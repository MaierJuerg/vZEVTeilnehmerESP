#include <WiFi.h>
#include <WebServer.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>

// --- Konfiguration, preferences variablen ---
// defaults in preferences-zuweisung
bool isStaticLease;
String ipStr;
String gwStr;
String snStr;
int teilnehmerId;
String vzevUrl;
String vzevPost;
bool debug;

// --- Pins für LEDs ---
// usb = hinten, sicht von oben auf den chip
const int PIN_LED_GREEN = 6; // 2. pin vorne rechts
const int PIN_LED_RED = 9;   // 2. pin vorne links
const int PIN_LED_BOARD = 8;  // blau

// --- Timing & Zustände ---
unsigned long lastPollTime = 0;
const long pollInterval = 10000; // Alle 10 Sekunden abfragen

// Globale Variablen für den Zustand
enum LedState { LED_OFF, LED_ON, LED_BLINK_GREEN, LED_BLINK_RED, LED_BOTH_ON };
volatile LedState currentLedState = LED_BOTH_ON; 
volatile int blinkFrequency = 1;

unsigned long lastBlinkTime = 0;
bool ledToggle = false;

volatile float pi = 0;
volatile float po = 0;
volatile float ei = 0;
volatile float eo = 0;

// Verwendung der vZEV Verwalter adresse beim POST
// local = 
Preferences preferences;
bool isLocal = false;

// Webserver auf Port 80
WebServer server(80);

// Task-Handles definieren
TaskHandle_t blinkTaskHandle = NULL;

// Deklarationen
void sendAndReceive(float pi, float po, float ei, float eo);


bool saveIpKey(const char* key, String rawVal) {
  rawVal.trim();
  IPAddress parsed;
  if (parsed.fromString(rawVal)) {
    preferences.putString(key, parsed.toString());
    Serial.printf("-> Gespeichert: %s = %s\n", key, parsed.toString().c_str());
    return true;
  } else {
    Serial.printf("-> Fehler: Ungueltige IPv4 fuer %s\n", key);
    return false;
  }
}


void loadPreferences() {
  preferences.begin("vzev-cfg", true);  // true = read_only
  isStaticLease = preferences.getBool("isStaticLease", true);
  ipStr = preferences.getString("ip_addr", "");
  gwStr = preferences.getString("gw_addr", "");
  snStr = preferences.getString("sn_addr", "");
  teilnehmerId = preferences.getInt("teilnehmerId", 0);
  vzevUrl = preferences.getString("vzevUrl", "");
  debug = preferences.getBool("debug", false);
  preferences.end(); 
}


void printCurrentConfig() {
  Serial.println("--- Aktuelle Konfiguration ---");

  Serial.printf("-> TeilnehmerId: %d\n", teilnehmerId);
  Serial.printf("-> StaticLease: %s\n", isStaticLease ? "true" : "false");
  Serial.printf("-> IP: %s | GW: %s | SN: %s\n",
                ipStr.length() ? ipStr.c_str() : "(leer)",
                gwStr.length() ? gwStr.c_str() : "(leer)",
                snStr.c_str());
  Serial.printf("-> vzevUrl: %s\n", vzevUrl.c_str());
  // In printCurrentConfig() statt der alten vzevUrl-Zeile:
  //Serial.printf("Debug Info -> len=%u, ptr=%p, val='%s'\n",
  //            static_cast<unsigned int>(vzevUrl.length()),
  //            vzevUrl.c_str(),
  //            vzevUrl.c_str());  
  Serial.printf("-> debug: %s\n", debug ? "true" : "false");  
  Serial.println();              
}

