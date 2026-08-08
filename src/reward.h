// reward.h — opsiyonel kisa odul melodisi (I2S mic<->hoparlor guvenli gecisi)
//
// Core2'de mikrofon ve hoparlor ayni I2S'i paylasir. Bu yuzden SADECE olay
// aninda (her karede DEGIL) mikrofonu birakip kisa jingle calariz, sonra
// mikrofona geri doneriz. Gecis sirasinda birkaç kare ses olcumu kaybi normaldir.
#pragma once
#include <M5Unified.h>

// kisa, yukselen "basari" jingle'i. soundOn=false ise hiçbir sey yapmaz.
static inline void rewardJingle(bool soundOn) {
  if (!soundOn) return;
  M5.Mic.end();
  M5.Speaker.begin();
  M5.Speaker.setVolume(120);
  static const int notes[] = { 784, 988, 1319 };   // G5, B5, E6
  for (int i = 0; i < 3; i++) {
    M5.Speaker.tone(notes[i], 90);
    M5.delay(95);
  }
  M5.Speaker.stop();
  M5.Speaker.end();
  M5.Mic.begin();
}
