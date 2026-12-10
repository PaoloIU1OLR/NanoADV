// ============================================================================
//  ui.h  -  nanoAdv  -  IU1OLR
//  Schermo del Cardputer ADV (240 x 135):
//    - schermata di avvio colorata
//    - schermata di stato (NanoVNA, rete, password, indirizzo)
//    - pagina impostazioni (nome e password della rete nanoAdv, bip SWR, volume)
//    - segnale acustico "sensore di parcheggio" sull'SWR minimo
//  Tasti sulla schermata di stato:  S / OK = impostazioni   B = bip on/off
// ============================================================================
#pragma once

#define AP_SSID_DEF "nanoAdv"
#define AP_PASS_DEF "nanovna73"

// colori (RGB565)
#define C_BG    0x0000
#define C_BAR   0x10A2
#define C_DIM   0x8C51
#define C_TXT   0xFFFF
#define C_OK    0x2E68
#define C_BAD   0xF9A6
#define C_AC    0xFEA0
#define C_AC2   0x06DF
#define C_SEL   0x1A6E

// impostazioni salvate
static String  apSsid = AP_SSID_DEF, apPass = AP_PASS_DEF;
static bool    beepOn  = false;
static uint8_t beepVol = 6;           // 1..10
static uint8_t beepFrom = 30;         // SWR x10: sotto questo valore iniziano i bip (default 3.0)
static uint8_t beepCont = 12;         // SWR x10: sotto questo valore suono continuo (default 1.2)

// stato schermo (definiti nel .ino)
extern bool   apMode;
extern String netSsid, netPass, netUrl;

enum UiMode { UI_STATUS, UI_SETTINGS };
static UiMode uiMode = UI_STATUS;
static String scrKey;

static void loadUiPrefs(Preferences &p) {
  apSsid  = p.getString("apssid", AP_SSID_DEF);
  apPass  = p.getString("appass", AP_PASS_DEF);
  beepOn  = p.getBool("beep", false);
  beepVol = constrain(p.getUChar("vol", 6), 1, 10);
  beepFrom = constrain(p.getUChar("bfrom", 30), 15, 99);
  beepCont = constrain(p.getUChar("bcont", 12), 10, beepFrom - 1);
  if (apSsid.length() == 0) apSsid = AP_SSID_DEF;
}

// ----------------------------------------------------------------------------
//  utilita' di disegno
// ----------------------------------------------------------------------------
static void fitText(const String &s, int x, int y, int maxW) {
  auto &d = M5Cardputer.Display;
  String t = s;
  while (t.length() > 1 && d.textWidth(t) > maxW) t.remove(t.length() - 1);
  if (t.length() < s.length() && t.length() > 2) { t.remove(t.length() - 1); t += "~"; }
  d.drawString(t, x, y);
}

static uint16_t hue565(float h) {          // h 0..1 -> colore saturo
  float r, g, b; int i = (int)(h * 6) % 6; float f = h * 6 - (int)(h * 6);
  switch (i) {
    case 0: r = 1; g = f; b = 0; break;     case 1: r = 1 - f; g = 1; b = 0; break;
    case 2: r = 0; g = 1; b = f; break;     case 3: r = 0; g = 1 - f; b = 1; break;
    case 4: r = f; g = 0; b = 1; break;     default: r = 1; g = 0; b = 1 - f; break;
  }
  return M5Cardputer.Display.color565(r * 255, g * 255, b * 255);
}

