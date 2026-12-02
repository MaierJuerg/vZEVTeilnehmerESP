float readLocalEnergyMeter() {
  HTTPClient http;
  
  // Für Gen 2 / Plus / Pro / Gen 3 Geräte:
  String url = String("http://") + shellyIp + "/rpc/Shelly.GetStatus";
  
  // Falls du noch ein altes Gen 1 Gerät nutzt, verwende stattdessen:
  // String url = String("http://") + shellyIp + "/status";

  http.begin(url);
  int httpCode = http.GET();
  
  float power = 0.0;
  if (httpCode > 0) {
    String payload = http.getString();
    
    // Grösser dimensionieren bei Gen 2, da das JSON grösser ist
    StaticJsonDocument<2048> doc;
    DeserializationError error = deserializeJson(doc, payload);
    
    if (!error) {
      // Leistung auslesen (Pfad für Gen 2/Plus/Pro: switch:0 oder emeter:0)
      power = doc["switch:0"]["apower"] | doc["emeter:0"]["power"] | 0.0; 
    } else {
      Serial.print("JSON Parse Fehler: ");
      Serial.println(error.c_str());
    }
  } else {
    Serial.printf("Shelly HTTP-GET Fehler: %d\n", httpCode);
  }
  
  http.end();
  return power; // Positiv = Bezug, Negativ = Einspeisung
}