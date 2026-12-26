// WLAN, Einstellungen und Weboberfläche der Mini-CPU (nur auf dem Board, nicht in der Emulation).
// Nach dem gemeinsamen Standard der ESP-Projekte (Vorlage: esp32-DigitalRain-Matrix, net.* und web.*):
//  - Hotspot WIFI_AP_SSID immer an (wie beim esp32-textdisplay; ab Werk offen, optional mit Passwort),
//    Captive Portal unter http://192.168.4.1 – die Mini-CPU braucht kein Internet
//  - zusätzlich bis zu 8 Heimnetze im NVS, das stärkste zuerst: dann auch unter http://WIFI_HOSTNAME.local, mehrere Boards nummerieren sich (names.*)
//  - Dreifachklick auf BOOT (T-Display-S3 auch KEY) zeigt WLAN-Name, Passwort, Adressen und IP auf dem Display
//
// Webserver und WLAN laufen in einem eigenen Task. Mit der Ablaufsteuerung (App) sprechen sie nur
// über eine Warteschlange (Tasten wie über Serial), eine JSON-Kopie des Zustands und die
// Einstellungen, die loop() über poll() übernimmt – so stört eine Anfrage nie das Zeichnen.
#pragma once
#include <stdint.h>

class App;

// Einstellungen der Weboberfläche (NVS, wirken sofort; Programm, Ablauf und Zeitlupe beim Einschalten)
struct Settings {
  uint8_t prog   = 0;     // Startprogramm 0..3
  uint8_t sap    = 0;     // 1 = SAP-1-Ablauf beim Start
  uint8_t slow   = 0;     // 1 = Zeitlupe beim Start
  uint8_t bright = 200;   // Display-Helligkeit 10..255
  uint8_t led    = 40;    // RGB-LED, Maximalwert je Kanal 0..120
  uint8_t lang   = 0;     // Sprache des WLAN-Infoschirms: 0 = Deutsch, 1 = Englisch
};

namespace net {
Settings load();                     // gespeicherte Einstellungen (vor App::configure)
void begin(App& app);                // WLAN und Webserver starten (in setup())
// in loop(): Befehle der Seite ausführen, Zustand bereitstellen. true = Einstellungen geändert
// (dann Helligkeit von Display und LED aus *changed übernehmen)
bool poll(App& app, uint32_t now, Settings* changed);
void setFps(float fps);              // für die Statusanzeige
void printInfo();                    // WLAN-Zustand auf Serial (Befehl W)
void log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));   // Serial + Protokoll der Seite
}
