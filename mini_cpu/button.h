// BOOT-Taste (low-aktiv) mit Entprellung.
// Liefert kurzen Druck, Doppelklick und langen Druck als Ereignis.
//  - Der lange Druck wird schon beim Erreichen der Haltezeit gemeldet.
//  - Ein kurzer Druck wird erst gemeldet, wenn innerhalb von BTN_DOUBLE_MS
//    kein zweiter Klick folgt (sonst wird es ein Doppelklick).
#pragma once
#include <stdint.h>

enum class ButtonEvent : uint8_t { None, Short, Double, Long, VeryLong };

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
  bool     pendingShort_ = false;  // erster Klick wartet auf möglichen zweiten
  uint32_t firstRelease_ = 0;
};
