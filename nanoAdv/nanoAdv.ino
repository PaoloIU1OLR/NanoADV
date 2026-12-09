/*
  nanoAdv v0.4  -  IU1OLR
  NanoVNA-H comandato dal M5Stack Cardputer ADV via USB-C (OTG),
  gestito interamente dalla pagina web (smartphone / tablet / PC).
  Lo schermo del Cardputer mostra solo: stato NanoVNA, rete, password, indirizzo.

  Versione "gemella" di nanoTab (Tab5): stesso protocollo (vna.h) e stessa pagina web (web.h).

  File del progetto:
    nanoAdv.ino  avvio, WiFi, server web, schermo di stato
    vna.h        USB host + protocollo NanoVNA (sweep a segmenti fino a 1001 punti)
    calc.h       SWR, impedenza, return loss, preset di banda
    web.h        pagina web

  Arduino IDE: scheda M5Cardputer (core M5Stack 3.3.x), partizione Huge APP 3 MB,
  USB CDC On Boot "Disabled", USB Mode "USB-OTG (TinyUSB)".
  Librerie: M5Cardputer (M5Unified / M5GFX).

  Collegamento: cavo/adattatore USB-C OTG dal Cardputer al NanoVNA-H.
  Il NanoVNA va acceso con la sua batteria (il Cardputer non lo alimenta).

  WiFi: al primo avvio crea la rete "nanoAdv" (password nanovna73):
  collegati e apri http://192.168.4.1 , poi da "WiFi" puoi inserire la rete di casa.
  Se la rete di casa non risponde entro 15 s torna da solo alla rete "nanoAdv".
*/

#define FW_VERSION "v0.4"

#include <M5Cardputer.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

#include "vna.h"
#include "calc.h"
#include "web.h"

#define AP_SSID  "nanoAdv"
#define AP_PASS  "nanovna73"
#define MDNS_NAME "nanoadv"

static WebServer   server(80);
static Preferences prefs;
static bool        saveCfgPending = false;
static uint32_t    saveCfgAt = 0;
static bool        apMode = false;
static String      netSsid, netPass, netUrl, netInfo;

// ============================================================================
//  impostazioni
// ============================================================================
static void loadCfg() {
  prefs.begin("nanoadv", true);
  cfg.start  = prefs.getUInt("start", cfg.start);
  cfg.stop   = prefs.getUInt("stop",  cfg.stop);
  cfg.points = prefs.getInt("points", cfg.points);
  cfg.band   = prefs.getInt("band",   cfg.band);
  cfg.run    = prefs.getBool("run",   true);
  prefs.end();
  if (cfg.stop <= cfg.start || cfg.start < 10000) { cfg.start = 6500000; cfg.stop = 7500000; }
  cfg.points = constrain(cfg.points, 11, VNA_MAXP);
}
static void saveCfgLater() { saveCfgPending = true; saveCfgAt = millis() + 2000; }
static void saveCfgNow() {
  prefs.begin("nanoadv", false);
  prefs.putUInt("start", cfg.start); prefs.putUInt("stop", cfg.stop);
  prefs.putInt("points", cfg.points); prefs.putInt("band", cfg.band);
  prefs.putBool("run", cfg.run);
  prefs.end();
  saveCfgPending = false;
}

static void setRange(uint32_t s, uint32_t e, int band) {
  if (s < 10000) s = 10000;
  if (e > 1500000000UL) e = 1500000000UL;
  if (e <= s + 1000) return;
  cfg.start = s; cfg.stop = e; cfg.band = band;
  cfgChanged = true;
  saveCfgLater();
}

// ============================================================================
//  schermo di stato (240 x 135) - ridisegnato solo quando cambia qualcosa
// ============================================================================
#define C_BG    0x0000
#define C_BAR   0x10A2
#define C_DIM   0x8C51
#define C_TXT   0xFFFF
#define C_OK    0x2E68
#define C_BAD   0xF9A6
#define C_AC    0xFEA0
#define C_AC2   0x06DF

static String scrKey;   // "firma" dell'ultimo disegno

static void fitText(const String &s, int x, int y, int maxW) {
  auto &d = M5Cardputer.Display;
  String t = s;
  while (t.length() > 1 && d.textWidth(t) > maxW) t.remove(t.length() - 1);
  if (t.length() < s.length() && t.length() > 2) { t.remove(t.length() - 1); t += "~"; }
  d.drawString(t, x, y);
}

