// Board-Auswahl: Pins für die unterstützten Waveshare-Boards.
//
// Das Board wird automatisch am Zielchip erkannt (fqbn esp32s3 bzw. esp32c6).
// Diese Datei ist in display_test/ und mini_cpu/ identisch (Arduino-Sketche
// können keine Dateien teilen) – Änderungen bitte in beiden Ordnern machen.
#pragma once
#include <sdkconfig.h>

#if defined(CONFIG_IDF_TARGET_ESP32S3)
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
constexpr bool LCD_USE_DMA    = true;   // SPI-DMA (noch nicht am Gerät geprüft)
constexpr int LED_PIN  = 38;            // RGB-LED (Typ laut Wiki offen, WS2812 angenommen)
constexpr int BTN_PIN  = 0;             // BOOT-Taste (Standard beim ESP32-S3, nicht im Wiki)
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
constexpr int LED_PIN  = 8;             // WS2812 (bestätigt)
constexpr int BTN_PIN  = 9;             // BOOT-Taste (bestätigt)
}  // namespace board

#else
#error "Unbekanntes Board: nur ESP32-S3 (esp32s3) und ESP32-C6 (esp32c6) werden unterstützt"
#endif
