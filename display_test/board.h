// Board-Auswahl: Pins für die unterstützten Boards.
//
// Die Waveshare-Boards werden automatisch am Zielchip erkannt (fqbn esp32s3
// bzw. esp32c6). Das LILYGO T-Display-S3 hat denselben Chip wie der
// Waveshare-S3 und wird am eigenen Arduino-Board erkannt
// (fqbn esp32:esp32:lilygo_t_display_s3, setzt ARDUINO_LILYGO_T_DISPLAY_S3).
// Diese Datei ist in display_test/ und mini_cpu/ identisch (Arduino-Sketche
// können keine Dateien teilen) – Änderungen bitte in beiden Ordnern machen.
//
// Jedes Board legt fest:
//   LCD_PANEL_W / LCD_OFFSET_X  sichtbare Displaybreite (Hochformat) und Spalten-Offset
//                               im 240x320-RAM des ST7789
//   LCD_POWER                   Pin, der vor dem Start auf HIGH muss (-1 = keiner)
//   LED_PIN                     WS2812-RGB-LED (-1 = keine LED)
#pragma once
#include <sdkconfig.h>
#include <stdint.h>

#if defined(ARDUINO_LILYGO_T_DISPLAY_S3)
// ---------------------------------------------------------------------------
// LILYGO T-Display-S3 (ESP32-S3R8, 16 MB Flash, 8 MB OPI-PSRAM, 1,9" ST7789 170x320)
// Pins laut https://github.com/Xinyuan-LilyGO/T-Display-S3 (pin_config.h).
// Display am 8-Bit-Parallelbus (i8080) statt SPI. Keine RGB-LED.
// Am Gerät getestet, läuft mit diesen Werten (Offset 35, invert, rgb_order, Rotation, Takt).
// ---------------------------------------------------------------------------
#define BOARD_NAME "LILYGO T-Display-S3"
#define BOARD_CHIP "ESP32-S3"
#define BOARD_LCD_PARALLEL8 1   // lgfx_config.h: Bus_Parallel8 statt Bus_SPI
namespace board {
constexpr int LCD_D0 = 39, LCD_D1 = 40, LCD_D2 = 41, LCD_D3 = 42;
constexpr int LCD_D4 = 45, LCD_D5 = 46, LCD_D6 = 47, LCD_D7 = 48;
constexpr int LCD_WR   = 8;
constexpr int LCD_RD   = 9;
constexpr int LCD_DC   = 7;
constexpr int LCD_CS   = 6;
constexpr int LCD_RST  = 5;
constexpr int LCD_BL   = 38;
constexpr int LCD_POWER = 15;           // schaltet Display und Akku-Versorgung ein
constexpr int LCD_PANEL_W  = 170;       // 1,9": zwei Pixel schmaler als die 1,47"-Boards
constexpr int LCD_OFFSET_X = 35;        // (240 - 170) / 2
constexpr uint32_t LCD_FREQ = 20000000; // Schreibtakt des Parallelbusses (max. 80 MHz)
constexpr int LED_PIN  = -1;            // keine RGB-LED (nur Lade-LED)
constexpr int BTN_PIN  = 0;             // BOOT-Taste (linke Taste, USB unten)
constexpr int BTN2_PIN = 14;            // KEY: WLAN-Infoschirm und Setup-WLAN (wie Dreifachklick auf BOOT)
}  // namespace board

#elif defined(CONFIG_IDF_TARGET_ESP32S3)
// ---------------------------------------------------------------------------
// Waveshare ESP32-S3-LCD-1.47 (USB-A-Stick, ESP32-S3R8, 16 MB Flash, 8 MB OPI-PSRAM)
// Pins laut https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-S3-LCD-1.47"
#define BOARD_CHIP "ESP32-S3"
namespace board {
constexpr int LCD_MOSI = 45;
constexpr int LCD_SCLK = 40;
constexpr int LCD_CS   = 42;
constexpr int LCD_DC   = 41;
constexpr int LCD_RST  = 39;
constexpr int LCD_BL   = 48;
constexpr bool LCD_BUS_SHARED = false;  // SD-Karte hängt an eigenen SDMMC-Pins (14-18, 21)
constexpr bool LCD_USE_DMA    = true;   // SPI-DMA (am Gerät geprüft, ~38 fps)
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;        // (240 - 172) / 2
constexpr int LED_PIN  = 38;            // WS2812 (bestätigt)
constexpr int BTN_PIN  = 0;             // BOOT-Taste (bestätigt)
constexpr int BTN2_PIN = -1;            // keine zweite Taste
}  // namespace board

#elif defined(CONFIG_IDF_TARGET_ESP32C6)
// ---------------------------------------------------------------------------
// Waveshare ESP32-C6-LCD-1.47 (Display dieses Exemplars defekt)
// Pins laut https://www.waveshare.com/wiki/ESP32-C6-LCD-1.47
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-C6-LCD-1.47"
#define BOARD_CHIP "ESP32-C6"
namespace board {
constexpr int LCD_MOSI = 6;
constexpr int LCD_SCLK = 7;
constexpr int LCD_CS   = 14;
constexpr int LCD_DC   = 15;
constexpr int LCD_RST  = 21;
constexpr int LCD_BL   = 22;
constexpr bool LCD_BUS_SHARED = true;   // SPI-Bus mit der SD-Karte geteilt (CS 4, MISO 5)
// DMA aus: Mit LovyanGFX 1.3.1 blieb pushSprite() per DMA auf dem C6 reproduzierbar
// hängen (2026-11-29). Ohne DMA dauert ein ganzes Bild ~25 ms, das reicht für ~30 fps.
constexpr bool LCD_USE_DMA    = false;
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;        // (240 - 172) / 2
constexpr int LED_PIN  = 8;             // WS2812 (bestätigt)
constexpr int BTN_PIN  = 9;             // BOOT-Taste (bestätigt)
constexpr int BTN2_PIN = -1;            // keine zweite Taste
}  // namespace board

#else
#error "Unbekanntes Board: unterstützt sind ESP32-S3 (esp32s3), ESP32-C6 (esp32c6) und LILYGO T-Display-S3 (lilygo_t_display_s3)"
#endif