// ----------------------------------------------------------------------------
//  schermata di avvio
// ----------------------------------------------------------------------------
static void splashDraw() {
  auto &d = M5Cardputer.Display;
  d.startWrite();
  d.fillScreen(0x0006);
  // fasce arcobaleno sopra e sotto
  for (int x = 0; x < 240; x++) {
    uint16_t c = hue565(x / 240.0f);
    d.drawFastVLine(x, 0, 4, c);
    d.drawFastVLine(x, 131, 4, c);
  }
  // curva SWR stilizzata (valle di risonanza)
  int py = -1;
  for (int x = 6; x < 234; x++) {
    float u = (x - 120) / 26.0f;
    int y = 104 - (int)(22 * expf(-u * u));
    y = 82 + (104 - y);                     // valle verso il basso
    if (py >= 0) d.drawLine(x - 1, py, x, y, hue565(0.13f + 0.5f * (x / 240.0f)));
    py = y;
  }
  // titolo "NanoADV" lettera per lettera
  d.setFont(&fonts::FreeSansBold18pt7b);
  d.setTextDatum(top_left);
  const char *title = "NanoADV";
  const uint16_t cols[] = {0xFEA0, 0xFD20, 0xFB4B, 0xF81F, 0x07FF, 0x06DF, 0x2E68};
  int w = d.textWidth(title), x = (240 - w) / 2;
  for (int i = 0; title[i]; i++) {
    char ch[2] = {title[i], 0};
    d.setTextColor(0x0000);
    d.drawString(ch, x + 2, 12);           // ombra
    d.setTextColor(cols[i]);
    d.drawString(ch, x, 10);
    x += d.textWidth(ch);
  }
  d.setTextDatum(top_center);
  d.setFont(&fonts::FreeSansBold9pt7b);
  d.setTextColor(C_AC2);
  d.drawString("remote NanoVNA", 120, 46);
  d.setFont(&fonts::Font2);
  d.setTextColor(C_DIM);
  d.drawString("de", 88, 68);
  d.setFont(&fonts::FreeSansBold9pt7b);
  d.setTextColor(C_AC);
  d.drawString("IU1OLR", 136, 66);
  d.setTextDatum(top_left);
  d.endWrite();
}

static void splashStatus(const String &s, uint16_t col = C_TXT) {
  auto &d = M5Cardputer.Display;
  d.fillRect(0, 112, 240, 18, 0x0006);
  d.setFont(&fonts::Font2);
  d.setTextDatum(top_center);
  d.setTextColor(col, 0x0006);
  d.drawString(s, 120, 114);
  d.setTextDatum(top_left);
}

static void msgScreen(const String &s) {   // messaggio a tutto schermo (riavvio ecc.)
  splashDraw();
  splashStatus(s);
}

// ----------------------------------------------------------------------------
//  segnale acustico SWR (tipo sensore di parcheggio)
//    SWR >= inizio          : silenzio
//    inizio .. continuo     : bip sempre piu' fitti e acuti
//    SWR < continuo         : suono continuo
//    (soglie impostabili, predefinite 3.0 e 1.2)
// ----------------------------------------------------------------------------
static float    bSwr = 99;
static uint32_t bSwrAt = 0, bLastId = 0, bLastBeep = 0;
static bool     bCont = false;

static void beepApplyVolume() { M5Cardputer.Speaker.setVolume(beepVol * 25); }

static void beepTest() {
  beepApplyVolume();
  M5Cardputer.Speaker.tone(1400, 80);
}

static void beepTick() {
  if (swLast.id != bLastId) {               // nuovo sweep: SWR minimo
    bLastId = swLast.id;
    float m = 99;
    for (int i = 0; i < swLast.n; i++) { float v = swrOf(swLast.re[i], swLast.im[i]); if (v < m) m = v; }
    bSwr = m; bSwrAt = millis();
  }
  bool active = beepOn && uiMode == UI_STATUS && vnaConnected &&
                (millis() - bSwrAt) < 3000 && bSwr < beepFrom / 10.0f;
  if (!active) {
    if (bCont) { M5Cardputer.Speaker.stop(); bCont = false; }
    return;
  }
  float sFrom = beepFrom / 10.0f, sCont = beepCont / 10.0f;
  if (bSwr < sCont) {                       // accordato: suono continuo
    if (!bCont) { M5Cardputer.Speaker.tone(1900, UINT32_MAX); bCont = true; }
    return;
  }
  if (bCont) { M5Cardputer.Speaker.stop(); bCont = false; }
  float t = (sFrom - bSwr) / (sFrom - sCont);   // 0 = soglia inizio, 1 = soglia continuo
  t = constrain(t, 0.0f, 1.0f);
  uint32_t period = 70 + (uint32_t)(830.0f * powf(1.0f - t, 1.6f));   // 900 ms .. 70 ms
  float pitch = 900 + 900 * t;                                         // 900 .. 1800 Hz
  if (millis() - bLastBeep >= period) {
    bLastBeep = millis();
    M5Cardputer.Speaker.tone(pitch, period > 120 ? 60 : period / 2);
  }
}

