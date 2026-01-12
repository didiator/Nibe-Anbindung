/**
 * Nibe F1255 to MQTT Gateway - CLEAN VERSION
 * Hardware: ProDino MKR Zero Ethernet
 * Protocol: Native Nibe (NibeGW) - NOT Modbus!
 * 
 * Aufgeräumt basierend auf Nutzer-Feedback:
 * - Nur benötigte Register
 * - Alle Nibe-Register dokumentiert
 * - Direkte Initialisierung in addRegister()
 * - Konsolidierte Function Declarations
 * - Funktionierende LED-Signalisierung
 * - Keine defensive Programmierung (Option A/B/C entfernt)
 * - Nicht-matchende Register = Fehler
 * - Ungenutzte Funktionen entfernt
 */

#include <Ethernet.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>

// !!! WICHTIG: Kopiere config.h.example nach src/config.h und passe die Werte an !!!
// Diese Datei enthält MQTT-Credentials und IPs (wird NICHT in Git committed)
#include "config.h"

// ========== HARDWARE PIN DEFINITIONS (ProDino MKR Zero) ==========
// Relay Pins
const int RELAY_1 = 22;  // A3
const int RELAY_2 = 23;  // A4
const int RELAY_3 = 24;  // A5
const int RELAY_4 = 25;  // A6

// RS485 Control Pin
const int RS485_TX_ENABLE = 6;  // RS485 Transmit Enable

#define RS485Serial Serial1

#if defined(ARDUINO_ARCH_SAMD)
char *dtostrf(double val, signed char width, unsigned char prec, char *sout) {
  char fmt[20];
  sprintf(fmt, "%%%d.%df", width, prec);
  sprintf(sout, fmt, val);
  return sout;
}
#endif

// ========== CONFIGURATION ==========

// MQTT Client ID & Base Topic (kann so bleiben)
const char* mqttClientId = "NibeModbusGateway";
const char* mqttBaseTopic = "Nibe-WP";

// Nibe Protocol
const long NIBE_BAUDRATE = 9600;
const byte NIBE_START = 0x5C;
const byte NIBE_ACK = 0x06;
const byte NIBE_NAK = 0x15;
const byte NIBE_ADDR_MODBUS40 = 0x20;  // Modbus40 Request Address
const word NIBE_REGISTER_BASE = 0x2000; // Modbus40 Register Base (nicht für Frame-Parsing!)
const unsigned long NIBE_READ_TIMEOUT = 2000;
const int MAX_FRAME_LEN = 255;

// LED Status
#define STATUS_LED_YELLOW 13
enum LedMode { LED_OFF, LED_SLOW_BLINK, LED_FAST_BLINK, LED_FLICKER };
LedMode currentLedMode = LED_OFF;
unsigned long lastLedToggle = 0;
bool ledState = false;
unsigned long flickerStart = 0;
bool nibeOK = false;
bool mqttOK = false;

// ========== REGISTER STRUCTURE ==========
struct NibeRegister {
  uint16_t address;
  char name[32];
  bool writable;
  int32_t lastValue;   // Jetzt int32_t für S32-Unterstützung
  float divisor;
  bool active;
  int32_t lastPublished;
  bool hasBeenPublished;
  bool hasError;       // Markiert fehlerhaftes Register
  bool isS32;          // True wenn dies ein 32-Bit Register ist (benötigt 2 aufeinanderfolgende Adressen)
  bool s32HighReceived; // True wenn das High-Word empfangen wurde
  int16_t s32High;     // Speichert das High-Word für S32-Register
};

const int MAX_REGISTERS = 100;  // Erhöht für ALLE Register
NibeRegister registers[MAX_REGISTERS];
int numActiveRegisters = 0;

// ========== FUNCTION DECLARATIONS (NUR EINMAL!) ==========
// Setup & Loop
void handleSerialCommands();
void updateStatusLed();

// Nibe Protocol
void processNibeFrames();
void parseNibeFrame(const byte* frame, int len);
void sendNibeACK();
void sendNibeNAK();
void updateRegisterFromNibe(word nibeRegId, int16_t value);

// Register Management  
void initializeAllRegisters();  // NEU: initialisiert ALLE Register
bool addRegister(uint16_t address, const char* name, bool writable, float divisor, bool needed, bool isS32 = false);
bool removeRegister(uint16_t address);
void markAllRegistersAsError();  // Markiert alle Register bei Fehler

// MQTT
void mqttCallback(char* topic, byte* payload, unsigned int length);
void reconnectMQTT();
void publishRegister(int index);
void publishCommLog(const char* message);
void handleRelayCommand(int relayNumber, char* payload);
void setRelay(int relayNumber, bool state);

// Nibe Write
void sendNibeWrite(uint16_t regAddr, int16_t value);

// ===== WRITE REQUEST QUEUE =====
struct WriteRequest {
  uint16_t regAddr;
  int16_t value;
  bool pending;
};

WriteRequest pendingWrite = {0, 0, false};

// Relay states
bool relayStates[4] = {false, false, false, false};

// Globale Variablen
int consecutiveCrcErrors = 0;  // Zähler für aufeinanderfolgende CRC-Fehler

// ========== GLOBAL OBJECTS ==========
EthernetClient ethClient;
PubSubClient mqttClient(ethClient);
bool ethernetConnected = false;
unsigned long lastDhcpRetry = 0;

