// Zentrale Einstellungen für die Mini-CPU.
// Alles, was man zum Ausprobieren ändern möchte, steht hier.
#pragma once
#include <stdint.h>
#include "board.h"

// ---------------------------------------------------------------------------
// Takt
// ---------------------------------------------------------------------------
// Dauer eines kompletten Befehls. Jeder Befehl hat 6 Phasen
// (TICK, PC, FETCH, DECODE, EXECUTE, PC + 1 / JUMP); das Original wechselt
// etwa alle 0,5 s die Phase -> ein Befehl dauert rund 3 s.
static constexpr uint32_t INSTRUCTION_MS      = 3000;
static constexpr uint32_t PHASES_PER_INSTR    = 6;
// Dauer einer Phase (= ein Takt) in Millisekunden.
static constexpr uint32_t STEP_MS = INSTRUCTION_MS / PHASES_PER_INSTR;

// Nach einem 8-Bit-Überlauf (A + B > 255) "OVERFLOW" zeigen und die CPU
// neu starten. false = still bei 256 umbrechen und weiterzählen.
static constexpr bool RESTART_ON_OVERFLOW = true;

// Startbildschirm "MINI CPU" (0 = aus)
static constexpr uint32_t SPLASH_MS = 2000;

// ---------------------------------------------------------------------------
// Hardware: Pins stehen board-abhängig in board.h (ESP32-S3 / ESP32-C6)
// ---------------------------------------------------------------------------
// (Namen mit CFG_-Präfix: PIN_RGB_LED ist im ESP32-Core schon als Makro belegt)
static constexpr int     CFG_LED_PIN  = board::LED_PIN;   // RGB-LED (WS2812)
static constexpr int     CFG_BTN_PIN  = board::BTN_PIN;   // BOOT-Taste, low-aktiv
static constexpr uint8_t LCD_ROTATION = 1;   // Querformat 320x172 (3 = 180° gedreht)
static constexpr uint8_t LCD_BRIGHTNESS = 200;

// ---------------------------------------------------------------------------
// RGB-LED: Herzschlag ("lub-dub") in der Phasenfarbe bei jeder Taktflanke
// ---------------------------------------------------------------------------
// Helligkeiten als Anteil (0..1) der Phasenfarbe; die Farben selbst stehen in
// mini_cpu.ino (ledColorFor), abgestimmt auf die WS2812 (Grün ist dort sehr hell).
static constexpr float    LED_BASE      = 0.05f; // Grundglimmen zwischen den Schlägen
static constexpr float    LED_PEAK      = 1.00f; // Helligkeit 1. Schlag
static constexpr float    LED_PEAK2     = 0.55f; // Helligkeit 2. Schlag
static constexpr uint8_t  LED_MAX       = 40;    // Maximalwert je Farbkanal (gedimmt, max 255)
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
