// audio.h — donanimdan BAGIMSIZ sinyal isleme cekirdegi (host'ta test edilebilir)
#pragma once
#include <stdint.h>
#include <stddef.h>

#define WAVE_W 120   // dalga formu icin ekran sutunu sayisi

struct SoundState {
  float   level    = 0;   // 0..1 yumusatilmis seviye (olcer icin)
  float   rawLevel = 0;   // 0..1 anlik
  int     peak     = 0;   // 0..32767 tepe genlik
  int     rms      = 0;   // ham RMS
  bool    clap     = false;
  int     band     = 0;   // 0 sessiz, 1 orta, 2 yuksek
  int16_t wave[WAVE_W];   // asaltilmis dalga formu
};

class SoundLab {
public:
  // ayarlanabilir esikler (cocuk/ortam icin degistir)
  float fullScaleRms = 1600.0f;  // "tam seviye" RMS
  int   clapPeak     = 5500;     // alkis tepe esigi
  float loudLevel    = 0.55f;    // "yuksek" esigi
  float quietLevel   = 0.16f;    // "sessiz" esigi

  void begin();
  // saf DSP: mikrofon tamponunu isler, donanim/zaman disaridan verilir
  void process(const int16_t* buf, size_t n, uint32_t now_ms);
  const SoundState& state() const { return st; }

private:
  SoundState st;
  int      prevPeak = 0;
  uint32_t lastClap = 0;
  bool     everClapped = false;
};