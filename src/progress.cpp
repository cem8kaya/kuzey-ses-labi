// progress.cpp — Preferences (NVS) ile kalici saklama
#include "progress.h"
#include <Preferences.h>

static Preferences prefs;
static const char* NS = "kuzey";   // NVS namespace

void Progress::begin() {
  prefs.begin(NS, false);
  _stars  = prefs.getInt("stars", 0);
  _badges = prefs.getUInt("badges", 0);
  settings.difficulty = (uint8_t)prefs.getUChar("diff", 0);
  settings.brightness = (uint8_t)prefs.getUChar("bri", 110);
  settings.ledOn      = prefs.getBool("led", true);
  settings.soundOn    = prefs.getBool("snd", true);
  prefs.end();
}

void Progress::save() {
  prefs.begin(NS, false);
  prefs.putInt("stars", _stars);
  prefs.putUInt("badges", _badges);
  prefs.end();
}

void Progress::addStars(int n) {
  if (n <= 0) return;
  _stars += n;
  if (_stars > 0 && !hasBadge(B_FIRST_STAR)) _badges |= (1u << B_FIRST_STAR);
  save();
}

void Progress::unlock(int b) {
  if (b < 0 || b >= 32) return;
  if ((_badges >> b) & 1u) return;   // zaten acik
  _badges |= (1u << b);
  save();
}

int Progress::friendsUnlocked() const {
  int c = 0;
  for (int i = 0; i < FRIEND_COUNT; i++) if (_stars >= FRIEND_THRESHOLDS[i]) c++;
  return c;
}

void Progress::saveSettings() {
  prefs.begin(NS, false);
  prefs.putUChar("diff", settings.difficulty);
  prefs.putUChar("bri",  settings.brightness);
  prefs.putBool("led",   settings.ledOn);
  prefs.putBool("snd",   settings.soundOn);
  prefs.end();
}

void Progress::resetAll() {
  prefs.begin(NS, false);
  prefs.clear();
  prefs.end();
  _stars = 0; _badges = 0;
  settings = Settings();
}
