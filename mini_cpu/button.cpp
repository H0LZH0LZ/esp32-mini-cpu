#include "button.h"
#include "config.h"
#include <Arduino.h>

void Button::begin() {
  pinMode(pin_, INPUT_PULLUP);
}

ButtonEvent Button::poll(uint32_t now) {
  const bool raw = digitalRead(pin_) == LOW;
  if (raw != lastRaw_) {
    lastRaw_    = raw;
    lastChange_ = now;
  }

  // Zustand erst übernehmen, wenn er BTN_DEBOUNCE_MS stabil war
  if (raw != stable_ && now - lastChange_ >= BTN_DEBOUNCE_MS) {
    stable_ = raw;
    if (stable_) {                       // gerade gedrückt
      pressStart_ = now;
      longFired_  = false;
    } else if (!longFired_ && now - pressStart_ >= BTN_LONG_MS) {
      // losgelassen nach 0,7..2 s: langer Druck (erst beim Loslassen, damit er
      // sich vom sehr langen Druck unterscheiden lässt)
      clicks_ = 0;
      return ButtonEvent::Long;
    } else if (!longFired_) {            // losgelassen, war kurz: Klick zählen
      clicks_      = clicks_ && now - lastRelease_ <= BTN_DOUBLE_MS ? clicks_ + 1 : 1;
      lastRelease_ = now;
    }
  }

  // Sehr langer Druck: löst schon beim Halten aus
  if (stable_ && !longFired_ && now - pressStart_ >= BTN_VERY_LONG_MS) {
    longFired_ = true;
    clicks_    = 0;
    return ButtonEvent::VeryLong;
  }

  // Kein weiterer Klick gekommen: einfach, doppelt oder dreifach
  if (clicks_ && !stable_ && now - lastRelease_ > BTN_DOUBLE_MS) {
    const uint8_t n = clicks_;
    clicks_ = 0;
    return n == 1 ? ButtonEvent::Short : n == 2 ? ButtonEvent::Double : ButtonEvent::Triple;
  }
  return ButtonEvent::None;
}