// Nibe frame buffer
byte nibeFrameBuffer[MAX_FRAME_LEN];
int nibeFramePos = 0;
unsigned long nibeFrameStartTime = 0;
bool nibeWaitingForStart = true;

// ========== REGISTER INITIALIZATION ==========
/**
 * Initialisiert ALLE bekannten Nibe F1255 Register
 * - needed=true: Wird aktiv genutzt
 * - needed=false: Dokumentiert für Fehler-Erkennung
 * 
 * Register-Adressen von OpenHAB nibeheatpump binding (F1X55.java)
 */
void initializeAllRegisters() {
  Serial.println("\n=== Register Initialisierung ===");
  
  // ===== REGISTER AUS OPENHAB F1X55.JAVA =====
  // Von Nibe TATSÄCHLICH GESENDET (aus comm logs): 
  // 40004, 40008, 40012, 40013, 40014, 40015, 40016, 40940, 40941, 42101, 43005, 43141, 47011
  // Zusätzlich gewünscht: 40107 (Momentanverbrauch kW)
  // 65535 = 0xFFFF = End-Marker (ignoriert in updateRegisterFromNibe)
  
  // Parameter: (addr, name, writable, divisor, needed)
  // needed=true: Wird nach MQTT publiziert
  // needed=false: Nur intern, KEINE MQTT-Publikation!
  
  // ===== TEMPERATUREN (User-Namen) =====
  addRegister(40004, "BT1_Aussentemperatur", false, 10.0, true);
  addRegister(40008, "BT2_HeizungVorlauf", false, 10.0, true);
  addRegister(40012, "BT3_HeizungRuecklauf", false, 10.0, true);
  addRegister(40013, "BT7_WarmwasserOben", false, 10.0, true);
  addRegister(40014, "BT6_WarmwasserVorlauf", false, 10.0, true);
  addRegister(40015, "BT10_SoleEingang", false, 10.0, true);
  addRegister(40016, "BT11_SoleAusgang", false, 10.0, true);
  
  // ===== EINSTELLUNGEN =====
  addRegister(47011, "Kurvenverschiebung", true, 1.0, true);  // S8, writable!
  
  Serial.print("Initialisiert: ");
  Serial.print(numActiveRegisters);
  Serial.println(" Register");
}

// ========== ADD REGISTER (16-BIT) ==========
/**
 * Fügt Register hinzu UND initialisiert es direkt
 * - needed=true: Register wird aktiviert und "undefined" an MQTT gesendet
 * - needed=false: Register nur dokumentiert, nicht aktiv
 */
bool addRegister(uint16_t address, const char* name, bool writable, float divisor, bool needed, bool isS32) {
  // Prüfe ob bereits vorhanden
  for (int i = 0; i < MAX_REGISTERS; i++) {
    if (registers[i].active && registers[i].address == address) {
      Serial.print("Register ");
      Serial.print(address);
      Serial.println(" existiert bereits");
      return true;
    }
  }
  
  // Finde freien Slot
  for (int i = 0; i < MAX_REGISTERS; i++) {
    if (!registers[i].active) {
      registers[i].address = address;
      strncpy(registers[i].name, name, sizeof(registers[i].name) - 1);
      registers[i].name[sizeof(registers[i].name) - 1] = '\0';
      registers[i].writable = writable;
      registers[i].lastValue = 0;
      registers[i].divisor = divisor;
      registers[i].active = needed;  // NUR aktivieren wenn needed=true!
      registers[i].lastPublished = -99999;  // Garantiert dass erster Wert publisht wird
      registers[i].hasBeenPublished = false;
      registers[i].hasError = false;
      registers[i].isS32 = isS32;
      registers[i].s32HighReceived = false;
      registers[i].s32High = 0;
      
      if (needed) {
        numActiveRegisters++;
        Serial.print("[ACT] ");
      } else {
        Serial.print("[DOC] ");
      }
      Serial.print(address);
      Serial.print(" ");
      Serial.println(name);
      
      // DIREKT "undefined" publishen wenn MQTT verbunden UND needed=true UND NICHT _intern
      if (needed && mqttClient.connected() && !strstr(name, "_intern")) {
        // Bestimme Kategorie
        const char* category;
        if (address >= 40000 && address < 43000) category = "Sensoren";
        else if (address >= 43000 && address < 47000) category = "Einstellungen";
        else if (address >= 47000) category = "Extern";
        else category = "Sonstiges";
        
        char topic[96];
        snprintf(topic, sizeof(topic), "%s/%s/%s", mqttBaseTopic, category, name);
        mqttClient.publish(topic, "undefined", false);
        Serial.print("  → ");
        Serial.print(topic);
        Serial.println(" = undefined");
      }
      
      return true;
    }
  }
  
  Serial.println("FEHLER: Keine freien Register-Slots!");
  return false;
}

