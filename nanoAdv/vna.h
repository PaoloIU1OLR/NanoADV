// ============================================================================
//  vna.h  -  nanoAdv  -  IU1OLR
//  USB host CDC-ACM + protocollo testuale NanoVNA (DiSlord e firmware 0.x)
//  Tutto il protocollo gira nel loop(); i callback USB riempiono solo rxSB.
// ============================================================================
#pragma once
#include "usb/usb_host.h"
#include "freertos/stream_buffer.h"

#define VNA_MAXP     1001     // punti massimi per sweep (a segmenti)
#define VNA_SEGP     101      // punti massimi per singolo comando scan (NanoVNA-H)

// ---------------- dati sweep ----------------
struct Sweep {
  uint32_t id = 0;
  int      n  = 0;
  double   f[VNA_MAXP];
  float    re[VNA_MAXP];
  float    im[VNA_MAXP];
};
static Sweep swWork, swLast;            // in costruzione / ultimo completo

// ---------------- configurazione ----------------
struct VnaCfg {
  uint32_t start = 6500000, stop = 7500000;
  int      points = 201;
  bool     run = true;
  int      band = 3;                    // indice preset, -1 = personalizzato
};
static VnaCfg cfg;
static volatile bool cfgChanged = true;
static bool singleReq = false;

// ---------------- stato pubblico ----------------
static volatile bool vnaConnected = false;
static String vnaVersion = "";
static bool   vnaLegacy  = false;       // firmware 0.x (scan senza dati)
static String vnaMsg     = "In attesa del NanoVNA";
static uint32_t sweepMs  = 0;           // durata ultimo sweep

// ---------------- console (comandi manuali) ----------------
static String   conBuf;                 // testo console
static uint32_t conBase = 0;            // offset assoluto del primo carattere
static void conAdd(const String &s) {
  conBuf += s; conBuf += '\n';
  if (conBuf.length() > 8000) {
    int cut = conBuf.length() - 6000;
    conBuf.remove(0, cut); conBase += cut;
  }
}
static String rawQueue[8];
static int rawHead = 0, rawTail = 0;
static bool queueRaw(const String &c) {
  int nx = (rawTail + 1) % 8;
  if (nx == rawHead) return false;
  rawQueue[rawTail] = c; rawTail = nx; return true;
}

// ============================================================================
//  USB host
// ============================================================================
static usb_host_client_handle_t uClient = nullptr;
static usb_device_handle_t      uDev    = nullptr;
static volatile uint8_t  uNewAddr = 0;
static volatile bool     uEvNew = false, uEvGone = false, uOutBusy = false;
static uint8_t  uEpIn = 0, uEpOut = 0, uIfData = 0xFF, uIfComm = 0;
static uint16_t uMpsIn = 64;
static usb_transfer_t *uIn = nullptr, *uOut = nullptr, *uCtrl = nullptr;
static StreamBufferHandle_t uRx;
static volatile bool uJustConnected = false, uJustGone = false;

static void uInCb(usb_transfer_t *t) {
  if (t->status == USB_TRANSFER_STATUS_COMPLETED && t->actual_num_bytes)
    xStreamBufferSend(uRx, t->data_buffer, t->actual_num_bytes, 0);
  if (vnaConnected && t->status != USB_TRANSFER_STATUS_NO_DEVICE &&
      t->status != USB_TRANSFER_STATUS_CANCELED)
    usb_host_transfer_submit(t);
}
static void uOutCb(usb_transfer_t *t)  { uOutBusy = false; }
static void uCtrlCb(usb_transfer_t *t) { }

static void uClientCb(const usb_host_client_event_msg_t *m, void *) {
  if (m->event == USB_HOST_CLIENT_EVENT_NEW_DEV) { uNewAddr = m->new_dev.address; uEvNew = true; }
  else if (m->event == USB_HOST_CLIENT_EVENT_DEV_GONE) uEvGone = true;
}

