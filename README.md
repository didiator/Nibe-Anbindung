# NIBE F1255 MQTT Gateway

MQTT-Gateway für Nibe F1255 Wärmepumpe basierend auf ProDino MKR Zero und dem MODBUS40-Protokoll.

## 🎯 Features

- ✅ **Temperatur-Sensoren** auslesen (Außen, Vorlauf, Rücklauf, Warmwasser, Sole)
- ✅ **Kurvenverschiebung** per MQTT setzen (dynamische Heizungssteuerung)
- ✅ **4x Relais** schaltbar per MQTT
- ✅ **Change-Detection** - nur Updates bei Wertänderungen
- ✅ **Retained Messages** - Werte bleiben nach Neustart verfügbar
- ✅ **Auto-Cleanup** - alte Register werden automatisch entfernt

## 📋 Hardware

- **ProDino MKR Zero** (Ethernet + RS485)
- **Nibe F1255** Wärmepumpe mit MODBUS40-Schnittstelle
- **Netzwerk**: DHCP oder statische IP
- **MQTT Broker**: z.B. Mosquitto

## 🔌 Anschluss

### RS485 Verbindung zur Nibe

Verbinde die ProDino RS485-Schnittstelle mit dem MODBUS40-Port der Nibe F1255:

```
ProDino RS485    →    Nibe MODBUS40
    A+ (Data+)   →    Pin 6 (A)
    B- (Data-)   →    Pin 8 (B)
    GND          →    Pin 5 (GND)
```

**Wichtig:** Verwende geschirmtes, verdrilltes Kabel (Cat5/6 Ethernet-Kabel funktioniert gut).

### Ethernet

- Verbinde ProDino mit deinem Netzwerk per Ethernet-Kabel
- DHCP ist aktiviert (IP wird automatisch bezogen)
- IP-Adresse wird beim Start über Serial ausgegeben (115200 Baud)

## 📡 MQTT Topics

### Sensor-Werte (Read-Only)

Alle Sensor-Werte werden unter `Nibe-WP/Sensoren/` published:

```
Nibe-WP/Sensoren/BT1_Aussentemperatur       # Außentemperatur (°C)
Nibe-WP/Sensoren/BT2_HeizungVorlauf         # Vorlauftemperatur (°C)
Nibe-WP/Sensoren/BT3_HeizungRuecklauf       # Rücklauftemperatur (°C)
Nibe-WP/Sensoren/BT6_WarmwasserVorlauf      # Warmwasser Ladung (°C)
Nibe-WP/Sensoren/BT7_WarmwasserOben         # Warmwasser oben (°C)
Nibe-WP/Sensoren/BT10_SoleEingang           # Sole Eingang (°C)
Nibe-WP/Sensoren/BT11_SoleAusgang           # Sole Ausgang (°C)
```

**Eigenschaften:**
- Werte sind auf ganze Zahlen gerundet (°C)
- Updates nur bei Änderungen (Change-Detection)
- Retained Messages (Werte bleiben nach Neustart)

### Kurvenverschiebung (Read/Write)

**Register 47011 - Offset System 1**

Topic: `Nibe-WP/Extern/Kurvenverschiebung`

**Wertebereich:** -10 bis +10 (Kelvin)

**Lesen:**
```bash
mosquitto_sub -h <broker-ip> -t "Nibe-WP/Extern/Kurvenverschiebung"
```

**Setzen:**
```bash
mosquitto_pub -h <broker-ip> -t "Nibe-WP/Extern/Kurvenverschiebung/set" -m "-7"
```

**Beispiel-Anwendung:**
- Wärmepumpe bei Solar-Überschuss "aufheizen" (z.B. -7 = 7K wärmer)
- Bei wenig Solar wieder zurücksetzen (z.B. -8 = 8K wärmer = weniger Offset)
- Dynamische Optimierung für Eigenverbrauch

### Relais (Read/Write)

