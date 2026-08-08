// audio.cpp — saf sinyal isleme (M5 icermez, host'ta derlenir/test edilir)
#include "audio.h"
#include <math.h>

void SoundLab::begin() { st = SoundState(); prevPeak = 0; lastClap = 0; everClapped = false; }

void SoundLab::process(const int16_t* buf, size_t n, uint32_t now) {
  if (n == 0) return;

  // 1) DC bileseni (ortalama) cikar
  long sum = 0;
  for (size_t i = 0; i < n; i++) sum += buf[i];
  int mean = (int)(sum / (long)n);

  // 2) tepe + RMS (tek gecis, dusuk CPU)
  long sumSq = 0; int peak = 0;
  for (size_t i = 0; i < n; i++) {
    int v = buf[i] - mean;
    int a = v < 0 ? -v : v;
    if (a > peak) peak = a;
    sumSq += (long)v * v;
  }
  int rms = (int)sqrt((double)sumSq / (double)n);

  float raw = rms / fullScaleRms;
  if (raw > 1) raw = 1;
  if (raw < 0) raw = 0;
  st.rawLevel = raw; st.rms = rms; st.peak = peak;

  // 3) yumusatma: hizli cikis, yavas inis (VU olcer hissi)
  float k = (raw > st.level) ? 0.60f : 0.15f;
  st.level += (raw - st.level) * k;

  // 4) yuksek / orta / sessiz
  if      (st.level >= loudLevel)  st.band = 2;
  else if (st.level <= quietLevel) st.band = 0;
  else                             st.band = 1;

  // 5) alkis: sessizlikten gelen keskin tepe + 250ms refraktor
  st.clap = false;
  if (peak > clapPeak && prevPeak < (clapPeak / 2) && (!everClapped || (now - lastClap) > 250)) {
    st.clap = true;
    lastClap = now;
    everClapped = true;
  }
  prevPeak = peak;

  // 6) dalga formu: n ornegi WAVE_W kutuya asalt (isaretli)
  size_t step = n / WAVE_W; if (step == 0) step = 1;
  for (int i = 0; i < WAVE_W; i++) {
    size_t idx = (size_t)i * step; if (idx >= n) idx = n - 1;
    st.wave[i] = (int16_t)(buf[idx] - mean);
  }
}