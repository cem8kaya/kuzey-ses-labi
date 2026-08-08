// games.cpp — 6 gelismis modun uygulamalari
#include "games.h"
#include "reward.h"
#include <math.h>

// yardimci: dt (ms) sinirla
static uint32_t clampDt(uint32_t& lastNow, uint32_t now) {
  uint32_t dt = (lastNow == 0) ? 16 : (now - lastNow);
  if (dt > 100) dt = 100;
  lastNow = now;
  return dt;
}
static inline bool isHard(GameCtx& ctx) { return ctx.prog->settings.difficulty == 1; }
static inline float clampf(float v, float lo, float hi){ return v<lo?lo:(v>hi?hi:v); }

// ==================================================================
// 1) Yuksek/Alcak (Perde)
// ==================================================================
void PitchGame::newTarget() {
  targetY = 78 + random(0, 60);   // 78..138
}
void PitchGame::reset(GameCtx& ctx) {
  kuzeyY = 120; kuzeyX = 160; holdT = 0; sessionStars = 0;
  lastNow = 0; reached = false; reachedUntil = 0; flashUntil = 0; (void)ctx;
  newTarget();
}
void PitchGame::update(GameCtx& ctx, const SoundState& s, uint32_t now, uint32_t) {
  uint32_t dt = clampDt(lastNow, now);
  bool led = ctx.prog->settings.ledOn;

  // perde -> dikey konum (ince=yukari)
  float desired = kuzeyY;
  if (s.pitchHz > 0) {
    float t = clampf((s.pitchHz - 200.0f) / (1400.0f - 200.0f), 0, 1);
    desired = 150.0f - t * (150.0f - 74.0f);
  }
  kuzeyY += (desired - kuzeyY) * 0.20f;

  // IMU: hafif egme ile yatay konum (opsiyonel, ses ana giris)
  if (M5.Imu.isEnabled()) {
    float ax, ay, az; M5.Imu.getAccel(&ax, &ay, &az);
    kuzeyX += (clampf(160.0f + ax * 120.0f, 60.0f, 260.0f) - kuzeyX) * 0.10f;
  }

  float tol  = isHard(ctx) ? 12.0f : 18.0f;
  float need = isHard(ctx) ? 900.0f : 600.0f;
  bool near = fabsf(kuzeyY - targetY) < tol && s.level > 0.20f && s.pitchHz > 0;
  if (near) { holdT += dt; } else { holdT *= 0.90f; }

  if (holdT >= need && now > reachedUntil) {
    ctx.prog->addStars(1); ctx.prog->unlock(B_PITCH);
    sessionStars++; holdT = 0; reached = true; reachedUntil = now + 1200; flashUntil = now + 300;
    if (led) ctx.leds->flash(255, 255, 255);
    rewardJingle(ctx.prog->settings.soundOn);
    newTarget();
  }

  if (led && now >= flashUntil) {   // normal renk (flash sonrasi)
    uint8_t r, g, b; pitchColor(s.pitchBand, r, g, b);
    float br = 0.25f + s.level * 0.75f;
    ctx.leds->solid((uint8_t)(r*br), (uint8_t)(g*br), (uint8_t)(b*br));
  }
}
void PitchGame::draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) {
  gameChrome(g, title(), "INCE SES = YUKARI", accent(), s);
  starCounter(g, ctx.prog->stars());

  // hedef (bulut + yildiz)
  int tx = 160;
  g.fillRoundRect(tx-26, (int)targetY-12, 52, 22, 8, pal::dim);
  ptext(g, "*", tx, (int)targetY-2, 2, pal::yellow);
  // tutma ilerleme halkasi
  float need = isHard(ctx) ? 900.0f : 600.0f;
  int prog = (int)(clampf(holdT/need,0,1) * 24);
  g.drawRect(tx-14, (int)targetY+12, 28, 5, pal::dim);
  g.fillRect(tx-14, (int)targetY+12, prog, 5, pal::green);

  Expr e = (s.pitchBand == 2) ? EX_SING : (s.pitchBand == 0) ? EX_HAPPY : EX_HAPPY;
  drawKuzey((int)kuzeyX, (int)kuzeyY, 6, e, frame, s.level);
  g.pushSprite(0, 0);
}

