#pragma once

#include <stdint.h>

// Scan 0x20–0x27 on PIN_SDA/PIN_SCL. Returns true if exactly one ACK.
// Stores address for later live writes. Read-only config peek after ACK.
bool i2cScanOnce();
bool i2cHavePcf();
uint8_t i2cPcfAddr();
