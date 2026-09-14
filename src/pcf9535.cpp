#include "pcf9535.h"

#include <Wire.h>

static const uint8_t kCmdOutput0 = 0x02;
static const uint8_t kCmdConfig0 = 0x06;

bool pcf9535WriteOutputs(uint8_t addr, uint8_t port0, uint8_t port1) {
  Wire.beginTransmission(addr);
  Wire.write(kCmdOutput0);
  Wire.write(port0);
  Wire.write(port1);
  return Wire.endTransmission() == 0;
}

bool pcf9535WriteConfig(uint8_t addr, uint8_t cfg0, uint8_t cfg1) {
  Wire.beginTransmission(addr);
  Wire.write(kCmdConfig0);
  Wire.write(cfg0);
  Wire.write(cfg1);
  return Wire.endTransmission() == 0;
}