// ==================================================================
// 2) Nefes Balonu (Sureklilik)
// ==================================================================
void BreathGame::reset(GameCtx& ctx) { radius = 0.12f; sessionStars = 0; lastNow = 0; popUntil = 0; (void)ctx; }
void BreathGame::update(GameCtx& ctx, const SoundState& s, uint32_t now, uint32_t) {
  uint32_t dt = clampDt(lastNow, now);
  bool led = ctx.prog->settings.ledOn;
  float stabTh = isHard(ctx) ? 0.60f : 0.40f;

  bool blowing = s.level >= 0.22f && s.stability >= stabTh;
  if (blowing) radius += dt * 0.00110f * (0.5f + s.stability);
  else         radius -= dt * 0.00060f;
  radius = clampf(radius, 0.0f, 1.0f);

  if (radius >= 1.0f) {
    ctx.prog->addStars(1); ctx.prog->unlock(B_BREATH);
    sessionStars++; radius = 0.15f; popUntil = now + 900;
    if (led) ctx.leds->flash(255, 220, 120);
    rewardJingle(ctx.prog->settings.soundOn);
  }

  if (led && now > popUntil) {
    // yesil -> altin
    uint8_t r = (uint8_t)(60 + radius * 190);
    uint8_t gg= (uint8_t)(200 - radius * 0);
    uint8_t b = (uint8_t)(80 - radius * 20);
    ctx.leds->solid(r, gg, b);
  }
}
void BreathGame::draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) {
  gameChrome(g, title(), "UZUN VE DUZ SES VER", accent(), s);
  starCounter(g, ctx.prog->stars());

  int maxR = isHard(ctx) ? 82 : 72;
  int rr = 12 + (int)(radius * (maxR - 12));
  int cx = 160, cy = 112;
  // ip
  g.drawLine(cx, cy+rr, cx, cy+rr+22, pal::dim);
  // balon (yesilden altina)
  uint16_t col = (radius < 0.5f) ? pal::green : pal::yellow;
  g.fillCircle(cx, cy, rr, col);
  g.drawCircle(cx, cy, rr, pal::ink);
  // Kuzey ufleme (kucuk, altta)
  drawKuzey(cx, cy + rr + 44, 4, s.level > 0.22f ? EX_SING : EX_HAPPY, frame, s.level);

  char b[24]; snprintf(b, sizeof(b), "SABIT: %d%%", (int)(s.stability*100));
  ptext(g, b, 20, 162, 1, pal::cyan, ML_DATUM);
  g.pushSprite(0, 0);
}

// ==================================================================
// 3) Ritim Ustasi (Ritim)
// ==================================================================
void RhythmGame::reset(GameCtx& ctx) {
  period = isHard(ctx) ? 650 : 900;
  nextBeat = 0; lastBeatTime = 0; beatFlashUntil = 0;
  hits = 0; judge = 0; judgeUntil = 0; pend = 0; sessionStars = 0;
}
void RhythmGame::update(GameCtx& ctx, const SoundState& s, uint32_t now, uint32_t) {
  bool led = ctx.prog->settings.ledOn;
  if (nextBeat == 0) { nextBeat = now + period; lastBeatTime = now; }

  if (now >= nextBeat) {
    lastBeatTime = nextBeat;
    nextBeat += period;
    beatFlashUntil = now + 110;
    if (led) ctx.leds->flash(120, 120, 255);
  }
  // pendulum fazi 0..1
  uint32_t span = nextBeat - lastBeatTime; if (span == 0) span = period;
  pend = (float)(now - lastBeatTime) / (float)span;

  if (s.onset) {
    uint32_t d1 = now - lastBeatTime;
    uint32_t d2 = (nextBeat > now) ? (nextBeat - now) : 0;
    uint32_t d = d1 < d2 ? d1 : d2;
    uint32_t tamW = isHard(ctx) ? 100 : 140;
    if (d < tamW)       { judge = 1; hits++;
                          ctx.prog->addStars(1); ctx.prog->unlock(B_RHYTHM); sessionStars++;
                          if (led) ctx.leds->rainbow((uint8_t)(now/4), 0.9f);
                          rewardJingle(ctx.prog->settings.soundOn); }
    else if (d < 280)   { judge = 2; }
    else                { judge = 3; }
    judgeUntil = now + 650;
  }
  if (led && now >= beatFlashUntil && (judge != 1 || now > judgeUntil)) {
    ctx.leds->solid(20, 20, 60);
  }
  if (now > judgeUntil) judge = 0;
}
void RhythmGame::draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) {
  gameChrome(g, title(), "VURUSTA ALKISLA", accent(), s);
  starCounter(g, ctx.prog->stars());

  // metronom sarkaci (vurus fazina gore sallanir)
  int cx = 160, base = 150, len = 70;
  int ex = cx + (int)(sinf(pend * 6.2831f) * 60);
  g.drawLine(cx, base, ex, base - len, pal::ink);
  g.fillCircle(ex, base - len, 7, accent());
  g.fillRect(cx-30, base, 60, 6, pal::dim);

  // isabet metni (hep pozitif)
  const char* jt = judge==1 ? "TAM!" : judge==2 ? "YAKLAS!" : judge==3 ? "DEVAM ET!" : "";
  uint16_t jc  = judge==1 ? pal::green : judge==2 ? pal::yellow : pal::cyan;
  if (judge) ptext(g, jt, 160, 70, 2, jc);
  char b[24]; snprintf(b, sizeof(b), "ISABET: %d", hits);
  ptext(g, b, 20, 162, 1, pal::magenta, ML_DATUM);
  (void)ctx; (void)frame;
  g.pushSprite(0, 0);
}

