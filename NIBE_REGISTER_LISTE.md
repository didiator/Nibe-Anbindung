# Nibe F1255 Register-Definitionen (aus OpenHAB F1X55.java)

**Quelle:** https://github.com/openhab/openhab-addons  
**Binding:** `bundles/org.openhab.binding.nibeheatpump/src/main/java/org/openhab/binding/nibeheatpump/internal/models/F1X55.java`  
**Stand:** 12. Januar 2026 - **PRODUKTIV**

---

## ✅ AKTIVE REGISTER (Produktiv-System)

Die folgenden 8 Register sind **aktiv konfiguriert** und werden über MQTT bereitgestellt:

| Register | Name | Typ | Divisor | MQTT Topic | Writable | Beschreibung |
|----------|------|-----|---------|------------|----------|--------------|
| **40004** | BT1_Aussentemperatur | S16 | 10 | `Sensoren/BT1_Aussentemperatur` | ❌ | Außentemperatur |
| **40008** | BT2_HeizungVorlauf | S16 | 10 | `Sensoren/BT2_HeizungVorlauf` | ❌ | Vorlauftemperatur System 1 |
| **40012** | BT3_HeizungRuecklauf | S16 | 10 | `Sensoren/BT3_HeizungRuecklauf` | ❌ | Rücklauftemperatur |
| **40013** | BT7_WarmwasserOben | S16 | 10 | `Sensoren/BT7_WarmwasserOben` | ❌ | Warmwasser Temperatur oben |
| **40014** | BT6_WarmwasserVorlauf | S16 | 10 | `Sensoren/BT6_WarmwasserVorlauf` | ❌ | Warmwasser Ladung |
| **40015** | BT10_SoleEingang | S16 | 10 | `Sensoren/BT10_SoleEingang` | ❌ | Sole Eingangstemperatur |
| **40016** | BT11_SoleAusgang | S16 | 10 | `Sensoren/BT11_SoleAusgang` | ❌ | Sole Ausgangstemperatur |
| **47011** | Kurvenverschiebung | S8 | 1 | `Extern/Kurvenverschiebung` | ✅ | Offset System 1 (-10 bis +10K) |

### Hinweise zum Produktiv-System

- ✅ **Change-Detection:** Werte werden nur bei Änderung published
- ✅ **Retained Messages:** Alle Werte bleiben nach Neustart verfügbar
- ✅ **First-Value-Exception:** Initialer Wert wird immer gesendet
- ✅ **Auto-Cleanup:** Gelöschte Register werden beim Start automatisch aus MQTT entfernt

---

## 🗑️ ENTFERNTE REGISTER

Folgende Register wurden aus dem Produktiv-System entfernt:

| Register | Name | Grund der Entfernung |
|----------|------|---------------------|
| ~~**40940**~~ | Degree Minutes (32 bit) | S32 nicht implementiert |
| ~~**40941**~~ | UNDOKUMENTIERT | Unbekanntes Register |
| ~~**42101**~~ | HeizleistungDurchschnitt24h | Wert immer 0, nicht nützlich |
| ~~**42166**~~ | AktuelleLeistungTotal | Nibe sendet nicht automatisch, separater Leistungsmesser vorhanden |
| ~~**43005**~~ | Degree Minutes (16 bit) | Unklare Daten, nicht benötigt |
| ~~**43141**~~ | Register_43141 | Undokumentiert, unbekannte Funktion |
| ~~**65535**~~ | End-Marker | Protokoll-Marker, wird ignoriert |

**Auto-Cleanup:** Diese Topics werden beim Gateway-Start automatisch aus MQTT gelöscht (leere retained message).

---

## 📖 Vollständige F1X55 Register-Liste (OpenHAB)

### 🌡️ Temperaturen (BT = Brine Temperature / Sole-Sensoren)