4 Relais verfügbar (Relais 1-4):

**Topics:**
```
Nibe-WP/relay/1    # Relais 1
Nibe-WP/relay/2    # Relais 2
Nibe-WP/relay/3    # Relais 3
Nibe-WP/relay/4    # Relais 4
```

**Schalten:**
```bash
# Einschalten
mosquitto_pub -h <broker-ip> -t "Nibe-WP/relay/1" -m "ON"

# Ausschalten
mosquitto_pub -h <broker-ip> -t "Nibe-WP/relay/1" -m "OFF"
```

**Beispiel-Anwendung:**
- Externe Pumpen steuern
- Zusatzheizung schalten
- Signalleuchten ansteuern

### Status & Debug

```
Nibe-WP/status      # "online" wenn verbunden
Nibe-WP/comm        # Wichtige Events (WRITE_QUEUED, MQTT_READY)
Nibe-WP/debug       # Technische Details (CRC-Fehler, unbekannte Register)
```

## 🔧 Konfiguration

### ⚠️ WICHTIG: Erste Schritte nach dem Clone

**1. Konfigurationsdatei erstellen:**
```bash
cp config.h.example src/config.h
```

**2. MQTT Broker Einstellungen anpassen:**

Datei: `src/config.h`

```cpp
// MQTT Broker
IPAddress mqttServer(192, 168, 1, 10);  // IP des MQTT Brokers - ANPASSEN!
const int mqttPort = 1883;               // MQTT Port (Standard: 1883)
const char* mqttUser = "your-mqtt-user"; // MQTT Username - ANPASSEN!
const char* mqttPassword = "your-pass";  // MQTT Passwort - ANPASSEN!
```

**Hinweis:** Die Datei `src/config.h` wird durch `.gitignore` vom Git-Commit ausgeschlossen.
Das verhindert versehentliches Hochladen von Passwörtern!

### Register hinzufügen/entfernen

Datei: `src/main.cpp` - Funktion `initializeAllRegisters()`

**Neues Register hinzufügen:**
```cpp
addRegister(40XXX, "RegisterName", writable, divisor, expectedFromNibe);
//          ^^^^^  ^^^^^^^^^^^^^  ^^^^^^^^^  ^^^^^^^  ^^^^^^^^^^^^^^^^^
//          Adresse Name          true/false  10.0    true = Nibe sendet es
```

**Beispiel:**
```cpp
addRegister(40046, "Kompressor_Frequenz", false, 10.0, true);
```

**Parameter:**
- `address`: Nibe Register-Adresse (z.B. 40046)
- `name`: Eindeutiger Name (keine Leerzeichen!)
- `writable`: `true` wenn Register beschreibbar, `false` wenn read-only
- `divisor`: Teilungsfaktor (10.0 für Temperaturen, 1.0 für Ganzzahlen)
- `expectedFromNibe`: `true` wenn Nibe das Register automatisch sendet

**Register entfernen:**
1. Zeile mit `addRegister()` löschen/auskommentieren
2. Register zur `deprecatedRegs[]` Liste in `reconnectMQTT()` hinzufügen:

```cpp
const char* deprecatedRegs[] = {
  "Sensoren/AlterRegisterName",
  // ... weitere
};
```

Beim nächsten Start werden die Topics automatisch aus dem MQTT Broker gelöscht.

## 🚀 Installation & Upload

### PlatformIO

```bash
# Kompilieren
~/.platformio/penv/bin/platformio run

# OTA Upload (Gerät muss im Netzwerk sein)
python3 ota_upload.py

# Oder beides:
~/.platformio/penv/bin/platformio run && python3 ota_upload.py
```

### Über USB (erstmaliges Flashen)

```bash
# Upload über USB
platformio run --target upload --upload-port /dev/ttyACM0
```

## 📊 Monitoring

### MQTT Explorer

