# Nibe MODBUS Protokoll-Dokumentation

**Quelle:** Nibe Technical Information - MODBUS S-SERIES (TIF EN 2512 M12676EN)  
**Datum:** 12. Januar 2026

---

## ⚠️ Wichtige Unterscheidung

Dieses Projekt verwendet das **MODBUS40 Protokoll** (RS485 seriell), **NICHT** Modbus TCP/IP!

### MODBUS40 (RS485) vs. Modbus TCP/IP

| Feature | MODBUS40 (dieses Projekt) | Modbus TCP/IP (Nibe Doku) |
|---------|---------------------------|---------------------------|
| **Schnittstelle** | RS485 (seriell) | Ethernet (TCP/IP Port 502) |
| **Frame-Format** | Proprietär (0x5C/0xC0) | Standard Modbus |
| **Adressierung** | 16-bit Big Endian | Standard Modbus Register |
| **Write-Mechanismus** | Token-basiert (CMD 0x6B) | Standard FC03/FC06 |
| **Verfügbarkeit** | F1255, F1155 Serie | S-Serie (S1255, S1155, etc.) |

**Für dieses Projekt relevant:** MODBUS40 Protokoll (nicht in dieser PDF!)

---

## 📋 MODBUS40 Register-IDs (F1255)

Die folgenden Register-IDs aus der Nibe TCP/IP Dokumentation können als **Referenz** für MODBUS40 verwendet werden. Die **Adresse im Frame** ist jedoch anders!

### Umrechnung: Modbus ID → MODBUS40 Adresse

```
MODBUS40 Adresse = Modbus ID + 40000
```

**Beispiel:**
- Modbus TCP/IP ID: `4` (BT1 Outdoor Temperature)
- MODBUS40 Adresse: `40004` (wie im Code verwendet)

### Temperatursensoren (BT-Sensoren)

| Name | TCP/IP ID | MODBUS40 Addr | Faktor | Einheit | Typ |
|------|-----------|---------------|--------|---------|-----|
| BT1 Outdoor Temperature | 1 | 40004 | 10 | °C | S16 |
| BT2 Supply temp S1 | 5 | 40008 | 10 | °C | S16 |
| BT3 Return temp | 7 | 40012 | 10 | °C | S16 |
| BT7 HW Top | 8 | 40013 | 10 | °C | S16 |
| BT6 HW Load | 9 | 40014 | 10 | °C | S16 |
| BT10 Brine In | 10 | 40015 | 10 | °C | S16 |
| BT11 Brine Out | 11 | 40016 | 10 | °C | S16 |
| BT12 Supply line | 12 | 40019 | 10 | °C | S16 |
| BT14 Hot Gas | 13 | 40022 | 10 | °C | S16 |
| BT15 Liquid Line | 14 | 40025 | 10 | °C | S16 |
| BT50 Room temp 1 | 26 | - | 10 | °C | S16 |

### Kompressor & Betrieb

| Name | TCP/IP ID | MODBUS40 Addr | Faktor | Einheit | Typ | Wertebereich |
|------|-----------|---------------|--------|---------|-----|--------------|
| Compressor frequency | 1046 | - | 10 | Hz | U16 | - |
| Compressor status | 1100 | - | 1 | - | U8 | 0=off, 1=on |
| Heating medium pump (GP1) | 1102 | - | 1 | % | U8 | - |
| Brine pump (GP2) | 1104 | - | 1 | % | U8 | - |

### Schreibbare Register (Writable)

| Name | TCP/IP ID | MODBUS40 Addr | Faktor | Einheit | Typ | Wertebereich |
|------|-----------|---------------|--------|---------|-----|--------------|
| **Offset S1 (Kurvenverschiebung)** | **30** | **47011** | **1** | **K** | **S8** | **-10 bis +10** |
| Degree minutes | 11 | - | 10 | - | S32 | - |
| Heating curve | 26 | - | 1 | - | S8 | - |
| Operating mode | 237 | - | 1 | - | U8 | 0=auto, 1=manual, 2=add.heat |

---

## 🔧 MODBUS40 Protokoll-Details

### Frame-Struktur (Read/Response von Nibe)

```
[START][ADDR_H][ADDR_L][CMD][LEN][DATA...][CHECKSUM]
  0x5C   2 Byte Big Endian  0x62  n Byte  n Bytes    XOR
```