//void runConfigMenu(unsigned long timeoutMs = 120000) {
void runConfigMenu() {
  Serial.println("\n--- KONFIGURATIONS-MODUS AKTIV ---");
  Serial.println("Befehle:");
  Serial.println("  isStaticLease=on | isStaticLease=off");
  Serial.println("  ip=<adr> | gw=<adr> | sn=<adr>");
  Serial.println("  teilnehmerId=<nr>");
  Serial.println("  vzevUrl=<mai3.ddnsking.com>");
  Serial.println("  debug=on | debug=off");  
  Serial.println("  info | exit");

  preferences.begin("vzev-cfg", false);
  unsigned long lastActivity = millis();
  char buf[96];

  while (true) {
    if (Serial.available() > 0) {
      size_t len = Serial.readBytesUntil('\n', buf, sizeof(buf) - 1);
      if (len > 0) {
        buf[len] = '\0';
        if (buf[len - 1] == '\r') {
          buf[len - 1] = '\0';
        }
        lastActivity = millis();

        String cmd(buf);
        cmd.trim();
        
        Serial.println(cmd);
        if (cmd == "isStaticLease=on") {
          preferences.putBool("isStaticLease", true);
          isStaticLease = true;
          Serial.println("-> Gespeichert: isStaticLease = true");

        } else if (cmd == "isStaticLease=off") {
          preferences.putBool("isStaticLease", false);
          isStaticLease = false;
          Serial.println("-> Gespeichert: isStaticLease = false (DHCP)");

        } else if (cmd.startsWith("ip=")) {
          if (saveIpKey("ip_addr", cmd.substring(3))){
            ipStr = preferences.getString("ip_addr", "");
          };

        } else if (cmd.startsWith("gw=")) {
          if (saveIpKey("gw_addr", cmd.substring(3))) {
            gwStr = preferences.getString("gw_addr", "");
          };

        } else if (cmd.startsWith("sn=")) {
          if (saveIpKey("sn_addr", cmd.substring(3))) {
            snStr = preferences.getString("sn_addr", "");
          };

        } else if (cmd.startsWith("teilnehmerId=")) {
          const char* prefix = "teilnehmerId=";
          int id = cmd.substring(strlen(prefix)).toInt();
          if (id > 0) {
            preferences.putInt("teilnehmerId", id);
            Serial.printf("-> Gespeichert: teilnehmerId = %d\n", id);
          } else {
            Serial.println("-> Fehler: teilnehmerId=<nr> muss > 0 sein");
          }
        // http://mai3.ddnsking.com:60000/vzev/verwaltung
        } else if (cmd.startsWith("vzevUrl=")) {
          const char* prefix = "vzevUrl=";
          vzevUrl = cmd.substring(strlen(prefix));
          vzevUrl.trim();
          // Direkt nach vzevUrl.trim() beim Speichern:
          Serial.printf("Debug Save -> len=%u, ptr=%p, val='%s'\n",
              static_cast<unsigned int>(vzevUrl.length()),
              vzevUrl.c_str(),
              vzevUrl.c_str());          
          size_t written = preferences.putString("vzevUrl", vzevUrl);
          String check = preferences.getString("vzevUrl", "");
          Serial.printf("Geschriebene Bytes: %u | Geladen: %s\n",
              static_cast<unsigned int>(written), check.c_str());
                
        } else if (cmd == "debug=on") {
          preferences.putBool("debug", true);
          Serial.println("-> Gespeichert: DEBUG ON");

        } else if (cmd == "debug=off") {
           preferences.putBool("debug", false);
          Serial.println("-> Gespeichert: DEBUG OFF");

        } else if (cmd == "info") {
          printCurrentConfig();

        } else if (cmd == "exit") {
          Serial.println("-> Verlasse Konfiguration...");
          break;

        } else if (cmd.length() > 0) {
          Serial.println("-> Unbekannter Befehl");
        }
      }
    }
    delay(10);
  }

  preferences.end();
}


// Konfiguration per Serieller Schnittstelle beim Booten
void checkSerialConfig() {
  Serial.println("Drücke 'c' innerhalb von 5 Sekunden, um die Konfiguration zu öffnen...");
  
  unsigned long startTime = millis();
  bool enterConfig = false;

  while (millis() - startTime < 5000) { 
    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'c' || c == 'C') {
        enterConfig = true;
        break;
      }
    }
  }

  if (enterConfig) {
    runConfigMenu();
  } else {  // ohne konfigurationsänderung
    Serial.println("Normaler Start fortgesetzt...");
  }

}

void updateLedsNonBlocking() {
  unsigned long currentMillis = millis();
  
  if (currentLedState == LED_BOTH_ON) {
    digitalWrite(PIN_LED_GREEN, HIGH);
    digitalWrite(PIN_LED_RED, HIGH);
    return;
  }

  if (blinkFrequency < 1) blinkFrequency = 1;
  
  unsigned long interval = 1000 / (2 * blinkFrequency);

  if (currentMillis - lastBlinkTime >= interval) {
    lastBlinkTime = currentMillis;
    ledToggle = !ledToggle;

    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_RED, LOW);
    rgbLedWrite(48, 0, 0, 0); // mit onboard led

    if (currentLedState == LED_BLINK_GREEN) {
      digitalWrite(PIN_LED_GREEN, ledToggle ? HIGH : LOW);
      if (ledToggle) rgbLedWrite(48, 0, 50, 0);
      else rgbLedWrite(48, 0, 0, 0);

    } else if (currentLedState == LED_BLINK_RED) {
      digitalWrite(PIN_LED_RED, ledToggle ? HIGH : LOW);
      if (ledToggle) rgbLedWrite(48, 50, 0, 0);
      else rgbLedWrite(48, 0, 0, 0);
    }
  }
}

