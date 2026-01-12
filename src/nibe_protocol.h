#ifndef NIBE_PROTOCOL_H
#define NIBE_PROTOCOL_H

#include <Arduino.h>

// Nibe Protocol Constants
#define NIBE_START          0x5C
#define NIBE_ACK            0x06
#define NIBE_NAK            0x15
#define NIBE_MODBUS40_ADDR  0x0020
#define NIBE_SMS40_ADDR     0x0016
#define NIBE_RMU40_ADDR     0x0019

// Calculate XOR checksum for Nibe frame
byte nibeCalculateChecksum(const byte* data, int len);

// Process a complete Nibe frame
void nibeProcessFrame(const byte* frame, int frameLen,
                      void (*registerCallback)(word regId, int16_t value),
                      void (*logCallback)(const char* msg));

#endif
