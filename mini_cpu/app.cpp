#include "app.h"
#include "config.h"
#include "program.h"
#include <Arduino.h>

// LED-Farbe je Phase. Abgestimmt auf die WS2812: Grün leuchtet dort viel
// stärker als Rot, daher z. B. Gelb mit wenig Grün.
static LedColor ledColorFor(Phase p) {
  switch (p) {
    case Phase::Tick:     return {255, 150,   0};   // Gelb
    case Phase::Pc:       return {  0, 200, 255};   // Cyan
    case Phase::Fetch:    return {  0, 255,   0};   // Grün
    case Phase::Decode:   return {255,  70,   0};   // Orange
    case Phase::Execute:  return {255,   0, 200};   // Magenta
    case Phase::PcInc:    return {  0, 200, 255};   // Cyan
    case Phase::Jump:     return {  0, 200, 255};   // Cyan
    case Phase::Idle:     return { 60,  60,  60};   // Grau (SAP-1: leerer T-Zustand)
    case Phase::Overflow: return {255,   0,   0};   // Rot
  }
  return {255, 255, 255};
}

App::App(LGFX_Sprite& canvas, int ledPin)
    : renderer_(canvas),
      programIndex_(DEFAULT_PROGRAM),
      cpu_(PROGRAMS[DEFAULT_PROGRAM], DEFAULT_MODE, RESTART_ON_OVERFLOW),
      led_(ledPin) {}

// --------------------------------------------------------------------------
// Serial-Ausgabe
// --------------------------------------------------------------------------
void App::printHelp() {
  Serial.println(F("Befehle: P=Pause  T=Einzelschritt  N=naechster Schritt  R=Reset  1-4=Programm"));
  Serial.println(F("         M=Modus Reel/SAP-1  S=Screenshot  Z=Zeitlupe  H=Hilfe"));
  Serial.println(F("BOOT-Taste: kurz = Pause/Weiter (im Einzelschritt: naechster Schritt),"));
  Serial.println(F("            doppelt = Programm wechseln, lang = Einzelschritt an/aus,"));
  Serial.println(F("            sehr lang (2 s) = Zeitlupe an/aus"));
}

void App::logStep(const CpuState& s) {
  if (s.reset) Serial.println(F("--- Neustart nach OVERFLOW ---"));
  char tag[4] = "  ";
  if (s.tState) snprintf(tag, sizeof(tag), "T%u", s.tState);
  Serial.printf("[%s %-8s] %-20s | PC=%02u MAR=%02u A=%u B=%u OUT=%u IR=%02X\n",
                tag, phaseName(s.phase), s.text, s.regs.pc, s.regs.mar, s.regs.a, s.regs.b,
                s.regs.out, s.regs.ir);
}

// --------------------------------------------------------------------------
// Ablauf
// --------------------------------------------------------------------------
void App::begin(uint32_t now) {
  led_.begin();
  splashStart_ = now;
  lastMillis_  = now;
  started_     = SPLASH_MS == 0;
  if (started_) start(now);
}

// Nach dem Startbildschirm: Begrüßung ausgeben und den ersten Takt ausführen
void App::start(uint32_t now) {
  started_ = true;
  if (!greeted_) {   // Begrüßung nur beim Einschalten, nicht nach einem Programmwechsel
    greeted_ = true;
    Serial.println();
    Serial.println(F("=== MINI CPU ==="));
    Serial.printf("Board: %s  Programm: %s  Modus: %s  Takt: %lu ms pro Phase\n",
                  BOARD_NAME, PROGRAMS[programIndex_].name,
                  cpu_.mode() == CpuMode::Sap1 ? "SAP-1" : "Reel", (unsigned long)STEP_MS);
    printHelp();
  }
  lastMillis_ = now;
  doStep(simNow_, now);
}

void App::update(uint32_t now) {
  if (!started_) {
    // Startbildschirm ohne Warteschleife: jedes Frame neu zeichnen, bis die Zeit um ist
    const uint32_t t = now - splashStart_;
    if (t < SPLASH_MS) {
      renderer_.drawSplash(float(t) / SPLASH_MS, programIndex_ + 1, PROGRAMS[programIndex_].name);
      led_.update(now);
      return;
    }
    start(now);
  }

  const uint32_t dt = now - lastMillis_;
  lastMillis_ = now;
  if (!ui_.paused) {
    if (slowMotion_) {               // Zeitlupe: Restzeit mitnehmen, damit nichts verloren geht
      slowRemainder_ += dt;
      simNow_        += slowRemainder_ / SLOW_MOTION_DIV;
      slowRemainder_ %= SLOW_MOTION_DIV;
    } else {
      simNow_ += dt;
    }
  }

  if (ui_.singleStep) {
    // Am Ende des Schritts stehen bleiben, bis der nächste angefordert wird
    if (simNow_ - stepStart_ > STEP_MS) simNow_ = stepStart_ + STEP_MS;
    if (stepRequested_) doStep(simNow_, now);
  } else if (simNow_ - stepStart_ >= STEP_MS) {
    doStep(stepStart_ + STEP_MS, now);
  }
  stepRequested_ = false;

  const float progress = min(1.0f, float(simNow_ - stepStart_) / STEP_MS);
  ui_.program = programIndex_ + 1;
  renderer_.drawFrame(cpu_, progress, simNow_, clockTrace_, ui_);
  led_.update(now);
}