| Register | Name (F1X55.java) | Typ | Divisor | Einheit | Type |
|----------|-------------------|-----|---------|---------|------|
| 40004 | BT1 Outdoor Temperature | S16 | 10 | °C | SENSOR |
| 40008 | BT2 Supply temp S1 | S16 | 10 | °C | SENSOR |
| 40012 | EB100-EP14-BT3 Return temp | S16 | 10 | °C | SENSOR |
| 40013 | BT7 HW Top | S16 | 10 | °C | SENSOR |
| 40014 | BT6 HW Load | S16 | 10 | °C | SENSOR |
| 40015 | EB100-EP14-BT10 Brine In Temp | S16 | 10 | °C | SENSOR |
| 40016 | EB100-EP14-BT11 Brine Out Temp | S16 | 10 | °C | SENSOR |
| 40019 | EB100-EP14-BT12 Condenser Out | S16 | 10 | °C | SENSOR |
| 40022 | EB100-EP14-BT14 Hot Gas Temp | S16 | 10 | °C | SENSOR |
| 40025 | EB100-EP14-BT15 Liquid Line | S16 | 10 | °C | SENSOR |
| 40026 | EB100-EP14-BT16 Evaporator | S16 | 10 | °C | SENSOR |
| 40030 | EB100-EP14-BT20 Exhaust air temp 1 | S16 | 10 | °C | SENSOR |
| 40033 | EB100-EP14-BT21 Vented air temp 1 | S16 | 10 | °C | SENSOR |
| 40067 | BT1 Average | S16 | 10 | °C | SENSOR |
| 40071 | BT25 External Supply Temp S1 | S16 | 10 | °C | SENSOR |
| 40072 | Calculated supply temperature S1 | S16 | 10 | °C | SENSOR |

### ⚡ Kompressor

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 40046 | Current compressor frequency | S8 | 10 | Hz | SENSOR |
| 41046 | Compressor frequency actual | S16 | 10 | Hz | SENSOR |
| 41100 | Compressor status | S16 | 1 | - | SENSOR |
| 43086 | Compressor start temperature | S16 | 10 | °C | SETTING |
| 43103 | Max diff comp | S16 | 10 | K | SETTING |
| 43108 | Max diff add | S16 | 10 | K | SETTING |
| 43420 | Compressor starts EB100-EP14 | S32 | 1 | - | SENSOR |
| 43424 | Tot. op.time compr EB100-EP14 | S32 | 1 | h | SENSOR |
| 43416 | Compressor running time | S32 | 1 | h | SENSOR |

### 🔋 Leistung & Energie

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 40107 | Heat meter - Power kW | S16 | 100 | kW | SENSOR |
| 42166 | Total power input to brine circuit | S16 | 100 | kW | SENSOR |
| 42101 | Used heating power average, 24h | S16 | 10 | kW | SENSOR |
| 41583 | Tot. HW op.time compr | S32 | 10 | kWh | SENSOR |
| 41585 | Tot. heat op.time compr | S32 | 10 | kWh | SENSOR |
| 41587 | Tot. cool op.time compr | S32 | 10 | kWh | SENSOR |
| 43084 | EB100-EP14-Accumulated energy | S32 | 10 | kWh | SENSOR |

### 💧 Pumpen & Durchfluss

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 41102 | Heat medium pump speed | S8 | 1 | % | SENSOR |
| 41104 | Brine medium pump speed | S8 | 1 | % | SENSOR |
| 41110 | Speed ground water pump | S8 | 1 | % | SENSOR |
| 43009 | GP12 Brine medium pump | S8 | 1 | % | SETTING |
| 43013 | Speed heating medium pump | S8 | 1 | % | SETTING |
| 40079 | EB100-EP14-FR1 Flow sensor | S16 | 10 | l/min | SENSOR |
| 40081 | EB100-EP14-BP8 Pressure sensor | S16 | 10 | bar | SENSOR |

### 📏 Gradminuten & Steuerung

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 40940 | Degree Minutes (32 bit) | **S32** | 10 | DM | SETTING |
| 43005 | Degree Minutes (16 bit) | S16 | 10 | DM | SETTING |
| 43006 | Degree minutes 16 bit cooling | S16 | 10 | DM | SETTING |

### 🌡️ Heizkurve & Offset (WICHTIG für Steuerung!)

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 43030 | Heat offset S1 | S8 | 1 | K | SETTING |
| 47011 | Offset S1 | S8 | 1 | K | SETTING |
| 47015 | Heat curve S1 | S8 | 10 | - | SETTING |
| 47302 | Min supply system 1 | S16 | 10 | °C | SETTING |
| 47306 | Max supply system 1 | S16 | 10 | °C | SETTING |

### 🚿 Warmwasser

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 47041 | Hot water comfort mode | S8 | 1 | °C | SETTING |
| 47043 | Hot water economy mode | S8 | 1 | °C | SETTING |
| 47050 | Temporary Lux | S8 | 1 | h | SETTING |
| 47044 | Start temperature HW | S16 | 10 | °C | SETTING |
| 47045 | Stop temperature HW | S16 | 10 | °C | SETTING |
| 47046 | Stop temperature HW Luxary | S16 | 10 | °C | SETTING |