// ----------------------------------------------------------------------------
//  schermata di stato
// ----------------------------------------------------------------------------
static void drawStatus(bool force = false) {
  bool conn = vnaConnected;
  bool wifiUp = apMode || WiFi.status() == WL_CONNECTED;
  int clients = apMode ? WiFi.softAPgetStationNum() : -1;
  String ver = conn ? vnaVersion : String("");
  String key = String(conn) + "|" + ver + "|" + wifiUp + "|" + clients + "|" + netUrl + "|" + netSsid + "|" + netPass + "|" + beepOn;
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
  d.drawString(FW_VERSION, 62, 1);
  d.setTextColor(beepOn ? C_OK : C_DIM, C_BAR);
  d.drawString(beepOn ? "BIP" : "bip", 104, 1);
  d.setTextColor(C_DIM, C_BAR);
  d.drawString("S:menu", 134, 1);
  if (clients >= 0) {
    d.setTextDatum(top_right);
    d.setTextColor(C_TXT, C_BAR);
    d.drawString(String("c") + clients, 236, 1);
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
  fitText(netUrl, 4, 110, 236);
  d.setFont(&fonts::Font2);
  if (!apMode) {
    d.setTextColor(C_DIM, C_BG);
    d.setTextDatum(top_right);
    d.drawString("nanoadv.local", 236, 98);
    d.setTextDatum(top_left);
  }
  d.endWrite();
}

// ----------------------------------------------------------------------------
//  pagina impostazioni
// ----------------------------------------------------------------------------
enum { S_SSID, S_PASS, S_BEEP, S_FROM, S_CONT, S_VOL, S_SAVE, S_DEF, S_N };
#define S_ROWS 6                            // righe visibili (le altre scorrono)
static int    sSel = 0, sTop = 0;
static bool   sEdit = false;
static String sSsid, sPass, sBuf, sNote;
static uint16_t sNoteCol = C_DIM;

static void settingsOpen() {
  uiMode = UI_SETTINGS;
  sSel = 0; sTop = 0; sEdit = false;
  sSsid = apSsid; sPass = apPass;
  sNote = "";
  if (bCont) { M5Cardputer.Speaker.stop(); bCont = false; }
}

static void settingsDraw() {
  auto &d = M5Cardputer.Display;
  d.startWrite();
  d.fillScreen(C_BG);
  d.setFont(&fonts::Font2);
  d.setTextDatum(top_left);
  d.fillRect(0, 0, 240, 18, C_BAR);
  d.setTextColor(C_AC, C_BAR);
  d.drawString("Impostazioni", 4, 1);
  d.setTextColor(C_DIM, C_BAR);
  d.setTextDatum(top_right);
  d.drawString("rete nanoAdv / bip", 236, 1);
  d.setTextDatum(top_left);

  const char *lab[S_N] = {"Nome rete", "Password", "Bip SWR", "Bip sotto", "Continuo", "Volume", "Salva", "Predefiniti"};
  if (sSel < sTop) sTop = sSel;
  if (sSel >= sTop + S_ROWS) sTop = sSel - S_ROWS + 1;
  for (int i = sTop; i < S_N && i < sTop + S_ROWS; i++) {
    int y = 20 + (i - sTop) * 16;
    bool sel = (i == sSel);
    if (sel) d.fillRect(0, y - 1, 240, 16, C_SEL);
    uint16_t bg = sel ? C_SEL : C_BG;
    d.setTextColor(sel ? C_TXT : C_DIM, bg);
    d.drawString(lab[i], 6, y);
    String v; uint16_t vc = C_TXT;
    switch (i) {
      case S_SSID: v = (sEdit && sel) ? sBuf + "_" : sSsid; vc = (sEdit && sel) ? C_AC : C_TXT; break;
      case S_PASS: v = (sEdit && sel) ? sBuf + "_" : (sPass.length() ? sPass : String("(rete aperta)")); vc = (sEdit && sel) ? C_AC : C_TXT; break;
      case S_BEEP: v = beepOn ? "ACCESO" : "spento"; vc = beepOn ? C_OK : C_DIM; break;
      case S_FROM: v = "< SWR " + String(beepFrom / 10.0f, 1) + " >"; vc = C_AC2; break;
      case S_CONT: v = "< SWR " + String(beepCont / 10.0f, 1) + " >"; vc = C_AC2; break;
      case S_VOL:  v = "< " + String(beepVol) + " / 10 >"; break;
      case S_SAVE: v = (sSsid != apSsid || sPass != apPass) ? "e riavvia" : ""; vc = C_AC; break;
      case S_DEF:  v = "rete e soglie bip"; vc = C_DIM; break;
    }
    d.setTextColor(vc, bg);
    fitText(v, 88, y, 148);
  }
  // indicatore di scorrimento
  if (sTop > 0)               d.fillTriangle(232, 22, 236, 22, 234, 19, C_DIM);
  if (sTop + S_ROWS < S_N)    d.fillTriangle(232, 110, 236, 110, 234, 113, C_DIM);
  // riga di aiuto / messaggi
  d.fillRect(0, 118, 240, 17, C_BAR);
  d.setTextColor(sNote.length() ? sNoteCol : C_DIM, C_BAR);
  String help = sEdit ? "scrivi   DEL cancella   OK conferma   ` annulla"
                      : "; . scegli   OK cambia   , / valore   ` esci";
  fitText(sNote.length() ? sNote : help, 4, 119, 232);
  d.endWrite();
}

static void settingsSave();   // nel .ino (scrive le Preferences e riavvia se serve)

static void settingsKey(const Keyboard_Class::KeysState &k) {
  sNote = "";
  if (sEdit) {
    if (k.enter) {
      if (sSel == S_SSID) {
        sBuf.trim();
        if (sBuf.length() < 1 || sBuf.length() > 31) { sNote = "Nome rete: da 1 a 31 caratteri"; sNoteCol = C_BAD; settingsDraw(); return; }
        sSsid = sBuf;
      } else {
        if (sBuf.length() > 0 && (sBuf.length() < 8 || sBuf.length() > 63)) { sNote = "Password: 8-63 caratteri o vuota"; sNoteCol = C_BAD; settingsDraw(); return; }
        sPass = sBuf;
      }
      sEdit = false;
    } else if (k.del) {
      if (sBuf.length()) sBuf.remove(sBuf.length() - 1);
    } else {
      for (char c : k.word) {
        if (c == '`') { sEdit = false; break; }
        if (c >= 32 && c < 127 && sBuf.length() < (sSel == S_SSID ? 31u : 63u)) sBuf += c;
      }
    }
    settingsDraw();
    return;
  }

  for (char c : k.word) {
    if (c == ';') sSel = (sSel + S_N - 1) % S_N;
    else if (c == '.') sSel = (sSel + 1) % S_N;
    else if (c == ',' || c == '/') {
      int d = (c == '/') ? 1 : -1;
      if (sSel == S_VOL)  { beepVol = constrain(beepVol + d, 1, 10); beepTest(); }
      if (sSel == S_FROM) { beepFrom = constrain(beepFrom + d, 15, 99); if (beepCont >= beepFrom) beepCont = beepFrom - 1; }
      if (sSel == S_CONT) { beepCont = constrain(beepCont + d, 10, beepFrom - 1); }
    }
    else if (c == '`') {                    // esci: bip/soglie/volume restano salvati, nome/password no
      sSsid = apSsid; sPass = apPass;
      settingsSave();
      return;
    }
  }
  if (k.enter) {
    switch (sSel) {
      case S_SSID: sEdit = true; sBuf = sSsid; break;
      case S_PASS: sEdit = true; sBuf = sPass; break;
      case S_BEEP: beepOn = !beepOn; if (beepOn) beepTest(); break;
      case S_VOL:  beepVol = beepVol % 10 + 1; beepTest(); break;
      case S_FROM: beepFrom = beepFrom >= 99 ? 15 : beepFrom + 1; if (beepCont >= beepFrom) beepCont = beepFrom - 1; break;
      case S_CONT: beepCont = beepCont + 1 >= beepFrom ? 10 : beepCont + 1; break;
      case S_DEF:  sSsid = AP_SSID_DEF; sPass = AP_PASS_DEF; beepFrom = 30; beepCont = 12;
                   sNote = "Predefiniti pronti: scegli Salva"; sNoteCol = C_AC; break;
      case S_SAVE: settingsSave(); return;
    }
  }
  settingsDraw();
}

// ----------------------------------------------------------------------------
//  tastiera: da chiamare nel loop dopo M5Cardputer.update()
// ----------------------------------------------------------------------------
static void uiKeyboard() {
  if (!M5Cardputer.Keyboard.isChange() || !M5Cardputer.Keyboard.isPressed()) return;
  Keyboard_Class::KeysState k = M5Cardputer.Keyboard.keysState();
  if (uiMode == UI_SETTINGS) { settingsKey(k); return; }
  bool open = k.enter;
  for (char c : k.word) {
    if (c == 's' || c == 'S') open = true;
    else if (c == 'b' || c == 'B') {
      beepOn = !beepOn;
      settingsSave();                       // salva solo bip/volume (nessun riavvio)
      if (beepOn) beepTest();
      scrKey = "";
    }
  }
  if (open) { settingsOpen(); settingsDraw(); }
}
