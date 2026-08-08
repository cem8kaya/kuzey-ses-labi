// theme.h — 8-bit (Atari tarzi) palet + cizim yardimcilari
#pragma once
#include <M5Unified.h>
#include <math.h>

static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace pal {
  const uint16_t bg     = rgb(12,12,30);
  const uint16_t bgLine = rgb(22,22,48);
  const uint16_t ink    = rgb(232,232,248);
  const uint16_t cyan   = rgb(80,230,240);
  const uint16_t magenta= rgb(240,90,200);
  const uint16_t green  = rgb(96,222,112);
  const uint16_t yellow = rgb(250,215,72);
  const uint16_t orange = rgb(250,150,60);
  const uint16_t red    = rgb(240,84,84);
  const uint16_t blue   = rgb(80,140,240);
  const uint16_t purple = rgb(172,112,232);
  const uint16_t dim    = rgb(60,64,100);
}

extern M5Canvas canvas;                 // geri tampon (main.cpp)

const int HOME_X = 6, HOME_Y = 6, HOME_W = 46, HOME_H = 32;

// koyu arka plan + hafif tarama cizgileri (retro CRT hissi)
static inline void bg8(M5Canvas& g) {
  g.fillScreen(pal::bg);
  for (int y = 0; y < 240; y += 3) g.drawFastHLine(0, y, 320, pal::bgLine);
}

// bloklu (pixel) yazi: font 1 + buyutme
static inline void ptext(M5Canvas& g, const char* s, int x, int y, int size, uint16_t col, uint8_t datum = MC_DATUM) {
  g.setTextColor(col); g.setTextDatum(datum); g.setTextFont(1); g.setTextSize(size);
  g.drawString(s, x, y);
}

// geri (ev) butonu
static inline void homeButton(M5Canvas& g) {
  g.fillRoundRect(HOME_X, HOME_Y, HOME_W, HOME_H, 6, pal::dim);
  int cx = HOME_X + HOME_W/2, cy = HOME_Y + HOME_H/2;
  g.fillTriangle(cx+6, cy-8, cx+6, cy+8, cx-8, cy, pal::ink);
}

// 10 bloklu VU olcer
static inline void vuMeter(M5Canvas& g, int x, int y, int w, int h, float level) {
  const int n = 10, gap = 3;
  int bw = (w - gap*(n-1)) / n;
  int lit = (int)(level * n + 0.5f);
  for (int i = 0; i < n; i++) {
    uint16_t c = pal::dim;
    if (i < lit) c = (i < 6) ? pal::green : (i < 8) ? pal::yellow : pal::red;
    g.fillRect(x + i*(bw+gap), y, bw, h, c);
  }
}

// dalga formu osiloskobu (chunky)
static inline void scope(M5Canvas& g, const int16_t* wave, int nW, int x, int y, int w, int h, uint16_t col) {
  int mid = y + h/2;
  g.drawFastHLine(x, mid, w, pal::dim);
  int step = w / nW; if (step < 1) step = 1;
  for (int i = 0; i < nW; i++) {
    int v = wave[i] / 300;
    if (v >  h/2) v =  h/2;
    if (v < -h/2) v = -h/2;
    int bx = x + i*step, bw = step > 1 ? step-1 : 1;
    if (v >= 0) g.fillRect(bx, mid - v, bw, v + 1, col);
    else        g.fillRect(bx, mid,     bw, -v + 1, col);
  }
}