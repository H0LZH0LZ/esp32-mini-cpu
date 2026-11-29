// Browser-Emulation der Mini-CPU: Schnittstelle zwischen Firmware und JavaScript.
//
// Gebaut wird der unveränderte Firmware-Code (mini_cpu.ino, cpu, render, seg7,
// led, button) mit den Ersatz-Headern aus emu/ (lgfx_config.h, board.h,
// Arduino.h) – siehe emu/build.sh. JavaScript (web/emu.js) ruft pro
// Bildschirm-Frame emu_frame() auf und holt sich das Bild als RGBA.
#include "Arduino.h"
#include "config.h"
#include "render.h"
#include "led.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
#define IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(#name)))

IMPORT(js_now)    double js_now();                         // performance.now()
IMPORT(js_serial) void js_serial(const char* s, int len);  // Serial-Ausgabe

// Aus mini_cpu.ino
void setup();
void loop();
extern LGFX_Sprite canvas;
extern Renderer renderer;
extern HeartbeatLed led;

// ---- Arduino-Ersatz -------------------------------------------------------
static uint32_t timeOffset   = 0;      // springt beim Überspringen des Start-Wartens
static bool     skipWaits    = false;  // während setup(): Startbildschirm-Schleife sofort beenden
static bool     buttonDown   = false;
static uint8_t  ledR = 0, ledG = 0, ledB = 0;
static char     serialIn[64];
static int      serialHead = 0, serialTail = 0;

uint32_t millis() {
  if (skipWaits) timeOffset += SPLASH_MS;   // die Schleife in setup() läuft genau einmal
  return uint32_t(js_now()) + timeOffset;
}
void pinMode(int, int) {}
int  digitalRead(int pin) { return pin == board::BTN_PIN && buttonDown ? LOW : HIGH; }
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
int EmuSerial::available() { return serialHead != serialTail; }
int EmuSerial::read() {
  if (serialHead == serialTail) return -1;
  const int c = uint8_t(serialIn[serialTail]);
  serialTail = (serialTail + 1) % int(sizeof(serialIn));
  return c;
}

// ---- Schnittstelle für JavaScript -----------------------------------------
static uint32_t rgba[EMU_W * EMU_H];
static uint32_t splashStart = 0;
static int      stage = 0;   // 0 = Start, 1 = Startbildschirm, 2 = läuft

EXPORT(emu_width)  int emu_width()  { return EMU_W; }
EXPORT(emu_height) int emu_height() { return EMU_H; }

// Ein Frame: Startbildschirm bzw. loop() der Firmware, danach Bild nach RGBA
EXPORT(emu_frame) uint32_t* emu_frame() {
  if (stage == 0) {
    canvas.setColorDepth(16);
    canvas.createSprite(EMU_W, EMU_H);
    led.begin();
    splashStart = millis();
    stage = 1;
  }
  if (stage == 1) {
    // Startbildschirm wie in setup(), aber Frame für Frame statt in einer Schleife
    const uint32_t t = millis() - splashStart;
    if (t < SPLASH_MS) {
      renderer.drawSplash(float(t) / SPLASH_MS);
      led.update(millis());
    } else {
      skipWaits = true;   // setup() zeigt den Startbildschirm nicht noch einmal
      setup();
      skipWaits = false;
      stage = 2;
    }
  }
  if (stage == 2) loop();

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

// LED-Farbe wie an die WS2812 geschickt (0..LED_MAX je Kanal), gepackt 0xRRGGBB
EXPORT(emu_led) uint32_t emu_led() { return (uint32_t(ledR) << 16) | (uint32_t(ledG) << 8) | ledB; }
EXPORT(emu_led_max) int emu_led_max() { return LED_MAX; }

// BOOT-Taste gedrückt (1) / losgelassen (0)
EXPORT(emu_button) void emu_button(int down) { buttonDown = down != 0; }

// Ein Zeichen wie über die serielle Konsole senden (P, T, N, R, 1, 2, M, Z, H)
EXPORT(emu_key) void emu_key(int c) {
  const int next = (serialHead + 1) % int(sizeof(serialIn));
  if (next == serialTail) return;
  serialIn[serialHead] = char(c);
  serialHead = next;
}
