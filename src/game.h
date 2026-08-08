// game.h — tum oyun modlari icin ortak SoundGame arayuzu + paylasilan cizim
//
// Her mod bu arayuzden turer; boylece main.cpp tek bir dispatch ile calisir ve
// kod tekrari onlenir. update() = mantik/LED/ilerleme, draw() = cizim.
#pragma once
#include <cstdio>
#include "theme.h"
#include "audio.h"
#include "leds.h"
#include "kuzey.h"
#include "progress.h"

// oyunlara verilen baglam (donanim + kalicilik)
struct GameCtx {
  Leds*     leds = nullptr;
  Progress* prog = nullptr;
};

class SoundGame {
public:
  virtual ~SoundGame() {}

  // menu / baslik
  virtual const char* title()  const = 0;   // ekran basligi
  virtual const char* label()  const = 0;   // menu karti kisa etiketi
  virtual const char* icon()   const = 0;   // menu karti kisa ikon (ASCII)
  virtual uint16_t     accent() const = 0;   // accent rengi

  // yasam dongusu
  virtual void start(GameCtx& ctx) { reset(ctx); }
  virtual void reset(GameCtx& ctx) { (void)ctx; }

  // her cerceve: once update (mantik + LED + ilerleme), sonra draw (cizim)
  virtual void update(GameCtx& ctx, const SoundState& s, uint32_t now, uint32_t frame) = 0;
  virtual void draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) = 0;

  // geri butonu disi dokunma; true = islendi (menuye donmez)
  virtual bool handleTouch(GameCtx& ctx, int x, int y) { (void)ctx; (void)x; (void)y; return false; }
};

// ---------------- paylasilan cizim yardimcilari ----------------

// ust baslik + geri butonu + alt serit (scope + VU) — her modda ortak cerceve
static inline void gameChrome(M5Canvas& g, const char* title, const char* prompt,
                              uint16_t tcol, const SoundState& s) {
  bg8(g);
  homeButton(g);
  ptext(g, title, 160, 16, 2, tcol);
  if (prompt) ptext(g, prompt, 160, 40, 1, pal::ink);
  scope(g, s.wave, WAVE_W, 40, 176, 240, 26, pal::cyan);
  vuMeter(g, 40, 212, 240, 14, s.level);
}

// yuksek/orta/sessiz etiketi (ortak)
static inline void bandLabel(M5Canvas& g, const SoundState& s, int y = 162) {
  const char* t = (s.band == 2) ? "YUKSEK" : (s.band == 0) ? "SESSIZ" : "ORTA";
  uint16_t c   = (s.band == 2) ? pal::red : (s.band == 0) ? pal::green : pal::yellow;
  ptext(g, t, 160, y, 1, c);
}

// yildiz sayaci (sag ust)
static inline void starCounter(M5Canvas& g, int stars, uint16_t col = pal::yellow) {
  char b[24]; snprintf(b, sizeof(b), "YILDIZ: %d", stars);
  ptext(g, b, 300, 40, 1, col, MR_DATUM);
}

// perde -> renk (kalin=kirmizi ... ince=mavi)
static inline void pitchColor(int pitchBand, uint8_t& r, uint8_t& gg, uint8_t& b) {
  if      (pitchBand == 0) { r = 230; gg = 40;  b = 40; }   // kalin -> kirmizi
  else if (pitchBand == 2) { r = 40;  gg = 90;  b = 240; }  // ince  -> mavi
  else                     { r = 40;  gg = 210; b = 120; }  // orta  -> yesil
}
