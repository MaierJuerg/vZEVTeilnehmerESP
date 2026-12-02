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
Als Beispiel ist die Shelly-Abfrage als Datei im Projekt enthalten. KI kann bei Problemen gut helfen.  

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


Der gPlugM kann zusätzlich seine Daten auch über MQTT versenden. 
Die Angaben dazu können in der Tasmota-Konfiguration vorgegeben werden (Einstellungen/MQTT).  
Es können im Script aber auch weitere Websend Aufrufe eingetragen werden. 
z.B. für die Weitermeldung der aktuellen Leistungs und Energie Werte an andere Empfänger.


## Konfiguration des vZEVTeilnehmerESP
Den ESP-Teilnehmer per USB mit einem PC/Laptop verbinden.  
Im Laptop die Arduino IDE starten und das .ino laden.  
Den Serial Monitor öffnen und den Reset Button drücken oder die Versorgungsspannung kurz trennen.  

Es kommt ein Hinweis, dass durch Eingabe von 'c' (in der Message-Zeile) innerhalb von 5 Sekunden 
die Konfiguration angepasst werden kann.  

Erfolgt keine Eingabe, startet der Sketch im Betriebsmodus  

Durch Eingabe von c werden im SerialMonitor die Möglichkeiten der Konfiguration aufgelistet  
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
- (" isStaticLease=on | isStaticLease=off")  
	Unterscheidet zwischen Vorgabe der IP durch den Router (static Lease mit der MAC-Adresse des ESP)
 oder der Anwendung der manuell erfassten Vorgabewerte zu ip, gw, sn
Die staticLease ist der robustere Weg, weil damit sichergestellt ist, dass keine doppelten IP-Zuordnungen erfolgen.
Bei Erfassung der eigenen Werte für ip/gw/sn könnte es zu einer Kollision mit einer bereits vergebenen IP-Adresse kommen.

- (" ip= \<adr\> | gw=\<adr\> | sn=\<adr\>")  
	die adressen in der form xxx.xxx.xxx.xxx des Teilnehmer-ESP  
	**Diese Adresse muss in seinem gPlugM Skript als Ziel im websend übereinstimmen**  
  	Die gw Adresse ist der Internet-gateway, normalerweise die IP des Routers  
	Die sn Adresse ist die ip-Maske, normalerweise 255.255.255.0  
		
- (" teilnehmerId=");  
	Die Teilnehmer-Nummer. Sie muss numerisch und innerhalb des vZEV unique sein  
	