// ========== REMOVE REGISTER ==========
bool removeRegister(uint16_t address) {
  for (int i = 0; i < MAX_REGISTERS; i++) {
    if (registers[i].active && registers[i].address == address) {
      Serial.print("Entfernt: ");
      Serial.print(registers[i].name);
      Serial.print(" (");
      Serial.print(address);
      Serial.println(")");
      
      registers[i].active = false;
      numActiveRegisters--;
      return true;
    }
  }
  
  Serial.print("FEHLER: Register ");
  Serial.print(address);
  Serial.println(" nicht gefunden");
  return false;
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n###########################################");
  Serial.println("#  NIBE GATEWAY v2.0 - CLEAN VERSION     #");
  Serial.println("#  Native Nibe Protocol (NibeGW)         #");
  Serial.println("###########################################\n");
  
  // Status LED
  pinMode(STATUS_LED_YELLOW, OUTPUT);
  digitalWrite(STATUS_LED_YELLOW, LOW);
  
  // Hardware Init (Relays)
  Serial.println("=== Hardware Init ===");
  pinMode(RELAY_1, OUTPUT);
  pinMode(RELAY_2, OUTPUT);
  pinMode(RELAY_3, OUTPUT);
  pinMode(RELAY_4, OUTPUT);
  digitalWrite(RELAY_1, LOW);  // All Relays OFF
  digitalWrite(RELAY_2, LOW);
  digitalWrite(RELAY_3, LOW);
  digitalWrite(RELAY_4, LOW);
  
  // RS485 Control Pin
  pinMode(RS485_TX_ENABLE, OUTPUT);
  digitalWrite(RS485_TX_ENABLE, LOW);  // Receive mode
  Serial.println("Relays & RS485 OK");
  
  // Ethernet starten
  Serial.println("\n=== Ethernet DHCP ===");
  if (Ethernet.begin(mac, 3000) == 0) {
    Serial.println("DHCP FAILED! Retry in 10s...");
    ethernetConnected = false;
    lastDhcpRetry = millis();
  } else {
    ethernetConnected = true;
    Serial.print("OK - IP: ");
    Serial.println(Ethernet.localIP());
  }
  
  // RS485 für Nibe
  Serial.println("\n=== Nibe Protocol ===");
  RS485Serial.begin(NIBE_BAUDRATE);
  Serial.print("RS485: ");
  Serial.print(NIBE_BAUDRATE);
  Serial.println(" baud");
  Serial.print("Modbus40 Address: 0x");
  Serial.println(NIBE_ADDR_MODBUS40, HEX);
  
  // RX Buffer leeren
  while(RS485Serial.available()) {
    RS485Serial.read();
  }
  
  // Register initialisieren (NOCH VOR MQTT!)
  initializeAllRegisters();
  
  // MQTT konfigurieren (aber noch NICHT verbinden!)
  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(512);  // Default 256 ist zu klein!
  mqttClient.setKeepAlive(90);
  mqttClient.setSocketTimeout(10);
  
  // OTA
  if (ethernetConnected) {
    ArduinoOTA.begin(Ethernet.localIP(), "NibeGateway", "dgl150582", InternalStorage);
    Serial.println("OTA enabled on port 2040");
  }
  
  Serial.println("\n=== Setup Complete ===\n");
}

// ========== MAIN LOOP ==========
void loop() {
  handleSerialCommands();
  
  // DHCP Retry
  if (!ethernetConnected && (millis() - lastDhcpRetry >= 10000)) {
    lastDhcpRetry = millis();
    Serial.println("Retrying DHCP...");
    if (Ethernet.begin(mac, 3000) != 0) {
      ethernetConnected = true;
      Serial.print("DHCP OK! IP: ");
      Serial.println(Ethernet.localIP());
      ArduinoOTA.begin(Ethernet.localIP(), "NibeGateway", "dgl150582", InternalStorage);
    }
  }
  
  // OTA
  if (ethernetConnected) {
    ArduinoOTA.poll();
  }
  
  // LED
  updateStatusLed();
  
  // Ethernet maintain
  if (ethernetConnected) {
    int result = Ethernet.maintain();
    if (result == 4) {
      Serial.println("DHCP lost!");
      ethernetConnected = false;
      lastDhcpRetry = millis();
    }
  }
  
  // MQTT verbinden (nur wenn noch nicht verbunden)
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();
  
  // Nibe Frames verarbeiten
  processNibeFrames();
}

// ========== NIBE FRAME PROCESSING ==========
void processNibeFrames() {
  // Timeout Check - Frame-Empfang abgebrochen
  if (!nibeWaitingForStart && (millis() - nibeFrameStartTime) > NIBE_READ_TIMEOUT) {
    publishCommLog("NIBE_TIMEOUT");
    // Frame verwerfen und auf neuen START warten
    nibeWaitingForStart = true;
    nibeFramePos = 0;
    memset(nibeFrameBuffer, 0, MAX_FRAME_LEN);
    // NICHT den RS485 Buffer leeren! Andere Frames könnten schon da sein!
  }
  
  // Bytes lesen
  while (RS485Serial.available() > 0) {
    byte b = RS485Serial.read();
    
    // Start suchen
    if (nibeWaitingForStart) {
      if (b == NIBE_START) {
        nibeFrameBuffer[0] = b;
        nibeFramePos = 1;
        nibeFrameStartTime = millis();
        nibeWaitingForStart = false;
      }
      continue;
    }
    
    // Frame sammeln
    if (nibeFramePos < MAX_FRAME_LEN) {
      nibeFrameBuffer[nibeFramePos++] = b;
      
      // Haben wir Header komplett? (START + ADDR(2) + CMD + LEN = 5 bytes)
      if (nibeFramePos >= 5) {
        int expectedLen = nibeFrameBuffer[4] + 6; // DATA_LEN + START(1) + ADDR(2) + CMD(1) + LEN(1) + CHK(1)
        
        // Sanity Check: expectedLen zu groß?
        if (expectedLen > MAX_FRAME_LEN) {
          publishCommLog("NIBE_INVALID_LEN");
          nibeWaitingForStart = true;
          nibeFramePos = 0;
          memset(nibeFrameBuffer, 0, MAX_FRAME_LEN);
          return;
        }
        
        // Frame komplett?
        if (nibeFramePos >= expectedLen) {
          parseNibeFrame(nibeFrameBuffer, nibeFramePos);
          // Nach jedem Frame: kompletter Reset
          nibeWaitingForStart = true;
          nibeFramePos = 0;
          nibeFrameStartTime = millis();  // Reset timer um false Timeouts zu vermeiden
          memset(nibeFrameBuffer, 0, MAX_FRAME_LEN);
        }
      }
    } else {
      publishCommLog("NIBE_FRAME_TOO_LONG");
      nibeWaitingForStart = true;
      nibeFramePos = 0;
      memset(nibeFrameBuffer, 0, MAX_FRAME_LEN);
    }
  }
}

