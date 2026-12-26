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
  write(LED_BASE);
}

void HeartbeatLed::beat(uint32_t now, LedColor color, bool doubleBeat) {
  color_     = color;
  double_    = doubleBeat;
  beatStart_ = now;
  beating_   = true;
}

void HeartbeatLed::update(uint32_t now) {
  float level = LED_BASE;
  if (beating_) {
    const uint32_t t   = now - beatStart_;
    const uint32_t end = double_ ? LED_BEAT2_MS + LED_PULSE_MS : LED_BEAT1_MS + LED_PULSE_MS;
    if (t >= end) {
      beating_ = false;
    } else if (double_) {   // Einzelschritt: "lub-dub"
      const float p1 = pulse(t, LED_BEAT1_MS) * LED_PEAK;
      const float p2 = pulse(t, LED_BEAT2_MS) * LED_PEAK2;
      level = max(LED_BASE, max(p1, p2));
    } else {                // Automatik: ein gedimmter Schlag
      level = max(LED_BASE, pulse(t, LED_BEAT1_MS) * LED_PEAK_AUTO);
    }
  }
  write(level);
}

// Farbe mit Helligkeit level (0..1) und max_ (Standard LED_MAX) ausgeben – nur bei Änderung
void HeartbeatLed::write(float level) {
  const float k = level * max_ / 255.0f;
  const uint8_t r = uint8_t(color_.r * k + 0.5f);
  const uint8_t g = uint8_t(color_.g * k + 0.5f);
  const uint8_t b = uint8_t(color_.b * k + 0.5f);
  const uint32_t packed = (uint32_t(r) << 16) | (uint32_t(g) << 8) | b;
  if (packed != last_) {
    if (pin_ >= 0) rgbLedWrite(pin_, r, g, b);   // -1 = Board ohne RGB-LED
    last_ = packed;
  }
}

void HeartbeatLed::off() {
  if (pin_ >= 0) rgbLedWrite(pin_, 0, 0, 0);
  last_    = 0;
  beating_ = false;
}
