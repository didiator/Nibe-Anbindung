# MQTT-Befehle - Nibe Modbus Gateway

**Stand:** 12. Januar 2026 - **PRODUKTIV**

## 📡 Übersicht

Der Gateway liest Sensor-Werte von der Nibe F1255 und ermöglicht das Setzen der Kurvenverschiebung sowie Relais-Steuerung über MQTT.

---

## 📖 Sensor-Werte (Read-Only)

### Verfügbare Register

Alle Werte werden automatisch gelesen und bei Änderungen published:

| Topic | Register | Beschreibung | Einheit |
|-------|----------|--------------|---------|
| `Nibe-WP/Sensoren/BT1_Aussentemperatur` | 40004 | Außentemperatur | °C |
| `Nibe-WP/Sensoren/BT2_HeizungVorlauf` | 40008 | Vorlauftemperatur | °C |
| `Nibe-WP/Sensoren/BT3_HeizungRuecklauf` | 40012 | Rücklauftemperatur | °C |
| `Nibe-WP/Sensoren/BT6_WarmwasserVorlauf` | 40014 | WW Ladung | °C |
| `Nibe-WP/Sensoren/BT7_WarmwasserOben` | 40013 | WW oben | °C |
| `Nibe-WP/Sensoren/BT10_SoleEingang` | 40015 | Sole Eingang | °C |
| `Nibe-WP/Sensoren/BT11_SoleAusgang` | 40016 | Sole Ausgang | °C |

### Lesen

```bash
# Alle Sensoren abonnieren
mosquitto_sub -h 192.168.2.1 -t "Nibe-WP/Sensoren/#" -v

# Einzelnen Sensor
mosquitto_sub -h 192.168.2.1 -t "Nibe-WP/Sensoren/BT1_Aussentemperatur"
```

**Eigenschaften:**
- ✅ Werte als ganze Zahlen (°C)
- ✅ Updates nur bei Änderungen (Change-Detection)
- ✅ Retained Messages (Werte bleiben nach Neustart)
- ✅ Initial "undefined" bis erste Daten von Nibe kommen

---

---

## ✍️ Kurvenverschiebung setzen (Read/Write)

**Register 47011** - Offset System 1 (Heizkurve verschieben)

### Beschreibung

Die Kurvenverschiebung verschiebt die gesamte Heizkurve um einen Offset:
- **Negative Werte** (z.B. -7) = Wärmepumpe heizt **wärmer** (höhere Vorlauftemperatur)
- **Positive Werte** (z.B. +3) = Wärmepumpe heizt **kühler** (niedrigere Vorlauftemperatur)

**Wertebereich:** -10 bis +10 (Kelvin)

### Anwendungsfall: Solar-Eigenverbrauch

```bash
# Bei Solar-Überschuss: WP "aufheizen" (mehr Energie speichern)
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/Extern/Kurvenverschiebung/set" -m "-7"

# Bei wenig Solar: Zurück zu normal
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/Extern/Kurvenverschiebung/set" -m "-8"
```

### Aktuellen Wert lesen

```bash
mosquitto_sub -h 192.168.2.1 -t "Nibe-WP/Extern/Kurvenverschiebung" -C 1
```

### Hinweise

- ⚠️ Änderungen wirken **sofort** auf die Vorlauftemperatur
- ⚠️ Wert wird in der Nibe **persistent** gespeichert
- ✅ Nibe bestätigt Änderung automatisch (kein extra ACK nötig)
- ✅ Change-Detection: Wert erscheint nur im MQTT wenn er sich ändert

---

## 🔌 Relais steuern

4 Relais verfügbar zum Schalten externer Geräte.

### Einschalten

```bash
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/1" -m "ON"
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/2" -m "ON"
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/3" -m "ON"
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/4" -m "ON"
```

### Ausschalten

```bash
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/1" -m "OFF"
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/2" -m "OFF"
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/3" -m "OFF"
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/relay/4" -m "OFF"
```

### Anwendungsbeispiele

- Externe Sole-Pumpe steuern
- Zusatzheizung schalten
- Speicherladepumpe ansteuern
- Signalleuchte für Betriebszustände

