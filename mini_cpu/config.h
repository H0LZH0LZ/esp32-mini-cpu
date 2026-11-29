// Zentrale Einstellungen für die Mini-CPU.
// Alles, was man zum Ausprobieren ändern möchte, steht hier.
#pragma once
#include <stdint.h>

// ---------------------------------------------------------------------------
// Takt
// ---------------------------------------------------------------------------
// Dauer eines Mikroschritts (= ein Takt) in Millisekunden.
static constexpr uint32_t STEP_MS = 800;

// Nach einem 8-Bit-Überlauf (A + B > 255) "OVERFLOW" zeigen und die CPU
// neu starten. false = still bei 256 umbrechen und weiterzählen.
static constexpr bool RESTART_ON_OVERFLOW = true;

// Startbildschirm "MINI CPU" (0 = aus)
static constexpr uint32_t SPLASH_MS = 2000;

// ---------------------------------------------------------------------------
// Hardware (Waveshare ESP32-C6-LCD-1.47)
// ---------------------------------------------------------------------------
// (Namen mit CFG_-Präfix: PIN_RGB_LED ist im ESP32-Core schon als Makro belegt)
static constexpr int     CFG_LED_PIN  = 8;   // WS2812
static constexpr int     CFG_BTN_PIN  = 9;   // BOOT-Taste, low-aktiv
static constexpr uint8_t LCD_ROTATION = 1;   // Querformat 320x172 (3 = 180° gedreht)
static constexpr uint8_t LCD_BRIGHTNESS = 200;

// ---------------------------------------------------------------------------
// RGB-LED: grüner Herzschlag ("lub-dub") bei jeder Taktflanke
// ---------------------------------------------------------------------------
static constexpr uint8_t  LED_BASE      = 2;    // Grundglimmen zwischen den Schlägen
static constexpr uint8_t  LED_PEAK      = 40;   // Helligkeit 1. Schlag (max 255, gedimmt)
static constexpr uint8_t  LED_PEAK2     = 22;   // Helligkeit 2. Schlag
static constexpr uint32_t LED_BEAT1_MS  = 0;    // Beginn 1. Schlag nach der Flanke
static constexpr uint32_t LED_BEAT2_MS  = 230;  // Beginn 2. Schlag nach der Flanke
static constexpr uint32_t LED_PULSE_MS  = 150;  // Dauer eines Schlags

// ---------------------------------------------------------------------------
// BOOT-Taste
// ---------------------------------------------------------------------------
static constexpr uint32_t BTN_DEBOUNCE_MS = 30;
static constexpr uint32_t BTN_LONG_MS     = 700;  // ab hier "langer Druck"

// ---------------------------------------------------------------------------
// Serial
// ---------------------------------------------------------------------------
static constexpr uint32_t SERIAL_BAUD   = 115200;
static constexpr uint32_t FPS_REPORT_MS = 5000;   // FPS-Ausgabe alle n ms (0 = aus)
