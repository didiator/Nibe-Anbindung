# LED-Statusanzeige - Nibe Modbus Gateway

## Version 1.0.7

### LED-Signale (Gelbe LED, Pin 13)

| Muster | Bedeutung | System-Status |
|--------|-----------|---------------|
| **Langsames Blinken** (1 Hz) | ✅ **Normalbetrieb** | - Nibe angeschlossen und läuft<br>- MQTT verbunden<br>- Modbus-Kommunikation OK |
| **Schnelles Blinken** (5 Hz) | ⚠️ **FEHLER** | - MQTT nicht verbunden **ODER**<br>- Modbus-Kommunikation fehlgeschlagen<br>- Nibe nicht erreichbar |
| **Kurzes Flackern** (50ms) | 📡 **MQTT-Publish** | - Daten werden gerade an MQTT gesendet<br>- Überlagert das normale Blinken kurz |
| **Dauerhaft AUS** | 🔴 **Kritisch** | - System startet noch **ODER**<br>- Schwerer Fehler |

## MQTT-Verbindung

**Credentials:**
- **User:** `mqttuser`
- **Passwort:** `dgl150582`
- **Broker:** `192.168.2.1:1883`

⚠️ **WICHTIG:** Diese Zugangsdaten sind jetzt im Code konfiguriert!

## Fehlerdiagnose

### LED blinkt schnell?

1. **MQTT-Problem prüfen:**
   - Ist der MQTT-Broker erreichbar (192.168.2.1)?
   - Sind User/Passwort korrekt?
   - Serial Monitor zeigt: "FAILED (rc=...)"

2. **Modbus-Problem prüfen:**
   - Ist die Nibe F1255 eingeschaltet?
   - RS485-Verkabelung korrekt?
   - Slave ID = 1 korrekt konfiguriert?
   - Serial Monitor zeigt: "ERROR reading ..."

### LED blinkt langsam?

✅ **Alles OK!** System läuft normal.

### LED flackert ständig?

- Das ist normal während der Datenübertragung (alle 60 Sekunden)
- Bei 12 Registern: 12x kurzes Flackern hintereinander

## Hardware-Hinweise

- **Power LED:** Fest verdrahtet, immer an wenn Stromversorgung OK
- **Gelbe LED:** Status-Indikator (programmierbar, Pin 13)
- **Relais D4-D7:** Werden NICHT von der LED-Anzeige beeinflusst!

## Änderungen in Version 1.0.7

- ✅ MQTT-Credentials hinzugefügt (mqttuser/dgl150582)
- ✅ LED-Statusanzeige mit verschiedenen Blinkmustern
- ✅ Modbus-Status-Tracking (modbusOK Flag)
- ✅ MQTT-Status-Tracking (mqttOK Flag)
- ✅ Intelligente LED-Steuerung ohne Relais-Trigger