### Technische Daten (ProDino MKR Zero)

- **Schaltleistung:** 10A @ 250VAC / 10A @ 30VDC
- **Typ:** SPST Relais (1x Schließer)
- **Galvanisch getrennt** vom Controller

---

## 📊 Status & Debug Topics

### Status

```bash
# Gateway online?
mosquitto_sub -h 192.168.2.1 -t "Nibe-WP/status"
# Output: "online"
```

### Kommunikations-Log

```bash
# Wichtige Events (WRITE_QUEUED, MQTT_READY)
mosquitto_sub -h 192.168.2.1 -t "Nibe-WP/comm" -v
```

**Mögliche Meldungen:**
- `MQTT_READY` - Gateway verbunden und bereit
- `WRITE_QUEUED` - Write-Befehl empfangen, wartet auf Token
- `SUBSCRIBED:X_topics` - MQTT Subscriptions erfolgreich

### Debug-Informationen

```bash
# CRC-Fehler, unbekannte Register, etc.
mosquitto_sub -h 192.168.2.1 -t "Nibe-WP/debug" -v
```

**Typische Debug-Meldungen:**
- `UNKNOWN_REG:43005=...` - Register wird von Nibe gesendet aber nicht konfiguriert
- `CRC_ERR:calc=0xXX,recv=0xYY` - Checksummen-Fehler (Leitung gestört)
- `CRC_ERR_FLUSH` - RS485 Buffer geleert nach mehrfachen Fehlern

---

## 🔧 Erweiterte Konfiguration

### MQTT Broker Einstellungen ändern

Datei: `src/main.cpp` (Zeilen 35-40)

```cpp
const char* mqttServer = "192.168.2.1";
const int mqttPort = 1883;
const char* mqttUser = "mqttuser";
const char* mqttPassword = "dgl150582";
const char* mqttBaseTopic = "Nibe-WP";
```

### Neue Register hinzufügen

