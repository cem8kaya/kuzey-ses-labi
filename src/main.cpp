// main.cpp — Kuzey'in Ses Laboratuvari (M5Unified + dogrudan M5GFX, LVGL yok)
#include <M5Unified.h>
#include <cstdio>
#include "theme.h"
#include "audio.h"
#include "leds.h"
#include "kuzey.h"

M5Canvas canvas(&M5.Display);   // geri tampon (150KB PSRAM)

SoundLab lab;
Leds     leds;

static const int MIC_N = 256;
static int16_t   micBuf[MIC_N];

enum Mode { M_MENU, M_DANCE, M_CLAP, M_QUIET, M_LAB };
Mode mode = M_MENU;

uint32_t frame = 0;
uint8_t  phase = 0;
uint32_t awakeUntil = 0;   // CLAP modu
int      claps = 0;        // CLAP modu
int      danceStars = 0;   // DANCE modu
float    danceHold = 0;
float    calm = 0;         // QUIET modu 0..1

// ---------- mikrofon okuma (dusuk CPU: DMA dolarken bekle) ----------
void readMic() {
  if (!M5.Mic.isEnabled()) return;
  if (M5.Mic.record(micBuf, MIC_N, 16000)) {
    while (M5.Mic.isRecording()) M5.delay(1);
  }
  lab.process(micBuf, MIC_N, millis());
}

// ---------- menu ----------
struct Rect { int x, y, w, h; };
Rect tileRect(int i) {
  int gap = 12, tw = (320 - gap*3) / 2, th = 64, top = 70;
  int r = i/2, c = i%2;
  return { gap + c*(tw+gap), top + r*(th+12), tw, th };
}
const char* MENU_TITLE[] = {
  "DANS ETTIR", "ALKISLA UYANDIR", "SESSIZ OL", "SES OLCER"
};
const uint16_t MENU_COL[] = { pal::magenta, pal::cyan, pal::green, pal::yellow };

void drawMenu() {
  bg8(canvas);
  ptext(canvas, "KUZEY'IN SES LABI", 160, 22, 2, pal::cyan);
  ptext(canvas, "bir deney sec", 160, 46, 1, pal::ink);
  for (int i = 0; i < 4; i++) {
    Rect r = tileRect(i);
    canvas.fillRoundRect(r.x, r.y, r.w, r.h, 8, pal::dim);
    canvas.fillRoundRect(r.x, r.y, r.w, 6, 3, MENU_COL[i]);   // ust serit
    ptext(canvas, MENU_TITLE[i], r.x + r.w/2, r.y + r.h/2 + 4, 1, pal::ink);
    canvas.fillRect(r.x + r.w/2 - 10, r.y + 18, 20, 20, MENU_COL[i]);
  }
  canvas.pushSprite(0, 0);
}

// ---------- ortak alt panel (her modda) ----------
void drawCommon(const char* title, const char* prompt, uint16_t tcol) {
  bg8(canvas);
  homeButton(canvas);
  ptext(canvas, title, 160, 16, 2, tcol);
  if (prompt) ptext(canvas, prompt, 160, 40, 1, pal::ink);
  const SoundState& s = lab.state();
  scope(canvas, s.wave, WAVE_W, 40, 176, 240, 26, pal::cyan);
  vuMeter(canvas, 40, 212, 240, 14, s.level);
}

void bandLabel() {
  const SoundState& s = lab.state();
  const char* t = (s.band == 2) ? "YUKSEK" : (s.band == 0) ? "SESSIZ" : "ORTA";
  uint16_t c   = (s.band == 2) ? pal::red : (s.band == 0) ? pal::green : pal::yellow;
  ptext(canvas, t, 160, 162, 1, c);
}

// ---------- modlar ----------
void runDance() {
  const SoundState& s = lab.state();
  drawCommon("DANS!", "KUZEY'I DANS ETTIR", pal::magenta);
  Expr e = (s.level > 0.25f) ? EX_SING : EX_HAPPY;
  drawKuzey(160, 104, 10, e, frame, s.level);
  bandLabel();
  // dans yildizlari: yeterince yuksek tutunca kazan
  if (s.level > 0.30f) { danceHold += 0.03f; if (danceHold >= 1) { danceHold = 0; danceStars++; } }
  else danceHold *= 0.98f;
  char b[24]; snprintf(b, sizeof(b), "YILDIZ: %d", danceStars);
  ptext(canvas, b, 268, 40, 1, pal::yellow, MR_DATUM);
  canvas.pushSprite(0, 0);
  phase += (uint8_t)(2 + s.level * 10);
  leds.rainbow(phase, 0.2f + s.level);
}

