// Zentrale Einstellungen für die Mini-CPU.
// Alles, was man zum Ausprobieren ändern möchte, steht hier.
#pragma once
#include <stdint.h>
#include "board.h"

#define FIRMWARE_VERSION "1.0.0"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif

// ---------------------------------------------------------------------------
// Takt
// ---------------------------------------------------------------------------
// Dauer einer Phase (= ein Takt) in Millisekunden. Das Original wechselt etwa
// alle 0,5 s die Phase. Ein einfacher Befehl hat 6 Phasen (~3 s), Befehle mit
// RAM-Adresse (STA, ADD addr) haben im Reel-Modus 1-2 Execute-Teilschritte mehr.
static constexpr uint32_t PHASE_MS = 500;
static constexpr uint32_t STEP_MS  = PHASE_MS;   // (interner Name)
static constexpr uint32_t SLOW_MOTION_DIV = 4;   // Zeitlupe (Serial "Z"): 4x langsamer

// Ablauf nach dem Start: CpuMode::Reel (wie im Instagram-Vorbild) oder
// CpuMode::Sap1 (echte SAP-1-Reihenfolge T1-T6). Umschalten per Serial "M".
#define DEFAULT_MODE CpuMode::Reel
// Startprogramm (Index in PROGRAMS, program.h): 0 = Zweierpotenzen,
// 1 = Countdown, 2 = Zickzack, 3 = Reel-Demo
static constexpr uint8_t DEFAULT_PROGRAM = 0;

// Nach einem 8-Bit-Überlauf (A + B > 255) "OVERFLOW" zeigen und die CPU
// neu starten. false = still bei 256 umbrechen und weiterzählen.
static constexpr bool RESTART_ON_OVERFLOW = true;

// Startbildschirm "ESP32 MINI CPU" (0 = aus)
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
// RGB-LED: blitzt bei jeder Taktflanke in der Phasenfarbe auf
// ---------------------------------------------------------------------------
// Automatikbetrieb: ein gedimmter Schlag. Einzelschritt und Zeitlupe: Doppelschlag ("lub-dub").
// Helligkeiten als Anteil (0..1) der Phasenfarbe; die Farben selbst stehen in
// app.cpp (ledColorFor), abgestimmt auf die WS2812 (Grün ist dort sehr hell).
static constexpr float    LED_BASE      = 0.05f; // Grundglimmen zwischen den Schlägen
static constexpr float    LED_PEAK      = 1.00f; // Einzelschritt: Helligkeit 1. Schlag
static constexpr float    LED_PEAK2     = 0.55f; // Einzelschritt: Helligkeit 2. Schlag
static constexpr float    LED_PEAK_AUTO = 0.45f; // Automatik: Helligkeit des einen Schlags
static constexpr uint8_t  LED_MAX       = 40;    // Maximalwert je Farbkanal (gedimmt, max 255)
static constexpr uint32_t LED_BEAT1_MS  = 0;    // Beginn 1. Schlag nach der Flanke
static constexpr uint32_t LED_BEAT2_MS  = 230;  // Beginn 2. Schlag nach der Flanke
static constexpr uint32_t LED_PULSE_MS  = 150;  // Dauer eines Schlags

// ---------------------------------------------------------------------------
// BOOT-Taste
// ---------------------------------------------------------------------------
static constexpr uint32_t BTN_DEBOUNCE_MS = 30;
static constexpr uint32_t BTN_LONG_MS     = 700;  // ab hier "langer Druck" (Einzelschritt, beim Loslassen)
static constexpr uint32_t BTN_VERY_LONG_MS = 2000; // ab hier "sehr langer Druck" (Zeitlupe, schon beim Halten)
static constexpr uint32_t BTN_DOUBLE_MS   = 350;  // zweiter Klick innerhalb dieser Zeit = Doppelklick

// ---------------------------------------------------------------------------
// WLAN und Weboberfläche (net.cpp, Seite aus web/esp/)
// ---------------------------------------------------------------------------
// Ohne Heimnetz öffnet das Board das offene Setup-WLAN WIFI_AP_SSID; die Seite öffnet sich
// beim Verbinden von selbst (sonst http://192.168.4.1). Das Heimnetz trägt man dort ein,
// danach ist die Seite unter http://WIFI_HOSTNAME.local erreichbar.
static constexpr bool     WEB_ENABLED       = true;
#define WIFI_AP_SSID  "ESP32-Mini-CPU"
#define WIFI_HOSTNAME "mini-cpu"
static constexpr uint32_t WIFI_AP_AFTER_MS  = 20000;   // Heimnetz so lange weg -> Setup-WLAN öffnen

// ---------------------------------------------------------------------------
// Serial
// ---------------------------------------------------------------------------
static constexpr uint32_t SERIAL_BAUD   = 115200;
static constexpr uint32_t FPS_REPORT_MS = 5000;   // FPS-Ausgabe alle n ms (0 = aus)
