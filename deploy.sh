#!/bin/bash
# Deploy Script für Nibe Modbus Gateway

SOURCE="/home/dgl/.node-red/arduino/nibe_modbus_mqtt"
TARGET1="/home/dgl/snap/arduino/85/Arduino/nibe_modbus_mqtt"
TARGET2="/home/dgl/snap/arduino/current/Arduino/nibe_modbus_mqtt"

echo "=== Deploying Nibe Modbus Gateway ==="
echo "Source: $SOURCE"
echo "Target 1 (85): $TARGET1"
echo "Target 2 (current): $TARGET2"
echo ""

# Clear Arduino build cache (prevents stale code)
echo "Clearing Arduino build cache..."
rm -rf /tmp/arduino_build_* /tmp/arduino_cache_* 2>/dev/null
echo "Cache cleared."
echo ""

# Create target directories if they don't exist
mkdir -p "$TARGET1"
mkdir -p "$TARGET2"

# Copy .ino file to both locations
echo "Copying nibe_modbus_mqtt.ino..."
cp -v "$SOURCE/nibe_modbus_mqtt.ino" "$TARGET1/"
cp -v "$SOURCE/nibe_modbus_mqtt.ino" "$TARGET2/"

# Show file info
echo ""
echo "=== Deployment Complete ==="
echo "Target 1 (85):"
ls -lh "$TARGET1/nibe_modbus_mqtt.ino"
echo ""
echo "Target 2 (current):"
ls -lh "$TARGET2/nibe_modbus_mqtt.ino"
echo ""
echo "MD5 Checksum (both should match):"
md5sum "$TARGET1/nibe_modbus_mqtt.ino"
md5sum "$TARGET2/nibe_modbus_mqtt.ino"
echo ""
echo "Version Check:"
grep "VERSION: 1.0" "$TARGET1/nibe_modbus_mqtt.ino" | head -1
echo ""
echo "File ready to flash in Arduino IDE!"
echo "Open: $TARGET2/nibe_modbus_mqtt.ino"
echo ""
echo "⚠️  WICHTIG: Schließe Arduino IDE komplett und öffne neu!"