// ========== PARSE NIBE FRAME ==========
void parseNibeFrame(const byte* frame, int len) {
  // Validierung: Mindestlänge
  if (len < 6) {  // START + ADDR(2) + CMD + LEN + CHK = mindestens 6
    publishCommLog("NIBE_FRAME_TOO_SHORT");
    sendNibeACK();  // ACK um weiterzumachen
    return;
  }
  
  // Validierung: START byte
  if (frame[0] != NIBE_START) {
    publishCommLog("NIBE_INVALID_START");
    sendNibeACK();  // ACK um weiterzumachen
    return;
  }
  
  // Header extrahieren: [0x5C] [ADDR_HIGH] [ADDR_LOW] [CMD] [LEN] [DATA...] [CHK]
  word addr = (frame[1] << 8) | frame[2];  // Big Endian
  byte cmd = frame[3];
  byte dataLen = frame[4];
  const byte* data = &frame[5];
  
  // Validierung: Länge passt zu Frame?
  int expectedLen = dataLen + 6;  // LEN + START(1) + ADDR(2) + CMD(1) + LEN(1) + CHK(1)
  if (len != expectedLen) {
    char msg[64];
    snprintf(msg, sizeof(msg), "NIBE_LEN_MISMATCH:exp=%d,got=%d", expectedLen, len);
    publishCommLog(msg);
    sendNibeACK();  // ACK um weiterzumachen
    return;
  }
  
  // Checksum prüfen (XOR über alle Bytes außer START und Checksum selbst)
  byte checksum = 0;
  for (int i = 1; i < len - 1; i++) {
    checksum ^= frame[i];
  }
  
  if (checksum != frame[len - 1]) {
    char msg[64];
    snprintf(msg, sizeof(msg), "CRC_ERR:calc=0x%02X,recv=0x%02X", checksum, frame[len - 1]);
    
    // CRC-Fehler auf debug Topic
    if (mqttClient.connected()) {
      char topic[64];
      snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
      mqttClient.publish(topic, msg);
    }
    
    // DEBUG: Frame-Inhalt über debug Topic
    if (mqttClient.connected()) {
      char topic[64];
      char hexBuf[256];
      char* p = hexBuf;
      p += sprintf(p, "Frame(%d):", len);
      for (int i = 0; i < len && i < 30; i++) {
        p += sprintf(p, "%02X", frame[i]);
        if (i < len - 1) *p++ = ' ';
      }
      if (len > 30) p += sprintf(p, "...");
      snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
      mqttClient.publish(topic, hexBuf);
    }
    
    // DEBUG: Data-Bereich auf debug Topic
    if (mqttClient.connected()) {
      char topic[64];
      char hexBuf[256];
      char* p = hexBuf;
      p += sprintf(p, "Data(%d):", dataLen);
      for (int i = 0; i < dataLen && i < 24; i++) {
        p += sprintf(p, "%02X", data[i]);
        if (i < dataLen - 1 && i < 23) *p++ = ' ';
      }
      if (dataLen > 24) p += sprintf(p, "...");
      snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
      mqttClient.publish(topic, hexBuf);
    }
    
    consecutiveCrcErrors++;
    
    // OPTIMISTISCH: Versuche trotzdem Register zu parsen
    if (cmd == 0x68 || cmd == 0x6B) {  // DATA_MSG oder WRITE_MSG
      int offset = 0;
      int parsedCount = 0;
      while (offset + 4 <= dataLen) {
        word regId = (data[offset + 1] << 8) | data[offset];
        int16_t value = (data[offset + 3] << 8) | data[offset + 2];
        
        // Debug: Register-Info auf debug Topic
        char hexBuf[128];
        snprintf(hexBuf, sizeof(hexBuf), "Reg[%d]:ID=%d(0x%04X),Val=%d", 
                 offset, regId, regId, value);
        
        // Nur bekannte Register updaten
        for (int i = 0; i < MAX_REGISTERS; i++) {
          if (registers[i].active && registers[i].address == regId) {
            updateRegisterFromNibe(regId, value);
            parsedCount++;
            strcat(hexBuf, ",OK");
            break;
          }
        }
        if (mqttClient.connected()) {
          char topic[64];
          snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
          mqttClient.publish(topic, hexBuf);
        }
        offset += 4;
      }
      
      if (parsedCount > 0) {
        char logMsg[48];
        snprintf(logMsg, sizeof(logMsg), "CRC_ERR_RECOVERED:%d_regs", parsedCount);
        if (mqttClient.connected()) {
          char topic[64];
          snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
          mqttClient.publish(topic, logMsg);
        }
      }
    }
    
    // Bei zu vielen aufeinanderfolgenden Fehlern: RS485 Buffer leeren
    if (consecutiveCrcErrors >= 3) {
      if (mqttClient.connected()) {
        char topic[64];
        snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
        mqttClient.publish(topic, "CRC_ERR_FLUSH");
      }
      while (RS485Serial.available() > 0) {
        RS485Serial.read();
      }
      consecutiveCrcErrors = 0;
    }
    
    // Bei CRC-Fehler: Kein ACK/NAK senden! 
    // Die Nibe wird das als fehlende Antwort interpretieren und neu senden
    // Das ist besser als ACK (würde Frame akzeptieren) oder NAK (Endlosschleife)
    return;
  }
  
  // CRC OK - reset error counter
  consecutiveCrcErrors = 0;
  
  // Für uns? (0x00 = Master Response, 0x20 = Modbus40)
  if (addr != 0x00 && addr != NIBE_ADDR_MODBUS40) {
    sendNibeACK();  // ACK auch für fremde Frames
    return;
  }
  
  // WRITE TOKEN? (CMD=0x6B, LEN=0x00)
  if (cmd == 0x6B && dataLen == 0) {
    // Nur loggen wenn ein Write pending ist
    if (pendingWrite.pending) {
      publishCommLog("WRITE_TOKEN");
      sendNibeWrite(pendingWrite.regAddr, pendingWrite.value);
      pendingWrite.pending = false;
    }
    
    sendNibeACK();
    return;
  }
  
  // Data Frame?
  if (cmd == 0x68 || cmd == 0x6B) {
    int offset = 0;
    
    // Register-Daten parsen: feste 4-Byte-Pakete [ID 2B][Val 2B]
    while (offset + 4 <= dataLen) {
      word regId = (data[offset + 1] << 8) | data[offset];        // Little Endian
      int16_t value = data[offset + 2] | (data[offset + 3] << 8); // Little Endian
      offset += 4;
      
      updateRegisterFromNibe(regId, value);
    }
    
    // Falls Daten übrig (sollte nicht passieren)
    if (offset != dataLen) {
      char msg[48];
      snprintf(msg, sizeof(msg), "NIBE_DATA_REMAINDER:%d", dataLen - offset);
      publishCommLog(msg);
    }
    
    nibeOK = true;
  }
  
  sendNibeACK();
}

