# vZEVTeilnehmerESP

HW: Ein ESP32S3, Expressif Super Mini

## Funktion
Das Gerät wartet auf Websend Meldungen zu Leistung/Energie am Hausanschluss  

Die Daten werden per http-Post an einen vZEVVerwalterESP gesendet  

Der VerwalterESP summiert eingehende Meldungen und meldet im Respond die Anweisung zur Visualisierung
der aktuellen Gesamtleistung mittels blinkender LED's zurück

## Voraussetzungen
Das Gerät funktioniert im Zusammenhang mit einem gPlugM resp, einem Gerät, welches über Websend
die Stromdaten versenden kann (Pi, Po, Ei, Eo).  

Pi = Bezugs-Leistung in kWh (EW -> Hausanschluss)
Po = Einspeise-Leistung in kW (Hausanschluss -> EW)
Ei = Zählerstand Energie Bezug in kWh
Eo = Zählerstand Energie Einspeisung in kWh   

Durch Anpassung am Code können auch andere Geräte (z.B. Fronius) als Daten-Lieferant benutzt werden.

Als Empfänger der Daten kann ein vZEVVerwalterESP verwendet werden. Dieser wartet auf einkommende Meldungen und summiert die Leistung aller Teilnehmer.
Im Respond zur Meldung er basierend auf der aktuellen Gesamtleistung die Anweisung zum Blinken von LED's auf dem TeilnehmerESP an.  
Der Verwalter muss über das Internet erreichbar sein, z.B. über einen dns Dienst wie NoIp. 
Zusätzlich muss im Verwalter-Router ein Port-Forwarding auf Port 60000 eingerichtet sein 
(auf diesem Port wartet der VerwalterESP auf eintreffende Meldungen).  

Der vZEVTeilnehmer muss entweder:
- vom Router eine fixe IP-adresse erhalten
- seine IP-adresse durch Anpassung der Konfiguration im ESPTeilnehmer erhalten.  

## Vorkehrungen im gPlugM
Für andere Geräte als gPlugM muss ein analoges Verfahren eingerichtet werden
Im Standart-Script der gPlugM sind 2 Erweiterungen notwendig:

Im Router die IP des gPlugM ermitteln. Der gPlugM sollte als Device gPlug aufgeführt sein.  

