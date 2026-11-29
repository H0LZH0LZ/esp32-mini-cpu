// BOOT-Taste (GPIO9, low-aktiv) mit Entprellung.
// Liefert kurze und lange Tastendrücke als Ereignis.
// Der lange Druck wird schon beim Erreichen der Haltezeit gemeldet, nicht erst
// beim Loslassen – so merkt man sofort, dass er erkannt wurde.
#pragma once
#include <stdint.h>

enum class ButtonEvent : uint8_t { None, Short, Long };

class Button {
public:
  explicit Button(int pin) : pin_(pin) {}
  void begin();
  ButtonEvent poll(uint32_t now);

private:
  int      pin_;
  bool     stable_      = false;  // entprellter Zustand (true = gedrückt)
  bool     lastRaw_     = false;
  uint32_t lastChange_  = 0;
  uint32_t pressStart_  = 0;
  bool     longFired_   = false;
};
