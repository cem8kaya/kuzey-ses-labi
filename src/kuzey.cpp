// kuzey.cpp — pixel govde gridi + ifade katmani
#include "kuzey.h"
#include "theme.h"
#include <math.h>

// govde: O=outline, L=govde(camgobegi), W=karin(acik)
static const char* BODY[] = {
  "....OOOOOO....",
  "..OOLLLLLLOO..",
  ".OLLLLLLLLLLO.",
  "OLLLLLLLLLLLLO",
  "OLLLLLLLLLLLLO",
  "OLLWWWWWWWWLLO",
  "OLLWWWWWWWWLLO",
  "OLLWWWWWWWWLLO",
  ".OLLWWWWWWLLO.",
  ".OLLLLLLLLLLO.",
  "..OOLLLLLLOO..",
  "...OO....OO...",
  "..OOO....OOO..",
};
static const int ROWS = 13, COLS = 14;

static const uint16_t C_DARK  = rgb(28,80,150);
static const uint16_t C_BODY  = rgb(80,196,235);
static const uint16_t C_BELLY = rgb(228,244,255);
static const uint16_t C_FACE  = rgb(22,32,64);

static void note(int x, int y, uint16_t col) {
  canvas.fillCircle(x, y + 6, 3, col);   // nota kafasi
  canvas.fillRect(x + 2, y - 4, 2, 12, col); // sap
}

void drawKuzey(int cx, int cy, int px, Expr e, int frame, float level) {
  int w = COLS * px, h = ROWS * px;
  int bounce = 0;
  if (e == EX_SING) bounce = -(int)(fabsf(sinf(frame * 0.5f)) * (6 + level * 12));
  int ox = cx - w/2, oy = cy - h/2 + bounce;

  // --- govde ---
  for (int r = 0; r < ROWS; r++) {
    const char* row = BODY[r];
    for (int c = 0; c < COLS; c++) {
      uint16_t col;
      switch (row[c]) {
        case 'O': col = C_DARK;  break;
        case 'L': col = C_BODY;  break;
        case 'W': col = C_BELLY; break;
        default:  continue;
      }
      canvas.fillRect(ox + c*px, oy + r*px, px, px, col);
    }
  }

  // --- gozler ---
  int eyeY = oy + 3*px;
  int lx = ox + 3*px, rx = ox + 9*px;
  if (e == EX_SLEEP) {
    canvas.fillRect(lx, eyeY + px/2, 2*px, px/2, C_FACE);
    canvas.fillRect(rx, eyeY + px/2, 2*px, px/2, C_FACE);
  } else {
    canvas.fillRect(lx, eyeY, 2*px, 2*px, C_BELLY);
    canvas.fillRect(rx, eyeY, 2*px, 2*px, C_BELLY);
    int pd = 0;
    if (e == EX_SING) pd = (((frame/8) % 3) - 1) * (px/3); // hafif goz gezinmesi
    canvas.fillRect(lx + px/2 + pd, eyeY + px/2, px, px, C_FACE);
    canvas.fillRect(rx + px/2 + pd, eyeY + px/2, px, px, C_FACE);
  }

  // --- agiz ---
  int mx = cx, my = oy + 6*px;
  if (e == EX_SING) {
    canvas.fillCircle(mx, my + px/2, px, C_FACE);           // acik "O"
  } else if (e == EX_SAD) {
    canvas.fillRect(mx-2*px, my+px, px, px, C_FACE);        // asagi kavis
    canvas.fillRect(mx-1*px, my,   2*px, px, C_FACE);
    canvas.fillRect(mx+1*px, my+px, px, px, C_FACE);
  } else { // HAPPY / gulumseme
    canvas.fillRect(mx-2*px, my,   px, px, C_FACE);
    canvas.fillRect(mx-1*px, my+px, 2*px, px, C_FACE);
    canvas.fillRect(mx+1*px, my,   px, px, C_FACE);
  }

  // --- aksesuarlar ---
  if (e == EX_SLEEP) {
    ptext(canvas, "z", ox + w + 2,  oy + 4,  1, pal::ink);
    ptext(canvas, "Z", ox + w + 10, oy - 8,  2, pal::ink);
    ptext(canvas, "Z", ox + w + 22, oy - 24, 3, pal::ink);
  } else if (e == EX_SING) {
    int ny = oy - 6 + (int)(sinf(frame * 0.4f) * 4);
    note(ox - 10, ny,      pal::yellow);
    note(ox + w + 6, ny+4, pal::magenta);
  }
}