**Beispiel:** BT1 = -5.7°C
```
5C C4 04 62 06 44 9C F8 FF 00 00 E7
│  │  │  │  │  └─ Daten (6 Bytes)  │
│  └──┘  │  │                      └─ Checksum
│  ADDR  │  └─ LEN (6)
│  40004 └─ CMD (0x62 = READ)
└─ START
```

### Frame-Struktur (Write/Request zu Nibe)

```
[START][CMD][LEN][DATA...][CHECKSUM]
  0xC0  0x6B  n    n Bytes    XOR
```

**Wichtig:** Kein ADDR-Feld bei Request-Frames!

**Beispiel:** Kurvenverschiebung = -7K
```
C0 6B 06 2B B7 00 00 F9 FF 5B
│  │  │  └─ Daten (6 Bytes) │
│  │  └─ LEN (6)            └─ Checksum
│  └─ CMD (0x6B = WRITE)
└─ START
```

### Write-Token-Mechanismus

1. Nibe sendet **WRITE_TOKEN** (CMD=0x6B, LEN=0x00)
   ```
   5C C4 00 6B 00 96
   ```

2. Gateway sendet **ACK** (bestätigt Token empfangen)
   ```
   C0 69 00 A9
   ```

3. Gateway sendet **WRITE Request** mit Daten
   ```
   C0 6B 06 [DATA] [CHK]
   ```

4. Nibe übernimmt Wert (kein separates ACK)

**Wichtig:** Nur 1 Write pro Token! Neuer Token = neue Änderung möglich.

### Checksum-Berechnung

```cpp
uint8_t checksum = 0;
for (int i = 0; i < frameLength - 1; i++) {
  checksum ^= frame[i];  // XOR über ALLE Bytes (inkl. START!)
}
```

**KRITISCH:** START-Byte (0x5C oder 0xC0) **MUSS** in Checksum einbezogen werden!

---

## 📊 Modbus TCP/IP Register (Referenz - NICHT für MODBUS40!)

Die folgenden Informationen stammen aus der Nibe S-Series Dokumentation und gelten für **Modbus TCP/IP** (Port 502):

### Common Registers (TCP/IP)

| Function | ID | Type | Size | Unit | Factor | Mode | Status |
|----------|-----|------|------|------|--------|------|--------|
| Degree minutes | 11 | FC03 Holding | s32 | - | 10 | R/W | - |
| Degree minutes cooling | 20 | FC03 Holding | s16 | - | 1 | R/W | - |
| Reset alarm | 22 | FC03 Holding | u8 | - | 1 | R/W | - |
| Heating curve | 26 | FC03 Holding | s8 | - | 1 | R/W | - |
| Offset curve | 30 | FC03 Holding | s8 | - | 1 | R/W | - |
| Supply temp min | 34 | FC03 Holding | s16 | °C | 10 | R/W | - |
| Supply temp max | 38 | FC03 Holding | s16 | °C | 10 | R/W | - |
| Operating mode | 237 | FC03 Holding | u8 | - | 1 | R/W | 0=auto, 1=manual, 2=add.heat |

### Operating Mode Values

| Value | Description |
|-------|-------------|
| 0 | Auto |
| 1 | Manual |
| 2 | Additional heat only |

### Hot Water Demand Settings

| Value | Description |
|-------|-------------|
| 0 | Small |
| 1 | Medium |
| 2 | Large |
| 3 | Not in use |
| 4 | Smart control |

---

## 🔐 Sicherheitshinweise (aus Nibe Doku)

### Cyber Security

**WARNUNG von Nibe:**
> "Modbus/TCP communication over the open internet is very risky and is not recommended!"

**Empfehlungen:**
- ✅ Nur in lokalem Netzwerk verwenden
- ✅ Firewall/Network Segmentation einsetzen
- ✅ Trusted IP Address Restriction aktivieren
- ✅ Read-Only Mode wenn keine Writes benötigt
- ❌ NIEMALS direkt ins Internet exponieren

### MODBUS40 (RS485) Sicherheit

- ✅ Physisch isoliert (RS485 Kabel)
- ✅ Kein Netzwerk-Zugriff möglich
- ✅ Sicherer als TCP/IP in diesem Kontext
- ⚠️ MQTT Broker sollte trotzdem abgesichert sein

---

## 📖 Externe Sensoren (Modbus TCP/IP)

**Software Version 2.21.12 oder höher erforderlich**

Für TCP/IP können externe Sensoren über spezielle Register bereitgestellt werden:

| Sensor | Register | Typ | Faktor |
|--------|----------|-----|--------|
| BT1 Outdoor temp | 5217 | S16 | 1 |
| BT5 HW start | 5220 | S16 | 1 |
| BT6 HW charging | 5221 | S16 | 1 |
| BT7 HW top | 5222 | S16 | 1 |
| BT25 External supply | 5218 | S16 | 1 |
| BT51 Pool temp | 5223/5224 | S16 | 1 |
| BT52 Boiler temp | 5225 | S16 | 1 |
| BT71 Return temp | 5219 | S16 | 1 |

**Hinweis:** Diese Funktion ist **NICHT** für MODBUS40 verfügbar!

---

## 🔄 Vergleich: Projekt vs. Nibe Doku

| Feature | Dieses Projekt (MODBUS40) | Nibe S-Series (TCP/IP) |
|---------|---------------------------|------------------------|
| **Protokoll** | MODBUS40 (proprietär) | Modbus TCP/IP (Standard) |
| **Interface** | RS485 seriell | Ethernet |
| **Port** | /dev/ttyACM0 | TCP 502 |
| **Frame Start** | 0x5C (Read) / 0xC0 (Write) | Standard Modbus |
| **Adressierung** | 40004, 40008, etc. | ID 1, 5, etc. |
| **Write-Mechanismus** | Token-basiert (0x6B) | FC03/FC06 Standard |
| **Checksum** | XOR (inkl. START!) | CRC16 (Standard) |
| **Activation** | Hardwired (immer aktiv) | Menu 7.5.9 aktivieren |

---

## 📝 Register-Mapping (Produktiv)

Unsere **aktiven Register** im Gateway:

```cpp
// src/main.cpp (Zeilen 159-169)
addRegister(40004, "BT1_Aussentemperatur", false, 10.0, true);   // TCP/IP ID: 1
addRegister(40008, "BT2_HeizungVorlauf", false, 10.0, true);     // TCP/IP ID: 5
addRegister(40012, "BT3_HeizungRuecklauf", false, 10.0, true);   // TCP/IP ID: 7
addRegister(40013, "BT7_WarmwasserOben", false, 10.0, true);     // TCP/IP ID: 8
addRegister(40014, "BT6_WarmwasserVorlauf", false, 10.0, true);  // TCP/IP ID: 9
addRegister(40015, "BT10_SoleEingang", false, 10.0, true);       // TCP/IP ID: 10
addRegister(40016, "BT11_SoleAusgang", false, 10.0, true);       // TCP/IP ID: 11
addRegister(47011, "Kurvenverschiebung", true, 1.0, true);       // TCP/IP ID: 30 (writable!)
```

---

## 🛠️ Implementierungs-Hinweise

### MODBUS40 Frame-Parsing (unser Code)

```cpp
// Response Frame von Nibe
if (frame[0] == 0x5C) {
  uint16_t addr = (frame[1] << 8) | frame[2];  // Big Endian!
  uint8_t cmd = frame[3];
  uint8_t len = frame[4];
  uint8_t* data = &frame[5];
  uint8_t checksum = frame[5 + len];
  
  // Checksum prüfen (inkl. START-Byte!)
  uint8_t calc = 0;
  for (int i = 0; i < 5 + len; i++) {
    calc ^= frame[i];
  }
  if (calc != checksum) {
    // CRC Error!
  }
}
```

### Write-Token Handling

```cpp
// In parseNibeFrame():
if (cmd == 0x6B && dataLen == 0) {
  // WRITE_TOKEN empfangen
  if (pendingWrite.pending) {
    sendNibeWrite(pendingWrite.regAddr, pendingWrite.value);
    pendingWrite.pending = false;
  }
  sendNibeACK();  // Immer ACK senden!
}
```

---

## 📚 Weiterführende Informationen

### Nibe MODBUS40 Spezifikation

**Nicht öffentlich verfügbar!** 

Das MODBUS40 Protokoll ist nicht in der offiziellen Nibe-Dokumentation beschrieben. Die Implementierung basiert auf:
- Reverse Engineering
- OpenHAB Nibe Binding (Java Source Code)
- Community-Projekte (Arduino Nibe Library)

### Nibe Modbus TCP/IP

**Offiziell dokumentiert:** Siehe Original-PDF "MODBUS S-SERIES"
- Aktivierung: Menu 7.5.9 - "Modbus TCP/IP"
- Port: 502 (Standard Modbus)
- IP-Restriction möglich
- Read-Only Mode verfügbar

---

**Letzte Aktualisierung:** 12. Januar 2026  
**Projekt:** NIBE-Anbindung (MODBUS40 → MQTT Gateway)  
**Hardware:** ProDino MKR Zero mit RS485
