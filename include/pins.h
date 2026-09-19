#pragma once

// Helder 2026-09-13 silkscreen lock. FNK0085 CAM CSI labels on 8/9 intentional.
static const int PIN_SDA = 8;
static const int PIN_SCL = 9;
static const uint32_t kI2cHz = 100000;

// v0.9 box IO — hardware correction 2026-09-17.
// Cite asteroid-m@c406192 (fan ON/OFF); @a9bf6e1 (table fix).
static const int PIN_DHT11 = 1;
static const int PIN_LED_ASTEROID_M = 2;   // FastLED ×41
static const int PIN_LED_SWITCHBOARD = 42; // single digital LED
static const int PIN_LED_OUTDOOR = 39;     // FastLED ×131
static const int PIN_FAN_IN = 40;          // IRF520 gate; 5 V fan on drain
static const int PIN_FAN_OUT = 41;         // IRF520 gate; 5 V fan on drain

static const int kAsteroidLedCount = 41;
static const int kOutdoorLedCount = 131;

// v0.13 Sentinel — PCF8575 ×2 on Wire1 (separate from relay bus GPIO8/9).
// Cite asteroid-m@44702c4.
static const int PIN_SENTINEL_SDA = 16;
static const int PIN_SENTINEL_SCL = 17;
static const uint32_t kSentinelI2cHz = 100000;