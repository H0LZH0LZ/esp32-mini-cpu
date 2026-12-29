// Board-Auswahl: Pins für die unterstützten Boards.
//
// Die meisten Boards werden automatisch erkannt: am Zielchip (fqbn esp32s3, esp32c6, esp32c5,
// esp32c3) bzw. am eigenen Arduino-Board (LILYGO T-Display-S3: fqbn
// esp32:esp32:lilygo_t_display_s3, setzt ARDUINO_LILYGO_T_DISPLAY_S3).
// Drei Waveshare-Varianten haben denselben Chip wie ein anderes Board und lassen sich
// nicht unterscheiden. Für sie beim Bauen einen Schalter setzen
// (arduino-cli: --build-property "compiler.cpp.extra_flags=-DWAVESHARE_S3_LCD_147B",
// PlatformIO: build_flags) oder in der Arduino IDE hier die passende Zeile einkommentieren:
// #define WAVESHARE_S3_LCD_147B        // ESP32-S3-LCD-1.47B (USB-C, Hintergrundlicht an GPIO 46)
// #define WAVESHARE_S3_TOUCH_LCD_147   // ESP32-S3-Touch-LCD-1.47 (Display-Controller JD9853)
// #define WAVESHARE_C6_TOUCH_LCD_147   // ESP32-C6-Touch-LCD-1.47 (Display-Controller JD9853)
//
// Diese Datei ist in display_test/ und mini_cpu/ identisch (Arduino-Sketche
// können keine Dateien teilen) – Änderungen bitte in beiden Ordnern machen.
//
// Jedes Board legt fest:
//   LCD_PANEL_W / LCD_OFFSET_X  sichtbare Displaybreite (Hochformat) und Spalten-Offset
//                               im 240x320-RAM des Display-Controllers
//   LCD_POWER                   Pin, der vor dem Start auf HIGH muss (-1 = keiner)
//   LED_PIN                     WS2812-RGB-LED (-1 = keine LED)
// Sonderfälle (Makros): BOARD_LCD_PARALLEL8 = 8-Bit-Parallelbus statt SPI,
// BOARD_LCD_JD9853 = Controller JD9853 statt ST7789, BOARD_LCD_EXPANDER = CS, Reset und
// Hintergrundlicht hängen an einem I2C-Portexpander (ESP32-C3-LCD-1.47).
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
constexpr int BTN2_PIN = 14;            // KEY: WLAN-Infoschirm (wie Dreifachklick auf BOOT)
}  // namespace board

#elif defined(CONFIG_IDF_TARGET_ESP32S3) && defined(WAVESHARE_S3_TOUCH_LCD_147)
// ---------------------------------------------------------------------------
// Waveshare ESP32-S3-Touch-LCD-1.47 (USB-C, ESP32-S3R8, 16 MB Flash, 8 MB OPI-PSRAM)
// Display-Controller JD9853 (172x320), Touch AXS5106L (I2C 42/41, wird nicht benutzt).
// Pins laut Waveshare-Demo (ESP-IDF, bsp_display.h). Keine RGB-LED. Am Gerät noch nicht getestet.
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-S3-Touch-LCD-1.47"
#define BOARD_CHIP "ESP32-S3"
#define BOARD_LCD_JD9853 1
namespace board {
constexpr int LCD_MOSI = 39;
constexpr int LCD_SCLK = 38;
constexpr int LCD_CS   = 21;
constexpr int LCD_DC   = 45;
constexpr int LCD_RST  = 40;
constexpr int LCD_BL   = 46;
constexpr bool LCD_BUS_SHARED = false;  // SD-Karte an eigenen SDMMC-Pins
constexpr bool LCD_USE_DMA    = true;
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;        // Waveshare-Init: Spalten 34 bis 205
constexpr int LED_PIN  = -1;            // keine RGB-LED
constexpr int BTN_PIN  = 0;             // BOOT-Taste
constexpr int BTN2_PIN = -1;
}  // namespace board

