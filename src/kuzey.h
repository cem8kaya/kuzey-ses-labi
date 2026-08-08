// kuzey.h — 8-bit pixel karakter "Kuzey" (ifadeler + animasyon)
#pragma once
#include <M5Unified.h>

enum Expr { EX_SLEEP, EX_HAPPY, EX_SING, EX_SAD };

// cx,cy: merkez; px: piksel buyuklugu; e: ifade; frame: animasyon; level: 0..1 (ziplama)
void drawKuzey(int cx, int cy, int px, Expr e, int frame, float level);