// ==================================================================
// 4) Ses Ressami (Yaratici)
// ==================================================================
static const uint16_t PAINT_COL[] = { pal::dim, pal::red, pal::yellow, pal::green, pal::cyan, pal::blue, pal::magenta };
static const int PAINT_NCOL = 7;

void PainterGame::clearCanvas() { for (int i = 0; i < GW*GH; i++) grid[i] = 0; }
void PainterGame::reset(GameCtx& ctx) { clearCanvas(); cursorX = 0; lastPaintCol = 1; painted = false; (void)ctx; }

void PainterGame::update(GameCtx& ctx, const SoundState& s, uint32_t now, uint32_t) {
  bool led = ctx.prog->settings.ledOn;

  // IMU sallama -> temizle
  if (M5.Imu.isEnabled()) {
    float ax, ay, az; M5.Imu.getAccel(&ax, &ay, &az);
    float mag = sqrtf(ax*ax + ay*ay + az*az);
    if (mag > 2.2f) clearCanvas();
  }

  // firca ilerlemesi
  cursorX += 0.9f;
  if (cursorX >= GW) cursorX = 0;

  if (s.level >= 0.20f) {
    painted = true;
    if (!ctx.prog->hasBadge(B_PAINTER)) ctx.prog->unlock(B_PAINTER);
    int col = 1 + s.pitchBand * 2;            // pitchBand -> renk (1/3/5)
    if (col >= PAINT_NCOL) col = PAINT_NCOL-1;
    lastPaintCol = col;
    int r = 1 + (int)(s.level * 2.5f);        // level -> firca boyutu (hucre)
    int cxg = (int)cursorX;
    int cyg = (int)((1.0f - s.level) * (GH-1)); // yuksek ses -> yukari
    for (int dy = -r; dy <= r; dy++)
      for (int dx = -r; dx <= r; dx++) {
        int gx = cxg+dx, gy = cyg+dy;
        if (gx>=0 && gx<GW && gy>=0 && gy<GH && (dx*dx+dy*dy) <= r*r)
          grid[gy*GW+gx] = (uint8_t)col;
      }
    if (led) {
      uint8_t r8,g8,b8; pitchColor(s.pitchBand, r8,g8,b8);
      ctx.leds->solid((uint8_t)(r8*(0.3f+s.level*0.7f)),(uint8_t)(g8*(0.3f+s.level*0.7f)),(uint8_t)(b8*(0.3f+s.level*0.7f)));
    }
  } else if (led) {
    ctx.leds->solid(10,10,20);
  }
  (void)now;
}
void PainterGame::draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) {
  bg8(g); homeButton(g);
  ptext(g, title(), 160, 16, 2, accent());

  // tuval alani: x[10..310], y[54..168] -> hucre 6px
  const int OX = 10, OY = 54, CS = 6;
  g.drawRect(OX-1, OY-1, GW*CS+2, GH*CS+2, pal::dim);
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      uint8_t c = grid[y*GW+x];
      if (c) g.fillRect(OX + x*CS, OY + y*CS, CS, CS, PAINT_COL[c]);
    }
  // firca gostergesi
  int bx = OX + (int)cursorX*CS;
  g.drawFastVLine(bx, OY, GH*CS, pal::ink);

  // TEMIZLE butonu + ipucu
  g.fillRoundRect(230, 178, 82, 26, 6, pal::dim);
  ptext(g, "TEMIZLE", 271, 191, 1, pal::ink);
  ptext(g, "SALLA = TEMIZLE", 12, 191, 1, pal::cyan, ML_DATUM);
  // alt VU
  vuMeter(g, 12, 214, 210, 14, s.level);
  (void)ctx; (void)frame;
  g.pushSprite(0, 0);
}
bool PainterGame::handleTouch(GameCtx& ctx, int x, int y) {
  if (x >= 230 && x <= 312 && y >= 178 && y <= 204) { clearCanvas(); (void)ctx; return true; }
  return false;
}

