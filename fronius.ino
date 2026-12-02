
Der Fronius-Wechselrichter (bzw. der integrierte Fronius Datamanager) 
verfügt über eine eigenständige Funktion namens Push Service, mit der
er aktiv Daten per HTTP-POST an einen externen Server senden kann.   

Hierbei muss man zwischen zwei Ansätzen unterscheiden, Pull und Push   
1. Pull 
Ein externes System (z. B. Home Assistant oder ein eigenes Skript) 
fragt den Wechselrichter aktiv über HTTP-Get-Anfragen ab. 
Dafür muss die lokale Solar API im Wechselrichter freigeschaltet sein

2. Push 
Hier stößt der Wechselrichter die Kommunikation an. 
Er schickt in einem festgelegten Intervall von sich aus einen 
Datensatz per HTTP-POST an eine Zieladresse im lokalen Netzwerk. 
Für diesen ausgehenden Weg muss die blockierte REST-API in der Regel 
nicht aktiviert sein, da der Datamanager die Daten eigenständig exportiert.

Step-by-Step: 
Push Service im Fronius einrichten
1. Vorbereitung am Fronius Webinterface
Im Browser die IP-Adresse des Fronius-Wechselrichters (bzw. Datamanagers)
aufrufen.Anmelden (als Admin oder Techniker, falls Zugangsdaten gesetzt sind).
Navigieren zu Einstellungen -> Push Service.
2. Neuer Push-Job anlegenAuf + Hinzufügen klicken.
Name: Freier Name (z. B. ESP_Push).
Datentyp: Meterdata (oder SiteData / CurrentData, je nach Fronius-Firmware).
Wichtig: Für den Stromsaldo (Bezug/Einspeisung) wird Meterdata benötigt 
(Daten des Fronius Smart Meters).
Intervall: Gewünschten Wert in Sekunden eintragen (z. B. 5 oder 10).
Server / URL: http://<IP-des-ESP>:<PORT>/<PFAD>
(Beispiel: [http://192.168.1.198/fronius]
Upload-Modus: HTTP POST.Format: JSON (oder JSON (Form data) je nach Datamanager-Version).

Im vZEVTeilnehmerESP die Werte an den vZEVVerwalter weiterleiten.
Hinweis: der Fronius könnte seine Werte direkt an den vZEVVerwalter senden,
dann fehlt aber die Auswertung und Anzeige der Antwort vom Verwalter (Stromsaldo im vZEV Netz)