// ========== SEND ACK/NAK ==========
void sendNibeACK() {
  digitalWrite(RS485_TX_ENABLE, HIGH);  // TX mode
  RS485Serial.write(NIBE_ACK);
  RS485Serial.flush();  // Wait for transmission complete
  digitalWrite(RS485_TX_ENABLE, LOW);   // RX mode
}

void sendNibeNAK() {
  digitalWrite(RS485_TX_ENABLE, HIGH);  // TX mode
  RS485Serial.write(NIBE_NAK);
  RS485Serial.flush();  // Wait for transmission complete
  digitalWrite(RS485_TX_ENABLE, LOW);   // RX mode
  publishCommLog("NIBE_NAK_SENT");
}

// ========== PUBLISH REGISTER ERROR ==========
void publishRegisterError(int index) {
  if (!mqttClient.connected()) return;
  if (!registers[index].active) return;
  
  char topic[96];
  const char* category = registers[index].writable ? "Einstellungen" : "Sensoren";
  snprintf(topic, sizeof(topic), "%s/%s/%s", mqttBaseTopic, category, registers[index].name);
  mqttClient.publish(topic, "ERROR", false);
}

// ========== UPDATE REGISTER FROM NIBE ==========
void updateRegisterFromNibe(word nibeRegId, int16_t value) {
  // 65535 (0xFFFF) = End-Marker/Padding im Nibe-Protokoll ignorieren
  if (nibeRegId == 65535 || nibeRegId == 0xFFFF) {
    return;
  }
  
  // Suche Register mit dieser Adresse
  for (int i = 0; i < MAX_REGISTERS; i++) {
    if (registers[i].active && registers[i].address == nibeRegId) {
      // S32 Register: warte auf beide Teile
      if (registers[i].isS32) {
        // Basis-Adresse = LOW-Word (untere 16 Bits)
        registers[i].lastValue = (int32_t)value & 0xFFFF;
        return;  // Noch nicht publishen, warte auf HIGH-Word
      } else {
        // S16 Register: direkt speichern und publishen
        registers[i].lastValue = value;
        publishRegister(i);
        return;
      }
    }
    
    // Prüfe ob dies das HIGH-Word eines S32 Registers ist (address = base + 1)
    if (registers[i].active && registers[i].isS32 && registers[i].address + 1 == nibeRegId) {
      // Dies ist das HIGH-Word (obere 16 Bits)
      int32_t lowWord = registers[i].lastValue & 0xFFFF;
      int32_t highWord = (int32_t)value;
      registers[i].lastValue = (highWord << 16) | lowWord;
      
      // Jetzt publishen
      publishRegister(i);
      return;
    }
  }
  
  // NICHT GEFUNDEN = auf Debug-Topic publishen
  if (mqttClient.connected()) {
    char topic[64];
    char msg[64];
    snprintf(topic, sizeof(topic), "%s/debug", mqttBaseTopic);
    snprintf(msg, sizeof(msg), "UNKNOWN_REG:%d=%d", nibeRegId, value);
    mqttClient.publish(topic, msg);
  }
}

