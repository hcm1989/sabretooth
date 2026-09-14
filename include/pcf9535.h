#pragma once

#include <stdint.h>

// Thin PCA9535/PCF9535 driver. Not PCF857x.
bool pcf9535WriteOutputs(uint8_t addr, uint8_t port0, uint8_t port1);
bool pcf9535WriteConfig(uint8_t addr, uint8_t cfg0, uint8_t cfg1);
