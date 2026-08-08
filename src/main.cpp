// main.cpp — Kuzey'in Ses Laboratuvari (M5Unified + dogrudan M5GFX, ek UI kutuphanesi yok)
//
// Menu -> 6 gelismis mod (SoundGame arayuzu ile) + Ayarlar / Kalibrasyon / Defter.
// Tek 320x240 M5Canvas geri tampon. 16 kHz / 256 ornek mikrofon.
#include <M5Unified.h>
#include <cstdio>
#include "theme.h"
#include "audio.h"
#include "leds.h"
#include "kuzey.h"
#include "progress.h"
#include "game.h"
#include "games.h"

M5Canvas canvas(&M5.Display);   // geri tampon (PSRAM)

SoundLab lab;
Leds     leds;
Progress progress;
GameCtx  ctx;

static const int MIC_N = 256;         // <= 512 kisiti
static int16_t   micBuf[MIC_N];

// --- oyunlar (menu sirasi: Tier A once) ---
PitchGame  gPitch;
BreathGame gBreath;
RhythmGame gRhythm;
PainterGame gPainter;
SizeGame   gSize;
LabGame    gLab;
SoundGame* GAMES[] = { &gPitch, &gBreath, &gRhythm, &gPainter, &gSize, &gLab };
static const int NGAMES = 6;

enum Screen { SC_MENU, SC_GAME, SC_SETTINGS, SC_CALIB, SC_ACHIEVE };
Screen screen = SC_MENU;
int    activeGame = 0;

uint32_t frame = 0;

// ---------- yardimcilar ----------
struct Rect { int x, y, w, h; };
static inline bool inRect(int px, int py, const Rect& r) {
  return px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h;
}

// mikrofon okuma (dusuk CPU: DMA dolarken bekle)
void readMic() {
  if (!M5.Mic.isEnabled()) return;
  if (M5.Mic.record(micBuf, MIC_N, SAMPLE_RATE)) {
    while (M5.Mic.isRecording()) M5.delay(1);
  }
  lab.process(micBuf, MIC_N, millis());
}

// ---------- menu ----------
Rect cardRect(int i) {
  int gap = 10, tw = (320 - gap*3) / 2, th = 48, top = 36;
  int r = i/2, c = i%2;
  return { gap + c*(tw+gap), top + r*(th+8), tw, th };
}
Rect utilRect(int i) {   // 0=AYAR 1=DEFTER 2=KALIB
  int w = 96, gap = 8, y = 202, h = 32;
  return { 8 + i*(w+gap), y, w, h };
}

void drawMenu(float ayarHold = 0) {
  bg8(canvas);
  ptext(canvas, "KUZEY SES LABI", 12, 10, 2, pal::cyan, ML_DATUM);
  char sb[24]; snprintf(sb, sizeof(sb), "*%d", progress.stars());
  ptext(canvas, sb, 312, 12, 2, pal::yellow, MR_DATUM);

  for (int i = 0; i < NGAMES; i++) {
    Rect r = cardRect(i);
    canvas.fillRoundRect(r.x, r.y, r.w, r.h, 8, pal::dim);
    canvas.fillRoundRect(r.x, r.y, r.w, 6, 3, GAMES[i]->accent());
    // ikon kutusu
    canvas.fillRect(r.x + 8, r.y + 16, 26, 26, GAMES[i]->accent());
    ptext(canvas, GAMES[i]->icon(), r.x + 21, r.y + 29, 2, pal::bg);
    ptext(canvas, GAMES[i]->label(), r.x + 42, r.y + 29, 1, pal::ink, ML_DATUM);
  }

  const char* ut[] = { "AYAR", "DEFTER", "KALIB" };
  uint16_t uc[] = { pal::purple, pal::yellow, pal::green };
  for (int i = 0; i < 3; i++) {
    Rect r = utilRect(i);
    canvas.fillRoundRect(r.x, r.y, r.w, r.h, 6, pal::dim);
    canvas.drawRoundRect(r.x, r.y, r.w, r.h, 6, uc[i]);
    ptext(canvas, ut[i], r.x + r.w/2, r.y + r.h/2, 1, pal::ink);
  }
  // ayar kilidi: basili tutma ilerlemesi
  if (ayarHold > 0) {
    Rect r = utilRect(0);
    canvas.fillRect(r.x, r.y + r.h - 4, (int)(ayarHold * r.w), 4, pal::purple);
    ptext(canvas, "BASILI TUT", 160, 240 - 8, 1, pal::purple);
  }
  canvas.pushSprite(0, 0);
}