static void uOpen() {
  if (usb_host_device_open(uClient, uNewAddr, &uDev) != ESP_OK) { uDev = nullptr; return; }
  const usb_config_desc_t *cfgd;
  usb_host_get_active_config_descriptor(uDev, &cfgd);
  const uint8_t *p = (const uint8_t *)cfgd;
  int len = cfgd->wTotalLength, i = 0;
  uint8_t curClass = 0, curIf = 0xFF;
  uEpIn = uEpOut = 0; uIfData = 0xFF;
  while (i + 1 < len) {
    uint8_t bl = p[i], bt = p[i + 1];
    if (bl == 0) break;
    if (bt == 0x04) { curIf = p[i + 2]; curClass = p[i + 5]; if (curClass == 0x02) uIfComm = curIf; }
    else if (bt == 0x05 && curClass == 0x0A && (p[i + 3] & 3) == 2) {
      uint8_t a = p[i + 2];
      if (a & 0x80) { uEpIn = a; uMpsIn = p[i + 4] | (p[i + 5] << 8); } else uEpOut = a;
      uIfData = curIf;
    }
    i += bl;
  }
  if (!uEpIn || !uEpOut) { usb_host_device_close(uClient, uDev); uDev = nullptr; return; }

  esp_err_t ce = ESP_FAIL;
  for (int k = 0; k < 5 && ce != ESP_OK; k++) {
    ce = usb_host_interface_claim(uClient, uDev, uIfData, 0);
    if (ce != ESP_OK) vTaskDelay(pdMS_TO_TICKS(100));
  }
  if (ce != ESP_OK) { usb_host_device_close(uClient, uDev); uDev = nullptr; return; }

  usb_setup_packet_t *s = (usb_setup_packet_t *)uCtrl->data_buffer;   // DTR+RTS
  s->bmRequestType = 0x21; s->bRequest = 0x22; s->wValue = 3; s->wIndex = uIfComm; s->wLength = 0;
  uCtrl->num_bytes = sizeof(usb_setup_packet_t);
  uCtrl->device_handle = uDev; uCtrl->bEndpointAddress = 0; uCtrl->callback = uCtrlCb;
  usb_host_transfer_submit_control(uClient, uCtrl);

  uIn->device_handle  = uDev; uIn->bEndpointAddress  = uEpIn;  uIn->callback  = uInCb;
  uIn->num_bytes = (512 / uMpsIn) * uMpsIn;
  uOut->device_handle = uDev; uOut->bEndpointAddress = uEpOut; uOut->callback = uOutCb;

  uOutBusy = false;
  vnaConnected = true;
  usb_host_transfer_submit(uIn);
  uJustConnected = true;
}

static void uClose() {
  vnaConnected = false;
  if (uDev) {
    if (uIfData != 0xFF) usb_host_interface_release(uClient, uDev, uIfData);
    usb_host_device_close(uClient, uDev);
    uDev = nullptr;
  }
  uJustGone = true;
}

