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
    } else if (!longFired_) {            // losgelassen, war kurz
      return ButtonEvent::Short;
    }
  }

  if (stable_ && !longFired_ && now - pressStart_ >= BTN_LONG_MS) {
    longFired_ = true;
    return ButtonEvent::Long;
  }
  return ButtonEvent::None;
}
