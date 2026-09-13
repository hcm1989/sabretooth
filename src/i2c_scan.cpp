#include "i2c_scan.h"

#include "pins.h"

#include <Wire.h>

#ifndef ENABLE_RELAYS
#define ENABLE_RELAYS 0
#endif
#if ENABLE_RELAYS
#error "Live coils (ENABLE_RELAYS=1) are out of scope."
#endif

// PCA9535 config port 0 command. Read-only while ENABLE_RELAYS=0.
static const uint8_t kCmdConfig0 = 0x06;

void i2cScanOnce() {
  Wire.begin(PIN_SDA, PIN_SCL, kI2cHz);
  Serial.print("i2c begin SDA=");
  Serial.print(PIN_SDA);
  Serial.print(" SCL=");
  Serial.println(PIN_SCL);

  uint8_t hits = 0;
  uint8_t found = 0;
  for (uint8_t addr = 0x20; addr <= 0x27; addr++) {
    Wire.beginTransmission(addr);
    const uint8_t err = Wire.endTransmission();
    Serial.print("i2c 0x");
    if (addr < 0x10) {
      Serial.print('0');
    }
    Serial.print(addr, HEX);
    Serial.print(" code=");
    Serial.println(err);
    if (err == 0) {
      hits++;
      found = addr;
    }
  }

  if (hits == 0) {
    Serial.println("i2c not_found");
    return;
  }
  if (hits > 1) {
    Serial.println("i2c multi_hit — human");
    return;
  }

  Serial.print("i2c ack 0x");
  Serial.println(found, HEX);

  // Read-only identity check: config POR should be 0xFF on a fresh chip.
  Wire.beginTransmission(found);
  Wire.write(kCmdConfig0);
  if (Wire.endTransmission(false) != 0) {
    Serial.println("i2c config read failed");
    return;
  }
  const size_t n = Wire.requestFrom(found, static_cast<uint8_t>(1));
  if (n != 1) {
    Serial.println("i2c config read short");
    return;
  }
  const uint8_t cfg = Wire.read();
  Serial.print("i2c config0=0x");
  if (cfg < 0x10) {
    Serial.print('0');
  }
  Serial.println(cfg, HEX);
}
