// Browser-Emulation der Mini-CPU: Schnittstelle zwischen Firmware und JavaScript.
//
// Gebaut wird der unveränderte Firmware-Code (app, cpu, render, seg7, led) mit
// den Ersatz-Headern aus emu/ (lgfx_config.h, board.h, Arduino.h) – siehe
// emu/build.sh. mini_cpu.ino (Display, BOOT-Taste, Screenshot) braucht es hier
// nicht: Diese Datei übernimmt seine Rolle. JavaScript (web/emu.js) ruft pro
// Bildschirm-Frame emu_frame() auf und holt sich das Bild als RGBA.
#include "Arduino.h"
#include "config.h"
#include "app.h"
#include "button.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
#define IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(#name)))

IMPORT(js_now)    double js_now();                         // Emulationszeit in ms
IMPORT(js_serial) void js_serial(const char* s, int len);  // Serial-Ausgabe

// ---- Arduino-Ersatz -------------------------------------------------------
static uint8_t ledR = 0, ledG = 0, ledB = 0;

static bool btnDown[2] = {false, false};   // BOOT, KEY – in der Demo als Knöpfe (emu_button)

uint32_t millis() { return uint32_t(js_now()); }
void pinMode(int, int) {}
int  digitalRead(int pin) { return pin == board::BTN_PIN ? !btnDown[0] : pin == board::BTN2_PIN ? !btnDown[1] : HIGH; }
void rgbLedWrite(int, uint8_t r, uint8_t g, uint8_t b) { ledR = r; ledG = g; ledB = b; }

EmuSerial Serial;
void EmuSerial::print(const char* s) { js_serial(s, int(strlen(s))); }
void EmuSerial::printf(const char* fmt, ...) {
  char buf[256];
  va_list ap;
  va_start(ap, fmt);
  const int n = vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  if (n > 0) js_serial(buf, n < int(sizeof(buf)) ? n : int(sizeof(buf)) - 1);
}
int EmuSerial::available() { return 0; }
int EmuSerial::read() { return -1; }

// ---- Firmware ---------------------------------------------------------------
static LGFX_Sprite canvas;
static App         app(canvas, board::LED_PIN);
static bool        begun = false;
static Button      bootButton(board::BTN_PIN), keyButton(board::BTN2_PIN);
static int         infoLang = 0;   // Sprache des WLAN-Infoschirms (emu_lang)

// WLAN-Infoschirm (Dreifachklick / KEY): in der Demo gibt es kein WLAN, nur die Beispielwerte
// Versionsnummer setzt die Demo (emu_version_buf), sonst die Grundversion aus config.h
static char version[24] = FIRMWARE_VERSION;
EXPORT(emu_version_buf) char* emu_version_buf() { return version; }

static void demoInfo(App& a, uint32_t now) {
  char t[256];
  snprintf(t, sizeof(t), "%s   v%s%s", infoLang ? "WI-FI" : "WLAN", version, infoLang ? "\nHotspot\tESP32-Mini-CPU\nPassword\t(open)\nAddress\thttp://192.168.4.1\nHome\t(demo)\nAddress\thttp://mini-cpu.local\nIP\t-"
                      : "\nHotspot\tESP32-Mini-CPU\nPasswort\t(offen)\nAdresse\thttp://192.168.4.1\nHeimnetz\t(Demo)\nAdresse\thttp://mini-cpu.local\nIP\t-");
  a.showInfo(t, now, 20000);
}
static uint32_t    rgba[EMU_W * EMU_H];

EXPORT(emu_width)  int emu_width()  { return EMU_W; }
EXPORT(emu_height) int emu_height() { return EMU_H; }

// Ein Frame wie loop() auf dem Board, danach das Bild als RGBA
EXPORT(emu_frame) uint32_t* emu_frame() {
  if (!begun) {
    canvas.setColorDepth(16);
    canvas.createSprite(EMU_W, EMU_H);
    app.setInfoHandler(demoInfo);
    app.begin(millis());
    begun = true;
  }
  const uint32_t now = millis();
  app.onButton(bootButton.poll(now), now);
  if (keyButton.poll(now) != ButtonEvent::None) app.onButton(ButtonEvent::Triple, now);
  app.update(now);

  // RGB565 -> RGBA (Bytefolge R, G, B, A im Speicher)
  const uint16_t* src = canvas.pixels();
  for (int i = 0; i < EMU_W * EMU_H; i++) {
    const uint16_t p = src[i];
    const uint32_t r = (p >> 11) & 0x1F, g = (p >> 5) & 0x3F, b = p & 0x1F;
    rgba[i] = 0xFF000000u | (((b << 3) | (b >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) |
              ((r << 3) | (r >> 2));
  }
  return rgba;
}

// Befehl wie über die serielle Konsole (P, T, N, R, 1, 2, 3, 4, M, Z, H)
EXPORT(emu_key) void emu_key(int c) { app.onChar(char(c), millis()); }

// Zustand für die Knöpfe der Webseite, als Bits:
//  0 läuft (Startbildschirm vorbei), 1 Pause, 2 Einzelschritt, 3 Zeitlupe,
//  4 SAP-1-Modus, 8..15 Programm-Index
EXPORT(emu_state) uint32_t emu_state() {
  return (app.running() ? 1u : 0u) | (app.paused() ? 2u : 0u) | (app.singleStep() ? 4u : 0u) |
         (app.slowMotion() ? 8u : 0u) | (app.mode() == CpuMode::Sap1 ? 16u : 0u) |
         (uint32_t(app.programIndex()) << 8);
}

// LED-Farbe wie an die WS2812 geschickt (0..LED_MAX je Kanal), gepackt 0xRRGGBB
EXPORT(emu_led) uint32_t emu_led() { return (uint32_t(ledR) << 16) | (uint32_t(ledG) << 8) | ledB; }
EXPORT(emu_led_max) int emu_led_max() { return LED_MAX; }

// Zustand als JSON wie /state auf dem ESP (App::stateJson). Für die Vorschau der
// Weboberfläche (web/esp/) auf der Projektseite.
static char json[1024];
EXPORT(emu_json) const char* emu_json() {
  if (!app.stateJson(json, sizeof(json))) json[0] = 0;
  return json;
}

// Tasten der Demo: which 0 = BOOT, 1 = KEY; down 1 = gedrückt (entprellt wie am Board)
EXPORT(emu_button) void emu_button(int which, int down) { if (which == 0 || which == 1) btnDown[which] = down; }
EXPORT(emu_lang) void emu_lang(int en) { infoLang = en; }

// Live-Bild der Weboberfläche: diese Emulation folgt dem Board (web/esp/index.html, follow()).
// Kein eigener Takt, Schritte nur über emu_key('N'); Pause, Einzelschritt und Zeitlupe wie am Board.
EXPORT(emu_ext) void emu_ext(int on) { app.setExternalClock(on); }
EXPORT(emu_flags) void emu_flags(int paused, int step, int slow) { app.setFlags(paused, step, slow); }
EXPORT(emu_follow) void emu_follow(int prog, int sap, int no) { app.follow(uint8_t(prog), sap, uint32_t(no), millis()); }
EXPORT(emu_set_led) void emu_set_led(int m) { app.setLedMax(uint8_t(m)); }