### ⚙️ Betriebsmodus & Status

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 42195 | Alarm | S16 | 1 | - | SENSOR |
| 43001 | Software version | U16 | 1 | - | SENSOR |
| 43115 | Language | S8 | 1 | - | SETTING |
| 43161 | Operational mode heat medium pump | S8 | 1 | - | SETTING |
| 43162 | Operational mode brine medium pump | S8 | 1 | - | SETTING |
| 47138 | Use room sensor S1 | S8 | 1 | - | SETTING |
| 48132 | Accessory | S8 | 1 | - | SETTING |

### 🌬️ Fan (Lüftung, falls vorhanden)

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|
| 40919 | Fan speed current | S8 | 1 | % | SENSOR |
| 47260 | Fan speed 1 | S8 | 1 | % | SETTING |
| 47261 | Fan speed 2 | S8 | 1 | % | SETTING |
| 47262 | Fan speed 3 | S8 | 1 | % | SETTING |
| 47263 | Fan speed 4 | S8 | 1 | % | SETTING |

### 🏊 Pool / Solar (falls vorhanden)

| Register | Name | Typ | Divisor | Einheit | Type |
|----------|------|-----|---------|---------|------|

---

## 📚 Datentypen & Protokoll

### Datentypen

- **S8**: Signed 8-bit (-128 bis +127)
- **U8**: Unsigned 8-bit (0 bis 255)
- **S16**: Signed 16-bit (-32768 bis +32767)
- **U16**: Unsigned 16-bit (0 bis 65535)
- **S32**: Signed 32-bit (-2147483648 bis +2147483647) - **benötigt 2 Register!**

### Channel Types

- **SENSOR**: Read-only (nur lesen)
- **SETTING**: Read/Write (lesen + schreiben möglich)

### Wichtige Hinweise

1. **Register 65535 (0xFFFF)**: End-Marker/Padding im Nibe-Protokoll - **IMMER IGNORIEREN!**

2. **Undokumentierte Register**: 40941 und 43141 werden von der F1255 gesendet, sind aber **nicht** in der OpenHAB F1X55.java Definition vorhanden.

3. **32-bit Register**: Register 40940 (Degree Minutes) ist ein **S32-Wert** und belegt 2 aufeinanderfolgende Register!

4. **Divisoren beachten**: 
   - Temperaturen: ÷10 (z.B. Wert 309 = 30.9°C)
   - Leistung kW: ÷100 (z.B. Wert 150 = 1.50 kW)
   - Leistung Hz: ÷10 (z.B. Wert 450 = 45.0 Hz)
   - Prozent/Status: ÷1 (direkter Wert)

5. **SETTING vs. SENSOR**: Nur SETTING-Register können beschrieben werden! SENSOR-Register sind read-only.

---

## 🔌 Nibe-Protokoll Besonderheiten

Das native Nibe-Protokoll (NibeGW) ist **KEIN** Modbus RTU!

### Frame-Format

```
[0x5C] [ADDR] [CMD] [LEN] [DATA...] [XOR_CHECKSUM]
```

### Beispiel: Modbus40 Read Response

```
5C 00 62 0E 40 04 AF FE 40 12 B1 00 40 13 99 01 40 0F 1A 01 40 10 14 01 E6
│  │  │  │  └─────┬─────┘ └─────┬─────┘ └─────┬─────┘ └─────┬─────┘ └──────┘│
│  │  │  │        │             │             │             │                └─ XOR Checksum
│  │  │  │        │             │             │             └─ Reg 40016 = 276 (27.6°C)
│  │  │  │        │             │             └─ Reg 40015 = 282 (28.2°C)
│  │  │  │        │             └─ Reg 40013 = 409 (40.9°C Warmwasser)
│  │  │  │        └─ Reg 40004 = -337 (signed!)
│  │  │  └─ Länge: 14 Bytes Payload
│  │  └─ CMD: 0x62 = Modbus40 Read Response
│  └─ ADDR: 0x00 = Master
└─ Start: 0x5C
```

### ACK/NAK

- **ACK = 0x06**: Frame OK, verarbeitet
- **NAK = 0x15**: Frame defekt, Checksum-Fehler

### XOR Checksum Berechnung

```cpp
byte checksum = 0;
for (int i = 0; i < frameLength - 1; i++) {
  checksum ^= frame[i];
}
```

