// games.h — 6 gelismis mod (her biri SoundGame turevi)
#pragma once
#include "game.h"

// 1) Yuksek/Alcak — perde ile Kuzey'i dikey konumla, hedefe ulas
class PitchGame : public SoundGame {
public:
  const char* title()  const override { return "YUKSEK/ALCAK"; }
  const char* label()  const override { return "YUKSEK/ALCAK"; }
  const char* icon()   const override { return "^v"; }
  uint16_t     accent() const override { return pal::blue; }
  void reset(GameCtx&) override;
  void update(GameCtx&, const SoundState&, uint32_t, uint32_t) override;
  void draw(M5Canvas&, GameCtx&, const SoundState&, uint32_t) override;
private:
  float kuzeyY = 120, kuzeyX = 160, targetY = 90, holdT = 0;
  int   sessionStars = 0; uint32_t lastNow = 0; bool reached = false;
  uint32_t reachedUntil = 0, flashUntil = 0;
  void newTarget();
};

// 2) Nefes Balonu — sabit ses tut, balon sisir
class BreathGame : public SoundGame {
public:
  const char* title()  const override { return "NEFES BALONU"; }
  const char* label()  const override { return "NEFES BALONU"; }
  const char* icon()   const override { return "()"; }
  uint16_t     accent() const override { return pal::green; }
  void reset(GameCtx&) override;
  void update(GameCtx&, const SoundState&, uint32_t, uint32_t) override;
  void draw(M5Canvas&, GameCtx&, const SoundState&, uint32_t) override;
private:
  float radius = 0.12f; int sessionStars = 0; uint32_t lastNow = 0;
  uint32_t popUntil = 0;
};

// 3) Ritim Ustasi — metronoma uy, zamaninda alkisla
class RhythmGame : public SoundGame {
public:
  const char* title()  const override { return "RITIM USTASI"; }
  const char* label()  const override { return "RITIM USTASI"; }
  const char* icon()   const override { return ">>"; }
  uint16_t     accent() const override { return pal::magenta; }
  void reset(GameCtx&) override;
  void update(GameCtx&, const SoundState&, uint32_t, uint32_t) override;
  void draw(M5Canvas&, GameCtx&, const SoundState&, uint32_t) override;
private:
  uint32_t period = 900, nextBeat = 0, lastBeatTime = 0, beatFlashUntil = 0;
  int hits = 0, judge = 0; uint32_t judgeUntil = 0; float pend = 0;
  int sessionStars = 0;
};

// 4) Ses Ressami — sesle boya (pitch=renk, level=firca), IMU sallama=temizle
class PainterGame : public SoundGame {
public:
  const char* title()  const override { return "SES RESSAMI"; }
  const char* label()  const override { return "SES RESSAMI"; }
  const char* icon()   const override { return "//"; }
  uint16_t     accent() const override { return pal::purple; }
  void reset(GameCtx&) override;
  void update(GameCtx&, const SoundState&, uint32_t, uint32_t) override;
  void draw(M5Canvas&, GameCtx&, const SoundState&, uint32_t) override;
  bool handleTouch(GameCtx&, int, int) override;
private:
  static const int GW = 50, GH = 19;
  uint8_t grid[GW*GH] = {0};   // 0 = bos, 1..N = renk indeksi
  float cursorX = 0; int lastPaintCol = 1; bool painted = false;
  void clearCanvas();
};

// 5) Buyut-Kucult — Kuzey'i hedef boyutta tut
class SizeGame : public SoundGame {
public:
  const char* title()  const override { return "BUYUT-KUCULT"; }
  const char* label()  const override { return "BUYUT-KUCULT"; }
  const char* icon()   const override { return "><"; }
  uint16_t     accent() const override { return pal::orange; }
  void reset(GameCtx&) override;
  void update(GameCtx&, const SoundState&, uint32_t, uint32_t) override;
  void draw(M5Canvas&, GameCtx&, const SoundState&, uint32_t) override;
private:
  float scalePx = 6; float inT = 0; int targetPx = 8; int band = 2;
  int sessionStars = 0; uint32_t lastNow = 0; uint32_t okUntil = 0;
  void newTarget();
};

// 6) Analiz (Lab) — mini equalizer + scope + pitch + VU
class LabGame : public SoundGame {
public:
  const char* title()  const override { return "ANALIZ"; }
  const char* label()  const override { return "ANALIZ (LAB)"; }
  const char* icon()   const override { return "||"; }
  uint16_t     accent() const override { return pal::yellow; }
  void update(GameCtx&, const SoundState&, uint32_t, uint32_t) override;
  void draw(M5Canvas&, GameCtx&, const SoundState&, uint32_t) override;
};