void blinkTask(void *pvParameters) {
  for(;;) {   
    updateLedsNonBlocking();
    vTaskDelay(pdMS_TO_TICKS(10)); // Kurze Pause, um den Task nicht zu überlasten
  }
  vTaskDelete(NULL);
}

bool plausibleGplugWerte(float current_bezug, float current_einspeisung, float zaehler_bezug, float zaehler_einspeisung) {

      bool plausibel = true;
      // auf plausible werte prüfen
      if (current_bezug < 0){
        Serial.print("fehler: current_bezug < 0: ");Serial.println(current_bezug);
        plausibel = false;
      }
      if (current_bezug > 50000){
        Serial.print("fehler: current_bezug > 50: ");Serial.println(current_bezug);
        plausibel = false;
      }
      if (current_einspeisung < 0){
        Serial.print("fehler: current_einspeisung < 0: ");Serial.println(current_einspeisung);
        plausibel = false;
      }
      if (current_einspeisung > 50000){
        Serial.print("fehler: current_einspeisung > 50: ");Serial.println(current_einspeisung);
        plausibel = false;
      }
      // zähler-werte
      // neustart arduino, noch kein alter zählerstand
      if (ei == 0) return plausibel;

      if (zaehler_bezug - ei < 0){
        Serial.print("fehler: zaehler_bezug - ei < 0: ");Serial.println(zaehler_bezug - ei);
        plausibel = false;
      }

      if (zaehler_bezug - ei > 10000){
        Serial.print("fehler: zaehler_bezug - ei > 10: ");Serial.println(zaehler_bezug - ei);
        plausibel = false;
      }

      if (zaehler_einspeisung - eo < 0){
        Serial.print("fehler: zaehler_einspeisung - eo < 0: ");Serial.println(zaehler_einspeisung - eo);
        plausibel = false;
      }

      if (zaehler_einspeisung - eo > 10000){
        Serial.print("fehler: zaehler_einspeisung - eo > 10: ");Serial.println(zaehler_einspeisung - eo);
        plausibel = false;
      }
  return plausibel;
}


void handleGplugData() {
  if (server.hasArg("Pi") && server.hasArg("Po")) {
      float current_bezug = server.arg("Pi").toFloat() * 1000;
      float current_einspeisung = server.arg("Po").toFloat() * 1000;
      float zaehler_bezug = server.arg("Ei").toFloat() * 1000;
      float zaehler_einspeisung = server.arg("Eo").toFloat() * 1000;
      
      // Bestägigung an gPlug
      server.send(200, "text/plain", "OK");


      if (plausibleGplugWerte(current_bezug, current_einspeisung, zaehler_bezug, zaehler_einspeisung)) {
        // Werte in globale Variablen schreiben (falls andere Teile sie brauchen)
        pi = current_bezug;
        po = current_einspeisung;
        ei = zaehler_bezug;
        eo = zaehler_einspeisung;

        Serial.print("gPlug empfangen -> Bezug: "); Serial.print(current_bezug, 0); 
        Serial.print(" W | Einspeisung: "); Serial.print(current_einspeisung, 0);  Serial.print(" W | ");
        Serial.print("zaehler Bezug: "); Serial.print(zaehler_bezug, 0);
        Serial.print(" W | zaehler Einspeisung: "); Serial.print(zaehler_einspeisung, 0); Serial.println(" W");

        // JETZT genau einmal an den Server senden
        sendAndReceive(pi, po, ei, eo);
      }


  } else {
      server.send(400, "text/plain", "Missing arguments");
  }
}