- (" vzevUrl=z.B. mai3.ddnsking.com);
	die URL des vZEV-Verwalter-ESP  
	Der Verwalter muss, z.B. bei NoIp, einen Account haben und im Router einen Dynamic DNS aktivieren
und die Adresse und seine Credentials beim DNS Provider erfassen. Dies stellt sicher, dass bei Änderung der
eigenen Internet-Provider Adresse (ausser Kontrolle des Anwenders) die korrekte Weiterleitung der Meldungen erfolgen kann.  

	Im Verwalter-Router muss zusätzlich ein Port-Forwarding für Port 60000 und der IP-Adresse (default .199) des Verwalter-ESP eingerichtet sein.

- (" debug=on | debug=off")
  Mit debug=on werden zusätzliche Ausgaben im SerialMonitor gemacht.  
  
- (" info | exit");


### Ablauf zur Einrichtung des Teilnehmers 
Der vZEVTeilnehmerESP startet den Arduino WiFiManager.  
Der Manager prüft auf eine bereits vorhandene WiFi Konfiguration.  
Im Auslieferzustand ist kein WiFi vorgegeben - es muss eine Verbindung mit dem lokalen WAN des Teilnehmers eingerichtet werden.
**Ändert ein Teilnehmer sein WLAN oder sein WLAN-Passwort, sind die folgenden Schritte von neuem durchzuführen**

Mit einem Handy Einstellungen/Verbindungen/WLAN aufrufen.
Es muss das WLAN "vZEV Teilnehmer Setup" angezeigt und ausgewählt werden.
Jetzt im Browser des Handy eingeben  
http://192.168.4.1 (Achtung http**s**:// funktioniert nicht)  

Es erscheint ein Dialog mit der Auflistung der vorhandenen WLAN beim Teilnehmer. Ein 2.4 GHz WLAN auswählen (SSID) und das WLAN-Passwort setzen (Achtung: WLAN Name und Passwort sollten vom Teilnehmer, nicht vom Verwalter, verdeckt eingeben werden, um seine Privatsphäre nicht preiszugeben)

Nach einem Neustart des vZEVTeilnehmerESP verbindet er sich automatisch mit diesem Netzwerk.

Im SerialMonitor wird auch die MAC-Adresse des vZEVTeilnehmerESP ausgegeben. Diese ggf. für die statische Vergabe der IP im Router eintragen.


**Normalbetrieb des vZEVTeilnehmerESP:**
Der ESP-Teilnehmer erhält vom gPlugM alle 10 Sekunden einen http-POST mit den aktuellen Stromwerten 
Pi Bezugsleistung vom EW in kW
Po Einspeiseleistung ans EW in kW
Ei - Zählerstand Energie-Bezug des EW Zählers in kWh
Eo - Zählerstand Energie-Einspeisung des EW Zählers in kWh
-> die Zählerstände sind immer aufsteigend, überstehen somit auch Ausfälle der Geräte (gPlugM, ESP-Teilnehmer)

Die 4 Werte und seine aktuele Teilnehmer-Nummer sendet der ESP-Teilnehmer weiter per html POST an den ESP-Verwalter (ein separater esp32 beim [[vZEV-Verwalter]]).  

Der vZEVVerwalterESP summiert alle eingehenden Leistungswerte und gibt das resultat im Response der POST-Meldung an den ESP-Teilnehmer zurück. 
Der vZEVTeilnehmerESP steuert mit der Antwort seine beiden LED, grün für Überschuss im vZEV, rot für Mangel im vZEV.  

Überschuss heisst, dass der Teilnehmer zusätzlichen Strom zum vZEV-Tarif vergünstigt beziehen kann  

Mangel heisst, dass der Teilnehmer zusätzlichen Strom zum EW-Tarif beziehen muss  

LED-Ansteuerung mit externen LED:
[GPIO 12/14] ---> [Widerstand 220 Ω] ---> [Anode (+) LED (+) langes bein] ---> [Kathode (-) LED (-) kurzes bein] ---> GND  
LED-Anschluss an GPIO 9, rot, GPIO6 grün  
Mit einem espressif ESP32S3 Super Mini steht auch eine rgb LED zur Verfügung und es braucht keine zusätzlichen Lötarbeiten.  
rgbLedWrite(48, 0, 0, 0) -> LED Aus  
rgbLedWrite(48,20, 0, 0) -> LED Rot
rgbLedWrite(48, 0,20, 0) -> LED Grün  
Die Helligkeit (im Beispiel = 20) kann im Bereich 0..255 vorgegeben werden.

## Probleme mit der Auswahl des Boards / Hochladen des Codes
Mein fabrikneues Board konnte von der Arduino IDE nicht erkannt werden.  
Ich musste das Device von der USB Verbindung trennen und mit ständig gedrückter BOOT Taste wieder anstecken. 
Nach weiteren 2 Sekunden die boot-Taste freigeben. In der Arduino IDE ESP32S3 Dev Modul als Board einstellen.

Im Tools Menu Option USB CDC on boot auf  "enabled" stellen.
Upload versuchen

Der WifiManager hat noch kein Wifi-Setting und wartet auf 
192.168.4.1
Mit Handy auf WLAN vZEV Teilnehmer verbinden
Im Browser http://192.168.4.1 öffnen
Auswahl des Netzwerkes und das Setzen des Passwortes.

Im log wird die MAC-Adresse angezeigt. Im Router muss die statische IP  .198 an diese mac-adresse gebunden werden.

