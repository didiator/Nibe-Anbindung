# Flash-Anleitung - Nibe Modbus Gateway

## ⚠️ WICHTIG: Arduino IDE Cache Problem

Die Arduino IDE cached kompilierte Dateien. Wenn du Änderungen nicht siehst:

### 1. Arduino IDE komplett schließen

```bash
# Alle Arduino-Prozesse beenden
killall arduino
```

### 2. Build-Cache löschen

```bash
# Arduino IDE Build-Cache löschen
rm -rf /tmp/arduino_*
rm -rf ~/snap/arduino/85/.arduino15/packages/arduino/tools/*/cache
```

### 3. Neustart mit frischem Kompilat

1. **Arduino IDE neu öffnen**
2. **Datei öffnen:** `/home/dgl/snap/arduino/85/Arduino/nibe_modbus_mqtt/nibe_modbus_mqtt.ino`
3. **WICHTIG:** Gehe zu `Sketch → Clean Build Folder`
4. **Kompilieren:** Klicke auf "Verify" (✓)
5. **Upload:** Klicke auf "Upload" (→)

### 4. Serial Monitor öffnen

1. **Tools → Serial Monitor**
2. **Baud Rate:** `115200`
3. **Board resetten** (Reset-Button auf dem Board)

## ✅ Du solltest jetzt als ERSTES sehen:

```
###########################################
#  NIBE MODBUS GATEWAY VERSION 1.0.11    #
###########################################
```

**Wenn du das NICHT siehst:**
- Die falsche Version ist geflasht
- Cache wurde nicht gelöscht
- Falsche Datei wurde geöffnet

## 🔧 Schnell-Deploy Script verwenden

```bash
# Automatisches Kopieren der aktuellen Version
cd /home/dgl/.node-red/arduino/nibe_modbus_mqtt
./deploy.sh
```

## 📝 Aktuelle Version prüfen

```bash
# Zeigt die Version in der Quell-Datei
grep "VERSION:" /home/dgl/.node-red/arduino/nibe_modbus_mqtt/nibe_modbus_mqtt.ino | head -1

# Zeigt die Version in der IDE-Datei
grep "VERSION:" /home/dgl/snap/arduino/85/Arduino/nibe_modbus_mqtt/nibe_modbus_mqtt.ino | head -1
```

Beide sollten identisch sein: `VERSION: 1.0.11`