// ========== PUBLISH REGISTER ==========
void publishRegister(int index) {
  if (!mqttClient.connected()) return;
  
  uint16_t addr = registers[index].address;
  float divisor = registers[index].divisor;
  
  // Rohwert holen
  int32_t rawValue = registers[index].lastValue;
  
  // S8 (8-bit signed) Register: nur untere 8 Bits als signed int8_t interpretieren
  if (addr == 47011 || addr == 43030 || addr == 40046) {
    int8_t s8value = (int8_t)(rawValue & 0xFF);
    rawValue = s8value;
  }
  
  // Wert berechnen
  float floatValue = rawValue / divisor;
  
  // Typ bestimmen und runden
  int32_t valueToPublish;
  bool isTemp = false;
  bool isPower = false;
  bool isEnergy = false;
  
  if ((addr >= 40001 && addr <= 40050) || strstr(registers[index].name, "BT") || 
      strstr(registers[index].name, "temp") || strstr(registers[index].name, "grad")) {
    // TEMPERATUR: runden auf Integer °C
    isTemp = true;
    valueToPublish = (int32_t)round(floatValue);
  }
  else if (strstr(registers[index].name, "leistung") || addr == 42166) {
    // LEISTUNG: kW (schon durch divisor=100 erreicht!)
    isPower = true;
    valueToPublish = (int32_t)round(floatValue);  // schon in kW!
  }
  else if (strstr(registers[index].name, "energie")) {
    // ENERGIE: kWh
    isEnergy = true;
    valueToPublish = (int32_t)round(floatValue);
  }
  else {
    // SONSTIGE
    valueToPublish = (int32_t)round(floatValue);
  }
  
  // CHANGE DETECTION (aber ersten echten Wert immer publishen)
  if (registers[index].hasBeenPublished && valueToPublish == registers[index].lastPublished) {
    return;  // Keine Änderung, nicht senden
  }
  
  registers[index].lastPublished = valueToPublish;
  registers[index].hasBeenPublished = true;
  
  // MQTT Topic
  const char* category;
  if (addr >= 40000 && addr < 43000) category = "Sensoren";
  else if (addr >= 43000 && addr < 47000) category = "Einstellungen";
  else if (addr >= 47000) category = "Extern";
  else category = "Sonstiges";
  
  char topic[80];
  snprintf(topic, sizeof(topic), "%s/%s/%s", mqttBaseTopic, category, registers[index].name);
  
  // Payload
  char payload[32];
  snprintf(payload, sizeof(payload), "%ld", valueToPublish);
  
  // Publish (NICHT retained - Sensordaten ändern sich ständig!)
  if (mqttClient.publish(topic, payload, false)) {
    Serial.print("PUB: ");
    Serial.print(topic);
    Serial.print(" = ");
    Serial.print(payload);
    if (isPower) Serial.print(" kW");
    else if (isEnergy) Serial.print(" kWh");
    else if (isTemp) Serial.print(" °C");
    Serial.println();
    
    currentLedMode = LED_FLICKER;
    flickerStart = millis();
  }
}

// ========== PUBLISH COMM LOG ==========
void publishCommLog(const char* message) {
  if (!mqttClient.connected()) return;  // Nur wenn MQTT verbunden!
  char topic[64];
  snprintf(topic, sizeof(topic), "%s/comm", mqttBaseTopic);
  mqttClient.publish(topic, message, false);
}

// ========== SEND NIBE WRITE ==========
void sendNibeWrite(uint16_t regAddr, int16_t value) {
  // REQUEST Frame: [START_REQ][CMD][LEN][DATA...][XOR_CHK]
  // START_REQ = 0xC0 (nicht 0x5C wie bei Responses!)
  // CMD 0x6B = MODBUS WRITE REQUEST
  // LEN = 0x06 (6 Bytes Data)
  // DATA = [REG_LOW][REG_HIGH][VAL_B0][VAL_B1][VAL_B2][VAL_B3] (32-bit value!)
  
  byte frame[10];
  frame[0] = 0xC0;           // START für REQUEST
  frame[1] = 0x6B;           // CMD = MODBUS WRITE REQUEST
  frame[2] = 0x06;           // LEN = 6 Bytes Data
  frame[3] = regAddr & 0xFF;        // REG_LOW (Little Endian)
  frame[4] = (regAddr >> 8) & 0xFF; // REG_HIGH
  
  // Value als 32-bit (auch wenn wir nur 16-bit nutzen)
  int32_t val32 = (int32_t)value;
  frame[5] = val32 & 0xFF;          // VAL Byte 0
  frame[6] = (val32 >> 8) & 0xFF;   // VAL Byte 1
  frame[7] = (val32 >> 16) & 0xFF;  // VAL Byte 2
  frame[8] = (val32 >> 24) & 0xFF;  // VAL Byte 3
  
  // XOR Checksum über ALLE Bytes inkl. START (wie bei Nibe-Protokoll)
  byte checksum = 0;
  for (int i = 0; i < 9; i++) {  // ab Index 0, inkl. START!
    checksum ^= frame[i];
  }
  frame[9] = checksum;
  
  // Frame senden
  digitalWrite(RS485_TX_ENABLE, HIGH);  // TX mode
  for (int i = 0; i < 10; i++) {
    RS485Serial.write(frame[i]);
  }
  RS485Serial.flush();  // Wait for transmission complete
  digitalWrite(RS485_TX_ENABLE, LOW);   // RX mode
  
  char msg[80];
  snprintf(msg, sizeof(msg), "NIBE_WRITE_REQ:reg=%d,val=%d", regAddr, value);
  publishCommLog(msg);
  
  Serial.print("Nibe Write Request: Reg ");
  Serial.print(regAddr);
  Serial.print(" = ");
  Serial.println(value);
}

