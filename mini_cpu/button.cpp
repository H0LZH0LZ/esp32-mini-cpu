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
      pendingShort_ = false;
      return ButtonEvent::Long;
    } else if (!longFired_) {            // losgelassen, war kurz
      if (pendingShort_ && now - firstRelease_ <= BTN_DOUBLE_MS) {
        pendingShort_ = false;
        return ButtonEvent::Double;
      }
      pendingShort_ = true;
      firstRelease_ = now;
    }
  }

  // Sehr langer Druck: löst schon beim Halten aus
  if (stable_ && !longFired_ && now - pressStart_ >= BTN_VERY_LONG_MS) {
    longFired_    = true;
    pendingShort_ = false;
    return ButtonEvent::VeryLong;
  }

  // Kein zweiter Klick gekommen: es war ein einfacher kurzer Druck
  if (pendingShort_ && !stable_ && now - firstRelease_ > BTN_DOUBLE_MS) {
    pendingShort_ = false;
    return ButtonEvent::Short;
  }
  return ButtonEvent::None;
}
