// WLAN und Weboberfläche – siehe net.h
#include "net.h"
#include "app.h"
#include "config.h"
#include "web_page.h"   // erzeugt von tools/make_esp_page.py aus web/esp/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

namespace {

WebServer     server(80);
DNSServer     dns;
QueueHandle_t keys = nullptr;                    // Tasten von der Seite -> loop()
portMUX_TYPE  snapMux = portMUX_INITIALIZER_UNLOCKED;
char          snap[1024] = "{}";                 // Zustand als JSON, von poll() aktualisiert

// Gespeichertes Heimnetz (NVS, Namensraum "minicpu"); das Passwort verlässt das Board nie
char     ssid[33] = "", pass[65] = "";
bool     apOn = false, wasConnected = false, mdnsOn = false;
volatile bool newNet = false;                    // Seite hat ein Netz gespeichert: sofort verbinden
uint32_t lastTry = 0, lostSince = 0, connectedSince = 0;

void loadNet() {
  Preferences p;
  if (!p.begin("minicpu", true)) return;
  p.getString("ssid", ssid, sizeof(ssid));
  p.getString("pass", pass, sizeof(pass));
  p.end();
}

void saveNet() {
  Preferences p;
  if (!p.begin("minicpu", false)) return;
  if (ssid[0]) { p.putString("ssid", ssid); p.putString("pass", pass); }
  else         { p.remove("ssid"); p.remove("pass"); }
  p.end();
}

// Text als JSON-String anhängen (Anführungszeichen, Backslash und Steuerzeichen maskiert)
void jsonStr(String& o, const char* s) {
  o += '"';
  for (; *s; s++) {
    const char c = *s;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (uint8_t(c) < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  o += '"';
}

void sendJson(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

// ---- Setup-WLAN ----------------------------------------------------------------
void apStart() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(WIFI_AP_SSID);                      // offen, ohne Passwort
  dns.start(53, "*", WiFi.softAPIP());            // jeder Name -> Board (Captive Portal)
  apOn = true;
  Serial.printf("[WLAN] Setup-WLAN \"%s\" offen: http://%s\n", WIFI_AP_SSID, WiFi.softAPIP().toString().c_str());
}

void apStop() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
  Serial.println(F("[WLAN] Setup-WLAN geschlossen"));
}

// Verbindung halten, Setup-WLAN bei Bedarf öffnen/schließen. Läuft im Web-Task.
void manage(uint32_t now) {
  const bool conn = WiFi.status() == WL_CONNECTED;
  if (conn && !wasConnected) {
    connectedSince = now;
    Serial.printf("[WLAN] verbunden mit \"%s\": http://%s.local  (http://%s)\n", ssid, WIFI_HOSTNAME,
                  WiFi.localIP().toString().c_str());
    if (!mdnsOn && MDNS.begin(WIFI_HOSTNAME)) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
  }
  if (!conn && wasConnected) {
    lostSince = now;
    Serial.println(F("[WLAN] Verbindung verloren"));
  }
  wasConnected = conn;

  const bool guests = apOn && WiFi.softAPgetStationNum() > 0;
  if (newNet) {                                   // gerade auf der Seite gespeichert
    newNet = false;
    WiFi.disconnect();
    if (ssid[0]) { WiFi.begin(ssid, pass); lastTry = now; lostSince = now; }
    else if (!apOn) apStart();
    return;
  }
  // Nicht verbunden: regelmäßig neu versuchen. Mit Gästen im Setup-WLAN seltener – jeder Versuch
  // wechselt kurz den Funkkanal und kann das Handy aus dem Setup-WLAN werfen.
  if (ssid[0] && !conn && now - lastTry >= (guests ? 60000UL : 15000UL)) {
    WiFi.begin(ssid, pass);
    lastTry = now;
  }
  // Setup-WLAN: ohne Heimnetz immer, sonst wenn es WIFI_AP_AFTER_MS nicht erreichbar ist.
  // Nach erfolgreicher Verbindung bleibt es noch offen, solange jemand damit verbunden ist
  // (höchstens 2 min), damit die Seite die neue Adresse zeigen kann.
  if (!apOn && !conn && (!ssid[0] || now - lostSince >= WIFI_AP_AFTER_MS)) apStart();
  if (apOn && conn && (!guests || now - connectedSince >= 120000UL)) apStop();
}

// ---- Anfragen -------------------------------------------------------------------
// Setup-WLAN: Anfragen an fremde Namen (Captive-Portal-Prüfung von Handy und Laptop) auf die
// Seite umleiten, dann öffnet das Betriebssystem sie von selbst
bool captive() {
  if (!apOn) return false;
  const String host = server.hostHeader();
  const String ip   = WiFi.softAPIP().toString();
  if (host == ip || host == String(WIFI_HOSTNAME) + ".local") return false;
  server.sendHeader("Location", String("http://") + ip + "/");
  server.send(302, "text/plain", "");
  return true;
}

void handleRoot() {
  if (captive()) return;
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", (const char*)WEB_INDEX_GZ, WEB_INDEX_GZ_LEN);
}

void handleFont() {
  server.sendHeader("Cache-Control", "max-age=31536000, immutable");
  server.send_P(200, "font/woff2", (const char*)WEB_FONT, WEB_FONT_LEN);
}

void handleState() {
  static char copy[sizeof(snap)];
  portENTER_CRITICAL(&snapMux);
  memcpy(copy, snap, sizeof(copy));
  portEXIT_CRITICAL(&snapMux);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", copy);
}

// /key?k=N – Befehl wie über Serial (P, T, N, R, 1-4, M, Z)
void handleKey() {
  const String k = server.arg("k");
  if (k.length() != 1 || !strchr("PTNR1234MZ", toupper(k[0]))) { server.send(400, "text/plain", "?"); return; }
  const char c = k[0];
  xQueueSend(keys, &c, 0);
  server.send(204);
}

void handleWifi() {
  if (server.method() == HTTP_POST) {             // Netz speichern (s, p) oder löschen (leeres s)
    const String s = server.arg("s"), p = server.arg("p");
    if (s.length() > 32 || p.length() > 64 || (p.length() > 0 && p.length() < 8)) {
      server.send(400, "text/plain", "?");
      return;
    }
    strlcpy(ssid, s.c_str(), sizeof(ssid));
    strlcpy(pass, p.c_str(), sizeof(pass));
    saveNet();
    newNet = true;
    Serial.printf("[WLAN] Netz gespeichert: \"%s\"\n", ssid);   // Passwort wird nie ausgegeben
  }
  const bool conn = WiFi.status() == WL_CONNECTED;
  String o = "{\"saved\":";
  jsonStr(o, ssid);
  o += ",\"conn\":"; o += conn ? "1" : "0";
  o += ",\"ip\":";   jsonStr(o, conn ? WiFi.localIP().toString().c_str() : "");
  o += ",\"host\":"; jsonStr(o, WIFI_HOSTNAME ".local");
  o += ",\"rssi\":"; o += conn ? int(WiFi.RSSI()) : 0;
  o += ",\"ap\":";   o += apOn ? "1" : "0";
  o += ",\"apssid\":"; jsonStr(o, WIFI_AP_SSID);
  o += ",\"apip\":"; jsonStr(o, WiFi.softAPIP().toString().c_str());
  o += ",\"here\":"; o += apOn && server.client().localIP() == WiFi.softAPIP() ? "1" : "0";   // Seite kommt übers Setup-WLAN
  o += '}';
  sendJson(o);
}

// /scan?start=1 startet die Suche, danach /scan bis "busy":0 – Ergebnis stärkstes Netz zuerst
void handleScan() {
  int n = WiFi.scanComplete();
  if (server.hasArg("start") && n != WIFI_SCAN_RUNNING) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
    n = WIFI_SCAN_RUNNING;
  }
  if (n < 0) { sendJson(n == WIFI_SCAN_RUNNING ? "{\"busy\":1}" : "{\"busy\":0,\"nets\":[]}"); return; }
  String o = "{\"busy\":0,\"nets\":[";
  bool first = true;
  for (int i = 0; i < n; i++) {
    const String s = WiFi.SSID(i);
    if (!s.length()) continue;                    // verstecktes Netz
    bool dup = false;                             // gleiches Netz auf mehreren Kanälen nur einmal
    for (int j = 0; j < i && !dup; j++) dup = WiFi.SSID(j) == s;
    if (dup) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"s\":"; jsonStr(o, s.c_str());
    o += ",\"r\":"; o += int(WiFi.RSSI(i));
    o += ",\"o\":"; o += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "1" : "0";
    o += '}';
  }
  o += "]}";
  sendJson(o);
}

void handleNotFound() {
  if (captive()) return;
  server.send(404, "text/plain", "404");
}

void task(void*) {
  for (;;) {
    if (apOn) dns.processNextRequest();
    server.handleClient();
    manage(millis());
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

}  // namespace

namespace net {

void begin() {
  if (!WEB_ENABLED) return;
  keys = xQueueCreate(16, sizeof(char));
  loadNet();
  WiFi.persistent(false);                         // Zugangsdaten verwaltet die Firmware selbst (NVS "minicpu")
  WiFi.setAutoReconnect(false);                   // neu verbinden macht manage() (Abstand je nach Setup-WLAN)
  WiFi.setHostname(WIFI_HOSTNAME);
  WiFi.mode(WIFI_STA);
  if (ssid[0]) {
    Serial.printf("[WLAN] verbinde mit \"%s\" ...\n", ssid);
    WiFi.begin(ssid, pass);
  } else {
    Serial.println(F("[WLAN] noch kein Heimnetz eingetragen"));
  }
  lastTry = lostSince = millis();

  server.on("/", handleRoot);
  server.on("/font.woff2", handleFont);
  server.on("/state", handleState);
  server.on("/key", handleKey);
  server.on("/wifi", handleWifi);
  server.on("/scan", handleScan);
  server.onNotFound(handleNotFound);
  server.begin();

  // Kern 0: dort läuft auch der WLAN-Treiber (S3); der C6 hat nur diesen einen Kern
  xTaskCreatePinnedToCore(task, "web", 8192, nullptr, 1, nullptr, 0);
}

void poll(App& app, uint32_t now) {
  if (!keys) return;
  char c;
  while (xQueueReceive(keys, &c, 0) == pdTRUE) app.onChar(c, now);

  // Zustand neu ablegen: bei jedem neuen Schritt sofort, sonst alle 100 ms (Fortschritt, Knöpfe)
  static uint32_t lastSeq = ~0u, lastAt = 0;
  if (app.seq() == lastSeq && now - lastAt < 100) return;
  lastSeq = app.seq();
  lastAt  = now;
  char buf[sizeof(snap)];
  if (!app.stateJson(buf, sizeof(buf))) return;
  portENTER_CRITICAL(&snapMux);
  memcpy(snap, buf, sizeof(snap));
  portEXIT_CRITICAL(&snapMux);
}

void printInfo() {
  if (!WEB_ENABLED) { Serial.println(F("[WLAN] aus (WEB_ENABLED in config.h)")); return; }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("[WLAN] verbunden mit \"%s\" (%d dBm): http://%s.local  (http://%s)\n", ssid, WiFi.RSSI(),
                  WIFI_HOSTNAME, WiFi.localIP().toString().c_str());
  else if (ssid[0])
    Serial.printf("[WLAN] nicht verbunden, gespeichert: \"%s\"\n", ssid);
  else
    Serial.println(F("[WLAN] kein Heimnetz gespeichert"));
  if (apOn)
    Serial.printf("[WLAN] Setup-WLAN \"%s\" offen (%d Geraete): http://%s\n", WIFI_AP_SSID,
                  WiFi.softAPgetStationNum(), WiFi.softAPIP().toString().c_str());
}

}  // namespace net
