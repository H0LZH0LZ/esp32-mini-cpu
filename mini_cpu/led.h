// Onboard-RGB-LED (WS2812 an GPIO8): Herzschlag in der Phasenfarbe.
//
// Bei jeder Taktflanke ruft das Hauptprogramm beat() mit der Farbe der neuen
// Phase auf. Die LED blitzt dann in dieser Farbe auf – im Automatikbetrieb
// einmal und gedimmt, im Einzelschritt und in der Zeitlupe als Doppelschlag
// ("lub-dub") – und
// glimmt dazwischen schwach in der zuletzt gezeigten Farbe weiter.
#pragma once
#include <stdint.h>

struct LedColor { uint8_t r, g, b; };   // volle Farbe (0..255), wird mit LED_MAX gedimmt

class HeartbeatLed {
public:
  explicit HeartbeatLed(int pin) : pin_(pin) {}
  void begin();
  void beat(uint32_t now, LedColor color, bool doubleBeat);   // Taktflanke
  void update(uint32_t now);                 // in jedem loop() aufrufen
  void off();
  void setMax(uint8_t m) { max_ = m; last_ = 0xFFFFFFFF; }   // Helligkeit (Einstellung der Weboberfläche)

private:
  void write(float level);

  int      pin_;
  LedColor color_     = {0, 255, 0};
  uint32_t beatStart_ = 0;
  bool     beating_   = false;
  bool     double_    = false;   // Doppelschlag (Einzelschritt, Zeitlupe) oder einfacher Schlag
  uint32_t last_      = 0xFFFFFFFF;   // zuletzt geschriebener Wert (r,g,b gepackt)
  uint8_t  max_       = 40;           // Maximalwert je Kanal, Standard LED_MAX (config.h)
};
