// audio.h — donanimdan BAGIMSIZ sinyal isleme cekirdegi (host'ta test edilebilir)
//
// Genisletilmis SoundLab: seviye + alkis (eski) VE perde(ZCR) + spektrum(Goertzel)
// + kararlilik/sureklilik + onset zaman damgalari + uyarlanabilir kalibrasyon.
//
// KURAL: bu dosya M5 / Serial / donanim ICERMEZ. process() saftir; zaman (now_ms)
// disaridan enjekte edilir. Boylece test/test_audio.cpp host'ta derlenir.
#pragma once
#include <stdint.h>
#include <stddef.h>

// ------------------------------------------------------------------
//  Boyut sabitleri
// ------------------------------------------------------------------
#define WAVE_W       120   // dalga formu icin ekran sutunu sayisi
#define NB             5   // mini equalizer icin Goertzel bin sayisi
#define SAMPLE_RATE 16000  // mikrofon ornekleme hizi (Hz)

// ==================================================================
//  AYARLANABILIR ESIKLER — tek blok (cocuk/ortam icin degistir)
//  Kalibrasyon bu degerlerden bazilarini CALISIRKEN gunceller.
//  Ayrintili aciklama: README (tuning tablosu).
// ==================================================================
struct SoundTuning {
  // --- seviye / VU ---
  float fullScaleRms = 1600.0f;  // "tam seviye" RMS (level = rms / fullScaleRms)
  float loudLevel    = 0.55f;    // "yuksek" bandi esigi
  float quietLevel   = 0.16f;    // "sessiz" bandi esigi

  // --- alkis / onset ---
  int   clapPeak     = 5500;     // alkis/vurus tepe esigi
  uint32_t clapRefractMs = 220;  // ard arda alkis icin en kisa aralik (ms)

  // --- perde (ZCR) histerezisi (Hz) ---
  float pitchLoHz    = 320.0f;   // altinda: kalin (band 0)
  float pitchHiHz    = 750.0f;   // ustunde: ince  (band 2); arasi: orta (band 1)
  float pitchHystHz  =  60.0f;   // band gecislerinde histerezis genisligi
  float pitchMinLevel= 0.20f;    // bu seviyenin altinda perde OLCULMEZ (pitchHz=0)

  // --- kararlilik / sureklilik ---
  float holdBandMin  = 0.22f;    // "tutuluyor" sayilan en dusuk seviye
  float stabilityStdK= 6.0f;     // std->stability olcegi (buyuk=daha katı; stability=1-std*K)

  // --- Goertzel merkez frekanslari (Hz) ve normalizasyon ---
  float bandHz[NB]   = { 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f };
  float bandScale    = 2200.0f;  // bin genligi bu degere bolunup 0..1 kirpilir

  // --- kalibrasyon ---
  float calNoiseK    = 2.5f;     // quietLevel = gurultu tabani + K*std
  float calHeadroom  = 6.0f;     // fullScaleRms = gurultu tabani * headroom
  int   roomNoisyRms = 900;      // ambient RMS bunun ustundeyse "gurultulu oda"
};

// ------------------------------------------------------------------
//  Cerceve basina uretilen durum (salt-okunur tuketiciler icin)
// ------------------------------------------------------------------
struct SoundState {
  // seviye
  float   level    = 0;   // 0..1 yumusatilmis seviye (olcer icin)
  float   rawLevel = 0;   // 0..1 anlik
  int     peak     = 0;   // 0..32767 tepe genlik
  int     rms      = 0;   // ham RMS
  int     band     = 0;   // 0 sessiz, 1 orta, 2 yuksek

  // alkis / ritim
  bool     clap        = false;  // bu cerceve alkis kenari mi
  bool     onset       = false;  // alkis ile ayni: genel "vurus" bayragi
  uint32_t lastOnsetMs = 0;      // son vurusun zaman damgasi (ritim skoru icin)

  // perde (frekans)
  float   pitchHz   = 0;  // kabaca baskin frekans (Hz), sessizde 0
  int     pitchBand = 1;  // 0 kalin, 1 orta, 2 ince (histerezisli)

  // mini spektrum (equalizer)
  float   bands[NB] = {0,0,0,0,0};  // 0..1 normalize bin genlikleri

  // kararlilik / sureklilik
  float    stability = 0;  // 0..1 (1 = cok sabit seviye)
  uint32_t holdMs    = 0;  // seviye holdBandMin ustunde kesintisiz kac ms

  // dalga formu
  int16_t wave[WAVE_W];    // asaltilmis dalga formu
};

// ------------------------------------------------------------------
//  Kalibrasyon sonucu (ekranda gostermek icin)
// ------------------------------------------------------------------
struct CalResult {
  int   ambientRms   = 0;      // olculen ortalama ortam RMS
  float quietLevel   = 0;      // uygulanan yeni quietLevel
  float fullScaleRms = 0;      // uygulanan yeni fullScaleRms
  bool  noisy        = false;  // oda gurultulu mu
};

class SoundLab {
public:
  SoundTuning cfg;   // tum esikler burada; UI/kalibrasyon degistirebilir

  void begin();

  // saf DSP: mikrofon tamponunu isler, donanim/zaman disaridan verilir.
  // Icinde M5. / Serial. YOKTUR.
  void process(const int16_t* buf, size_t n, uint32_t now_ms);

  const SoundState& state() const { return st; }

  // ---- Uyarlanabilir kalibrasyon (saf; ekran surer) ----
  void resetCalibration();                 // birikimi sifirla
  void feedCalibration(int rms);           // her cerceve ham RMS ekle
  CalResult applyCalibration();            // esikleri hesapla + uygula

private:
  SoundState st;
  int      prevPeak    = 0;
  uint32_t lastClap    = 0;
  bool     everClapped = false;

  // seviye penceresi (kararlilik/varyans)
  static const int LW = 16;    // ~0.5 sn (256 ornek @16k = 16ms/cerceve -> 16 cerceve)
  float    lvlWin[LW];
  int      lvlWinN = 0;
  int      lvlWinI = 0;
  uint32_t holdStartMs = 0;
  bool     holding     = false;

  // uyarlanabilir gurultu tabani (calisirken EMA)
  float    noiseFloor  = 0;

  // kalibrasyon birikimi
  long     calSum   = 0;
  long long calSumSq= 0;
  int      calN     = 0;
};