static void uHostTask(void *) {
  while (true) {
    uint32_t f;
    usb_host_lib_handle_events(portMAX_DELAY, &f);
    if (f & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
  }
}
static void uClientTask(void *) {
  while (true) {
    usb_host_client_handle_events(uClient, pdMS_TO_TICKS(10));
    if (uEvNew)  { uEvNew = false;  uOpen(); }
    if (uEvGone) { uEvGone = false; uClose(); }
  }
}

static bool usbBegin() {
  uRx = xStreamBufferCreate(8192, 1);
  usb_host_config_t hc = {};
  hc.skip_phy_setup = false;
  hc.intr_flags = ESP_INTR_FLAG_LEVEL1;
  if (usb_host_install(&hc) != ESP_OK) return false;
  xTaskCreatePinnedToCore(uHostTask, "usbhost", 4096, nullptr, 5, nullptr, 0);
  usb_host_client_config_t cc = {};
  cc.is_synchronous = false;
  cc.max_num_event_msg = 5;
  cc.async.client_event_callback = uClientCb;
  cc.async.callback_arg = nullptr;
  if (usb_host_client_register(&cc, &uClient) != ESP_OK) return false;
  usb_host_transfer_alloc(512, 0, &uIn);
  usb_host_transfer_alloc(256, 0, &uOut);
  usb_host_transfer_alloc(64,  0, &uCtrl);
  xTaskCreatePinnedToCore(uClientTask, "usbcli", 4096, nullptr, 5, nullptr, 0);
  return true;
}

static bool usbSend(const String &c) {
  if (!vnaConnected) return false;
  uint32_t t0 = millis();
  while (uOutBusy && millis() - t0 < 500) delay(1);
  if (uOutBusy) return false;
  size_t n = c.length();
  if (n > 250) n = 250;
  memcpy(uOut->data_buffer, c.c_str(), n);
  uOut->data_buffer[n] = '\r';
  uOut->num_bytes = n + 1;
  uOutBusy = true;
  if (usb_host_transfer_submit(uOut) != ESP_OK) { uOutBusy = false; return false; }
  return true;
}

// ============================================================================
//  Protocollo
// ============================================================================
enum Job { J_NONE, J_VERSION, J_INFO, J_RAW, J_SCAN, J_LSCAN, J_LFREQ, J_LDATA, J_PAUSE, J_SYNC };
static Job      job = J_NONE;
static String   jobCmd;
static uint32_t jobT0 = 0;
static bool     echoSkipped = false;
static String   rxLine;
static bool     needInit = false;
static uint32_t synStart = 0, synStop = 0;   // intervallo gia' impostato sullo schermo del NanoVNA

// sweep in corso
static bool     sweeping = false;
static int      segIdx = 0, nSeg = 0, segLen = 0;
static int      segA = 0, segN = 0;       // primo punto e numero punti del segmento
static int      segGot = 0, legFi = 0;
static double   legF[VNA_SEGP + 2];
static uint32_t sweepT0 = 0;

static double ptFreq(int i, int n) {
  if (n < 2) return cfg.start;
  return (double)cfg.start + ((double)cfg.stop - cfg.start) * i / (n - 1);
}

static void issue(Job j, const String &c) {
  if (!usbSend(c)) { vnaMsg = "Errore invio USB"; job = J_NONE; return; }
  job = j; jobCmd = c; jobT0 = millis(); echoSkipped = false;
}

static void startSegment() {
  segA = segIdx * segLen;
  segN = min(segLen, swWork.n - segA);
  int nReq = segN < 2 ? 2 : segN;
  uint32_t fa = (uint32_t)llround(ptFreq(segA, swWork.n));
  uint32_t fb = (uint32_t)llround(ptFreq(segA + nReq - 1, swWork.n));
  if (segN < 2) fb = fa + 1;
  segGot = 0; legFi = 0;
  char c[64];
  if (vnaLegacy) { snprintf(c, sizeof(c), "scan %lu %lu %d", (unsigned long)fa, (unsigned long)fb, nReq); issue(J_LSCAN, c); }
  else           { snprintf(c, sizeof(c), "scan %lu %lu %d 3", (unsigned long)fa, (unsigned long)fb, nReq); issue(J_SCAN, c); }
}

static void beginSweep() {
  int n = constrain(cfg.points, 11, VNA_MAXP);
  swWork.n = n;
  nSeg   = (n + VNA_SEGP - 1) / VNA_SEGP;
  segLen = (n + nSeg - 1) / nSeg;
  segIdx = 0;
  sweeping = true;
  sweepT0 = millis();
  for (int i = 0; i < n; i++) { swWork.f[i] = ptFreq(i, n); swWork.re[i] = 0; swWork.im[i] = 0; }
  startSegment();
}

static void storePoint(double f, float re, float im) {
  if (segGot >= segN) return;
  int i = segA + segGot;
  if (f > 0) swWork.f[i] = f;
  swWork.re[i] = re; swWork.im[i] = im;
  segGot++;
}

static void onSegmentDone() {
  segIdx++;
  if (segIdx < nSeg && !cfgChanged) { startSegment(); return; }
  sweeping = false;
  if (cfgChanged) return;                      // configurazione cambiata: si riparte
  uint32_t id = swLast.id + 1;
  memcpy(&swLast, &swWork, sizeof(Sweep));
  swLast.id = id;
  sweepMs = millis() - sweepT0;
  singleReq = false;
}

static void handleLine(String l) {
  l.trim();
  if (l.length() == 0) return;
  // finche' non arriva l'eco del comando, le righe non sono la sua risposta
  // (es. il saluto "NanoVNA Shell" che il NanoVNA manda appena collegato)
  if (job != J_NONE && !echoSkipped) {
    if (l == jobCmd || l.endsWith(jobCmd)) echoSkipped = true;
    else conAdd("< " + l);
    return;
  }
  double a, b, c;
  switch (job) {
    case J_VERSION:
      if (vnaVersion.length() == 0) vnaVersion = l;
      conAdd("< " + l);
      break;
    case J_SCAN:
      if (sscanf(l.c_str(), "%lf %lf %lf", &a, &b, &c) == 3) storePoint(a, b, c);
      else conAdd("< " + l);
      break;
    case J_LFREQ:
      if (sscanf(l.c_str(), "%lf", &a) == 1 && isdigit((unsigned char)l[0]) && legFi < VNA_SEGP + 2) legF[legFi++] = a;
      break;
    case J_LDATA:
      if (sscanf(l.c_str(), "%lf %lf", &a, &b) == 2) {
        double f = (segGot < legFi) ? legF[segGot] : 0;
        storePoint(f, a, b);
      }
      break;
    case J_LSCAN:
      if (l.startsWith("usage")) conAdd("< " + l);
      break;
    default:
      conAdd("< " + l);
  }
}

static void handlePrompt() {
  if (job != J_NONE && !echoSkipped) return;   // prompt non nostro (saluto iniziale o risposta vecchia)
  Job j = job;
  job = J_NONE;
  switch (j) {
    case J_VERSION: {
      String v = vnaVersion; v.toLowerCase();
      int k = 0; while (k < (int)v.length() && !isdigit((unsigned char)v[k])) k++;
      vnaLegacy = (k < (int)v.length() && v[k] == '0');
      vnaMsg = "NanoVNA " + vnaVersion + (vnaLegacy ? " (modo compatibile)" : "");
      issue(J_INFO, "info");
      break;
    }
    case J_SCAN:  onSegmentDone(); break;
    case J_LSCAN: issue(J_LFREQ, "frequencies"); break;
    case J_LFREQ: issue(J_LDATA, "data 0"); break;
    case J_LDATA: onSegmentDone(); break;
    default: break;
  }
}

// chiamata dal loop()
static void vnaLoop() {
  if (uJustConnected) {
    uJustConnected = false;
    xStreamBufferReset(uRx);
    rxLine = ""; job = J_NONE; sweeping = false;
    vnaVersion = ""; needInit = true;
    synStart = synStop = 0;
    vnaMsg = "NanoVNA collegato";
    conAdd("*** NanoVNA collegato");
  }
  if (uJustGone) {
    uJustGone = false;
    job = J_NONE; sweeping = false;
    vnaMsg = "NanoVNA scollegato";
    conAdd("*** NanoVNA scollegato");
  }

  uint8_t buf[512];
  size_t n;
  while ((n = xStreamBufferReceive(uRx, buf, sizeof(buf), 0)) > 0) {
    for (size_t i = 0; i < n; i++) {
      char ch = buf[i];
      if (ch == '\r') continue;
      if (ch == '\n') { handleLine(rxLine); rxLine = ""; continue; }
      rxLine += ch;
      if (rxLine.endsWith("ch> ")) {
        String pre = rxLine.substring(0, rxLine.length() - 4);
        rxLine = "";
        if (pre.length()) handleLine(pre);
        handlePrompt();
      }
    }
  }

  if (!vnaConnected) return;

  if (job != J_NONE) {
    if (millis() - jobT0 > 15000) {
      conAdd("*** timeout: " + jobCmd);
      vnaMsg = "Timeout dal NanoVNA";
      job = J_NONE; sweeping = false;
    }
    return;
  }

  // macchina libera: cosa fare adesso?
  if (needInit) {
    // lascia arrivare il saluto iniziale del NanoVNA e scartalo
    needInit = false;
    delay(800);
    xStreamBufferReset(uRx); rxLine = "";
    issue(J_VERSION, "version");
    return;
  }
  if (sweeping) return;                                   // (non dovrebbe capitare)
  if (rawHead != rawTail) {
    String c = rawQueue[rawHead]; rawHead = (rawHead + 1) % 8;
    conAdd("> " + c);
    issue(J_RAW, c);
    return;
  }
  // lo schermo del NanoVNA segue l'intervallo impostato (tocco, tastiera o pagina web)
  if (cfg.start != synStart || cfg.stop != synStop) {
    synStart = cfg.start; synStop = cfg.stop;
    char c[48];
    snprintf(c, sizeof(c), "sweep %lu %lu", (unsigned long)cfg.start, (unsigned long)cfg.stop);
    conAdd(String("> ") + c);
    issue(J_SYNC, c);
    return;
  }
  if (cfgChanged) { cfgChanged = false; }
  if (cfg.run || singleReq) beginSweep();
}