Siehe [README.md](README.md#konfiguration) für Details.

---

## 🎯 Node-RED Integration

### Flow-Beispiel: Solar-Eigenverbrauch

```json
[
  {
    "type": "mqtt in",
    "topic": "Solar/Leistung",
    "name": "Solar-Leistung"
  },
  {
    "type": "function",
    "func": "// Bei > 2kW Überschuss: WP aufheizen\nif (msg.payload > 2000) {\n  return {payload: '-7'};\n} else {\n  return {payload: '-8'};\n}"
  },
  {
    "type": "mqtt out",
    "topic": "Nibe-WP/Extern/Kurvenverschiebung/set"
  }
]
```

### Sensor-Werte lesen

```javascript
// Node-RED Function Node
msg.payload = {
  aussen: msg.payload.BT1_Aussentemperatur,
  vorlauf: msg.payload.BT2_HeizungVorlauf,
  warmwasser: msg.payload.BT7_WarmwasserOben
};
return msg;
```

---

## 📝 Hinweise

### Change-Detection

- Sensor-Werte werden **nur bei Änderungen** published
- Spart MQTT-Traffic und Last
- Initialer Wert wird **immer** gesendet (auch wenn gleich)
- Retained Messages bleiben nach Neustart verfügbar

### Retained Messages

Alle Sensor- und Status-Topics verwenden **retained=true**:
- MQTT-Clients bekommen sofort den letzten Wert beim Subscribe
- Ideal für Node-RED, Home Assistant, etc.
- Initial "undefined" wird durch echte Werte überschrieben

### Write-Protokoll

Kurvenverschiebung verwendet Nibe-Write-Token-Mechanismus:
1. MQTT Command empfangen → `WRITE_QUEUED`
2. Warte auf WRITE_TOKEN von Nibe
3. Sende Write-Frame mit Checksum
4. Nibe bestätigt und übernimmt Wert

**Normal:** 1-3 Sekunden bis Wert übernommen wird

---

**Letzte Aktualisierung:** 12. Januar 2026  
**Firmware:** v1.0  
**Autor:** DGL


### Status (10. Januar 2026)

**⚠️ IMPLEMENTIERT, ABER NOCH NICHT FUNKTIONSFÄHIG**

Die Write-Funktionalität wurde implementiert basierend auf dem OpenHAB Nibe Binding:
- ✅ REQUEST-Frame-Format (0xC0 statt 0x5C)
- ✅ Write-Token-Queue-Mechanismus (wartet auf 0x6B Token von Nibe)
- ✅ 32-bit Werte statt 16-bit
- ✅ Checksum inkl. START-Byte (XOR über alle Bytes)
- ❌ **Problem**: MQTT Callback empfängt keine `/set`-Nachrichten
  - WRITE_TOKEN wird korrekt erkannt
  - Aber WRITE_QUEUED erscheint nicht
  - Ursache noch unklar (Subscribe ist korrekt, Callback-Logik ist korrekt)

### Write-Befehl Format (wenn funktionsfähig)

```bash
mosquitto_pub -h 192.168.2.1 \
  -t "Nibe-WP/{Kategorie}/{RegisterName}/set" \
  -m "<wert>"
```

**Kategorien:**
- `Sensoren`: Register 40000-42999 (meist read-only)
- `Einstellungen`: Register 43000-46999 (meist writable)
- `Extern`: Register 47000+ (meist writable)

**Beispiele:**

```bash
# Kurvenverschiebung von -8 auf -7 setzen
mosquitto_pub -h 192.168.2.1 \
  -t "Nibe-WP/Extern/Kurvenverschiebung/set" \
  -m "-7"

# Heizkurve Offset ändern
mosquitto_pub -h 192.168.2.1 \
  -t "Nibe-WP/Einstellungen/heizkurve_offset/set" \
  -m "5"
```

**Protokoll-Ablauf:**
1. MQTT `/set` Nachricht empfangen
2. Write-Request in Queue speichern
3. Auf WRITE_TOKEN (0x6B, Länge 0) von Nibe warten
4. Bei Token: Write-Frame senden [0xC0][0x6B][0x06][REG_L][REG_H][VAL_4bytes][CHK]
5. Nibe validiert Checksum und verarbeitet Write

---

## 🔧 Register-Management (zur Laufzeit)

### Register hinzufügen

```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "ADD <address> <name> <writable> <divisor>"
```

**Parameter:**
- `address`: Modbus Register-Adresse (z.B. 40072)
- `name`: Eindeutiger Name für das Register (keine Leerzeichen!)
- `writable`: 0 = read-only, 1 = read-write
- `divisor`: Teilungsfaktor (10.0 für Temperaturen, 1.0 für Ganzzahlen)

**Beispiele:**

```bash
# Sole-Vorlauf BT10 (read-only, Temperatur ÷10)
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "ADD 40072 solevor_BT10 0 10.0"

# Externe Zusatzwärme (read-only, Leistung in %)
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "ADD 43084 zusatzwaerme 0 1.0"

# Comfort-Modus (read-write, 0/1)
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "ADD 47135 comfort_modus 1 1.0"

# Raumtemperatur Soll (read-write, Temperatur ÷10)
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "ADD 47398 raum_soll 1 10.0"
```

### Register entfernen

```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "REMOVE <address>"
```

**Beispiel:**
```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "REMOVE 40072"
```

### Register auflisten

```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/config" \
  -m "LIST"
```

**⚠️ Hinweis:** Maximale Anzahl: **50 Register**

---

## 🔌 Relay-Steuerung

Die 4 Relays können über MQTT geschaltet werden:

### Relay einschalten

```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/relay/1" \
  -m "ON"
```

### Relay ausschalten

```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/relay/1" \
  -m "OFF"
```

**Verfügbare Relays:**
- `Nibe-WP/relay/1` - Relay 1 (Pin D4)
- `Nibe-WP/relay/2` - Relay 2 (Pin D5)
- `Nibe-WP/relay/3` - Relay 3 (Pin D6)
- `Nibe-WP/relay/4` - Relay 4 (Pin D7)

---

## 📖 Werte lesen

### Alle Register abonnieren

```bash
mosquitto_sub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/#" -v
```

### Einzelnes Register abonnieren

```bash
mosquitto_sub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/vorlauf_BT2" -v
```

---

## ✍️ Werte schreiben (nur bei writable=1)

```bash
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/set/heizkurve_offset" \
  -m "5.0"
```

**Beispiele:**

```bash
# Heizkurve Offset auf +2.5°C setzen
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/set/heizkurve_offset" \
  -m "2.5"

# Externe Verstellung auf -3.0°C
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/set/externe_verstellung" \
  -m "-3.0"

# Betriebsmodus auf AUTO (Wert 0)
mosquitto_pub -h 192.168.2.1 -u mqttuser -P dgl150582 \
  -t "Nibe-WP/set/betriebsmodus" \
  -m "0"
```

---

## 📊 Standard-Register (vorinstalliert)

| Adresse | Name | Typ | Beschreibung |
|---------|------|-----|--------------|
| 40004 | aussen_BT1 | RO | Außentemperatur (÷10) |
| 40008 | vorlauf_BT2 | RO | Vorlauftemperatur S1 (÷10) |
| 40012 | ruecklauf_BT3 | RO | Rücklauftemperatur (÷10) |
| 40013 | warmwasser_BT7 | RO | Warmwassertemperatur oben (÷10) |
| 40014 | warmwasser_BT6 | RO | Warmwasser Ladung (÷10) |
| 40015 | sole_eingang_BT10 | RO | Sole Eingangstemperatur (÷10) |
| 40016 | sole_ausgang_BT11 | RO | Sole Ausgangstemperatur (÷10) |
| 42101 | heizleistung_24h | RO | Ø Heizleistung 24h (÷10) |
| 43141 | Register_43141 | RO | Unbekannt (wird von F1255 gesendet) |
| 47011 | Kurvenverschiebung | RW | Offset S1 (S8, -10 bis +10K) |

**Legende:**
- RO = Read-Only (nur lesen)
- RW = Read-Write (lesen & schreiben)
- ÷10 = Wert wird durch 10 geteilt (z.B. 225 → 22.5°C)

---

## 🔍 Nützliche Nibe F1255 Register

Häufig verwendete Register für dynamisches Hinzufügen:

| Adresse | Name | Beschreibung | Divisor |
|---------|------|--------------|---------|
| 40072 | solevor_BT10 | Sole-Vorlauf | 10.0 |
| 40073 | solerueck_BT11 | Sole-Rücklauf | 10.0 |
| 43005 | heizkurve_offset | Heizkurve Offset | 10.0 |
| 43009 | heizkurve_steigung | Heizkurve Steigung | 10.0 |
| 43084 | zusatzwaerme | Externe Zusatzwärme | 1.0 |
| 47011 | externe_verstellung | Externe Verstellung | 10.0 |
| 47135 | comfort_modus | Comfort-Modus | 1.0 |
| 47398 | raum_soll | Raumtemperatur Soll | 10.0 |

**📘 Vollständige Register-Liste:** Siehe Nibe Modbus Dokumentation

---

## 🔄 Polling-Intervall

- Alle Register werden alle **60 Sekunden** abgefragt
- Änderbar in `src/main.cpp`: `POLL_INTERVAL = 60000` (in ms)

---

## 🛠️ Serial Monitor Befehle

Über den Serial Monitor (115200 Baud) können Sie auch testen:

```
STATUS       - Zeigt Relay-Status
NET          - Zeigt Netzwerk-Status (IP, DHCP)
R1 ON        - Relay 1 einschalten
R1 OFF       - Relay 1 ausschalten
R2-R4        - Entsprechend für Relays 2-4
```

---

## 📡 MQTT Broker Konfiguration

**Standard-Konfiguration (im Code):**
- Broker: `192.168.2.1` (ccu-jack)
- Port: `1883`
- User: `mqttuser`
- Password: `dgl150582`
- Base Topic: `Nibe-WP`

**Änderbar in:** `src/main.cpp` → Zeile 35-40
