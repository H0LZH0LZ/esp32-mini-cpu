// Mini-CPU – animierte SAP-1-artige CPU auf den Waveshare-1.47"-Boards (ESP32-S3 / ESP32-C6)
//
// Dateien:
//   config.h      Takt, LED, Taste, Pins – hier wird "gedreht"
//   program.h     Das Programm im RAM (leicht änderbar)
//   cpu.h/.cpp    CPU-Logik als Zustandsautomat (ohne Grafik)
//   layout.h      Koordinaten und Farben
//   render.h/.cpp Zeichnet den Zustand der CPU
//   led.h/.cpp    Herzschlag der RGB-LED im Takt, in der Phasenfarbe
//   seg7.h/.cpp   7-Segment-Ziffern für PC, A, B, OUT
//   button.h/.cpp BOOT-Taste: kurz = Pause/Weiter, lang = Einzelschritt-Modus
//
// Serial (115200 Baud) – Befehle als einzelnes Zeichen senden:
//   P  Pause / Weiter          T  Einzelschritt-Modus an/aus
//   N  nächster Schritt        R  CPU neu starten
//   S  Screenshot (Rohdaten, siehe tools/screenshot.ps1)
//   H  Hilfe

#include "lgfx_config.h"
#include "config.h"
#include "cpu.h"
#include "program.h"
#include "render.h"
#include "led.h"
#include "button.h"

LGFX         lcd;
LGFX_Sprite  canvas(&lcd);
Renderer     renderer(canvas);
Cpu          cpu(PROGRAM, PROGRAM_LENGTH, RESTART_ON_OVERFLOW);
HeartbeatLed led(CFG_LED_PIN);
Button       bootButton(CFG_BTN_PIN);
ClockTrace   clockTrace;
UiStatus     ui;

// Animationszeit: läuft nur, wenn nicht pausiert. So bleibt bei Pause alles
// exakt stehen (auch Datenpakete und Taktwelle) und läuft danach nahtlos weiter.
uint32_t simNow     = 0;
uint32_t stepStart  = 0;   // simNow beim Beginn der aktuellen Phase
uint32_t lastMillis = 0;

bool stepRequested       = false;
bool screenshotRequested = false;

// --------------------------------------------------------------------------
// Serial-Ausgabe
// --------------------------------------------------------------------------
void printHelp() {
  Serial.println(F("Befehle: P=Pause  T=Einzelschritt  N=naechster Schritt  R=Reset  S=Screenshot  H=Hilfe"));
  Serial.println(F("BOOT-Taste: kurz = Pause/Weiter (im Einzelschritt: naechster Schritt), lang = Einzelschritt an/aus"));
}

void logStep(const CpuState& s) {
  if (s.reset) Serial.println(F("--- Neustart nach OVERFLOW ---"));
  Serial.printf("[%-8s] %-20s | PC=%02u A=%u B=%u OUT=%u IR=%02X\n",
                phaseName(s.phase), s.text, s.regs.pc, s.regs.a, s.regs.b, s.regs.out, s.regs.ir);
}

// Sendet den Sprite-Inhalt als Rohdaten (RGB565, High-Byte zuerst).
// Auf dem PC macht tools/screenshot.ps1 daraus ein PNG.
void sendScreenshot() {
  const int w = canvas.width(), h = canvas.height();
  const uint8_t* buf = static_cast<const uint8_t*>(canvas.getBuffer());
  const size_t total = size_t(w) * h * 2;
  constexpr size_t CHUNK = 1024;

  Serial.flush();
  Serial.printf("\n#SCREENSHOT %d %d RGB565BE\n", w, h);
  for (size_t off = 0; off < total; off += CHUNK) {
    Serial.write(buf + off, min(CHUNK, total - off));
  }
  Serial.print("\n#END\n");
  Serial.flush();
}

// --------------------------------------------------------------------------
// Ablaufsteuerung
// --------------------------------------------------------------------------
// LED-Farbe je Phase. Abgestimmt auf die WS2812: Grün leuchtet dort viel
// stärker als Rot, daher z. B. Gelb mit wenig Grün.
LedColor ledColorFor(Phase p) {
  switch (p) {
    case Phase::Tick:     return {255, 150,   0};   // Gelb
    case Phase::Pc:       return {  0, 200, 255};   // Cyan
    case Phase::Fetch:    return {  0, 255,   0};   // Grün
    case Phase::Decode:   return {255,  70,   0};   // Orange
    case Phase::Execute:  return {255,   0, 200};   // Magenta
    case Phase::PcInc:    return {  0, 200, 255};   // Cyan
    case Phase::Jump:     return {  0, 200, 255};   // Cyan
    case Phase::Overflow: return {255,   0,   0};   // Rot
  }
  return {255, 255, 255};
}

