// test_audio.cpp — SoundLab DSP cekirdegi icin HOST testleri (donanimsiz)
//
// Host'ta derle & calistir:
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/test_audio.cpp src/audio.cpp -o /tmp/ta && /tmp/ta
//
// PlatformIO native ortaminda da tek main() olarak calisir.
// Sentetik sinyaller: sinus 200/500/1000/3000/4000 Hz, sabit ton, darbe dizisi.
#include "audio.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("  [FAIL] %s\n", msg); g_fail++; } \
    else         { printf("  [ ok ] %s\n", msg); } \
  } while (0)

static const int N = 256;

// surekli fazli sinus uretici (ampl int16)
struct SineGen {
  double phase = 0;
  void fill(int16_t* buf, int n, double freq, double amp) {
    double dp = 2.0 * M_PI * freq / (double)SAMPLE_RATE;
    for (int i = 0; i < n; i++) {
      double v = amp * sin(phase);
      phase += dp;
      if (phase > 2*M_PI) phase -= 2*M_PI;
      if (v >  32767) v =  32767;
      if (v < -32768) v = -32768;
      buf[i] = (int16_t)v;
    }
  }
};

static void fillSilence(int16_t* buf, int n) { for (int i=0;i<n;i++) buf[i]=0; }
static void fillImpulse(int16_t* buf, int n, int amp) {
  // kisa keskin darbe blogu (alkis benzeri): yuksek tepe
  for (int i=0;i<n;i++) buf[i] = (i < 8) ? (int16_t)amp : 0;
}

// ------------------------------------------------------------------
static void test_pitch() {
  printf("[test] perde (ZCR) + pitchBand histerezisi\n");
  struct Case { double f; int expect; const char* name; };
  Case cases[] = {
    { 200.0, 0, "200 Hz -> kalin (band 0)" },
    { 500.0, 1, "500 Hz -> orta  (band 1)" },
    { 3000.0,2, "3000 Hz -> ince (band 2)" },
  };
  for (auto& c : cases) {
    SoundLab lab; lab.begin();
    SineGen g; int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 20; f++) { g.fill(buf, N, c.f, 4000); lab.process(buf, N, now); now += 16; }
    const SoundState& s = lab.state();
    // frekans tahmini kabaca dogru (%25 tolerans)
    bool freqOk = fabsf(s.pitchHz - (float)c.f) < 0.25f * (float)c.f;
    CHECK(freqOk, c.name);
    CHECK(s.pitchBand == c.expect, "  -> pitchBand dogru");
  }
  // sessizde pitchHz = 0
  {
    SoundLab lab; lab.begin();
    int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 5; f++) { fillSilence(buf, N); lab.process(buf, N, now); now += 16; }
    CHECK(lab.state().pitchHz == 0.0f, "sessizde pitchHz = 0");
  }
}

// ------------------------------------------------------------------
static void test_bands() {
  printf("[test] mini equalizer (Goertzel bands)\n");
  struct Case { double f; int idx; const char* name; };
  Case cases[] = {
    { 250.0,  0, "250 Hz  -> bin 0 baskin" },
    { 1000.0, 2, "1000 Hz -> bin 2 baskin" },
    { 4000.0, 4, "4000 Hz -> bin 4 baskin" },
  };
  for (auto& c : cases) {
    SoundLab lab; lab.begin();
    SineGen g; int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 20; f++) { g.fill(buf, N, c.f, 2500); lab.process(buf, N, now); now += 16; }
    const SoundState& s = lab.state();
    int amax = 0; for (int b = 1; b < NB; b++) if (s.bands[b] > s.bands[amax]) amax = b;
    CHECK(amax == c.idx, c.name);
    CHECK(s.bands[c.idx] > 0.15f, "  -> baskin bin belirgin (>0.15)");
  }
}

// ------------------------------------------------------------------
static void test_stability_hold() {
  printf("[test] kararlilik + holdMs\n");
  // sabit ton -> yuksek stability, artan holdMs
  float steadyStab; uint32_t steadyHold;
  {
    SoundLab lab; lab.begin();
    SineGen g; int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 40; f++) { g.fill(buf, N, 1000, 4000); lab.process(buf, N, now); now += 16; }
    steadyStab = lab.state().stability;
    steadyHold = lab.state().holdMs;
    CHECK(steadyStab > 0.6f, "sabit ton -> stability > 0.6");
    CHECK(steadyHold > 400,  "sabit ton -> holdMs > 400 ms");
  }
  // darbe dizisi -> dusuk stability
  {
    SoundLab lab; lab.begin();
    int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 40; f++) {
      if (f % 2 == 0) fillImpulse(buf, N, 9000); else fillSilence(buf, N);
      lab.process(buf, N, now); now += 16;
    }
    float pulseStab = lab.state().stability;
    CHECK(pulseStab < steadyStab, "darbe dizisi stability'si sabit tondan dusuk");
  }
  // sesin kesilmesi holdMs'i sifirlar
  {
    SoundLab lab; lab.begin();
    SineGen g; int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 20; f++) { g.fill(buf, N, 1000, 4000); lab.process(buf, N, now); now += 16; }
    CHECK(lab.state().holdMs > 0, "ton sirasinda holdMs > 0");
    for (int f = 0; f < 10; f++) { fillSilence(buf, N); lab.process(buf, N, now); now += 16; }
    CHECK(lab.state().holdMs == 0, "ses kesilince holdMs = 0");
  }
}

