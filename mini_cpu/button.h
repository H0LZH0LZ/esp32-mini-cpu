// BOOT-Taste (low-aktiv) mit Entprellung.
// Liefert kurzen Druck, Doppel- und Dreifachklick und langen Druck als Ereignis.
//  - Der lange Druck wird schon beim Erreichen der Haltezeit gemeldet.
//  - Klicks werden erst gemeldet, wenn innerhalb von BTN_DOUBLE_MS kein
//    weiterer folgt: 1 = kurzer Druck, 2 = Doppelklick, 3 und mehr = Dreifachklick.
#pragma once
#include <stdint.h>

enum class ButtonEvent : uint8_t { None, Short, Double, Long, VeryLong, Triple };

class Button {
public:
  explicit Button(int pin) : pin_(pin) {}
  void begin();
  ButtonEvent poll(uint32_t now);

private:
  int      pin_;
  bool     stable_       = false;  // entprellter Zustand (true = gedrückt)
  bool     lastRaw_      = false;
  uint32_t lastChange_   = 0;
  uint32_t pressStart_   = 0;
  bool     longFired_    = false;
  uint8_t  clicks_       = 0;      // kurze Klicks, die noch auf einen weiteren warten
  uint32_t lastRelease_  = 0;
};