---

---

## 🔧 PROTOKOLL-DETAILS (Stand: 10. Januar 2026)

### Frame-Struktur

**RESPONSE Frames (0x5C - von Nibe zu Gateway):**
```
[START] [ADDR_H] [ADDR_L] [CMD] [LEN] [DATA...] [CHK]
  0x5C    Big Endian   0x68   N    N Bytes    XOR
                       0x6B
```

**REQUEST Frames (0xC0 - von Gateway zu Nibe):**
```
[START] [CMD] [LEN] [DATA...] [CHK]
  0xC0   0x6B   0x06  REG+VAL   XOR
```

### Wichtige Erkenntnisse

1. **ADDR ist 2 Bytes Big Endian!**
   - 0x00 0x20 = MODBUS40 (Adressraum 40000-49999)
   - NICHT 1 Byte! Dieser Bug führte zu System-Instabilität

2. **Register-Daten sind Little Endian**
   - Adresse im Frame: [LOW_BYTE][HIGH_BYTE]
   - Wert im Frame: [LOW_BYTE][HIGH_BYTE] (S16/U16)
   - Beispiel: Register 40004 → Frame: [0x04][0x9C]

3. **Checksum über ALLE Bytes inkl. START!**
   - XOR über Index 0 bis Frame-Ende
   - Bug war: Checksum startete bei Index 1 → Writes wurden abgelehnt

4. **Write-Token-Mechanismus**
   - Nibe sendet periodisch: [0x5C][0x00][0x20][0x6B][0x00][CHK]
   - CMD=0x6B, LEN=0x00 → Signal "ready for write"
   - Gateway muss warten, dann [0xC0][0x6B][0x06][DATA][CHK] senden

5. **Gradminuten-Problem (ungelöst, ausgeblendet)**
   - Register 40940 (S32, angeblich 32-bit Gradminuten)
   - Register 40941 (undokumentiert)
   - Beide zeigen identischen Wert (z.B. 1000) statt 32-bit Split
   - S32-Implementierung funktioniert nicht wie erwartet
   - → Vorläufig aus System entfernt

### Bekannte Issues (10. Januar 2026)

**❌ Write-Funktionalität nicht operational**
- Problem: MQTT Callback empfängt keine `/set`-Nachrichten
- Subscribe ist korrekt: `Nibe-WP/{Kategorie}/{RegisterName}/set`
- WRITE_TOKEN wird erkannt (erscheint in comm log)
- Aber WRITE_QUEUED erscheint nie → mqttCallback wird nicht getriggert
- Code-Review zeigt keine offensichtlichen Fehler
- Next Step: Serial-Monitor-Debugging

**✅ Gelöste Probleme**
- ADDR-Struktur: 1 Byte → 2 Bytes Big Endian
- Checksum: Exkludierte START → Inkludiert START
- Write-Frame: RESPONSE-Format → REQUEST-Format
- Write-Timing: Sofort senden → Auf WRITE_TOKEN warten

---

**Stand:** 10. Januar 2026, 23:00 Uhr  
**Firmware:** main.cpp (1048 Zeilen)  
**Quelle:** https://github.com/openhab/openhab-addons/tree/main/bundles/org.openhab.binding.nibeheatpump


| Nibe-ID | Adresse | Name | Beschreibung | Einheit | MQTT-Topic |benötigt|
|---------|---------|------|--------------|---------|------------|--------|
| 92 | 43092 | periode_heizung | **Periodenzeit Heizung** | min (÷10) | Einstellungen/periode_heizung |-|
| 93 | 43093 | periode_ww | **Periodenzeit Warmwasser** | min (÷10) | Einstellungen/periode_ww |-|
| 97 | 43097 | gm_start_komp | **GM Start Kompressor** | GM | Einstellungen/gm_start_komp |-|
| 679 | 43679 | gm_start_zusatz | GM Start Zusatzheizung | GM | Einstellungen/gm_start_zusatz |-|
| 237 | 43237 | betriebsmodus | **Betriebsmodus** (0=Auto, 1=Manuell, 2=Nur Zusatz) | - | Einstellungen/betriebsmodus |-|

### 💧 Warmwasser

