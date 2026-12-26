// Mini-CPU – animierte SAP-1-artige CPU auf den Waveshare-1.47"-Boards (ESP32-S3 / ESP32-C6)
// und dem LILYGO T-Display-S3
//
// Dateien:
//   config.h      Takt, LED, Taste, Pins – hier wird "gedreht"
//   program.h     Die Programme im RAM (leicht änderbar)
//   app.h/.cpp    Ablaufsteuerung: Startbildschirm, Takt, Pause, Einzelschritt,
//                 Programm/Modus, Zeitlupe, LED, Serial-Protokoll (auch im Browser)
//   cpu.h/.cpp    CPU-Logik als Zustandsautomat (ohne Grafik)
//   layout.h      Koordinaten und Farben
//   render.h/.cpp Zeichnet den Zustand der CPU
//   led.h/.cpp    Herzschlag der RGB-LED im Takt, in der Phasenfarbe
//   seg7.h/.cpp   7-Segment-Ziffern für PC, A, B, OUT
//   net.h/.cpp    WLAN und Weboberfläche (Seite: web_page.h aus web/esp/)
//   button.h/.cpp BOOT-Taste: kurz = Pause/Weiter, doppelt = Programm wechseln,
//                 lang = Einzelschritt-Modus, sehr lang (2 s) = Zeitlupe
//
// Serial (115200 Baud) – Befehle als einzelnes Zeichen senden:
//   P  Pause / Weiter          T  Einzelschritt-Modus an/aus
//   N  nächster Schritt        R  CPU neu starten
//   1  Zweierpotenzen          2  Countdown 100, 90, ... 0
//   3  Zickzack +4/-2          4  Reel-Programm
//   M  Modus Reel <-> SAP-1    S  Screenshot (siehe tools/screenshot.ps1)
//   Z  Zeitlupe 1/4 an/aus (für Aufnahmen, z. B. tools/make_gif.ps1)
//   W  WLAN-Zustand und Adresse der Weboberfläche
//   H  Hilfe

#include "lgfx_config.h"
#include "config.h"
#include "app.h"
#include "button.h"
#include "layout.h"
#include "net.h"

// Diese Datei enthält nur, was echte Hardware braucht: Display, BOOT-Taste,
// Serial-Eingabe, Screenshot und FPS-Anzeige. Der Ablauf steckt in app.cpp.
LGFX        lcd;
LGFX_Sprite canvas(&lcd);
App         app(canvas, CFG_LED_PIN);
Button      bootButton(CFG_BTN_PIN);
Button      keyButton(board::BTN2_PIN);   // nur T-Display-S3 (KEY), sonst -1

// Das Bild ist immer 320x172 (layout.h). Ist das Display niedriger (T-Display-S3:
// 170 Zeilen), wird es mittig übertragen: oben und unten fällt je eine Zeile weg.
// Dort zeichnet die Firmware nie etwas (in der Emulation über alle Programme geprüft).
int canvasY = 0;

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

void setup() {
  Serial.begin(SERIAL_BAUD);
  Serial.println(F("ESP32 Mini CPU " FIRMWARE_VERSION));

  if (board::LCD_POWER >= 0) {   // T-Display-S3: Display-Versorgung einschalten
    pinMode(board::LCD_POWER, OUTPUT);
    digitalWrite(board::LCD_POWER, HIGH);
  }

  lcd.init();
  lcd.setRotation(LCD_ROTATION);
  const Settings cfg = net::load();      // Einstellungen der Weboberfläche (NVS)
  lcd.setBrightness(cfg.bright);

  canvas.setColorDepth(16);
  if (!canvas.createSprite(L::SCREEN_W, L::SCREEN_H)) {
    Serial.println(F("FEHLER: Sprite konnte nicht angelegt werden (zu wenig RAM?)"));
  }
  canvasY = (lcd.height() - L::SCREEN_H) / 2;   // 0 bei 172 Zeilen, -1 bei 170

  bootButton.begin();
  if (board::BTN2_PIN >= 0) keyButton.begin();
  app.configure(cfg.prog, cfg.sap ? CpuMode::Sap1 : CpuMode::Reel, cfg.slow);
  app.setLedMax(cfg.led);
  app.begin(millis());   // Startbildschirm läuft in loop(), ohne Warteschleife
  net::begin(app);       // WLAN und Weboberfläche (eigener Task), Dreifachklick = WLAN-Infoschirm
}

void loop() {
  static uint32_t fpsStart = millis();
  static uint32_t frames   = 0;
  static bool     screenshotRequested = false;

  const uint32_t now = millis();

  app.onButton(bootButton.poll(now), now);
  if (board::BTN2_PIN >= 0) {   // KEY: kurz = WLAN-Infoschirm (wie Dreifachklick auf BOOT)
    const ButtonEvent k = keyButton.poll(now);
    if (k != ButtonEvent::None) app.onButton(ButtonEvent::Triple, now);
  }
  while (Serial.available()) {
    const char c = Serial.read();
    if (toupper(c) == 'S') screenshotRequested = true;
    else if (toupper(c) == 'W') net::printInfo();
    else app.onChar(c, now);
  }

  Settings changed;
  if (net::poll(app, now, &changed)) {   // Befehle der Weboberfläche, Zustand für die Seite
    lcd.setBrightness(changed.bright);
    app.setLedMax(changed.led);
  }
  app.update(now);
  canvas.pushSprite(0, canvasY);

  if (screenshotRequested) {
    screenshotRequested = false;
    sendScreenshot();
  }

  frames++;
  if (FPS_REPORT_MS && now - fpsStart >= FPS_REPORT_MS) {
    const float f = frames * 1000.0f / (now - fpsStart);
    Serial.printf("FPS: %.1f\n", f);
    net::setFps(f);
    frames   = 0;
    fpsStart = now;
  }
}