#elif defined(CONFIG_IDF_TARGET_ESP32S3) && defined(WAVESHARE_S3_LCD_147B)
// ---------------------------------------------------------------------------
// Waveshare ESP32-S3-LCD-1.47B (USB-C, ESP32-S3R8, 16 MB Flash, 8 MB OPI-PSRAM)
// Wie ESP32-S3-LCD-1.47, nur das Hintergrundlicht hängt an GPIO 46 statt 48.
// Pins laut https://docs.waveshare.com/ESP32-S3-LCD-1.47B. Am Gerät noch nicht getestet.
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-S3-LCD-1.47B"
#define BOARD_CHIP "ESP32-S3"
namespace board {
constexpr int LCD_MOSI = 45;
constexpr int LCD_SCLK = 40;
constexpr int LCD_CS   = 42;
constexpr int LCD_DC   = 41;
constexpr int LCD_RST  = 39;
constexpr int LCD_BL   = 46;
constexpr bool LCD_BUS_SHARED = false;  // SD-Karte an eigenen SDMMC-Pins
constexpr bool LCD_USE_DMA    = true;
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;
constexpr int LED_PIN  = 38;            // WS2812
constexpr int BTN_PIN  = 0;             // BOOT-Taste
constexpr int BTN2_PIN = -1;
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

#elif defined(CONFIG_IDF_TARGET_ESP32C6) && defined(WAVESHARE_C6_TOUCH_LCD_147)
// ---------------------------------------------------------------------------
// Waveshare ESP32-C6-Touch-LCD-1.47 (USB-C, ESP32-C6, 8 MB Flash)
// Display-Controller JD9853 (172x320), Touch AXS5106L (I2C 18/19, wird nicht benutzt).
// Pins laut Waveshare-Demo (ESP-IDF, bsp_display.h). Keine RGB-LED. Am Gerät noch nicht getestet.
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-C6-Touch-LCD-1.47"
#define BOARD_CHIP "ESP32-C6"
#define BOARD_LCD_JD9853 1
namespace board {
constexpr int LCD_MOSI = 2;
constexpr int LCD_SCLK = 1;
constexpr int LCD_CS   = 14;
constexpr int LCD_DC   = 15;
constexpr int LCD_RST  = 22;
constexpr int LCD_BL   = 23;
constexpr bool LCD_BUS_SHARED = true;   // SPI-Bus mit der SD-Karte geteilt (CS 4, MISO 3)
constexpr bool LCD_USE_DMA    = false;  // wie beim ESP32-C6-LCD-1.47
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;        // Waveshare-Init: Spalten 34 bis 205
constexpr int LED_PIN  = -1;            // keine RGB-LED
constexpr int BTN_PIN  = 9;             // BOOT-Taste
constexpr int BTN2_PIN = -1;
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

#elif defined(CONFIG_IDF_TARGET_ESP32C5)
// ---------------------------------------------------------------------------
// Waveshare ESP32-C5-LCD-1.47 (USB-C, ESP32-C5FH4, 4 MB Flash, WLAN 2,4 und 5 GHz)
// Pins laut https://docs.waveshare.com/ESP32-C5-LCD-1.47 und Waveshare-Beispiel
// (08_board_showcase). Am Gerät noch nicht getestet.
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-C5-LCD-1.47"
#define BOARD_CHIP "ESP32-C5"
namespace board {
constexpr int LCD_MOSI = 6;
constexpr int LCD_SCLK = 7;
constexpr int LCD_CS   = 23;
constexpr int LCD_DC   = 24;
constexpr int LCD_RST  = 26;
constexpr int LCD_BL   = 10;
constexpr bool LCD_BUS_SHARED = true;   // SPI-Bus mit der SD-Karte geteilt (CS 4, MISO 5)
constexpr bool LCD_USE_DMA    = false;  // wie beim C6, bis es am Gerät geprüft ist
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;
constexpr int LED_PIN  = 8;             // WS2812
constexpr int BTN_PIN  = 28;            // BOOT-Taste (Strapping-Pin GPIO 28 des ESP32-C5)
constexpr int BTN2_PIN = -1;
}  // namespace board

#elif defined(CONFIG_IDF_TARGET_ESP32C3)
// ---------------------------------------------------------------------------
// Waveshare ESP32-C3-LCD-1.47 (USB-C, ESP32-C3FH4, 4 MB Flash)
// Display-CS, -Reset und das Hintergrundlicht (PWM) hängen an einem I2C-Portexpander
// (Adresse 0x24, SDA 4, SCL 3), siehe lgfx_config.h. Pins laut Waveshare-Beispiel
// (github.com/waveshareteam/ESP32-C3-LCD-1.47, ESP32_C3_LCD_1in47.cpp). Keine RGB-LED.
// Am Gerät noch nicht getestet.
// ---------------------------------------------------------------------------
#define BOARD_NAME "ESP32-C3-LCD-1.47"
#define BOARD_CHIP "ESP32-C3"
#define BOARD_LCD_EXPANDER 1
namespace board {
constexpr int LCD_MOSI = 5;
constexpr int LCD_SCLK = 7;
constexpr int LCD_CS   = -1;            // Portexpander IO0
constexpr int LCD_DC   = 8;
constexpr int LCD_RST  = -1;            // Portexpander IO1
constexpr int LCD_BL   = -1;            // PWM des Portexpanders
constexpr int EXP_SDA  = 4;
constexpr int EXP_SCL  = 3;
constexpr uint8_t EXP_ADDR = 0x24;
constexpr bool LCD_BUS_SHARED = false;  // SD-Karte (MISO 6) bleibt per Expander abgeschaltet
constexpr bool LCD_USE_DMA    = false;
constexpr int LCD_POWER    = -1;
constexpr int LCD_PANEL_W  = 172;
constexpr int LCD_OFFSET_X = 34;
constexpr int LED_PIN  = -1;            // keine RGB-LED
constexpr int BTN_PIN  = 9;             // BOOT-Taste
constexpr int BTN2_PIN = -1;
}  // namespace board

#else
#error "Unbekanntes Board: unterstützt sind ESP32-S3, ESP32-C6, ESP32-C5, ESP32-C3 (Waveshare 1,47 Zoll) und LILYGO T-Display-S3 (lilygo_t_display_s3)"
#endif
