#include "led.h"
#include "config.h"
#include <Arduino.h>
#include <math.h>

// Helligkeit eines einzelnen Schlags: weiche Sinus-Halbwelle, quadriert,
// damit der Puls fürs Auge knackig an- und abschwillt.
static float pulse(uint32_t t, uint32_t start) {
  if (t < start || t >= start + LED_PULSE_MS) return 0.0f;
  const float x = float(t - start) / LED_PULSE_MS;   // 0..1
  const float s = sinf(x * PI);
  return s * s;
}

void HeartbeatLed::begin() {
  rgbLedWrite(pin_, 0, LED_BASE, 0);
  lastLevel_ = LED_BASE;
}

void HeartbeatLed::beat(uint32_t now) {
  beatStart_ = now;
  beating_   = true;
}

void HeartbeatLed::update(uint32_t now) {
  int level = LED_BASE;
  if (beating_) {
    const uint32_t t = now - beatStart_;
    if (t >= LED_BEAT2_MS + LED_PULSE_MS) {
      beating_ = false;
    } else {
      const float p1 = pulse(t, LED_BEAT1_MS) * LED_PEAK;
      const float p2 = pulse(t, LED_BEAT2_MS) * LED_PEAK2;
      level = max(int(LED_BASE), int(max(p1, p2) + 0.5f));
    }
  }
  if (level != lastLevel_) {
    rgbLedWrite(pin_, 0, level, 0);   // nur Grün
    lastLevel_ = level;
  }
}

void HeartbeatLed::off() {
  rgbLedWrite(pin_, 0, 0, 0);
  lastLevel_ = 0;
  beating_   = false;
}