void sendAndReceive(float pi, float po, float ei, float eo) {

  // blaue led an
  rgbLedWrite(48, 0, 0, 50); // Blau an (R, G, B)

  HTTPClient http;
  String gesamtUrl = "http://" + vzevUrl + ":60000/vzev/update";

  if (debug) {
    Serial.print("gesamtUrl: "); Serial.println(gesamtUrl);
  }

  http.begin(gesamtUrl);
  http.addHeader("Content-Type", "application/json");

  char teilnehmer[24];
  snprintf(teilnehmer, sizeof(teilnehmer), "teilnehmer_%02d", teilnehmerId);

  StaticJsonDocument<200> reqDoc;
  reqDoc["id"] = teilnehmer;
  reqDoc["pi"] = pi;
  reqDoc["po"] = po;
  reqDoc["ei"] = ei;
  reqDoc["eo"] = eo;
  String requestBody;
  serializeJson(reqDoc, requestBody);

  int httpResponseCode = http.POST(requestBody);

  if (httpResponseCode > 0) {

    String responseString = http.getString();

    if (debug) {
      Serial.print("Response: "); Serial.println(responseString);
    }
    StaticJsonDocument<250> resDoc;
    DeserializationError error = deserializeJson(resDoc, responseString);
    
    if (!error) {
      String ledStateStr = resDoc["state"] | "off";
      if (ledStateStr == "green_blink") currentLedState = LED_BLINK_GREEN;
      else if (ledStateStr == "red_blink") currentLedState = LED_BLINK_RED;
      else if (ledStateStr == "both_on") currentLedState = LED_BOTH_ON;
      else currentLedState = LED_OFF;

      blinkFrequency = resDoc["freq"] | 1;
      float vZEV = resDoc["vZEV"] | 0.0f;
      
      if (debug) {
        Serial.printf("Server-Antwort erfolgreich geparst -> State: %s, Freq: %d, vZEV: %.2f\n", 
                    ledStateStr.c_str(), blinkFrequency, vZEV);
      }
    } else {  // error beim parsen
        Serial.print("Fehler beim Parsen der Server-Antwort: ");
        Serial.println(error.c_str());
    }
  } else {  // response code = 0
    currentLedState = LED_BOTH_ON;
    Serial.println("kein response, beide LED");
  }
  http.end();

  // blaue led aus
  rgbLedWrite(48, 0, 0, 0); // Blau an (R, G, B)
}


void setup() {

  // 1. CPU-Takt auf 80 MHz senken (spart ca. 20-30 mA im Peak)
  setCpuFrequencyMhz(80); 

  Serial.begin(115200);
  delay(500);

  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  
  digitalWrite(PIN_LED_GREEN, HIGH);
  digitalWrite(PIN_LED_RED, HIGH);

  loadPreferences();
  checkSerialConfig();  // prüfe auf eingabe von c im serialMonitor

  printCurrentConfig();

  WiFiManager wm;
  IPAddress ip, gw, sn;

  if (isStaticLease) {
    // Router setzt Werte anhand der MAC-Adresse per DHCP
    Serial.println("ip von router ueber MAC + DHCP");
  } else {
    bool ipOk = ip.fromString(ipStr);
    bool gwOk = gw.fromString(gwStr);
    bool snOk = sn.fromString(snStr);

    if (!ipOk) {
      Serial.printf("ip mit falschem Format: %s\n", ipStr.c_str());
    }
    if (!gwOk) {
      Serial.printf("gw mit falschem Format: %s\n", gwStr.c_str());
    }
    if (!snOk) {
      Serial.printf("sn mit falschem Format: %s\n", snStr.c_str());
    }

    if (ipOk && gwOk && snOk) {
      wm.setSTAStaticIPConfig(ip, gw, sn, gw);  // zweiter gw als dns1
      Serial.printf("Selbst gesetzte IP aktiv: %s (GW: %s, SN: %s)\n",
                    ip.toString().c_str(), gw.toString().c_str(), sn.toString().c_str());
    } else {
      Serial.println("Ungueltige IP/GW/SN -> Fallback auf DHCP");
    }
  }


  char hostname[24];
  snprintf(hostname, sizeof(hostname), "vZEV-Teilnehmer_%02d", teilnehmerId);
  WiFi.setHostname(hostname);

  bool res = wm.autoConnect("vZEV-Teilnehmer-Setup");
  if(!res) {
    Serial.println("Verbindung fehlgeschlagen, Neustart...");
    ESP.restart();
  }

  Serial.printf("Aktive Netz-Config -> IP: %s | GW: %s | SN: %s | DNS1: %s | DNS2: %s\n",
              WiFi.localIP().toString().c_str(),
              WiFi.gatewayIP().toString().c_str(),
              WiFi.subnetMask().toString().c_str(),
              WiFi.dnsIP(0).toString().c_str(),
              WiFi.dnsIP(1).toString().c_str());

  Serial.print("vZEVTeilnehmer MAC-Adresse: ");
  Serial.println(WiFi.macAddress());
  Serial.println("Mit WLAN verbunden!");

  Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());

  server.on("/gplug", HTTP_GET, handleGplugData);
  server.begin();
  Serial.println("Arduino Webserver für gPlug gestartet.");

  // Blink Task starten
  xTaskCreatePinnedToCore(
    blinkTask, "BlinkTask", 2048, NULL, 
    2, &blinkTaskHandle, 1
  );

  // strom sparen
  esp_wifi_set_ps(WIFI_PS_MAX_MODEM);

}

void loop() {
  server.handleClient();
  vTaskDelay(pdMS_TO_TICKS(10));
}