Empfohlenes Tool: [MQTT Explorer](http://mqtt-explorer.com/)

- Verbinde zu deinem MQTT Broker
- Browse Topics unter `Nibe-WP/`
- Sehe Echtzeit-Updates der Sensor-Werte
- Teste Write-Commands

### Mosquitto CLI

```bash
# Alle Nibe Topics monitoren
mosquitto_sub -h <broker-ip> -t "Nibe-WP/#" -v

# Nur Sensoren
mosquitto_sub -h <broker-ip> -t "Nibe-WP/Sensoren/#" -v

# Debug-Ausgaben
mosquitto_sub -h <broker-ip> -t "Nibe-WP/debug" -v
```

## 🔍 Troubleshooting

### Keine Sensor-Werte

1. **Serial Monitor prüfen** (115200 Baud):
   - Wird eine IP bezogen?
   - Verbindet MQTT?
   - Werden Nibe Frames empfangen?

2. **RS485 Verkabelung prüfen:**
   - A+ und B- korrekt?
   - GND verbunden?
   - Kabel geschirmt?

3. **Debug Topic überwachen:**
   ```bash
   mosquitto_sub -h <broker-ip> -t "Nibe-WP/debug" -v
   ```
   - CRC-Fehler? → Kabelprobleme
   - UNKNOWN_REG? → Register wird gesendet aber nicht konfiguriert

### Write-Command funktioniert nicht

1. **Prüfe Topic-Syntax:**
   ```bash
   # RICHTIG:
   mosquitto_pub -h <broker-ip> -t "Nibe-WP/Extern/Kurvenverschiebung/set" -m "-7"
   
   # FALSCH (ohne /set):
   mosquitto_pub -h <broker-ip> -t "Nibe-WP/Extern/Kurvenverschiebung" -m "-7"
   ```

2. **Überwache comm Topic:**
   ```bash
   mosquitto_sub -h <broker-ip> -t "Nibe-WP/comm" -v
   ```
   - Erscheint `WRITE_QUEUED`? → Command empfangen, wartet auf Token
   - Keine Reaktion? → MQTT Callback Problem

3. **Register writable?**
   - Prüfe `addRegister()` - 3. Parameter muss `true` sein
   - Nur Register mit `writable=true` können gesetzt werden

### Häufige CRC-Fehler

- **Ursache:** Störungen auf RS485-Leitung
- **Lösung:** 
  - Besseres/geschirmtes Kabel verwenden
  - Kabel kürzer halten
  - Von Stromleitungen fernhalten
- **Normal:** Gelegentliche CRC-Fehler sind ok, System recovered automatisch
- **Problematisch:** Ständige CRC-Fehler (> 10/Minute)

## 📚 Weitere Dokumentation

- [MQTT-BEFEHLE.md](MQTT-BEFEHLE.md) - Detaillierte MQTT-Kommandos
- [NIBE_REGISTER_LISTE.md](NIBE_REGISTER_LISTE.md) - Alle verfügbaren Register
- [DEBUG-STATUS.md](DEBUG-STATUS.md) - Entwickler-Dokumentation

## 🔐 Sicherheit

- MQTT läuft **ohne TLS** (lokales Netzwerk)
- User/Password sind **hardcoded** (für Produktion ändern!)
- Relais haben **keine Sicherheitsabfrage** (direkte Schaltung)
- **Nicht direkt ins Internet** exponieren

## 📝 Lizenz

MIT License - siehe LICENSE Datei

## 🙏 Credits

- Basiert auf [OpenHAB Nibe Binding](https://github.com/openhab/openhab-addons/tree/main/bundles/org.openhab.binding.nibeheatpump)
- ProDino MKR Zero Library von KMP Electronics
- MODBUS40 Protokoll-Dokumentation von Nibe

---

**Stand:** 12. Januar 2026  
**Firmware Version:** 1.0  
**Hardware:** ProDino MKR Zero  
**Kompatibel mit:** Nibe F1255, F1155, F1245 (MODBUS40)
