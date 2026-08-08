// progress.h — kalici ilerleme (yildiz + rozet) ve ayarlar (ESP32 NVS / Preferences)
//
// Tum NVS anahtarlari tek modulde toplanir. Cihaz kapansa da veriler saklanir.
#pragma once
#include <stdint.h>

// ---- basari rozetleri (bit indeksleri) ----
enum Badge {
  B_FIRST_STAR = 0,   // ilk yildiz kazanildi
  B_PITCH      = 1,   // Yuksek/Alcak: hedefe ulasildi
  B_BREATH     = 2,   // Nefes Balonu: balon dolduruldu
  B_RHYTHM     = 3,   // Ritim Ustasi: tam isabet
  B_PAINTER    = 4,   // Ses Ressami: ilk boyama
  B_SIZE       = 5,   // Buyut-Kucult: hedefte kalindi
  BADGE_COUNT  = 6
};

// yildiz esiklerinde acilan kozmetik arkadas/kostum sayisi
static const int FRIEND_THRESHOLDS[] = { 3, 10, 25, 50 };
static const int FRIEND_COUNT = 4;

struct Settings {
  uint8_t difficulty = 0;    // 0 = Kolay, 1 = Normal
  uint8_t brightness = 110;  // ekran parlakligi 40..250
  bool    ledOn      = true;
  bool    soundOn    = true;
};

class Progress {
public:
  Settings settings;

  void begin();                    // NVS ac + degerleri yukle
  int  stars() const { return _stars; }
  void addStars(int n);            // ekle + kaydet (ilk yildiz rozetini de acar)
  bool hasBadge(int b) const { return (_badges >> b) & 1u; }
  void unlock(int b);              // rozet ac + kaydet (zaten aciksa no-op)
  int  friendsUnlocked() const;    // yildiz sayisina gore acilan arkadas sayisi
  void saveSettings();             // ayarlari NVS'e yaz
  void resetAll();                 // (bakim) her seyi sil

private:
  int      _stars  = 0;
  uint32_t _badges = 0;
  void save();                     // yildiz + rozet yaz
};
