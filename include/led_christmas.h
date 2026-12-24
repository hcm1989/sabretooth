#pragma once

#include <Arduino.h>
#include <FastLED.h>

// v1.113 Cyber-Holiday effect (paper r1). Pure integer, fixed RAM, no heap.
// One shared animation clock for both strips so Asteroid M echoes Outdoor.
enum LedMode : uint8_t { kModeSolid = 0, kModeChristmas = 1 };

static const int kFxAsteroidLeds = 41;
static const int kFxOutdoorLeds = 131;
static const uint32_t kFxFrameMs = 30;        // 33.3 FPS
static const uint8_t kFxTrailDecay = 230;     // per frame, /256
static const uint8_t kFxCometPeak = 200;
static const uint8_t kFxRiseStep = 36;        // max trail rise per frame
static const uint16_t kFxGoldPeriod = 240;    // frames per traversal (7.2 s)
static const uint16_t kFxIcePeriod = 360;     // frames per traversal (10.8 s)
static const uint8_t kFxFadeInFrames = 25;    // 750 ms fade-in

void ledFxReset();
void ledFxRender(CRGB* asteroid, int nAsteroid, CRGB* outdoor, int nOutdoor,
                 bool drawAsteroid, bool drawOutdoor, uint32_t frame, uint8_t fade);
