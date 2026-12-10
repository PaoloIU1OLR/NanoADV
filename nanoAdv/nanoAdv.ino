/*
  nanoAdv v0.5  -  IU1OLR
  NanoVNA-H comandato dal M5Stack Cardputer ADV via USB-C (OTG),
  gestito interamente dalla pagina web (smartphone / tablet / PC).
  Lo schermo del Cardputer mostra: stato NanoVNA, rete, password, indirizzo.

  Versione "gemella" di nanoTab (Tab5): stesso protocollo (vna.h) e stessa pagina web (web.h).

  File del progetto:
    nanoAdv.ino  avvio, WiFi, server web
    ui.h         schermata di avvio, schermata di stato, impostazioni, bip SWR
    vna.h        USB host + protocollo NanoVNA (sweep a segmenti fino a 1001 punti)
    calc.h       SWR, impedenza, return loss, preset di banda
    web.h        pagina web

  Tasti sul Cardputer:
    S oppure OK  pagina impostazioni (nome e password della rete nanoAdv, bip SWR, volume)
    B            bip SWR acceso / spento
                 (soglie impostabili: bip da SWR 3.0, continuo sotto 1.2)

  Arduino IDE: scheda M5Cardputer (core M5Stack 3.3.x), partizione Huge APP 3 MB,
  USB CDC On Boot "Disabled", USB Mode "USB-OTG (TinyUSB)".
  Librerie: M5Cardputer (M5Unified / M5GFX).

  Collegamento: cavo/adattatore USB-C OTG dal Cardputer al NanoVNA-H.
  Il NanoVNA va acceso con la sua batteria (il Cardputer non lo alimenta).

  WiFi: al primo avvio crea la rete "nanoAdv" (password nanovna73), modificabili
  dalle impostazioni; collegati e apri http://192.168.4.1 . Dalla pagina web
  ("WiFi") puoi inserire la rete di casa: se non risponde entro 15 s
  torna da solo alla rete del Cardputer.
*/

#define FW_VERSION "v0.5"

#include <M5Cardputer.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

#include "vna.h"
#include "calc.h"
#include "web.h"

#define MDNS_NAME "nanoadv"

static WebServer   server(80);
static Preferences prefs;
static bool        saveCfgPending = false;
static uint32_t    saveCfgAt = 0;
bool   apMode = false;
String netSsid, netPass, netUrl;
static String netInfo;

#include "ui.h"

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
  loadUiPrefs(prefs);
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

// chiamata dalla pagina impostazioni (Salva) e dal tasto B
static void settingsSave() {
  bool netChanged = (uiMode == UI_SETTINGS) && (sSsid != apSsid || sPass != apPass);
  prefs.begin("nanoadv", false);
  prefs.putBool("beep", beepOn);
  prefs.putUChar("vol", beepVol);
  prefs.putUChar("bfrom", beepFrom);
  prefs.putUChar("bcont", beepCont);
  if (netChanged) { prefs.putString("apssid", sSsid); prefs.putString("appass", sPass); }
  prefs.end();
  beepApplyVolume();
  if (netChanged) {
    if (saveCfgPending) saveCfgNow();
    msgScreen("Salvato - riavvio...");
    delay(800);
    ESP.restart();
  }
  if (uiMode == UI_SETTINGS) { uiMode = UI_STATUS; scrKey = ""; }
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
//  WiFi
// ============================================================================
static void wifiStart() {
  prefs.begin("nanoadv", true);
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.length()) {
    splashStatus("Collegamento a " + ssid + "...");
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
    splashStatus("Rete di casa non trovata", C_BAD);
    delay(600);
  }
  apMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid.c_str(), apPass.length() ? apPass.c_str() : nullptr);
  netSsid = apSsid; netPass = apPass;
  netUrl  = "http://" + WiFi.softAPIP().toString();
  netInfo = "WiFi " + apSsid + "  " + WiFi.softAPIP().toString();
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
  msgScreen("Riavvio...");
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
  M5Cardputer.begin(mc, true);           // tastiera attiva (impostazioni, bip)
  // rotazione: si tiene quella impostata dalla libreria per il Cardputer ADV;
  // se per qualsiasi motivo lo schermo risultasse verticale, lo si porta in orizzontale
  if (M5Cardputer.Display.width() < M5Cardputer.Display.height())
    M5Cardputer.Display.setRotation((M5Cardputer.Display.getRotation() + 1) & 3);
  M5Cardputer.Display.setBrightness(120);
  uint32_t tSplash = millis();
  splashDraw();
  splashStatus("Avvio...");

  loadCfg();
  beepApplyVolume();
  splashStatus("Avvio USB host...");
  if (!usbBegin()) vnaMsg = "Errore avvio USB host";
  wifiStart();
  splashStatus("Server web...");
  webBegin();

  splashStatus("S impostazioni   -   B bip SWR", C_AC);
  while (millis() - tSplash < 2500) delay(20);

  cfgChanged = true;
  drawStatus(true);
}

void loop() {
  M5Cardputer.update();
  uiKeyboard();
  vnaLoop();
  server.handleClient();
  beepTick();
  if (saveCfgPending && (int32_t)(millis() - saveCfgAt) > 0) saveCfgNow();

  static uint32_t tScr = 0;
  if (uiMode == UI_STATUS && millis() - tScr > 500) { tScr = millis(); drawStatus(); }
  delay(2);
}
