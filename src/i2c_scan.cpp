#include "i2c_scan.h"
#include "pins.h"
#include <Arduino.h>
#include <Wire.h>

static const uint8_t kCmdConfig0 = 0x06;
static bool g_have = false;
static uint8_t g_addr = 0;

bool i2cHavePcf() { return g_have; }
uint8_t i2cPcfAddr() { return g_addr; }

bool i2cScanOnce() {
  g_have = false;
  g_addr = 0;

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
    return false;
  }
  if (hits > 1) {
    Serial.println("i2c multi_hit — human");
    return false;
  }

  g_have = true;
  g_addr = found;
  Serial.print("i2c ack 0x");
  Serial.println(found, HEX);

  Wire.beginTransmission(found);
  Wire.write(kCmdConfig0);
  if (Wire.endTransmission(false) != 0) {
    Serial.println("i2c config read failed");
    return true;
  }
  const size_t n = Wire.requestFrom(found, static_cast<uint8_t>(1));
  if (n != 1) {
    Serial.println("i2c config read short");
    return true;
  }
  const uint8_t cfg = Wire.read();
  Serial.print("i2c config0=0x");
  if (cfg < 0x10) {
    Serial.print('0');
  }
  Serial.println(cfg, HEX);
  return true;
}
