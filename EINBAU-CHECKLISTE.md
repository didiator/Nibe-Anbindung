# Checkliste vor Einbau - Nibe Modbus Gateway

## ✅ Hardware-Vorbereitung

### 1. RS485-Verkabelung klären
- [ ] **Welcher Modbus-Port an der Nibe F1255 wird verwendet?**
  - Modbus 40 (Standardport für Nibe) oder anderer?
  - Position am Gerät lokalisieren
  
- [ ] **Kabeltyp vorhanden?**
  - Empfohlen: Geschirmtes Twisted-Pair Kabel
  - Mindestens 2-adrig (A/B), besser 3-adrig (A/B/GND)
  - Maximale Kabellänge: 1000m (bei 9600 Baud)
  
- [ ] **Kabellänge messen**
  - Von Nibe-Position bis Gateway-Montageort
  - Kabelweg vorplanen (Kabelkanäle, Durchführungen)

- [ ] **Abschlusswiderstände prüfen**
  - 120Ω Terminierung am Kabelende nötig?
  - Bei Leitungen >10m empfohlen

### 2. Ethernet-Verkabelung
- [ ] **Netzwerkanschluss am Montageort vorhanden?**
  - CAT5/CAT6 Ethernet-Kabel
  - Länge messen (max. 100m)
  - Switch/Router-Port verfügbar?

- [ ] **IP-Adresse festlegen**
  - DHCP verfügbar? ✅ (aktuell aktiv)
  - Feste IP gewünscht? (dann im Code ändern)
  - Aktuelle IP: `192.168.2.4` (via DHCP)

- [ ] **MQTT Broker erreichbar?**
  - Broker: `192.168.2.1:1883`
  - Test: `ping 192.168.2.1` ✅
  - Firewall-Regeln prüfen

### 3. Stromversorgung
- [ ] **USB-C Netzteil vorhanden?**
  - Mindestens 5V / 1A
  - Steckdose am Montageort verfügbar?
  - Kabelweg für USB-C Kabel

- [ ] **Alternative: PoE möglich?**
  - ProDino MKR Zero hat kein PoE
  - PoE-Splitter wäre nötig (nicht empfohlen)

### 4. Montageort
- [ ] **Wo wird das Gateway montiert?**
  - In Nähe der Nibe (kurzes RS485-Kabel)
  - Oder in Nähe des Netzwerkschranks (kurzes Ethernet)
  - Kompromiss: Mittelweg
  
- [ ] **Hutschienen-Montage geplant?**
  - ProDino MKR Zero hat Hutschienen-Halterung
  - Gehäuse vorhanden? (empfohlen gegen Staub)

- [ ] **Umgebungstemperatur OK?**
  - Betriebstemperatur: 0-70°C
  - Nicht in direkter Sonneneinstrahlung
  - Nicht in Nähe von Heizkörpern

---

## ⚙️ Nibe F1255 Konfiguration

### 5. Modbus-Einstellungen prüfen
- [ ] **Modbus in Nibe aktiviert?**
  - Menü: `Service → Modbus → Modbus aktivieren`
  
- [ ] **Slave-ID korrekt?**
  - Standard: `1` (im Code: `MODBUS_SLAVE_ID = 1`)
  - Falls anders: Code anpassen!
  
- [ ] **Baudrate prüfen**
  - Standard: `9600 Baud` (im Code fest)
  - Nibe-Menü: `Service → Modbus → Baudrate`
  
- [ ] **Parität/Stopbits**
  - Standard: `8N1` (8 Datenbits, No Parity, 1 Stopbit)
  
- [ ] **Welche Register werden benötigt?**
  - Standard-Register OK? (siehe MQTT-BEFEHLE.md)
  - Zusätzliche Register? → Liste erstellen

### 6. Zugriffsrechte
- [ ] **Service-Menü zugänglich?**
  - PIN-Code vorhanden?
  - Installateurszugang nötig?

---

## 💻 Software-Vorbereitung

### 7. Code anpassen (falls nötig)
- [ ] **MAC-Adresse ändern?**
  - Aktuell: `DE:AD:BE:EF:FE:ED`
  - Bei mehreren Gateways: MUSS geändert werden!
  - Zeile 35 in `src/main.cpp`

- [ ] **MQTT Konfiguration prüfen**
  - Broker IP korrekt? (`192.168.2.1`)
  - Credentials korrekt? (`mqttuser` / `dgl150582`)
  - Base Topic OK? (`Nibe-WP`)

- [ ] **Nibe Modbus Slave-ID**
  - Im Code: `MODBUS_SLAVE_ID = 1`
  - Mit Nibe-Einstellung abgleichen!

- [ ] **Zusätzliche Register hinzufügen?**
  - Entweder im Code (`initializeDefaultRegisters()`)
  - Oder später via MQTT (flexibler!)

