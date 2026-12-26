// WLAN und Weboberfläche der Mini-CPU (nur auf dem Board, nicht in der Emulation).
//
// Ohne eingetragenes Heimnetz (oder wenn es nicht erreichbar ist) öffnet das Board das offene
// WLAN WIFI_AP_SSID mit Captive Portal: Handy verbinden, die Seite öffnet sich von selbst
// (sonst http://192.168.4.1). Im Heimnetz ist sie unter http://WIFI_HOSTNAME.local erreichbar.
//
// Der Webserver läuft in einem eigenen Task. Mit der Ablaufsteuerung (App) spricht er nur über
// eine Warteschlange (Tasten wie über Serial) und eine Kopie des Zustands als JSON, die loop()
// über poll() aktuell hält – so stört eine Anfrage nie das Zeichnen.
#pragma once
#include <stdint.h>

class App;

namespace net {
void begin();                        // WLAN und Webserver starten (in setup())
void poll(App& app, uint32_t now);   // in loop(): Befehle der Seite ausführen, Zustand bereitstellen
void printInfo();                    // WLAN-Zustand auf Serial (Befehl W)
}
