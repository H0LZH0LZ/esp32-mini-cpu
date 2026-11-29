// Onboard-RGB-LED (WS2812 an GPIO8): grüner Herzschlag im CPU-Takt.
//
// Bei jeder Taktflanke ruft das Hauptprogramm beat() auf. Die LED macht dann
// einen Doppelschlag ("lub-dub") und glimmt dazwischen schwach grün weiter.
#pragma once
#include <stdint.h>

class HeartbeatLed {
public:
  explicit HeartbeatLed(int pin) : pin_(pin) {}
  void begin();
  void beat(uint32_t now);     // Taktflanke: Herzschlag starten
  void update(uint32_t now);   // in jedem loop() aufrufen
  void off();

private:
  int      pin_;
  uint32_t beatStart_ = 0;
  bool     beating_   = false;
  int      lastLevel_ = -1;    // nur schreiben, wenn sich etwas ändert
};