| Nibe-ID | Adresse | Name | Beschreibung | Werte | MQTT-Topic |benötigt|
|---------|---------|------|--------------|-------|------------|--------|
| 56 | 43056 | ww_bedarf | WW Bedarf (0=Klein, 1=Mittel, 2=Groß) | 0-4 | Einstellungen/ww_bedarf |-|
| 59 | 43059 | ww_start_temp | WW Starttemperatur | °C (÷10) | Einstellungen/ww_start_temp |-|
| 63 | 43063 | ww_stopp_temp | WW Stopptemperatur | °C (÷10) | Einstellungen/ww_stopp_temp |-|

### 🚨 Alarm & Steuerung

| Nibe-ID | Adresse | Name | Beschreibung | Werte | MQTT-Topic |benötigt|
|---------|---------|------|--------------|-------|------------|---------|
| 22 | 43022 | alarm_reset | **Alarm zurücksetzen** | 1=Reset | Einstellungen/alarm_reset |-|
| 2195 | 42195 | alarm_aktiv | Alarm aktiv (0=Nein, 1=Ja) | 0/1 | Sensoren/alarm_aktiv |x|
| 1975 | 41975 | alarm_nummer | Alarm-Nummer | - | Sensoren/alarm_nummer |-|

---

## ⭐ EMPFOHLENE ZUSÄTZLICHE REGISTER

### Für Leistungs-Monitoring:
```
|Adresse| Name | Beschreibung | benötigt |
|41046 | komp_frequenz        | Kompressor-Frequenz (Hz) |x|
|42166 | leistung_w           | ⚡ Momentane Leistungsaufnahme (W)|x|
|40046 | strom_be3            | Stromaufnahme Stufe 3 (A)|-|
|41100 | komp_status          | Kompressor An/Aus|-|
|41102 | pump_heizmedium      | Heizmedium-Pumpe %|x|
|41104 | pump_sole            | Sole-Pumpe %|x|
```

### Für Effizienz-Berechnung (COP):
```
1583   energie_ww_komp      - Energie WW nur Kompressor (kWh)
1585   energie_heiz_komp    - Energie Heizung nur Kompressor (kWh)
1577   energie_gesamt       - Energie gesamt (Komp + Zusatz) (kWh)
1087   laufzeit_komp        - Kompressor-Laufzeit (h)
```

### Für Außentemperatur-Kompensation:
```
40001  BT1_aussen           - ⭐ Außentemperatur (WICHTIG!)
41017  vorlauf_berechnet    - Berechnete Vorlauftemperatur
43026  heizkurve            - Heizkurve
43030  offset_kurve         - Offset Heizkurve
```

### Für Sole/Erdwärme-Überwachung:
```
40010  BT10_sole_ein        - Sole Eingangstemperatur
40011  BT11_sole_aus        - Sole Ausgangstemperatur
41104  pump_sole            - Sole-Pumpe Drehzahl %
```

---

## 📝 HINWEISE

### Adress-Berechnung:
- **Input Registers (nur lesbar)**: Adresse = 40000 + Nibe-ID (MEISTENS, aber Nibe hat eigenes Schema!)
- **Holding Registers (schreibbar)**: Adresse = 43000 + Nibe-ID

### Faktoren:
- **Temperaturen**: Rohwert ÷ 10 = °C
- **Energie (kWh)**: Rohwert ÷ 10 oder ÷ 100 (je nach Register)
- **Prozent/Status**: Rohwert direkt verwenden
- **Zeit**: Rohwert ÷ 10 = Minuten/Stunden

### Schreib-Zugriff (⚠️ VORSICHTIG!):
Alle Register mit **43xxx** sind **schreibbar** via MQTT:
```
mosquitto_pub -h 192.168.2.1 -t "Nibe-WP/set/heizkurve" -m "5"
```

---

## 🎯 DEINE GEWÜNSCHTE LEISTUNGSAUFNAHME

**Register 2166 (Adresse 42166): `leistung_w`**
- **Beschreibung**: Momentane elektrische Leistungsaufnahme der Wärmepumpe
- **Einheit**: Watt (Rohwert ÷ 10)
- **Beispiel**: Rohwert 15234 = 1523.4 Watt
- **MQTT-Topic**: `Nibe-WP/Sensoren/leistung_w`
- **Kategorie**: Input Register (nur lesbar)

**Zusätzlich interessant:**
- **41046 (komp_frequenz)**: Zeigt wie stark der Kompressor läuft (Hz)
- **40046/40048/40050 (strom_beX)**: Stromaufnahme der einzelnen Heizstäbe (Ampere)
- **41100 (komp_status)**: 0 = Kompressor Aus, 1 = Kompressor An