void App::doStep(uint32_t newStepStart, uint32_t realNow) {
  const CpuState& s = cpu_.step();
  stepStart_ = newStepStart;
  clockTrace_.addTick(stepStart_);
  // Automatik: ein gedimmter Schlag, Einzelschritt und Zeitlupe: Doppelschlag
  led_.beat(realNow, ledColorFor(s.phase), ui_.singleStep || slowMotion_);
  logStep(s);
}

// --------------------------------------------------------------------------
// Befehle
// --------------------------------------------------------------------------
void App::togglePause() {
  if (ui_.singleStep) return;           // im Einzelschritt-Modus ohne Bedeutung
  ui_.paused = !ui_.paused;
  Serial.println(ui_.paused ? F("PAUSE") : F("WEITER"));
}

void App::toggleSingleStep() {
  ui_.singleStep = !ui_.singleStep;
  ui_.paused     = false;
  Serial.println(ui_.singleStep ? F("EINZELSCHRITT an") : F("EINZELSCHRITT aus"));
}

void App::restart(uint32_t now) {
  Serial.println(F("--- RESET ---"));
  cpu_.reset();
  clockTrace_.clear();
  doStep(simNow_, now);
}

void App::selectProgram(uint8_t index, uint32_t now) {
  programIndex_ = index % PROGRAM_COUNT;
  Serial.printf("--- Programm %u: %s ---\n", programIndex_ + 1, PROGRAMS[programIndex_].name);
  cpu_.load(PROGRAMS[programIndex_]);
  clockTrace_.clear();
  // Wie beim Einschalten zuerst der Startbildschirm, danach beginnt das Programm
  // (start() führt dann den ersten Takt aus)
  if (SPLASH_MS > 0) {
    started_     = false;
    splashStart_ = now;
  } else {
    doStep(simNow_, now);
  }
}

void App::toggleMode(uint32_t now) {
  const CpuMode m = cpu_.mode() == CpuMode::Reel ? CpuMode::Sap1 : CpuMode::Reel;
  Serial.println(m == CpuMode::Sap1 ? F("--- Modus: SAP-1 (T1-T6) ---") : F("--- Modus: Reel ---"));
  cpu_.setMode(m);
  clockTrace_.clear();
  doStep(simNow_, now);
}

void App::toggleSlowMotion() {
  slowMotion_ = !slowMotion_;
  Serial.println(slowMotion_ ? F("ZEITLUPE an") : F("ZEITLUPE aus"));
}

// --------------------------------------------------------------------------
// Eingaben
// --------------------------------------------------------------------------
void App::onButton(ButtonEvent ev, uint32_t now) {
  if (!started_) return;
  switch (ev) {
    case ButtonEvent::Short:
      if (ui_.singleStep) requestStep();
      else                togglePause();
      break;
    case ButtonEvent::Double: selectProgram(programIndex_ + 1, now); break;
    case ButtonEvent::Long:     toggleSingleStep(); break;
    case ButtonEvent::VeryLong: toggleSlowMotion(); break;
    default: break;
  }
}

bool App::onChar(char c, uint32_t now) {
  c = toupper(c);
  if (c == 'H' || c == '?') { printHelp(); return true; }
  if (!started_) return c == 'P' || c == 'T' || c == 'N' || c == 'R' || c == '1' || c == '2' || c == '3' || c == '4' ||
                        c == 'M' || c == 'Z';   // bekannt, aber noch ohne Wirkung
  switch (c) {
    case 'P': togglePause(); return true;
    case 'T': toggleSingleStep(); return true;
    case 'N': requestStep(); return true;
    case 'R': restart(now); return true;
    case '1': selectProgram(0, now); return true;
    case '2': selectProgram(1, now); return true;
    case '3': selectProgram(2, now); return true;
    case '4': selectProgram(3, now); return true;
    case 'M': toggleMode(now); return true;
    case 'Z': toggleSlowMotion(); return true;
    default:  return false;
  }
}