static void drawScreen(bool force = false) {
  bool conn = vnaConnected;
  bool wifiUp = apMode || WiFi.status() == WL_CONNECTED;
  int clients = apMode ? WiFi.softAPgetStationNum() : -1;
  String ver = conn ? vnaVersion : String("");
  String key = String(conn) + "|" + ver + "|" + wifiUp + "|" + clients + "|" + netUrl + "|" + netSsid;
  if (!force && key == scrKey) return;
  scrKey = key;

  auto &d = M5Cardputer.Display;
  d.startWrite();
  d.fillScreen(C_BG);
  d.setTextDatum(top_left);

  // barra titolo
  d.fillRect(0, 0, 240, 18, C_BAR);
  d.setFont(&fonts::Font2);
  d.setTextColor(C_AC, C_BAR);
  d.drawString("nanoAdv", 4, 1);
  d.setTextColor(C_DIM, C_BAR);
  d.drawString(FW_VERSION "  IU1OLR", 66, 1);
  if (clients >= 0) {
    d.setTextDatum(top_right);
    d.setTextColor(C_TXT, C_BAR);
    d.drawString(String("client ") + clients, 236, 1);
    d.setTextDatum(top_left);
  }

  // stato NanoVNA
  d.fillCircle(11, 31, 6, conn ? C_OK : C_BAD);
  d.setTextColor(conn ? C_OK : C_BAD, C_BG);
  d.drawString(conn ? "NanoVNA collegato" : "NanoVNA non collegato", 24, 23);
  d.setTextColor(C_DIM, C_BG);
  fitText(conn ? (ver.length() ? ver : String("lettura versione...")) : String("collega via USB-C OTG"), 24, 40, 212);

  d.drawFastHLine(0, 58, 240, C_BAR);

  // rete e password
  d.setTextColor(C_DIM, C_BG);
  d.drawString(apMode ? "Rete" : "Rete casa", 4, 62);
  d.drawString("Password", 4, 80);
  d.setTextColor(wifiUp ? C_TXT : C_BAD, C_BG);
  fitText(wifiUp ? netSsid : netSsid + " (persa)", 78, 62, 158);
  d.setTextColor(C_TXT, C_BG);
  fitText(netPass.length() ? netPass : String("(nessuna)"), 78, 80, 158);

  // indirizzo pagina
  d.setTextColor(C_DIM, C_BG);
  d.drawString("Pagina web", 4, 98);
  d.setFont(&fonts::Font4);
  d.setTextColor(C_AC2, C_BG);
  fitText(netUrl, 4, 112 - 2, 236);
  d.setFont(&fonts::Font2);
  if (!apMode) {
    d.setTextColor(C_DIM, C_BG);
    d.setTextDatum(top_right);
    d.drawString(MDNS_NAME ".local", 236, 98);
    d.setTextDatum(top_left);
  }
  d.endWrite();
}

static void bootMsg(const String &s) {
  auto &d = M5Cardputer.Display;
  d.fillScreen(C_BG);
  d.setFont(&fonts::Font4);
  d.setTextColor(C_AC, C_BG);
  d.setTextDatum(middle_center);
  d.drawString("nanoAdv", 120, 45);
  d.setFont(&fonts::Font2);
  d.setTextColor(C_DIM, C_BG);
  d.drawString(FW_VERSION "  -  IU1OLR", 120, 70);
  d.setTextColor(C_TXT, C_BG);
  d.drawString(s, 120, 105);
  d.setTextDatum(top_left);
}

// ============================================================================
//  WiFi
// ============================================================================
static void wifiStart() {
  prefs.begin("nanoadv", true);
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.length()) {
    bootMsg("Collegamento a " + ssid + "...");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), pass.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      apMode  = false;
      netSsid = ssid; netPass = pass;
      netUrl  = "http://" + WiFi.localIP().toString();
      netInfo = WiFi.localIP().toString() + "  (" MDNS_NAME ".local)";
      return;
    }
    WiFi.disconnect(true);
  }
  apMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  netSsid = AP_SSID; netPass = AP_PASS;
  netUrl  = "http://" + WiFi.softAPIP().toString();
  netInfo = "WiFi " AP_SSID "  " + WiFi.softAPIP().toString();
}