void doStep(uint32_t newStepStart, uint32_t realNow) {
  const CpuState& s = cpu.step();
  stepStart = newStepStart;
  clockTrace.addTick(stepStart);
  led.beat(realNow, ledColorFor(s.phase));
  logStep(s);
}

void togglePause() {
  if (ui.singleStep) return;           // im Einzelschritt-Modus ohne Bedeutung
  ui.paused = !ui.paused;
  Serial.println(ui.paused ? F("PAUSE") : F("WEITER"));
}

void toggleSingleStep() {
  ui.singleStep = !ui.singleStep;
  ui.paused     = false;
  Serial.println(ui.singleStep ? F("EINZELSCHRITT an") : F("EINZELSCHRITT aus"));
}

void restartCpu(uint32_t realNow) {
  Serial.println(F("--- RESET ---"));
  cpu.reset();
  clockTrace.clear();
  doStep(simNow, realNow);
}

void handleInput(uint32_t now) {
  switch (bootButton.poll(now)) {
    case ButtonEvent::Short:
      if (ui.singleStep) stepRequested = true;
      else               togglePause();
      break;
    case ButtonEvent::Long:
      toggleSingleStep();
      break;
    default:
      break;
  }

  while (Serial.available()) {
    switch (toupper(Serial.read())) {
      case 'P': togglePause(); break;
      case 'T': toggleSingleStep(); break;
      case 'N': stepRequested = true; break;
      case 'R': restartCpu(now); break;
      case 'S': screenshotRequested = true; break;
      case 'H': case '?': printHelp(); break;
      default: break;
    }
  }
}

// --------------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD);

  lcd.init();
  lcd.setRotation(LCD_ROTATION);
  lcd.setBrightness(LCD_BRIGHTNESS);

  canvas.setColorDepth(16);
  if (!canvas.createSprite(lcd.width(), lcd.height())) {
    Serial.println(F("FEHLER: Sprite konnte nicht angelegt werden (zu wenig RAM?)"));
  }

  led.begin();
  bootButton.begin();

  // Startbildschirm
  const uint32_t splashStart = millis();
  while (millis() - splashStart < SPLASH_MS) {
    renderer.drawSplash(float(millis() - splashStart) / SPLASH_MS);
    canvas.pushSprite(0, 0);
    led.update(millis());
  }

  Serial.println();
  Serial.println(F("=== MINI CPU ==="));
  Serial.printf("Programm: %u Befehle, Takt: %lu ms pro Phase\n",
                PROGRAM_LENGTH, (unsigned long)STEP_MS);
  printHelp();

  lastMillis = millis();
  doStep(simNow, lastMillis);
}

void loop() {
  static uint32_t fpsStart = millis();
  static uint32_t frames   = 0;

  const uint32_t now = millis();
  const uint32_t dt  = now - lastMillis;
  lastMillis = now;

  handleInput(now);
  if (!ui.paused) simNow += dt;

  if (ui.singleStep) {
    // Am Ende des Schritts stehen bleiben, bis der nächste angefordert wird
    if (simNow - stepStart > STEP_MS) simNow = stepStart + STEP_MS;
    if (stepRequested) doStep(simNow, now);
  } else if (simNow - stepStart >= STEP_MS) {
    doStep(stepStart + STEP_MS, now);
  }
  stepRequested = false;

  const float progress = min(1.0f, float(simNow - stepStart) / STEP_MS);
  renderer.drawFrame(cpu, progress, simNow, clockTrace, ui);
  canvas.pushSprite(0, 0);
  led.update(now);

  if (screenshotRequested) {
    screenshotRequested = false;
    sendScreenshot();
  }

  frames++;
  if (FPS_REPORT_MS && now - fpsStart >= FPS_REPORT_MS) {
    Serial.printf("FPS: %.1f\n", frames * 1000.0f / (now - fpsStart));
    frames   = 0;
    fpsStart = now;
  }
}
