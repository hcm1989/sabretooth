#pragma once

#include <Arduino.h>

// v0.13 Sentinel — PCF8575 ×2 read-only inputs on Wire1.
// Cite asteroid-m@44702c4. Gated by ENABLE_SENTINEL.
void sentinelBegin();
void sentinelOnConnected();
void sentinelPoll();