// ---------- ayarlar ----------
void drawSettings() {
  bg8(canvas);
  homeButton(canvas);
  ptext(canvas, "AYARLAR", 160, 16, 2, pal::purple);
  Settings& s = progress.settings;
  char buf[32];

  // 0 Zorluk
  ptext(canvas, "ZORLUK", 20, 56, 1, pal::ink, ML_DATUM);
  canvas.fillRoundRect(150, 46, 150, 24, 5, pal::dim);
  ptext(canvas, s.difficulty ? "NORMAL" : "KOLAY", 225, 58, 1, pal::cyan);

  // 1 Parlaklik
  ptext(canvas, "PARLAKLIK", 20, 92, 1, pal::ink, ML_DATUM);
  canvas.fillRoundRect(150, 82, 24, 24, 5, pal::dim); ptext(canvas, "-", 162, 94, 2, pal::ink);
  canvas.fillRoundRect(276, 82, 24, 24, 5, pal::dim); ptext(canvas, "+", 288, 94, 2, pal::ink);
  snprintf(buf, sizeof(buf), "%d", s.brightness);
  ptext(canvas, buf, 225, 94, 1, pal::yellow);

  // 2 LED
  ptext(canvas, "LED", 20, 128, 1, pal::ink, ML_DATUM);
  canvas.fillRoundRect(150, 118, 150, 24, 5, pal::dim);
  ptext(canvas, s.ledOn ? "ACIK" : "KAPALI", 225, 130, 1, s.ledOn ? pal::green : pal::red);

  // 3 Ses
  ptext(canvas, "SES", 20, 164, 1, pal::ink, ML_DATUM);
  canvas.fillRoundRect(150, 154, 150, 24, 5, pal::dim);
  ptext(canvas, s.soundOn ? "ACIK" : "KAPALI", 225, 166, 1, s.soundOn ? pal::green : pal::red);

  // 4 Kalibrasyon
  canvas.fillRoundRect(40, 196, 240, 30, 6, pal::dim);
  canvas.drawRoundRect(40, 196, 240, 30, 6, pal::green);
  ptext(canvas, "KALIBRASYON", 160, 211, 1, pal::green);

  canvas.pushSprite(0, 0);
}

// ---------- kalibrasyon ----------
uint32_t calT0 = 0; int calPhase = 0; CalResult calRes;
void startCalib() { calPhase = 0; calT0 = millis(); lab.resetCalibration(); }

void drawCalib() {
  bg8(canvas);
  homeButton(canvas);
  ptext(canvas, "KALIBRASYON", 160, 16, 2, pal::green);
  uint32_t el = millis() - calT0;

  if (calPhase == 0) {                 // 2 sn geri sayim: SESSIZ OL
    ptext(canvas, "SESSIZ OL", 160, 90, 3, pal::cyan);
    int left = 2 - (int)(el / 1000);
    if (left < 0) left = 0;
    char b[8]; snprintf(b, sizeof(b), "%d", left + 1);
    ptext(canvas, b, 160, 140, 4, pal::yellow);
    if (el >= 2000) { calPhase = 1; calT0 = millis(); lab.resetCalibration(); }
  } else if (calPhase == 1) {          // ~1.2 sn olcum
    ptext(canvas, "OLCULUYOR...", 160, 110, 2, pal::yellow);
    lab.feedCalibration(lab.state().rms);
    int dots = (int)((millis()/200) % 4);
    char b[8] = "...."; b[dots] = 0;
    ptext(canvas, b, 160, 140, 3, pal::ink);
    if (el >= 1200) { calRes = lab.applyCalibration(); calPhase = 2; }
  } else {                             // sonuc
    ptext(canvas, calRes.noisy ? "ODA: GURULTULU" : "ODA: SESSIZ", 160, 84, 2,
          calRes.noisy ? pal::orange : pal::green);
    char b[32];
    snprintf(b, sizeof(b), "ORTAM RMS: %d", calRes.ambientRms); ptext(canvas, b, 160, 118, 1, pal::ink);
    snprintf(b, sizeof(b), "SESSIZ ESIK: %d%%", (int)(calRes.quietLevel*100)); ptext(canvas, b, 160, 138, 1, pal::cyan);
    ptext(canvas, "DOKUN -> GERI", 160, 176, 1, pal::yellow);
  }
  canvas.pushSprite(0, 0);
}

// ---------- basari defteri ----------
const char* BADGE_NAME[BADGE_COUNT] = {
  "ILK YILDIZ", "PERDE USTASI", "UZUN NEFES", "RITIM", "RESSAM", "KONTROL"
};
void drawAchieve() {
  bg8(canvas);
  homeButton(canvas);
  ptext(canvas, "BASARI DEFTERI", 160, 16, 2, pal::yellow);
  char b[32];
  snprintf(b, sizeof(b), "YILDIZ: %d   ARKADAS: %d/%d",
           progress.stars(), progress.friendsUnlocked(), FRIEND_COUNT);
  ptext(canvas, b, 160, 42, 1, pal::cyan);

  for (int i = 0; i < BADGE_COUNT; i++) {
    int r = i/2, c = i%2;
    int x = 20 + c*160, y = 62 + r*46;
    bool got = progress.hasBadge(i);
    canvas.fillRoundRect(x, y, 140, 40, 6, got ? pal::dim : pal::bgLine);
    canvas.fillRect(x+8, y+8, 24, 24, got ? pal::yellow : pal::dim);
    if (got) ptext(canvas, "*", x+20, y+21, 2, pal::bg);
    ptext(canvas, BADGE_NAME[i], x+40, y+21, 1, got ? pal::ink : pal::dim, ML_DATUM);
  }
  canvas.pushSprite(0, 0);
}

