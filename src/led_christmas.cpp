#include "led_christmas.h"

#include <string.h>

// Palette hoisted as static const inside paint() so dry env (ENABLE_BOX_IO=0) dead-strips it.
static const CRGB kGold(255, 170, 40);
static const CRGB kIce(190, 225, 255);
static const CRGB kStar(200, 225, 255);

static uint8_t trailGoldA[kFxAsteroidLeds];
static uint8_t trailIceA[kFxAsteroidLeds];
static uint8_t trailGoldO[kFxOutdoorLeds];
static uint8_t trailIceO[kFxOutdoorLeds];

static uint8_t h8(uint8_t i, uint8_t salt) {
  uint32_t x = (static_cast<uint32_t>(i) + 1u) * 0x9E3779B1u +
               static_cast<uint32_t>(salt) * 0x85EBCA6Bu;
  x ^= x >> 15;
  x *= 0x2C1B3C6Du;
  x ^= x >> 12;
  return static_cast<uint8_t>(x >> 8);
}

static uint16_t cometPos(uint32_t f, int n, uint16_t period, int dir, uint16_t offset) {
  const uint32_t span = static_cast<uint32_t>(n) << 8;
  uint32_t ph = ((f * span) / period + offset) % span;
  if (dir < 0) {
    ph = span - 1u - ph;
  }
  return static_cast<uint16_t>(ph);
}

static void stamp(uint8_t* buf, int n, uint16_t p16) {
  const int k = p16 >> 8;
  const uint8_t f = static_cast<uint8_t>(p16 & 0xFF);
  const uint8_t t0 = scale8(static_cast<uint8_t>(255 - f), kFxCometPeak);
  const uint8_t t1 = scale8(f, kFxCometPeak);
  const int i0 = k % n;
  const int i1 = (k + 1) % n;
  if (t0 > buf[i0]) {
    buf[i0] = (t0 - buf[i0] > kFxRiseStep) ? static_cast<uint8_t>(buf[i0] + kFxRiseStep) : t0;
  }
  if (t1 > buf[i1]) {
    buf[i1] = (t1 - buf[i1] > kFxRiseStep) ? static_cast<uint8_t>(buf[i1] + kFxRiseStep) : t1;
  }
}

static void stepTrails(uint8_t* g, uint8_t* c, int n, uint32_t f) {
  for (int i = 0; i < n; i++) {
    g[i] = scale8(g[i], kFxTrailDecay);
    c[i] = scale8(c[i], kFxTrailDecay);
  }
  stamp(g, n, cometPos(f, n, kFxGoldPeriod, +1, 0));
  stamp(c, n, cometPos(f, n, kFxIcePeriod, -1, static_cast<uint16_t>((n << 8) / 2)));
}

static void paint(CRGB* leds, const uint8_t* g, const uint8_t* c, int n, uint32_t f,
                  uint8_t fade, uint8_t salt) {
  static const CRGBPalette16 kCyberHolidayPalette(
      CRGB(150, 0, 25),  CRGB(190, 0, 30),  CRGB(220, 10, 45), CRGB(190, 0, 55),
      CRGB(140, 0, 70),  CRGB(80, 20, 80),  CRGB(20, 60, 90),  CRGB(0, 110, 100),
      CRGB(0, 160, 110), CRGB(0, 200, 120), CRGB(0, 170, 130), CRGB(0, 120, 130),
      CRGB(30, 70, 110), CRGB(90, 30, 80),  CRGB(140, 10, 55), CRGB(160, 0, 40));
  const uint8_t p1 = static_cast<uint8_t>(f);
  const uint8_t p2 = static_cast<uint8_t>(f * 2u);
  const uint8_t breath = static_cast<uint8_t>(150 + ((sin8(static_cast<uint8_t>(f)) * 60) >> 8));
  for (int i = 0; i < n; i++) {
    const uint8_t u = static_cast<uint8_t>((i * 256) / n);
    const uint8_t w1 = sin8(static_cast<uint8_t>(u * 2 + p1));
    const uint8_t w2 = sin8(static_cast<uint8_t>(u * 3 - p2 + 85));
    const uint8_t w3 = sin8(static_cast<uint8_t>(u + p1 + 170));
    const uint8_t idx = static_cast<uint8_t>((w1 * 2 + w2 + w3) >> 2);
    CRGB col = ColorFromPalette(kCyberHolidayPalette, idx, breath, LINEARBLEND);
    CRGB gold = kGold;
    gold.nscale8(g[i]);
    col += gold;
    CRGB ice = kIce;
    ice.nscale8(c[i]);
    col += ice;
    const uint8_t sel = h8(static_cast<uint8_t>(i), 7) & 3;
    const uint8_t sp = (sel == 0) ? 1 : (sel == 3 ? 3 : 2);
    const uint8_t env = sin8(static_cast<uint8_t>(f * sp + h8(static_cast<uint8_t>(i), salt)));
    if (env > 200 && g[i] < 96 && c[i] < 96) {
      uint8_t a = static_cast<uint8_t>(((env - 200) * 200) >> 6);
      a = scale8(a, a);
      CRGB star = kStar;
      star.nscale8(a);
      col += star;
    }
    if (fade != 255) {
      col.nscale8(fade);
    }
    leds[i] = col;
  }
}

void ledFxReset() {
  memset(trailGoldA, 0, sizeof(trailGoldA));
  memset(trailIceA, 0, sizeof(trailIceA));
  memset(trailGoldO, 0, sizeof(trailGoldO));
  memset(trailIceO, 0, sizeof(trailIceO));
}

void ledFxRender(CRGB* asteroid, int nAsteroid, CRGB* outdoor, int nOutdoor,
                 bool drawAsteroid, bool drawOutdoor, uint32_t frame, uint8_t fade) {
  if (nAsteroid > 0 && nAsteroid <= kFxAsteroidLeds) {
    stepTrails(trailGoldA, trailIceA, nAsteroid, frame);
    if (drawAsteroid && asteroid != nullptr) {
      paint(asteroid, trailGoldA, trailIceA, nAsteroid, frame, fade, 1);
    }
  }
  if (nOutdoor > 0 && nOutdoor <= kFxOutdoorLeds) {
    stepTrails(trailGoldO, trailIceO, nOutdoor, frame);
    if (drawOutdoor && outdoor != nullptr) {
      paint(outdoor, trailGoldO, trailIceO, nOutdoor, frame, fade, 2);
    }
  }
}
