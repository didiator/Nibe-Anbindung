/**
 * Nibe F1255 Protocol Implementation
 * Implements the native Nibe protocol (NOT Modbus RTU)
 * 
 * Frame format:
 * [0x5C][ADDR_L][ADDR_H][CMD][LEN][DATA...][CHECKSUM]
 * 
 * Addresses:
 *   0x0016 = SMS40
 *   0x0019 = RMU40
 *   0x0020 = MODBUS40 (we emulate this)
 * 
 * Checksum: XOR of bytes 1 to len+4
 */

#include "nibe_protocol.h"

byte nibeCalculateChecksum(const byte* data, int len) {
  byte checksum = 0;
  for (int i = 1; i < len; i++) {  // Start from byte 1, skip 0x5C
    checksum ^= data[i];
  }
  return checksum;
}

void nibeProcessFrame(const byte* frame, int frameLen, 
                      void (*registerCallback)(word regId, int16_t value),
                      void (*logCallback)(const char* msg)) {
  
  if (frameLen < 6) {
    if (logCallback) logCallback("NIBE_FRAME_TOO_SHORT");
    return;
  }
  
  // Parse header
  word addr = frame[1] | (frame[2] << 8);
  byte cmd = frame[3];
  byte len = frame[4];
  
  // Validate checksum
  byte rxChecksum = frame[frameLen-1];
  byte calcChecksum = nibeCalculateChecksum(frame, frameLen-1);
  
  if (rxChecksum != calcChecksum) {
    if (logCallback) {
      char msg[64];
      snprintf(msg, sizeof(msg), "NIBE_CRC_ERR:calc=0x%02X,rx=0x%02X", calcChecksum, rxChecksum);
      logCallback(msg);
    }
    return;
  }
  
  // Check if it's for MODBUS40
  if (addr != NIBE_MODBUS40_ADDR) {
    if (logCallback) {
      char msg[64];
      snprintf(msg, sizeof(msg), "NIBE_NOT_FOR_US:Addr=0x%04X", addr);
      logCallback(msg);
    }
    return;
  }
  
  if (logCallback) {
    char msg[64];
    snprintf(msg, sizeof(msg), "NIBE_DATA_FRAME:CMD=0x%02X,Len=%d", cmd, len);
    logCallback(msg);
  }
  
  // Process data frames (CMD 0x68, 0x6B, etc.)
  if (cmd == 0x68 || cmd == 0x6B || cmd == 0x6C) {
    // Parse registers (4 bytes per register: ID_L, ID_H, VAL_L, VAL_H)
    for (int i = 0; i < len; i += 4) {
      if (i + 3 < len) {
        word regId = frame[5 + i] | (frame[6 + i] << 8);
        int16_t regVal = frame[7 + i] | (frame[8 + i] << 8);
        
        if (registerCallback) {
          registerCallback(regId, regVal);
        }
        
        if (logCallback) {
          char msg[64];
          snprintf(msg, sizeof(msg), "NIBE_REG:ID=%d,VAL=%d", regId, regVal);
          logCallback(msg);
        }
      }
    }
  }
}