### 8. Test-Upload durchführen
- [ ] **Code kompilieren**
  ```bash
  ~/.platformio/penv/bin/platformio run
  ```
  
- [ ] **OTA-Upload testen** ✅ (erfolgreich getestet!)
  ```bash
  python3 ota_upload.py
  ```

- [ ] **Serial Monitor prüfen**
  - Verbindung mit 115200 Baud
  - Version anzeigen lassen
  - Netzwerk-Status prüfen (`NET`)

---

## 🔧 Installation & Inbetriebnahme

### 9. Schritt-für-Schritt Einbau
- [ ] **1. Nibe AUSSCHALTEN**
  - Stromlos machen (Sicherung raus!)
  - 5 Minuten warten
  
- [ ] **2. RS485 an Nibe anschließen**
  - A → A (oder +)
  - B → B (oder -)
  - GND → GND (falls vorhanden)
  - Schirm auf einer Seite erden
  
- [ ] **3. RS485 am Gateway anschließen**
  - A/+ an Klemme 1 (RS485+)
  - B/- an Klemme 2 (RS485-)
  - Siehe ProDino Pinout
  
- [ ] **4. Ethernet anschließen**
  - RJ45 Kabel einstecken
  - Link-LED prüfen
  
- [ ] **5. USB-C Stromversorgung**
  - Netzteil anschließen
  - Power-LED leuchtet?
  
- [ ] **6. Nibe wieder EINSCHALTEN**

### 10. Funktionstest
- [ ] **LED-Status prüfen**
  - Gelbe LED langsam blinkend? → Alles OK
  - Gelbe LED schnell blinkend? → MQTT/Modbus Fehler
  - Siehe `LED-STATUS.md`

- [ ] **Ping-Test**
  ```bash
  ping 192.168.2.4
  ```
  
- [ ] **MQTT-Verbindung prüfen**
  ```bash
  mosquitto_sub -h 192.168.2.1 -u mqttuser -P dgl150582 \
    -t "Nibe-WP/#" -v
  ```
  
- [ ] **Erste Werte sichtbar?**
  - Nach max. 60 Sekunden sollten Werte kommen
  - Temperaturen plausibel?

- [ ] **Modbus-Kommunikation OK?**
  - Werte != 0 oder Fehlerwerte?
  - Bei Fehler: Verkabelung prüfen!

### 11. Relay-Test (optional)
- [ ] **Relays frei verdrahtet?**
  - Keine Last angeschlossen beim ersten Test!
  
- [ ] **Test via MQTT**
  ```bash
  mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
    -t "Nibe-WP/relay/1" -m "ON"
  ```
  
- [ ] **Klick-Geräusch hörbar?**

---

## 📋 Dokumentation & Notizen

### 12. Für später dokumentieren
- [ ] **Kabelfarben notieren**
  - RS485 A → Farbe?
  - RS485 B → Farbe?
  
- [ ] **IP-Adresse notieren**
  - Falls DHCP: MAC-Adresse im Router fixieren?
  
- [ ] **Passwörter sicher speichern**
  - OTA-Password: `dgl150582`
  - MQTT-Password: `dgl150582`
  
- [ ] **Register-Liste pflegen**
  - Welche Register wurden hinzugefügt?
  - Dokumentation aktualisieren

---

## ⚠️ Troubleshooting-Vorbereitung

### 13. Tools bereithalten
- [ ] **Multimeter**
  - Spannungsmessung (RS485)
  - Durchgangsprüfung
  
- [ ] **USB-C Kabel & Laptop**
  - Für Serial Monitor
  - Falls OTA nicht funktioniert
  
- [ ] **Netzwerkkabel (Ersatz)**
  
- [ ] **USB-C Netzteil (Ersatz)**

### 14. Kontakte
- [ ] **Nibe Support-Nummer notieren**
- [ ] **Elektriker-Kontakt** (falls nötig)

---

## 🎯 Kritische Punkte

**VOR dem Einbau unbedingt klären:**

1. **Modbus Slave-ID der Nibe F1255**  
   → Im Code muss `MODBUS_SLAVE_ID` übereinstimmen!

2. **RS485 Kabelweg und -länge**  
   → Bei >50m: Terminierung planen

3. **Netzwerk-Zugang am Montageort**  
   → Ethernet-Kabel und Switch-Port

4. **Stromversorgung**  
   → USB-C Netzteil und Steckdose

5. **MQTT Broker läuft?**  
   → Test: `mosquitto_pub/sub` Befehle

---

## 📞 Support

Bei Problemen:
1. `LED-STATUS.md` konsultieren
2. Serial Monitor (115200 Baud) auslesen
3. MQTT-Log prüfen
4. Modbus-Verkabelung durchmessen

**Logs aktivieren:** Bereits im Code integriert (Serial.println)