// ==================================================================
// 5) Buyut-Kucult (Ses Kontrolu)
// ==================================================================
void SizeGame::newTarget() {
  band = random(0, 3);                 // 0 kucuk, 1 orta, 2 buyuk
  targetPx = (band == 0) ? 5 : (band == 1) ? 8 : 11;
}
void SizeGame::reset(GameCtx& ctx) { scalePx = 6; inT = 0; sessionStars = 0; lastNow = 0; okUntil = 0; (void)ctx; newTarget(); }
void SizeGame::update(GameCtx& ctx, const SoundState& s, uint32_t now, uint32_t) {
  uint32_t dt = clampDt(lastNow, now);
  bool led = ctx.prog->settings.ledOn;

  float desired = 4.0f + s.level * 8.0f;    // 4..12 px
  scalePx += (desired - scalePx) * 0.30f;

  float tol  = isHard(ctx) ? 1.0f : 1.8f;
  float need = isHard(ctx) ? 2500.0f : 1500.0f;
  bool inRange = fabsf(scalePx - targetPx) <= tol;
  if (inRange) inT += dt; else inT *= 0.92f;

  if (inT >= need && now > okUntil) {
    ctx.prog->addStars(1); ctx.prog->unlock(B_SIZE);
    sessionStars++; inT = 0; okUntil = now + 1000;
    if (led) ctx.leds->flash(120, 255, 120);
    rewardJingle(ctx.prog->settings.soundOn);
    newTarget();
  }
  if (led && now > okUntil) {
    if (inRange) ctx.leds->solid(40, 220, 80);
    else {
      float dd = fabsf(scalePx - targetPx);
      if (dd < 3) ctx.leds->solid(230, 200, 40); else ctx.leds->solid(220, 60, 40);
    }
  }
}
void SizeGame::draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) {
  gameChrome(g, title(), "KUZEY'I HEDEF BOYUTTA TUT", accent(), s);
  starCounter(g, ctx.prog->stars());

  int cx = 160, cy = 110;
  // hedef aralik halkalari (px -> yaklasik yaricap)
  int rTarget = targetPx * 7;
  g.drawCircle(cx, cy, rTarget, pal::green);
  g.drawCircle(cx, cy, rTarget+6, pal::dim);
  g.drawCircle(cx, cy, rTarget-6 > 4 ? rTarget-6 : 4, pal::dim);

  Expr e = (fabsf(scalePx - targetPx) <= (isHard(ctx)?1.0f:1.8f)) ? EX_SING : EX_HAPPY;
  drawKuzey(cx, cy, (int)scalePx, e, frame, s.level);

  float need = isHard(ctx) ? 2500.0f : 1500.0f;
  int pr = (int)(clampf(inT/need,0,1) * 200);
  g.drawRect(60, 160, 200, 6, pal::dim);
  g.fillRect(60, 160, pr, 6, pal::green);
  g.pushSprite(0, 0);
}

// ==================================================================
// 6) Analiz (Lab)
// ==================================================================
void LabGame::update(GameCtx& ctx, const SoundState& s, uint32_t, uint32_t) {
  if (ctx.prog->settings.ledOn) ctx.leds->vu(s.level);
}
void LabGame::draw(M5Canvas& g, GameCtx& ctx, const SoundState& s, uint32_t frame) {
  gameChrome(g, title(), nullptr, accent(), s);

  // mini equalizer (NB bar)
  const char* names[NB] = { "250", "500", "1K", "2K", "4K" };
  int x0 = 34, area = 250, bw = area / NB;
  for (int b = 0; b < NB; b++) {
    int bx = x0 + b*bw;
    int hgt = (int)(s.bands[b] * 90);
    int by = 150 - hgt;
    uint16_t c = (b < 2) ? pal::green : (b < 4) ? pal::yellow : pal::red;
    g.fillRect(bx, by, bw-6, hgt, c);
    g.drawRect(bx, 60, bw-6, 90, pal::dim);
    ptext(g, names[b], bx + (bw-6)/2, 158, 1, pal::ink);
  }
  bandLabel(g, s, 46);
  char b[28];
  snprintf(b, sizeof(b), "PERDE: %d Hz", (int)s.pitchHz);
  ptext(g, b, 300, 40, 1, pal::cyan, MR_DATUM);
  const char* loud = (s.band==2) ? "LOUD" : (s.band==0) ? "QUIET" : "MID";
  ptext(g, loud, 20, 40, 1, pal::orange, ML_DATUM);

  Expr e = (s.band == 2) ? EX_SING : (s.band == 0) ? EX_SLEEP : EX_HAPPY;
  drawKuzey(285, 110, 3, e, frame, s.level);
  (void)ctx;
  g.pushSprite(0, 0);
}