// ---------- ekran dongucukleri ----------
uint32_t ayarHoldStart = 0;

void loopMenu() {
  bool touching = M5.Touch.getCount() > 0;
  auto t = M5.Touch.getDetail();

  // ayar kilidi (basili tut)
  float hold = 0;
  Rect ar = utilRect(0);
  if (touching && inRect(t.x, t.y, ar)) {
    if (ayarHoldStart == 0) ayarHoldStart = millis();
    hold = (float)(millis() - ayarHoldStart) / 900.0f; if (hold > 1) hold = 1;
    if (millis() - ayarHoldStart > 900) { screen = SC_SETTINGS; ayarHoldStart = 0; drawSettings(); return; }
  } else {
    ayarHoldStart = 0;
  }

  if (t.wasPressed()) {
    for (int i = 0; i < NGAMES; i++) {
      Rect r = cardRect(i);
      if (inRect(t.x, t.y, r)) {
        activeGame = i; screen = SC_GAME;
        GAMES[i]->start(ctx);
        return;
      }
    }
    if (inRect(t.x, t.y, utilRect(1))) { screen = SC_ACHIEVE; drawAchieve(); return; }
    if (inRect(t.x, t.y, utilRect(2))) { screen = SC_CALIB; startCalib(); return; }
    // AYAR: sadece basili tutma ile acilir (kilit)
  }
  drawMenu(hold);
  M5.delay(16);
}

void loopGame() {
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    if (t.x >= HOME_X && t.x <= HOME_X + HOME_W && t.y >= HOME_Y && t.y <= HOME_Y + HOME_H) {
      screen = SC_MENU; leds.off(); drawMenu(); return;
    }
    GAMES[activeGame]->handleTouch(ctx, t.x, t.y);
  }
  SoundGame* g = GAMES[activeGame];
  g->update(ctx, lab.state(), millis(), frame);
  g->draw(canvas, ctx, lab.state(), frame);
}

void loopSettings() {
  auto t = M5.Touch.getDetail();
  Settings& s = progress.settings;
  if (t.wasPressed()) {
    if (t.x >= HOME_X && t.x <= HOME_X + HOME_W && t.y >= HOME_Y && t.y <= HOME_Y + HOME_H) {
      screen = SC_MENU; drawMenu(); return;
    }
    bool changed = false;
    if (t.y >= 46 && t.y <= 70 && t.x >= 150) { s.difficulty ^= 1; changed = true; }
    else if (t.y >= 82 && t.y <= 106) {
      if (t.x >= 150 && t.x <= 174) { if (s.brightness > 40)  s.brightness -= 30; changed = true; }
      if (t.x >= 276 && t.x <= 300) { if (s.brightness < 250) s.brightness += 30; changed = true; }
      M5.Display.setBrightness(s.brightness);
    }
    else if (t.y >= 118 && t.y <= 142 && t.x >= 150) { s.ledOn ^= 1; if (!s.ledOn) leds.off(); changed = true; }
    else if (t.y >= 154 && t.y <= 178 && t.x >= 150) { s.soundOn ^= 1; changed = true; }
    else if (t.y >= 196 && t.y <= 226) { screen = SC_CALIB; startCalib(); return; }
    if (changed) progress.saveSettings();
  }
  drawSettings();
  M5.delay(16);
}

void loopCalib() {
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    if (t.x >= HOME_X && t.x <= HOME_X + HOME_W && t.y >= HOME_Y && t.y <= HOME_Y + HOME_H) {
      screen = SC_MENU; drawMenu(); return;
    }
    if (calPhase == 2) { screen = SC_MENU; drawMenu(); return; }
  }
  drawCalib();
  M5.delay(16);
}

void loopAchieve() {
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) { screen = SC_MENU; drawMenu(); return; }
  drawAchieve();
  M5.delay(30);
}

// ---------- setup / loop ----------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Speaker.end();               // mic & hoparlor ayni anda calisamaz
  M5.Mic.begin();
  M5.Imu.begin();                 // opsiyonel (Ses Ressami sallama, Perde egme)
  progress.begin();
  M5.Display.setBrightness(progress.settings.brightness);
  canvas.setPsram(true);
  canvas.createSprite(320, 240);
  leds.begin();
  lab.begin();
  ctx.leds = &leds;
  ctx.prog = &progress;
  drawMenu();
}

void loop() {
  M5.update();
  readMic();
  frame++;
  switch (screen) {
    case SC_MENU:     loopMenu();     break;
    case SC_GAME:     loopGame();     break;
    case SC_SETTINGS: loopSettings(); break;
    case SC_CALIB:    loopCalib();    break;
    case SC_ACHIEVE:  loopAchieve();  break;
  }
}