void runClap() {
  const SoundState& s = lab.state();
  if (s.clap) { awakeUntil = millis() + 2500; claps++; leds.flash(255,255,255); }
  bool awake = millis() < awakeUntil;
  drawCommon("UYAN!", "ALKISLA, KUZEY UYANSIN", pal::cyan);
  drawKuzey(160, 104, 10, awake ? EX_HAPPY : EX_SLEEP, frame, awake ? 0.3f : 0.0f);
  char b[24]; snprintf(b, sizeof(b), "ALKIS: %d", claps);
  ptext(canvas, b, 268, 40, 1, pal::cyan, MR_DATUM);
  canvas.pushSprite(0, 0);
  if (awake) { phase += 6; leds.rainbow(phase, 0.7f); }
  else       leds.solid(8, 8, 40);
}

void runQuiet() {
  const SoundState& s = lab.state();
  if      (s.band == 0) { calm += 0.02f; if (calm > 1) calm = 1; }
  else if (s.band == 2) { calm -= 0.06f; if (calm < 0) calm = 0; }
  drawCommon("SSS...", "SESSIZ BIR SES CIKAR", pal::green);
  Expr e = (s.band == 2) ? EX_SAD : EX_HAPPY;
  drawKuzey(160, 104, 10, e, frame, 0.0f);
  bandLabel();
  // sukunet cubugu
  int bw = (int)(calm * 200);
  canvas.drawRect(60, 150, 200, 8, pal::dim);
  canvas.fillRect(60, 150, bw, 8, pal::green);
  canvas.pushSprite(0, 0);
  if (s.band == 2) leds.solid(120, 20, 20);
  else             leds.solid((uint8_t)(10 + calm*20), (uint8_t)(40 + calm*120), 30);
}

void runLab() {
  const SoundState& s = lab.state();
  drawCommon("SES OLCER", nullptr, pal::yellow);
  Expr e = (s.band == 2) ? EX_SING : (s.band == 0) ? EX_SLEEP : EX_HAPPY;
  drawKuzey(160, 100, 9, e, frame, s.level);
  bandLabel();
  char b[24]; snprintf(b, sizeof(b), "TEPE: %d", s.peak);
  ptext(canvas, b, 268, 40, 1, pal::orange, MR_DATUM);
  canvas.pushSprite(0, 0);
  leds.vu(s.level);
}

// ---------- setup / loop ----------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Speaker.end();               // mic & hoparlor ayni anda calisamaz
  M5.Mic.begin();
  M5.Display.setBrightness(110);
  canvas.setPsram(true);
  canvas.createSprite(320, 240);
  leds.begin();
  lab.begin();
  drawMenu();
}

void loop() {
  M5.update();
  readMic();
  frame++;
  auto t = M5.Touch.getDetail();

  if (mode == M_MENU) {
    if (t.wasPressed()) {
      for (int i = 0; i < 4; i++) {
        Rect r = tileRect(i);
        if (t.x >= r.x && t.x <= r.x + r.w && t.y >= r.y && t.y <= r.y + r.h) {
          mode = (Mode)(M_DANCE + i);
          claps = 0; danceStars = 0; danceHold = 0; calm = 0; awakeUntil = 0;
          break;
        }
      }
    }
    M5.delay(20);
    return;
  }

  // oyun icinde: geri butonu -> menu
  if (t.wasPressed() && t.x >= HOME_X && t.x <= HOME_X + HOME_W && t.y >= HOME_Y && t.y <= HOME_Y + HOME_H) {
    mode = M_MENU; leds.off(); drawMenu();
    return;
  }

  switch (mode) {
    case M_DANCE: runDance(); break;
    case M_CLAP:  runClap();  break;
    case M_QUIET: runQuiet(); break;
    case M_LAB:   runLab();   break;
    default: break;
  }
}