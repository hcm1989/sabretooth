#pragma once

// Helder 2026-09-13 silkscreen lock. FNK0085 CAM CSI labels on 8/9 intentional.
static const int PIN_SDA = 8;
static const int PIN_SCL = 9;
static const uint32_t kI2cHz = 100000;

// v0.9 box IO — Helder lock 2026-09-17. Cite asteroid-m@d54092c.
static const int PIN_DHT11 = 1;
static const int PIN_LED_ASTEROID_M = 2;
static const int PIN_LED_SWITCHBOARD = 42;
static const int PIN_LED_OUTDOOR = 39;
static const int PIN_FAN_IN = 41;   // IRF520 gate; 12 V fan on drain
static const int PIN_FAN_OUT = 40;