// ========== MQTT CALLBACK ==========
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  char message[length + 1];
  memcpy(message, payload, length);
  message[length] = '\0';
  
  Serial.print("MQTT << ");
  Serial.print(topic);
  Serial.print(" = ");
  Serial.println(message);
  
  // Relay Commands: Nibe-WP/relay/{1-4}
  char relayPrefix[64];
  snprintf(relayPrefix, sizeof(relayPrefix), "%s/relay/", mqttBaseTopic);
  
  if (strncmp(topic, relayPrefix, strlen(relayPrefix)) == 0) {
    int relayNum = atoi(topic + strlen(relayPrefix));
    if (relayNum >= 1 && relayNum <= 4) {
      handleRelayCommand(relayNum, message);
    }
    return;
  }
  
  // Write Commands: Nibe-WP/{Kategorie}/{RegisterName}/set
  // Prüfe ob Topic auf "/set" endet
  int topicLen = strlen(topic);
  
  if (topicLen > 4 && strcmp(topic + topicLen - 4, "/set") == 0) {
    // Suche nach Register mit diesem Namen
    for (int i = 0; i < MAX_REGISTERS; i++) {
      if (!registers[i].active || !registers[i].writable) continue;
      
      // Erstelle erwarteten Topic-Pfad
      const char* category;
      uint16_t addr = registers[i].address;
      if (addr >= 40000 && addr < 43000) category = "Sensoren";
      else if (addr >= 43000 && addr < 47000) category = "Einstellungen";
      else if (addr >= 47000) category = "Extern";
      else category = "Sonstiges";
      
      char expectedTopic[96];
      snprintf(expectedTopic, sizeof(expectedTopic), "%s/%s/%s/set", 
               mqttBaseTopic, category, registers[i].name);
      
      if (strcmp(topic, expectedTopic) == 0) {
        // Register gefunden - Wert schreiben
        int32_t value = atol(message);
        Serial.print("Write request: ");
        Serial.print(registers[i].name);
        Serial.print(" = ");
        Serial.println(value);
        
        // Speichere Write-Request - wird gesendet wenn WRITE_TOKEN empfangen wird
        pendingWrite.regAddr = registers[i].address;
        pendingWrite.value = (int16_t)value;
        pendingWrite.pending = true;
        
        publishCommLog("WRITE_QUEUED");
        return;
      }
    }
  }
}

// ========== RECONNECT MQTT ==========
void reconnectMQTT() {
  if (!ethernetConnected) return;
  
  static unsigned long lastAttempt = 0;
  if (millis() - lastAttempt < 5000) return;
  lastAttempt = millis();
  
  Serial.print("MQTT connect...");
  
  if (mqttClient.connect(mqttClientId, mqttUser, mqttPassword)) {
    mqttOK = true;
    Serial.println(" OK");
    
    // Subscribe Relays
    for (int i = 1; i <= 4; i++) {
      char topic[64];
      snprintf(topic, sizeof(topic), "%s/relay/%d", mqttBaseTopic, i);
      mqttClient.subscribe(topic);
    }
    
    // Subscribe schreibbare Register
    for (int i = 0; i < MAX_REGISTERS; i++) {
      if (registers[i].active && registers[i].writable) {
        const char* category;
        uint16_t addr = registers[i].address;
        if (addr >= 40000 && addr < 43000) category = "Sensoren";
        else if (addr >= 43000 && addr < 47000) category = "Einstellungen";
        else if (addr >= 47000) category = "Extern";
        else category = "Sonstiges";
        
        char topic[96];
        snprintf(topic, sizeof(topic), "%s/%s/%s/set", mqttBaseTopic, category, registers[i].name);
        mqttClient.subscribe(topic);
      }
    }
    
    // Status
    char statusTopic[64];
    snprintf(statusTopic, sizeof(statusTopic), "%s/status", mqttBaseTopic);
    mqttClient.publish(statusTopic, "online", true);
    
    // Publiziere Subscribe-Info
    delay(100);  // Kurz warten damit Subscribe durch ist
    char infoMsg[128];
    snprintf(infoMsg, sizeof(infoMsg), "SUBSCRIBED:%d_topics", 4 + (registers[0].active && registers[0].writable ? 1 : 0) + (registers[1].active && registers[1].writable ? 1 : 0));
    mqttClient.publish("Nibe-WP/comm", infoMsg);
    
    // Cleanup: Alte/gelöschte Register entfernen (retained messages löschen)
    Serial.println("Cleaning up old topics...");
    const char* deprecatedRegs[] = {
      "Sensoren/HeizleistungDurchschnitt24h",
      "Einstellungen/Register_43141",
      "Sensoren/ThermischeLeistung",
      "Sensoren/ElektrischeLeistung",
      "Sensoren/AktuelleLeistungTotal",
      "Sensoren/MomentanverbrauchKW"
    };
    for (int i = 0; i < 6; i++) {
      char topic[96];
      snprintf(topic, sizeof(topic), "%s/%s", mqttBaseTopic, deprecatedRegs[i]);
      mqttClient.publish(topic, "", true);  // Leere retained message = löschen
    }
    
    // "undefined" für alle aktiven Register publishen (außer _intern)
    Serial.println("Publishing initial values...");
    for (int i = 0; i < MAX_REGISTERS; i++) {
      if (registers[i].active && !strstr(registers[i].name, "_intern")) {
        const char* category;
        uint16_t addr = registers[i].address;
        if (addr >= 40000 && addr < 43000) category = "Sensoren";
        else if (addr >= 43000 && addr < 47000) category = "Einstellungen";
        else if (addr >= 47000) category = "Extern";
        else category = "Sonstiges";
        
        char topic[96];
        snprintf(topic, sizeof(topic), "%s/%s/%s", mqttBaseTopic, category, registers[i].name);
        mqttClient.publish(topic, "undefined", true);  // retain=true!
      }
    }
    
    publishCommLog("MQTT_READY");
    Serial.println("MQTT ready - listening for Nibe frames...");
  } else {
    Serial.print(" FAIL, rc=");
    Serial.println(mqttClient.state());
  }
}

