// ============================================================================
//  calc.h  -  nanoAdv  -  IU1OLR
//  Calcoli su S11: SWR, impedenza, return loss, risonanza, larghezza di banda
// ============================================================================
#pragma once

static inline float swrOf(float re, float im) {
  float g = sqrtf(re * re + im * im);
  if (g >= 0.9999f) return 99.0f;
  float s = (1 + g) / (1 - g);
  return s > 99.0f ? 99.0f : s;
}
static inline void zOf(float re, float im, float &R, float &X) {
  float d = (1 - re) * (1 - re) + im * im;
  if (d < 1e-9f) { R = 9999; X = 0; return; }
  R = 50.0f * (1 - re * re - im * im) / d;
  X = 50.0f * (2 * im) / d;
}
static inline float rlOf(float re, float im) {
  float g = sqrtf(re * re + im * im);
  if (g < 1e-6f) return 99.0f;
  return -20.0f * log10f(g);
}

struct Analysis {
  bool   valid = false;
  int    iMin = 0;
  double fMin = 0;
  float  swrMin = 0, R = 0, X = 0, Z = 0, RL = 0;
  double bw2lo = 0, bw2hi = 0, bw15lo = 0, bw15hi = 0;
  bool   bw2 = false, bw15 = false;
};
static Analysis an;

// cerca i bordi a SWR = thr attorno a iMin con interpolazione lineare
static bool bwEdges(const Sweep &s, int iMin, float thr, double &lo, double &hi) {
  if (swrOf(s.re[iMin], s.im[iMin]) > thr) return false;
  int i = iMin;
  while (i > 0 && swrOf(s.re[i - 1], s.im[i - 1]) <= thr) i--;
  if (i == 0) lo = s.f[0];
  else {
    float a = swrOf(s.re[i - 1], s.im[i - 1]), b = swrOf(s.re[i], s.im[i]);
    double t = (a - thr) / (a - b + 1e-9);
    lo = s.f[i - 1] + (s.f[i] - s.f[i - 1]) * t;
  }
  i = iMin;
  while (i < s.n - 1 && swrOf(s.re[i + 1], s.im[i + 1]) <= thr) i++;
  if (i == s.n - 1) hi = s.f[s.n - 1];
  else {
    float a = swrOf(s.re[i], s.im[i]), b = swrOf(s.re[i + 1], s.im[i + 1]);
    double t = (thr - a) / (b - a + 1e-9);
    hi = s.f[i] + (s.f[i + 1] - s.f[i]) * t;
  }
  return true;
}

static void analyze(const Sweep &s) {
  an.valid = false;
  if (s.n < 2) return;
  int best = 0; float bs = 1e9;
  for (int i = 0; i < s.n; i++) {
    float v = swrOf(s.re[i], s.im[i]);
    if (v < bs) { bs = v; best = i; }
  }
  an.iMin = best; an.fMin = s.f[best]; an.swrMin = bs;
  zOf(s.re[best], s.im[best], an.R, an.X);
  an.Z  = sqrtf(an.R * an.R + an.X * an.X);
  an.RL = rlOf(s.re[best], s.im[best]);
  an.bw2  = bwEdges(s, best, 2.0f, an.bw2lo, an.bw2hi);
  an.bw15 = bwEdges(s, best, 1.5f, an.bw15lo, an.bw15hi);
  an.valid = true;
}

// ---------------- preset di banda ----------------
struct Band { const char *name; uint32_t lo, hi; };
static const Band BANDS[] = {
  {"160m",   1810000,   2000000},
  {"80m",    3500000,   3800000},
  {"60m",    5351500,   5366500},
  {"40m",    7000000,   7200000},
  {"30m",   10100000,  10150000},
  {"20m",   14000000,  14350000},
  {"17m",   18068000,  18168000},
  {"15m",   21000000,  21450000},
  {"12m",   24890000,  24990000},
  {"10m",   28000000,  29700000},
  {"6m",    50000000,  52000000},
  {"2m",   144000000, 146000000},
  {"70cm", 430000000, 440000000},
  {"HF",     1000000,  30000000},
};
static const int NBANDS = sizeof(BANDS) / sizeof(BANDS[0]);

// span mostrato: banda allargata del 50% per lato (per vedere la risonanza anche fuori banda)
static void bandSpan(int b, uint32_t &start, uint32_t &stop) {
  const Band &B = BANDS[b];
  if (!strcmp(B.name, "HF")) { start = B.lo; stop = B.hi; return; }
  uint32_t w = B.hi - B.lo;
  uint32_t ext = w / 2;
  if (ext < 100000) ext = 100000;             // almeno +-100 kHz
  start = (B.lo > ext + 50000) ? B.lo - ext : 50000;
  stop  = B.hi + ext;
}
