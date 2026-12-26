// Ablaufsteuerung der Mini-CPU: Startbildschirm, Takt, Pause, Einzelschritt,
// Programm- und Moduswechsel, Zeitlupe, LED und Serial-Protokoll.
//
// Ohne Display- und Tasten-Hardware: mini_cpu.ino liefert Zeit, Tasten-
// ereignisse und Serial-Zeichen und schickt danach den Sprite ans Display.
// Die Browser-Emulation (emu/) benutzt genau diesen Code.
#pragma once
#include <stdint.h>
#include "cpu.h"
#include "render.h"
#include "led.h"
#include "button.h"

class App {
public:
  App(LGFX_Sprite& canvas, int ledPin);

  // Gespeicherte Einstellungen vor begin(): Startprogramm (0..3), Ablauf, Zeitlupe
  void configure(uint8_t program, CpuMode mode, bool slow);
  void begin(uint32_t now);       // Startbildschirm beginnt (auch nach jedem Programmwechsel)
  void update(uint32_t now);      // ein Frame: Zeit weiterzählen, ggf. Takt, zeichnen, LED

  // Eingaben (werden während des Startbildschirms ignoriert)
  void onButton(ButtonEvent ev, uint32_t now);
  bool onChar(char c, uint32_t now);   // Serial-Befehl; false = unbekannt (z. B. 'S' für die .ino)

  // Befehle
  void togglePause();
  void toggleSingleStep();
  void requestStep() { stepRequested_ = true; }
  void restart(uint32_t now);
  void selectProgram(uint8_t index, uint32_t now);
  void toggleMode(uint32_t now);
  void toggleSlowMotion();

  // Zustand (z. B. für die Knöpfe der Webseite)
  bool    running() const { return started_; }   // Startbildschirm vorbei
  bool    paused() const { return ui_.paused; }
  bool    singleStep() const { return ui_.singleStep; }
  bool    slowMotion() const { return slowMotion_; }
  uint8_t programIndex() const { return programIndex_; }
  CpuMode mode() const { return cpu_.mode(); }
  uint32_t stepNo() const { return stepNo_; }   // Schritt seit Programmstart/Reset/Neustart (1 = erster)
  uint32_t seq() const { return seq_; }         // alle Schritte seit dem Einschalten (für Änderungen)

  // Zustand als JSON für die Weboberfläche (net.cpp) und die Emulation (emu.cpp).
  // Liefert die Länge (ohne Nullbyte); passt der Text nicht in den Puffer, 0.
  size_t stateJson(char* buf, size_t size) const;

  static void printHelp();

  // WLAN-Infoschirm: Dreifachklick ruft den Handler (net.cpp öffnet das Setup-WLAN und liefert den Text).
  // Der Text hat eine Titelzeile, danach Zeilen "Bezeichnung\tWert"; jede Taste schließt ihn.
  void setInfoHandler(void (*handler)(App& app, uint32_t now)) { infoHandler_ = handler; }
  void showInfo(const char* text, uint32_t now, uint32_t ms);

  // Nur für das Live-Bild der Weboberfläche (Emulation folgt dem Board): kein eigener Takt,
  // Schritte nur über requestStep(); Pause/Einzelschritt/Zeitlupe wie am Board, ohne Serial-Ausgabe
  void setLedMax(uint8_t m) { led_.setMax(m); }
  void setExternalClock(bool on) { externalClock_ = on; }
  // Springt ohne Animation auf Schritt no des Programms (wie /api/state: prog 0..3, Ablauf, Schritt seit Start)
  void follow(uint8_t program, bool sap, uint32_t no, uint32_t now);
  void setFlags(bool paused, bool singleStep, bool slow) { ui_.paused = paused; ui_.singleStep = singleStep; slowMotion_ = slow; }

private:
  void start(uint32_t now);       // nach dem Startbildschirm
  void doStep(uint32_t newStepStart, uint32_t realNow);
  void logStep(const CpuState& s);

  Renderer     renderer_;
  uint8_t      programIndex_;
  Cpu          cpu_;
  HeartbeatLed led_;
  ClockTrace   clockTrace_;
  UiStatus     ui_;

  bool     started_    = false;
  bool     greeted_    = false;   // Begrüßung auf Serial schon ausgegeben
  uint32_t splashStart_ = 0;

  // Animationszeit: läuft nur, wenn nicht pausiert. So bleibt bei Pause alles
  // exakt stehen (auch Datenpakete und Taktwelle) und läuft danach nahtlos weiter.
  uint32_t simNow_     = 0;
  uint32_t stepStart_  = 0;   // simNow beim Beginn der aktuellen Phase
  uint32_t lastMillis_ = 0;

  bool     stepRequested_ = false;
  uint32_t stepNo_ = 0, seq_ = 0;
  bool     externalClock_ = false;
  void   (*infoHandler_)(App&, uint32_t) = nullptr;
  char     info_[320] = "";
  uint32_t infoUntil_ = 0;          // 0 = kein Infoschirm
  bool     slowMotion_    = false;   // Animationszeit läuft mit SLOW_MOTION_DIV-tel Tempo
  uint32_t slowRemainder_ = 0;       // Rest der ganzzahligen Teilung
};
