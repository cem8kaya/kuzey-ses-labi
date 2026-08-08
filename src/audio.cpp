// audio.cpp — saf sinyal isleme (M5 icermez, host'ta derlenir/test edilir)
#include "audio.h"
#include <math.h>

void SoundLab::begin() {
  st = SoundState();
  prevPeak = 0; lastClap = 0; everClapped = false;
  lvlWinN = 0; lvlWinI = 0;
  holdStartMs = 0; holding = false;
  noiseFloor = 0;
  resetCalibration();
}

void SoundLab::resetCalibration() { calSum = 0; calSumSq = 0; calN = 0; }
void SoundLab::feedCalibration(int rms) {
  calSum += rms; calSumSq += (long long)rms * rms; calN++;
}

CalResult SoundLab::applyCalibration() {
  CalResult r;
  if (calN <= 0) { r.quietLevel = cfg.quietLevel; r.fullScaleRms = cfg.fullScaleRms; return r; }
  float mean = (float)calSum / (float)calN;
  float var  = (float)((double)calSumSq / (double)calN - (double)mean * mean);
  if (var < 0) var = 0;
  float sd   = sqrtf(var);
  float noiseRms = mean + cfg.calNoiseK * sd;           // gurultu tabani (RMS)

  // yuksek ses gurultu tabaninin ~headroom kati kadar ustunde olsun
  float fs = noiseRms * cfg.calHeadroom;
  if (fs < 800.0f) fs = 800.0f;                          // asiri sessiz odada taban
  cfg.fullScaleRms = fs;

  // sessizlik esigi: gurultunun hemen ustu (level cinsinden), makul araliga kirp
  float q = noiseRms / fs + 0.02f;
  if (q < 0.08f) q = 0.08f;
  if (q > 0.40f) q = 0.40f;
  cfg.quietLevel = q;
  if (cfg.loudLevel < q + 0.20f) cfg.loudLevel = q + 0.20f;  // bantlar carismasin

  r.ambientRms   = (int)(mean + 0.5f);
  r.quietLevel   = cfg.quietLevel;
  r.fullScaleRms = cfg.fullScaleRms;
  r.noisy        = mean > (float)cfg.roomNoisyRms;
  return r;
}

