// WLAN, Einstellungen und Weboberfläche – siehe net.h.
// Der WLAN-Ablauf (bis zu 8 Netze, das stärkste zuerst, Setup-WLAN) ist aus esp32-DigitalRain-Matrix
// (FormulaRain/net.cpp, MIT, gleicher Autor) übernommen und an den eigenen Task angepasst.
#include "net.h"
#include "app.h"
#include "config.h"
#include "program.h"    // PROGRAM_COUNT
#include "web_page.h"   // erzeugt von tools/make_esp_page.py aus web/esp/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <stdarg.h>

namespace {

constexpr int      MAX_NETS = 8, MAX_FOUND = 20;
constexpr uint32_t JOIN_MS = 15000, LOST_MS = 10000, RETRY_MS = 60000, AP_LINGER_MS = 120000, AP_OPEN_MS = 300000;

WebServer     server(80);
DNSServer     dns;
QueueHandle_t keys = nullptr;                    // Tasten von der Seite -> loop()
portMUX_TYPE  mux = portMUX_INITIALIZER_UNLOCKED;
char          snap[1024] = "{}";                 // Zustand als JSON, von poll() aktualisiert
Settings      cfg;                               // gilt; Änderungen der Seite setzt cfgDirty
volatile bool cfgDirty = false;
volatile bool apRequest = false;                 // Dreifachklick: Setup-WLAN für 5 Minuten
float         fps = 0;

// ---- Protokoll: die letzten Meldungen für die Seite ------------------------------
constexpr int LOG_N = 40, LOG_W = 100;
char     logBuf[LOG_N][LOG_W];
uint32_t logSeq = 0;                              // Anzahl Meldungen seit dem Start

// ---- Heimnetze und Setup-WLAN (aus FormulaRain/net.cpp) -----------------------
enum class State : uint8_t { Idle, Scan, Join, Online };
struct Net   { String ssid, pass; };
struct Found { String ssid; int rssi; bool open; };
Net      nets[MAX_NETS];
int      netCount = 0;
String   apPassword;
Found    results[MAX_FOUND];
int      resultCount = 0;
bool     scanRunning = false, ap = false;
State    state = State::Idle;
int      order[MAX_NETS], orderCount = 0, orderPos = 0;
uint32_t since = 0, apUntil = 0;                 // apUntil 0 = Setup-WLAN bleibt offen
bool     reconnectPending = false;
uint32_t reconnectAt = 0, restartAt = 0;

void saveNets() {
  Preferences p;
  if (!p.begin("mc-wifi", false)) return;
  p.clear();
  p.putUChar("n", netCount);
  p.putString("ap", apPassword);
  for (int i = 0; i < netCount; i++) {
    p.putString(("s" + String(i)).c_str(), nets[i].ssid);
    p.putString(("p" + String(i)).c_str(), nets[i].pass);
  }
  p.end();
}

void loadNets() {
  Preferences p;
  if (!p.begin("mc-wifi", true)) return;
  netCount   = min<int>(p.getUChar("n", 0), MAX_NETS);
  apPassword = p.getString("ap", "");
  for (int i = 0; i < netCount; i++) {
    nets[i].ssid = p.getString(("s" + String(i)).c_str(), "");
    nets[i].pass = p.getString(("p" + String(i)).c_str(), "");
  }
  p.end();
}

int find(const String& ssid) {
  for (int i = 0; i < netCount; i++) if (nets[i].ssid == ssid) return i;
  return -1;
}

void apStart() {
  if (ap) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(WIFI_AP_SSID, apPassword.length() ? apPassword.c_str() : nullptr);
  dns.start(53, "*", WiFi.softAPIP());            // jeder Name -> Board (Captive Portal)
  ap = true;
  net::log("[WLAN] Setup-WLAN \"%s\" offen%s: http://%s", WIFI_AP_SSID, apPassword.length() ? " (mit Passwort)" : "",
           WiFi.softAPIP().toString().c_str());
}

void apStop() {
  if (!ap) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  ap = false;
  net::log("[WLAN] Setup-WLAN geschlossen");
}

void joinNext(uint32_t now) {
  since = now;
  if (orderPos >= orderCount) {                   // keins erreichbar: Setup-WLAN auf, später neu versuchen
    WiFi.disconnect();
    state   = State::Idle;
    apUntil = 0;
    apStart();
    return;
  }
  const Net& n = nets[order[orderPos++]];
  state = State::Join;
  net::log("[WLAN] verbinde mit \"%s\"", n.ssid.c_str());
  WiFi.begin(n.ssid.c_str(), n.pass.length() ? n.pass.c_str() : nullptr);
}

// Stärkstes Netz zuerst; nicht gefundene (versteckte) zuletzt
void sortNets() {
  int rssi[MAX_NETS];
  orderCount = netCount;
  orderPos   = 0;
  for (int i = 0; i < netCount; i++) {
    rssi[i] = -1000;
    for (int k = 0; k < resultCount; k++)
      if (results[k].ssid == nets[i].ssid) rssi[i] = max(rssi[i], results[k].rssi);
    int j = i;
    for (; j > 0 && rssi[order[j - 1]] < rssi[i]; j--) order[j] = order[j - 1];
    order[j] = i;
  }
}

void startScan() {
  if (scanRunning || state == State::Join) return;   // beim Verbinden sucht der Chip nicht
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  scanRunning = true;
}

void pollScan(uint32_t now) {
  if (!scanRunning) return;
  const int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  scanRunning = false;
  resultCount = 0;
  for (int i = 0; i < n; i++) {
    const String s = WiFi.SSID(i);
    if (!s.length()) continue;
    int k = 0;
    while (k < resultCount && results[k].ssid != s) k++;   // Repeater: nur das stärkste Signal
    if (k == MAX_FOUND) continue;
    if (k == resultCount) results[resultCount++] = {s, int(WiFi.RSSI(i)), WiFi.encryptionType(i) == WIFI_AUTH_OPEN};
    else if (WiFi.RSSI(i) > results[k].rssi) results[k].rssi = WiFi.RSSI(i);
  }
  WiFi.scanDelete();
  if (state == State::Scan) { sortNets(); joinNext(now); }
}

void reconnect() {
  WiFi.disconnect();
  since = millis();
  if (!netCount) { state = State::Idle; apUntil = 0; apStart(); return; }
  state = State::Scan;
  startScan();
}

bool online() { return state == State::Online && WiFi.status() == WL_CONNECTED; }

void manage(uint32_t now) {
  if (ap) dns.processNextRequest();
  pollScan(now);
  if (apRequest) {                                 // Dreifachklick: zusätzlich für 5 Minuten öffnen
    apRequest = false;
    if (!ap) { apStart(); apUntil = (now + AP_OPEN_MS) | 1; }
  }
  if (reconnectPending && int32_t(now - reconnectAt) >= 0) { reconnectPending = false; reconnect(); }
  if (restartAt && int32_t(now - restartAt) >= 0) ESP.restart();

  const bool connected = WiFi.status() == WL_CONNECTED;
  switch (state) {
    case State::Join:
      if (connected) {
        state = State::Online;
        since = now;
        net::log("[WLAN] verbunden mit \"%s\": http://%s.local oder http://%s", WiFi.SSID().c_str(), WIFI_HOSTNAME,
                 WiFi.localIP().toString().c_str());
        // Noch kurz offen lassen, damit die Seite im Setup-WLAN die neue Adresse zeigen kann
        if (ap) apUntil = (now + AP_LINGER_MS) | 1;
      } else if (now - since > JOIN_MS) {
        joinNext(now);
      }
      break;
    case State::Online:
      if (connected) since = now;
      else if (now - since > LOST_MS) { net::log("[WLAN] Verbindung verloren"); reconnect(); }
      break;
    case State::Idle:                              // Setup-WLAN: nicht stören, solange jemand verbunden ist
      if (netCount && now - since > RETRY_MS && !WiFi.softAPgetStationNum()) reconnect();
      break;
    case State::Scan:
      if (!scanRunning) startScan();
      break;
  }
  if (ap && apUntil && int32_t(now - apUntil) >= 0) {
    if (state == State::Online) apStop();
    apUntil = 0;
  }
}

// ---- Einstellungen ------------------------------------------------------------------
void saveCfg(const Settings& s) {
  Preferences p;
  if (!p.begin("mc-cfg", false)) return;
  p.putBytes("s", &s, sizeof(s));
  p.end();
}

Settings defaults() {
  Settings s;
  s.prog   = DEFAULT_PROGRAM;
  s.sap    = DEFAULT_MODE == CpuMode::Sap1;
  s.slow   = 0;
  s.bright = LCD_BRIGHTNESS;
  s.led    = LED_MAX;
  s.lang   = 0;
  return s;
}

void setCfg(const Settings& s) {
  portENTER_CRITICAL(&mux);
  cfg      = s;
  cfgDirty = true;
  portEXIT_CRITICAL(&mux);
  saveCfg(s);
}

// ---- Anfragen -------------------------------------------------------------------------
String quote(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (uint8_t(c) < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o + '"';
}

void json(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}
void result(const char* code) { json(String("{\"r\":\"") + code + "\"}"); }   // Text dazu hat die Seite

// Setup-WLAN: Anfragen an fremde Namen (Captive-Portal-Prüfung von Handy und Laptop) auf die
// Seite umleiten, dann öffnet das Betriebssystem sie von selbst
bool captive() {
  if (!ap) return false;
  const String host = server.hostHeader();
  const String ip   = WiFi.softAPIP().toString();
  if (host == ip || host == String(WIFI_HOSTNAME) + ".local" || (online() && host == WiFi.localIP().toString())) return false;
  server.sendHeader("Location", String("http://") + ip + "/");
  server.send(302, "text/plain", "");
  return true;
}

void sendGz(const uint8_t* data, size_t len, const char* type, bool cache) {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", cache ? "max-age=86400" : "no-cache");
  server.send_P(200, type, (const char*)data, len);
}

void sendState() {
  static char copy[sizeof(snap)];
  portENTER_CRITICAL(&mux);
  memcpy(copy, snap, sizeof(copy));
  portEXIT_CRITICAL(&mux);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", copy);
}

// /api/key?k=N – Befehl wie über Serial (P, T, N, R, 1-4, M, Z)
void postKey() {
  const String k = server.arg("k");
  if (k.length() != 1 || !strchr("PTNR1234MZ", toupper(k[0]))) { server.send(400, "text/plain", "?"); return; }
  const char c = toupper(k[0]);
  xQueueSend(keys, &c, 0);
  result("ok");
}

void sendConfig() {
  Settings s;
  portENTER_CRITICAL(&mux);
  s = cfg;
  portEXIT_CRITICAL(&mux);
  json(String("{\"prog\":") + (s.prog + 1) + ",\"sap\":" + s.sap + ",\"slow\":" + s.slow + ",\"bright\":" + s.bright +
       ",\"led\":" + s.led + ",\"lang\":" + s.lang + ",\"hasLed\":" + (board::LED_PIN >= 0 ? 1 : 0) + "}");
}

void postConfig() {
  Settings s;
  portENTER_CRITICAL(&mux);
  s = cfg;
  portEXIT_CRITICAL(&mux);
  auto num = [](const char* k, long lo, long hi, uint8_t& v) {
    if (server.hasArg(k)) v = uint8_t(constrain(server.arg(k).toInt(), lo, hi));
  };
  uint8_t prog = s.prog + 1;
  num("prog", 1, PROGRAM_COUNT, prog);
  s.prog = prog - 1;
  num("sap", 0, 1, s.sap);
  num("slow", 0, 1, s.slow);
  num("bright", 10, 255, s.bright);
  num("led", 0, 120, s.led);
  num("lang", 0, 1, s.lang);
  setCfg(s);
  sendConfig();
}

void sendStatus() {
  const bool on = online();
  String j = String("{\"v\":\"" FIRMWARE_VERSION "\",\"board\":\"" BOARD_NAME "\",\"online\":") + (on ? 1 : 0) +
             ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) + ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) +
             "\",\"rssi\":" + (on ? int(WiFi.RSSI()) : 0) + ",\"host\":\"" WIFI_HOSTNAME ".local\",\"ap\":" + (ap ? 1 : 0) +
             ",\"apssid\":\"" WIFI_AP_SSID "\",\"apip\":\"" + WiFi.softAPIP().toString() + "\",\"appass\":" +
             (apPassword.length() ? 1 : 0) + ",\"here\":" + (ap && server.client().localIP() == WiFi.softAPIP() ? 1 : 0) +
             ",\"fps\":" + String(fps, 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"minheap\":" +
             ESP.getMinFreeHeap() / 1024 + ",\"up\":" + millis() / 1000 + ",\"max\":" + MAX_NETS + ",\"nets\":[";
  for (int i = 0; i < netCount; i++) j += (i ? "," : "") + quote(nets[i].ssid);   // Passwörter nie
  json(j + "]}");
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
void sendScan() {
  if (!server.hasArg("poll")) startScan();
  if (scanRunning) { json("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < resultCount; i++)
    j += String(i ? "," : "") + "{\"ssid\":" + quote(results[i].ssid) + ",\"rssi\":" + results[i].rssi +
         ",\"open\":" + (results[i].open ? 1 : 0) + "}";
  json(j + "]}");
}

void reconnectSoon() { reconnectPending = true; reconnectAt = millis() + 500; }   // erst antworten

void postWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  const String pw = server.arg("pw");
  if (ssid.length() < 1 || ssid.length() > 32 || (pw.length() && (pw.length() < 8 || pw.length() > 63))) { result("invalid"); return; }
  int i = find(ssid);
  if (i < 0) {
    if (netCount == MAX_NETS) { result("full"); return; }
    i = netCount++;
  }
  nets[i] = {ssid, pw};
  saveNets();
  net::log("[WLAN] Netz gespeichert: \"%s\"", ssid.c_str());   // Passwort wird nie ausgegeben
  result("ok");
  reconnectSoon();
}

void postWifiDelete() {
  const String ssid = server.arg("ssid");
  const int i = find(ssid);
  if (i < 0) { result("notfound"); return; }
  const bool current = online() && WiFi.SSID() == ssid;
  for (int j = i; j + 1 < netCount; j++) nets[j] = nets[j + 1];
  nets[--netCount] = Net();
  saveNets();
  net::log("[WLAN] Netz gelöscht: \"%s\"", ssid.c_str());
  result("ok");
  if (current || !netCount) reconnectSoon();
}

void postApPass() {
  const String pw = server.arg("pw");
  if (pw.length() && (pw.length() < 8 || pw.length() > 63)) { result("invalid"); return; }
  apPassword = pw;                                // gilt ab dem nächsten Öffnen, sonst flöge man jetzt hinaus
  saveNets();
  net::log(pw.length() ? "[WLAN] Setup-WLAN bekommt ein Passwort" : "[WLAN] Setup-WLAN wieder ohne Passwort");
  result("ok");
}

void sendLog() {
  const uint32_t since = strtoul(server.arg("since").c_str(), nullptr, 10);
  String j;
  portENTER_CRITICAL(&mux);
  const uint32_t seq = logSeq;
  portEXIT_CRITICAL(&mux);
  // since > seq: Das Board wurde neu gestartet, also alles schicken
  const uint32_t from = since > seq || seq - since > LOG_N ? (seq > LOG_N ? seq - LOG_N : 0) : since;
  j = String("{\"seq\":") + seq + ",\"lines\":[";
  for (uint32_t k = from; k < seq; k++) {
    char line[LOG_W];
    portENTER_CRITICAL(&mux);
    memcpy(line, logBuf[k % LOG_N], LOG_W);
    portEXIT_CRITICAL(&mux);
    j += (k > from ? "," : "") + quote(line);
  }
  json(j + "]}");
}

void postRestart() { result("ok"); net::log("[System] Neustart über die Weboberfläche"); restartAt = millis() + 500; }

void postFactory() {                               // Einstellungen und WLANs löschen, dann neu starten
  Preferences p;
  if (p.begin("mc-cfg", false)) { p.clear(); p.end(); }
  if (p.begin("mc-wifi", false)) { p.clear(); p.end(); }
  net::log("[System] Werkseinstellungen, Neustart");
  result("ok");
  restartAt = millis() + 500;
}

void task(void*) {
  for (;;) {
    server.handleClient();
    manage(millis());
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// Text des WLAN-Infoschirms (App::showInfo): Titel, dann "Bezeichnung\tWert"
void infoScreen(App& app, uint32_t now) {
  apRequest = true;                                // Setup-WLAN öffnet der Web-Task (nicht aus loop())
  const bool en = cfg.lang == 1, on = online();
  char t[320];   // Werte höchstens 24 Zeichen (Spleen 8 px: 320 - 118 px Platz)
  snprintf(t, sizeof(t), "%s\n%s\t%s\n%s\t%.24s\n%s\thttp://192.168.4.1\n%s\t%.24s\n%s\thttp://%s.local\nIP\t%s",
           en ? "WI-FI" : "WLAN", en ? "Setup" : "Setup-WLAN", WIFI_AP_SSID, en ? "Password" : "Passwort",
           apPassword.length() ? apPassword.c_str() : (en ? "(open)" : "(offen)"), en ? "Address" : "Adresse",
           en ? "Home" : "Heimnetz",
           on ? WiFi.SSID().c_str() : netCount ? (en ? "not connected" : "nicht verbunden") : (en ? "none saved" : "keins gespeichert"),
           en ? "Address" : "Adresse", WIFI_HOSTNAME, on ? WiFi.localIP().toString().c_str() : "-");
  app.showInfo(t, now, 20000);
  net::log("[WLAN] Infoschirm, Setup-WLAN für 5 Minuten");
}

}  // namespace

namespace net {

void log(const char* fmt, ...) {
  char line[LOG_W];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(line, sizeof(line), fmt, ap);
  va_end(ap);
  Serial.println(line);
  portENTER_CRITICAL(&mux);
  memcpy(logBuf[logSeq % LOG_N], line, LOG_W);
  logSeq++;
  portEXIT_CRITICAL(&mux);
}

Settings load() {
  Settings s = defaults();
  Preferences p;
  if (p.begin("mc-cfg", true)) {
    if (p.getBytesLength("s") == sizeof(Settings)) p.getBytes("s", &s, sizeof(s));
    p.end();
  }
  s.prog %= PROGRAM_COUNT;
  cfg = s;
  return s;
}

void begin(App& app) {
  app.setInfoHandler(infoScreen);
  if (!WEB_ENABLED) return;
  keys = xQueueCreate(16, sizeof(char));
  loadNets();
  WiFi.persistent(false);                         // Zugangsdaten verwaltet die Firmware selbst (NVS "mc-wifi")
  WiFi.setAutoReconnect(false);
  WiFi.setHostname(WIFI_HOSTNAME);
  WiFi.mode(WIFI_STA);
  if (MDNS.begin(WIFI_HOSTNAME)) MDNS.addService("http", "tcp", 80);
  if (!netCount) log("[WLAN] noch kein Heimnetz eingetragen");
  reconnect();

  server.on("/", [] { if (!captive()) sendGz(WEB_INDEX_GZ, WEB_INDEX_GZ_LEN, "text/html; charset=utf-8", false); });
  server.on("/font.woff2", [] {
    server.sendHeader("Cache-Control", "max-age=31536000, immutable");
    server.send_P(200, "font/woff2", (const char*)WEB_FONT, WEB_FONT_LEN);
  });
  server.on("/emu.wasm", [] { sendGz(WEB_EMU_GZ, WEB_EMU_GZ_LEN, "application/wasm", false); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/key", HTTP_POST, postKey);
  server.on("/api/config", HTTP_GET, sendConfig);
  server.on("/api/config", HTTP_POST, postConfig);
  server.on("/api/defaults", HTTP_POST, [] { setCfg(defaults()); net::log("[System] Einstellungen auf Standard"); sendConfig(); });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/scan", HTTP_GET, sendScan);
  server.on("/api/wifi", HTTP_POST, postWifi);
  server.on("/api/wifi/delete", HTTP_POST, postWifiDelete);
  server.on("/api/appass", HTTP_POST, postApPass);
  server.on("/api/log", HTTP_GET, sendLog);
  server.on("/api/restart", HTTP_POST, postRestart);
  server.on("/api/factory", HTTP_POST, postFactory);
  server.onNotFound([] { if (!captive()) server.send(404, "text/plain", "404"); });
  server.begin();

  // Kern 0: dort läuft auch der WLAN-Treiber (S3); der C6 hat nur diesen einen Kern
  xTaskCreatePinnedToCore(task, "web", 8192, nullptr, 1, nullptr, 0);
}

bool poll(App& app, uint32_t now, Settings* changed) {
  if (!keys) return false;
  char c;
  while (xQueueReceive(keys, &c, 0) == pdTRUE) app.onChar(c, now);

  bool dirty = false;
  portENTER_CRITICAL(&mux);
  if (cfgDirty) { cfgDirty = false; dirty = true; if (changed) *changed = cfg; }
  portEXIT_CRITICAL(&mux);

  // Zustand neu ablegen: bei jedem neuen Schritt sofort, sonst alle 100 ms (Fortschritt, Knöpfe)
  static uint32_t lastSeq = ~0u, lastAt = 0;
  if (app.seq() != lastSeq || now - lastAt >= 100) {
    lastSeq = app.seq();
    lastAt  = now;
    char buf[sizeof(snap)];
    if (app.stateJson(buf, sizeof(buf))) {
      portENTER_CRITICAL(&mux);
      memcpy(snap, buf, sizeof(snap));
      portEXIT_CRITICAL(&mux);
    }
  }
  return dirty;
}

void setFps(float f) { fps = f; }

void printInfo() {
  if (!WEB_ENABLED) { Serial.println(F("[WLAN] aus (WEB_ENABLED in config.h)")); return; }
  if (online())
    Serial.printf("[WLAN] verbunden mit \"%s\" (%d dBm): http://%s.local  (http://%s)\n", WiFi.SSID().c_str(),
                  int(WiFi.RSSI()), WIFI_HOSTNAME, WiFi.localIP().toString().c_str());
  else
    Serial.printf("[WLAN] nicht verbunden, %d Heimnetz(e) gespeichert\n", netCount);
  if (ap)
    Serial.printf("[WLAN] Setup-WLAN \"%s\" offen (%s, %d Geraete): http://%s\n", WIFI_AP_SSID,
                  apPassword.length() ? "mit Passwort" : "offen", WiFi.softAPgetStationNum(), WiFi.softAPIP().toString().c_str());
}

}  // namespace net