// ========== RELAY CONTROL ==========
void setRelay(int relayNumber, bool state) {
  if (relayNumber < 1 || relayNumber > 4) return;
  
  // Set relay pin
  int relayPin;
  switch(relayNumber) {
    case 1: relayPin = RELAY_1; break;
    case 2: relayPin = RELAY_2; break;
    case 3: relayPin = RELAY_3; break;
    case 4: relayPin = RELAY_4; break;
    default: return;  // Invalid relay number
  }
  
  digitalWrite(relayPin, state ? HIGH : LOW);
  relayStates[relayNumber - 1] = state;
  
  Serial.print("Relay ");
  Serial.print(relayNumber);
  Serial.print(" = ");
  Serial.println(state ? "ON" : "OFF");
}

void handleRelayCommand(int relayNumber, char* payload) {
  bool state;
  if (strcmp(payload, "ON") == 0 || strcmp(payload, "1") == 0) {
    state = true;
  } else if (strcmp(payload, "OFF") == 0 || strcmp(payload, "0") == 0) {
    state = false;
  } else {
    return;
  }
  
  setRelay(relayNumber, state);
  
  if (mqttClient.connected()) {
    char topic[64];
    snprintf(topic, sizeof(topic), "%s/relay/%d/state", mqttBaseTopic, relayNumber);
    mqttClient.publish(topic, state ? "ON" : "OFF", true);
  }
}

// ========== LED STATUS ==========
void updateStatusLed() {
  unsigned long now = millis();
  
  // Modus bestimmen
  if (!mqttOK) {
    currentLedMode = LED_FAST_BLINK;
  } else if (!nibeOK) {
    currentLedMode = LED_FAST_BLINK;
  } else {
    currentLedMode = LED_SLOW_BLINK;
  }
  
  // Flicker hat Vorrang
  if (flickerStart > 0) {
    if ((now - flickerStart) < 50) {
      digitalWrite(STATUS_LED_YELLOW, HIGH);
      return;
    } else {
      flickerStart = 0;
    }
  }
  
  // Blinken
  unsigned long interval = 0;
  switch (currentLedMode) {
    case LED_OFF:
      digitalWrite(STATUS_LED_YELLOW, LOW);
      return;
    case LED_SLOW_BLINK:
      interval = 500;  // 1 Hz
      break;
    case LED_FAST_BLINK:
      interval = 100;  // 5 Hz
      break;
    case LED_FLICKER:
      return;
  }
  
  if (now - lastLedToggle >= interval) {
    ledState = !ledState;
    digitalWrite(STATUS_LED_YELLOW, ledState ? HIGH : LOW);
    lastLedToggle = now;
  }
}

// ========== SERIAL COMMANDS ==========
void handleSerialCommands() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    
    if (cmd == "STATUS") {
      Serial.println("=== Status ===");
      for (int i = 0; i < 4; i++) {
        Serial.print("Relay ");
        Serial.print(i + 1);
        Serial.print(": ");
        Serial.println(relayStates[i] ? "ON" : "OFF");
      }
      Serial.println();
    } else if (cmd == "NET") {
      Serial.println("=== Network ===");
      Serial.print("Ethernet: ");
      Serial.println(ethernetConnected ? "OK" : "DOWN");
      if (ethernetConnected) {
        Serial.print("IP: ");
        Serial.println(Ethernet.localIP());
      }
      Serial.print("MQTT: ");
      Serial.println(mqttOK ? "OK" : "DOWN");
      Serial.print("Nibe: ");
      Serial.println(nibeOK ? "OK" : "NO DATA");
      Serial.println();
    } else if (cmd.startsWith("R")) {
      int relayNum = cmd.charAt(1) - '0';
      if (relayNum >= 1 && relayNum <= 4) {
        bool newState = cmd.indexOf("ON") > 0;
        setRelay(relayNum, newState);
      }
    }
  }
}