void SoundLab::process(const int16_t* buf, size_t n, uint32_t now) {
  if (n == 0) return;

  // 1) DC bileseni (ortalama) cikar
  long sum = 0;
  for (size_t i = 0; i < n; i++) sum += buf[i];
  int mean = (int)(sum / (long)n);

  // Goertzel bin durumlari
  float coeff[NB], s1[NB], s2[NB];
  for (int b = 0; b < NB; b++) {
    float w = 2.0f * (float)M_PI * cfg.bandHz[b] / (float)SAMPLE_RATE;
    coeff[b] = 2.0f * cosf(w);
    s1[b] = 0; s2[b] = 0;
  }

  // 2) tek gecis: tepe + RMS + sifir-gecis (ZCR) + Goertzel besleme
  long sumSq = 0; int peak = 0;
  int zc = 0; int lastSign = 0;
  const int gate = 40;   // sifir-gecis olu bant: kucuk gurultu gecis saymasin
  for (size_t i = 0; i < n; i++) {
    int v = buf[i] - mean;
    int a = v < 0 ? -v : v;
    if (a > peak) peak = a;
    sumSq += (long)v * v;

    // sifir-gecis (histerezisli isaret)
    if (v > gate) {
      if (lastSign < 0) zc++;
      lastSign = 1;
    } else if (v < -gate) {
      if (lastSign > 0) zc++;
      lastSign = -1;
    }

    // Goertzel adimi (her bin)
    float fv = (float)v;
    for (int b = 0; b < NB; b++) {
      float s = fv + coeff[b] * s1[b] - s2[b];
      s2[b] = s1[b]; s1[b] = s;
    }
  }
  int rms = (int)sqrt((double)sumSq / (double)n);

  float raw = rms / cfg.fullScaleRms;
  if (raw > 1) raw = 1;
  if (raw < 0) raw = 0;
  st.rawLevel = raw; st.rms = rms; st.peak = peak;

  // 3) yumusatma: hizli cikis, yavas inis (VU olcer hissi)
  float k = (raw > st.level) ? 0.60f : 0.15f;
  st.level += (raw - st.level) * k;

  // 4) yuksek / orta / sessiz
  if      (st.level >= cfg.loudLevel)  st.band = 2;
  else if (st.level <= cfg.quietLevel) st.band = 0;
  else                                 st.band = 1;

  // 4b) gurultu tabani izleyici (sessizken yavas EMA) — bilgi amacli
  if (st.band == 0) noiseFloor += ((float)rms - noiseFloor) * 0.05f;

  // 5) alkis/onset: sessizlikten gelen keskin tepe + refraktor
  st.clap = false;
  if (peak > cfg.clapPeak && prevPeak < (cfg.clapPeak / 2) &&
      (!everClapped || (now - lastClap) > cfg.clapRefractMs)) {
    st.clap = true;
    lastClap = now;
    everClapped = true;
    st.lastOnsetMs = now;
  }
  st.onset = st.clap;
  prevPeak = peak;

  // 6) perde (ZCR ile kaba frekans) — yalnizca yeterince yuksekken
  if (st.level >= cfg.pitchMinLevel && zc > 0) {
    // f = gecis_sayisi * fs / (2*N)
    st.pitchHz = (float)zc * (float)SAMPLE_RATE / (2.0f * (float)n);
  } else {
    st.pitchHz = 0;
  }
  // pitchBand histerezisli (yalnizca gecerli olcumde guncelle)
  if (st.pitchHz > 0) {
    float lo = cfg.pitchLoHz, hi = cfg.pitchHiHz, hy = cfg.pitchHystHz;
    if (st.pitchBand == 0) {            // kalindan cikmak icin lo+hy asilmali
      if (st.pitchHz > lo + hy) st.pitchBand = (st.pitchHz > hi + hy) ? 2 : 1;
    } else if (st.pitchBand == 2) {     // inceden inmek icin hi-hy altina
      if (st.pitchHz < hi - hy) st.pitchBand = (st.pitchHz < lo - hy) ? 0 : 1;
    } else {                            // ortadan iki yana
      if      (st.pitchHz > hi + hy) st.pitchBand = 2;
      else if (st.pitchHz < lo - hy) st.pitchBand = 0;
    }
  }

  // 7) mini spektrum (Goertzel bin genlikleri, EMA yumusatmali)
  for (int b = 0; b < NB; b++) {
    float power = s1[b]*s1[b] + s2[b]*s2[b] - coeff[b]*s1[b]*s2[b];
    if (power < 0) power = 0;
    float mag = sqrtf(power);
    float amp = mag * 2.0f / (float)n;         // ~ sinus genligi
    float norm = amp / cfg.bandScale;
    if (norm > 1) norm = 1;
    if (norm < 0) norm = 0;
    st.bands[b] += (norm - st.bands[b]) * 0.40f;
  }

  // 8) kararlilik: son ~0.5 sn level penceresinin std'si
  lvlWin[lvlWinI] = st.level;
  lvlWinI = (lvlWinI + 1) % LW;
  if (lvlWinN < LW) lvlWinN++;
  {
    float m = 0; for (int i = 0; i < lvlWinN; i++) m += lvlWin[i]; m /= (float)lvlWinN;
    float vsum = 0; for (int i = 0; i < lvlWinN; i++) { float d = lvlWin[i]-m; vsum += d*d; }
    float sd = sqrtf(vsum / (float)lvlWinN);
    float stab = 1.0f - sd * cfg.stabilityStdK;
    if (stab < 0) stab = 0;
    if (stab > 1) stab = 1;
    st.stability = stab;
  }

  // 9) sureklilik: level holdBandMin ustunde kesintisiz kac ms
  if (st.level >= cfg.holdBandMin) {
    if (!holding) { holding = true; holdStartMs = now; }
    st.holdMs = now - holdStartMs;
  } else {
    holding = false;
    st.holdMs = 0;
  }

  // 10) dalga formu: n ornegi WAVE_W kutuya asalt (isaretli)
  size_t step = n / WAVE_W; if (step == 0) step = 1;
  for (int i = 0; i < WAVE_W; i++) {
    size_t idx = (size_t)i * step; if (idx >= n) idx = n - 1;
    st.wave[i] = (int16_t)(buf[idx] - mean);
  }
}