// ============================================================================
//  server web (stesse API di nanoTab)
// ============================================================================
static String jsEsc(const String &s) {
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

static void hStatus() {
  String j = "{";
  j += "\"conn\":" + String(vnaConnected ? "true" : "false");
  j += ",\"ver\":\"" + jsEsc(vnaVersion) + "\"";
  j += ",\"msg\":\"" + jsEsc(vnaMsg) + "\"";
  j += ",\"run\":" + String(cfg.run ? "true" : "false");
  j += ",\"start\":" + String(cfg.start) + ",\"stop\":" + String(cfg.stop);
  j += ",\"points\":" + String(cfg.points) + ",\"band\":" + String(cfg.band);
  j += ",\"id\":" + String(swLast.id) + ",\"ms\":" + String(sweepMs);
  j += ",\"net\":\"" + jsEsc(netInfo) + "\"";
  j += ",\"kbd\":false";
  j += ",\"fw\":\"" FW_VERSION "\"}";
  server.send(200, "application/json", j);
}

static void hSweep() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  const Sweep &s = swLast;
  String c; c.reserve(2200);
  c = "{\"id\":" + String(s.id) + ",\"n\":" + String(s.n) + ",\"f\":[";
  char b[32];
  for (int i = 0; i < s.n; i++) {
    snprintf(b, sizeof(b), "%s%.0f", i ? "," : "", s.f[i]); c += b;
    if (c.length() > 2000) { server.sendContent(c); c = ""; }
  }
  c += "],\"re\":[";
  for (int i = 0; i < s.n; i++) {
    snprintf(b, sizeof(b), "%s%.6f", i ? "," : "", s.re[i]); c += b;
    if (c.length() > 2000) { server.sendContent(c); c = ""; }
  }
  c += "],\"im\":[";
  for (int i = 0; i < s.n; i++) {
    snprintf(b, sizeof(b), "%s%.6f", i ? "," : "", s.im[i]); c += b;
    if (c.length() > 2000) { server.sendContent(c); c = ""; }
  }
  c += "]}";
  server.sendContent(c);
  server.sendContent("");
}

static void hSet() {
  if (server.hasArg("points")) {
    int p = constrain(server.arg("points").toInt(), 11, VNA_MAXP);
    if (p != cfg.points) { cfg.points = p; cfgChanged = true; saveCfgLater(); }
  }
  if (server.hasArg("start") && server.hasArg("stop")) {
    int band = server.hasArg("band") ? server.arg("band").toInt() : -1;
    if (band >= NBANDS) band = -1;
    setRange(strtoul(server.arg("start").c_str(), nullptr, 10), strtoul(server.arg("stop").c_str(), nullptr, 10), band);
  }
  if (server.hasArg("run"))    { cfg.run = server.arg("run").toInt() != 0; saveCfgLater(); }
  if (server.hasArg("single")) singleReq = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

static void hCmd() {
  String c = server.arg("c"); c.trim();
  bool ok = c.length() && queueRaw(c);
  server.send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

static void hConsole() {
  uint32_t from = strtoul(server.arg("from").c_str(), nullptr, 10);
  uint32_t end = conBase + conBuf.length();
  if (from < conBase || from > end) from = conBase;
  String t = conBuf.substring(from - conBase);
  server.send(200, "application/json", "{\"t\":\"" + jsEsc(t) + "\",\"next\":" + String(end) + "}");
}

static void hWifiScan() {
  int n = WiFi.scanNetworks();
  String j = "[";
  for (int i = 0; i < n && i < 25; i++) {
    if (i) j += ",";
    j += "{\"ssid\":\"" + jsEsc(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  j += "]";
  WiFi.scanDelete();
  server.send(200, "application/json", j);
}

static void hWifi() {
  prefs.begin("nanoadv", false);
  if (server.hasArg("forget")) { prefs.remove("ssid"); prefs.remove("pass"); }
  else { prefs.putString("ssid", server.arg("ssid")); prefs.putString("pass", server.arg("pass")); }
  prefs.end();
  server.send(200, "application/json", "{\"ok\":true}");
  bootMsg("Riavvio...");
  delay(500);
  ESP.restart();
}

static void webBegin() {
  server.on("/", []() { server.send(200, "text/html", WEB_PAGE); });
  server.on("/api/status",   hStatus);
  server.on("/api/sweep",    hSweep);
  server.on("/api/set",      hSet);
  server.on("/api/cmd",      hCmd);
  server.on("/api/console",  hConsole);
  server.on("/api/wifiscan", hWifiScan);
  server.on("/api/wifi",     hWifi);
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.begin();
  MDNS.begin(MDNS_NAME);
  MDNS.addService("http", "tcp", 80);
}

// ============================================================================
void setup() {
  auto mc = M5.config();
  M5Cardputer.begin(mc, false);          // tastiera non usata
  // rotazione: si tiene quella impostata dalla libreria per il Cardputer ADV;
  // se per qualsiasi motivo lo schermo risultasse verticale, lo si porta in orizzontale
  if (M5Cardputer.Display.width() < M5Cardputer.Display.height())
    M5Cardputer.Display.setRotation((M5Cardputer.Display.getRotation() + 1) & 3);
  M5Cardputer.Display.setBrightness(120);
  bootMsg("Avvio...");

  loadCfg();
  bootMsg("Avvio USB host...");
  if (!usbBegin()) vnaMsg = "Errore avvio USB host";
  wifiStart();
  bootMsg("Server web...");
  webBegin();

  cfgChanged = true;
  drawScreen(true);
}

void loop() {
  M5Cardputer.update();
  vnaLoop();
  server.handleClient();
  if (saveCfgPending && (int32_t)(millis() - saveCfgAt) > 0) saveCfgNow();

  static uint32_t tScr = 0;
  if (millis() - tScr > 500) { tScr = millis(); drawScreen(); }
  delay(2);
}