Im Browser die Seite des Gerätes öfnnen (http://<ip des gPlugM) -> Achtung: https:// geht nicht

Auf der Tasmota-Seite im unteren Teil sind die weiterführenden Buttons aufgeführt.

Werkzeuge/Skript bearbeiten wählen

In der Sektion state vars eine timer-variable t1 ergänzen

`;Timer für den Push-Intervall (z.B. alle 10 Sekunden)`  
`t=0`  

und gegen Ende des Scriptes in der Sektion 
**>S**

`; Alle 10 Sekunden Daten an den Arduino pushen`  
`t+=1`  
`if t>=10 {`  
  `t=0`  
  `; Werte auslesen und per WebSend an den Arduino schicken`  
  `; Ersetze 192.168.X.YYY mit der statischen IP deines Arduinos`  
  ` =>websend [192.168.X.YYY] /gplug?Pi=%Pi%&Po=%Po%&Ei=%Ei%&Eo=%Eo%`  
  ` print Pi, Po, Ei, Eo an .198 gesendet`  
`}`  

------- TODO

der gPlugM kann zusätzlich seine Daten auch über MQTT versenden. 
Die Angaben dazu können in der Tasmota-Konfiguration vorgegeben werden (Einstellungen/MQTT).
Es können im Script aber auch mehrere websend Aufrufe, 
z.B. für die Weitermeldung der aktuellen Ei und Eo Zählerstände an andere Empfänger ergänzt werden.


## Ändern der Konfiguration im vZEVTeilnehmer
Den ESP-Teilnehmer per USB mit einem PC/Laptop verbinden.  
Im Laptop die Arduino IDE starten und das .ino laden.
Den Serial Monitor öffnen.  
Den ESP resetten.   
Es kommt ein Hinweis, dass durch Eingabe von 'c' (in der Message-Zeile) innerhalb von 5 Sekunden 
die Konfiguration angepasst werden kann.  

--- KONFIGURATIONS-MODUS AKTIV ---  
Befehle:  
- isStaticLease=on oder isStaticLease=off"  
- ip=<adr> | gw=<adr> | sn=<adr>")  
- teilnehmerId=<nr>  
- vzevUrl=<mai3.ddnsking.com>  
- debug=on | debug=off  
- info | exit"  

mit "info" kann die aktuelle Konfiguration angezeigt werden.

#### Mögliche Einstellungen:
- (" static=on | static=off");
	Unterscheidet zwischen statischer IP durch den Router oder der Anwendung
der Vorgabewerte ip, gw, sn

- (" ip= \<adr\> | gw=\<adr\> | sn=\<adr\>");
	die ip adresse in der form xxx.xxx.xxx.xxx des Teilnehmer-ESP
	**Diese Adresse muss in seinem gPlugM Skript als Ziel im websend übereinstimmen**  
  	Die gw Adresse ist der Internet-gateway, normalerweise die IP des Routers  
	Die sn Adresse ist die ip-Maske, normalerweise 255.255.255.0  
		
- (" teilnehmer=\<nr\>");  
	Die Teilnehmer-Nummer 1..8 welche auf dem ESP-Gehäuse steht  
	
- (" verwalter=<http://mai3.ddnsking.com:60000/vzev/update>");
	die URL des vZEV-Verwalter-ESP
	Im Verwalter-Router muss ein Port-Forwarding für Port 60000 und der IP-Adresse (default .199( des Verwalter-ESP eingerichtet sein
	
- (" info | exit");


**Aufgabe des Verwalters:**
Arduino-IDE muss installiert sein
Die Datei  .../vzevTeilnehmer.ino öffnen
Den code auf den ESP hochladen

**Ablauf zur Einrichtung des Teilnehmers**
Der ESP-Teilnehmer startet den Arduino WiFiManager. 
Der Manager prüft auf vorhandene WiFi Vorgabe. 
Im Auslieferzustand ist kein WiFi vorgegeben - es muss eine Verbindung mit dem lokalen WAN des Teilnehmers eingerichtet werden.

- Ändert ein Teilnehmer sein WLAN oder sein WLAN-Passwort, sind die folgenden Schritte von neuem durchzuführen

Mit einem Handy Einstellungen/Verbindungen/WLAN aufrufen.
Es muss das WLAN vZEV Teilnehmer Setup angewählt werden.
Jetzt im Browser des Handy eingeben
http://192.168.4.1 (Achtung http**s**:// funktioniert nicht)
Es erscheint ein Dialog mit der Auflistung der vorhandenen WLAN beim Teilnehmer. Ein 2.4 GHz WLAN auswählen (SSID) und das WLAN-Passwort setzen (Achtung: WLAN Name und Passwort sollten vom Teilnehmer, nicht vom Verwalter,  verdeckt eingeben werden, um seine Privatsphäre nicht preiszugeben)

Nach einem Neustart verbindet sich der ESP automatisch wieder mit diesem Netzwerk. 

Den Anweisungen für das Einrichten des gPlugM folgen
[[vZEV gPlugM]]



**Ablauf im ESP:**
Der ESP-Teilnehmer erhält vom gPlugM alle 10 Sekunden einen http-POST mit den aktuellen Stromwerten 
Pi Bezugsleistung vom EW in kW
Po Einspeiseleistung ans EW in kW
Ei - Zählerstand Energie-Bezug des EW Zählers in kWh
Eo - Zählerstand Energie-Einspeisung des EW Zählers in kWh
-> die Zählerstände sind immer aufsteigend, überstehen somit auch Ausfälle der Geräte (gPlugM, ESP-Teilnehmer)

Die 4 Werte und seine aktuele Teilnehmer-Nummer sendet der ESP-Teilnehmer weiter per html POST an den ESP-Verwalter (ein separater esp32 beim [[vZEV-Verwalter]]).

[[vZEV ESP-Verwalter]]

Der ESP-Verwalter summiert alle eingehenden Leistungswerte und gibt das resultat:
- im Response der POST-Meldung an den ESP-Teilnehmer zurück. Die Teilnehmer-Box steuert mit der Antwort seine beiden LED, grün für Überschuss im vZEV, rot für Mangel im vZEV. 
  Überschuss heisst, dass der Teilnehmer zusätzlichen Strom zum vZEV-Tarif vergünstigt beziehen kann
  Mangel heisst, dass der Teilnehmer zusätzlichen Strom zum EW-Tarif beziehen muss
- mittels MQTT an einen immer laufenden Python Task weiter
- der Python-Task 
  a) zeichnet die daten in eine datenbank auf
  b) aktualisiert eine Webseite mit Auflistung der aktuellen Leistung und seinem Energie Saldo des aktuellen Quartals. 
- Bei der vZEVMoerikon ist das http://mai3.ddnsking.com:5010.
  Login mit Benutzer teilnehmer und Passwort vZEVMoerikon


LED-Ansteuerung:
[GPIO 12/14] ---> [Widerstand 220 Ω] ---> [Anode (+) LED (+) langes bein] ---> [Kathode (-) LED (-) kurzes bein] ---> GND 

## Laden
Anfänglich probleme, musste device usb trennen, mit gedrückter BOOT taste wieder anstecken und nach weiteren 2 Sekunden die boot-Taste lösen

Als Board muss ESP32S3 Dev Modul eingestellt sein und es muss über Tools die Option USB CDC on boot auf  "enabled" gestellt werden.
Upload verlangen

Der WifiManager hat noch kein Wifi-Setting und wartet auf 
192.168.4.1
Mit Handy auf WLAN vZEV Teilnehmer verbinden
Im Browser http://192.168.4.1 öffnen
Auswahl des Netzwerkes und das Setzen des Passwortes.

LED-Anschluss an GPIO 9, rot, GPIO6 grün

Nach booten durch eingabe von c\<ENTER\> ggf. auf isLocal umstellen (Standard ist isExtern).
Notwendig, weil der lokale esp-Teilnehmer eine interne adresse für den esp-verwalter verwenden muss, externe esp-Teilnehmer aber die öffentliche Adresse mai3.ddnsking.com:60000

Im log wird die MAC-Adresse angezeigt. Im Router muss die statische IP  .198 an diese mac-adresse gebunden werden.