// ------------------------------------------------------------------
static void test_onset_timing() {
  printf("[test] onset zaman damgalari (ritim)\n");
  SoundLab lab; lab.begin();
  int16_t buf[N];
  uint32_t now = 0;
  int onsets = 0;
  uint32_t lastSeen = 0;
  // 300 ms araliklarla darbe (refraktor 220 ms -> hepsi gecmeli)
  uint32_t nextBeat = 100;
  for (int f = 0; f < 60; f++) {          // 60 * 16 ms ~ 960 ms
    if (now >= nextBeat && now < nextBeat + 16) { fillImpulse(buf, N, 9000); nextBeat += 300; }
    else fillSilence(buf, N);
    lab.process(buf, N, now);
    if (lab.state().onset) { onsets++; lastSeen = lab.state().lastOnsetMs; }
    now += 16;
  }
  CHECK(onsets >= 3, "en az 3 vurus algilandi");
  CHECK(lastSeen > 0 && lastSeen <= now, "lastOnsetMs makul zaman damgasi");

  // refraktor: cok yakin iki darbe tek onset sayilmali
  {
    SoundLab lab2; lab2.begin();
    int cnt = 0; uint32_t t = 0;
    for (int f = 0; f < 6; f++) {
      // her cerceve loud->silent degil; ard arda 3 loud cerceve (16ms arayla, <220ms)
      if (f < 3) fillImpulse(buf, N, 9000); else fillSilence(buf, N);
      lab2.process(buf, N, t);
      if (lab2.state().onset) cnt++;
      t += 16;
    }
    CHECK(cnt == 1, "refraktor: ard arda darbeler tek onset");
  }
}

// ------------------------------------------------------------------
static void test_calibration() {
  printf("[test] uyarlanabilir kalibrasyon\n");
  // sessiz oda: dusuk ortam -> dusuk quietLevel, gurultusuz
  {
    SoundLab lab; lab.begin();
    SineGen g; int16_t buf[N]; uint32_t now = 0;
    lab.resetCalibration();
    for (int f = 0; f < 30; f++) {
      g.fill(buf, N, 1000, 120);            // cok hafif ambient
      lab.process(buf, N, now);
      lab.feedCalibration(lab.state().rms);
      now += 16;
    }
    CalResult r = lab.applyCalibration();
    CHECK(!r.noisy, "sessiz oda -> noisy=false");
    CHECK(r.quietLevel >= 0.08f && r.quietLevel <= 0.40f, "quietLevel makul araliga kirpildi");
  }
  // gurultulu oda: yuksek ortam -> quietLevel yukari, fullScaleRms buyur
  {
    SoundLab labQ; labQ.begin();
    SoundLab labN; labN.begin();
    SineGen gq, gn; int16_t buf[N]; uint32_t now = 0;
    for (int f = 0; f < 30; f++) {
      gq.fill(buf, N, 300, 150);  labQ.process(buf, N, now); labQ.feedCalibration(labQ.state().rms);
      gn.fill(buf, N, 300, 2500); labN.process(buf, N, now); labN.feedCalibration(labN.state().rms);
      now += 16;
    }
    CalResult rq = labQ.applyCalibration();
    CalResult rn = labN.applyCalibration();
    CHECK(rn.fullScaleRms > rq.fullScaleRms, "gurultulu oda fullScaleRms daha buyuk");
    CHECK(rn.noisy, "gurultulu oda -> noisy=true");
  }
}

// ------------------------------------------------------------------
static void test_level_clap_regression() {
  printf("[test] eski davranis (level bandlari + clap) korunuyor\n");
  SoundLab lab; lab.begin();
  SineGen g; int16_t buf[N]; uint32_t now = 0;
  for (int f = 0; f < 20; f++) { g.fill(buf, N, 1000, 4000); lab.process(buf, N, now); now += 16; }
  CHECK(lab.state().band == 2, "yuksek ton -> band 2 (YUKSEK)");
  for (int f = 0; f < 30; f++) { fillSilence(buf, N); lab.process(buf, N, now); now += 16; }
  CHECK(lab.state().band == 0, "sessizlik -> band 0 (SESSIZ)");
}

int main() {
  printf("=== Kuzey Ses Labi — SoundLab DSP testleri ===\n");
  test_pitch();
  test_bands();
  test_stability_hold();
  test_onset_timing();
  test_calibration();
  test_level_clap_regression();
  printf("=============================================\n");
  if (g_fail == 0) { printf("TUM TESTLER GECTI\n"); return 0; }
  printf("%d TEST BASARISIZ\n", g_fail);
  return 1;
}
