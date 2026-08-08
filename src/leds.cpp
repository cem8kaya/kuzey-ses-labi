// leds.cpp — Adafruit NeoPixel ile 10x SK6812 (GPIO25, GRB)
#include "leds.h"
#include <Adafruit_NeoPixel.h>

#define LED_PIN  25
#define LED_N    10

static Adafruit_NeoPixel strip(LED_N, LED_PIN, NEO_GRB + NEO_KHZ800);

void Leds::begin() {
  strip.begin();
  strip.setBrightness(70);
  strip.clear();
  strip.show();
}

void Leds::off() { strip.clear(); strip.show(); }

void Leds::vu(float level) {
  if (level < 0) level = 0;
  if (level > 1) level = 1;
  strip.setBrightness(70);
  int lit = (int)(level * LED_N + 0.5f);
  for (int i = 0; i < LED_N; i++) {
    uint32_t c = 0;
    if (i < lit) {
      float t = (float)i / (LED_N - 1);            // 0..1 yesil->sari->kirmizi
      uint8_t r = (t < 0.5f) ? (uint8_t)(t * 2 * 255) : 255;
      uint8_t g = (t < 0.5f) ? 255 : (uint8_t)((1 - (t - 0.5f) * 2) * 255);
      c = strip.Color(r, g, 0);
    }
    strip.setPixelColor(i, c);
  }
  strip.show();
}

void Leds::rainbow(uint8_t phase, float bright) {
  if (bright < 0) bright = 0;
  if (bright > 1) bright = 1;
  strip.setBrightness((uint8_t)(30 + bright * 90));
  for (int i = 0; i < LED_N; i++) {
    uint16_t hue = (uint16_t)((phase * 256) + i * (65536 / LED_N));
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue)));
  }
  strip.show();
}

void Leds::solid(uint8_t r, uint8_t g, uint8_t b) {
  strip.setBrightness(70);
  for (int i = 0; i < LED_N; i++) strip.setPixelColor(i, strip.Color(r, g, b));
  strip.show();
}

void Leds::flash(uint8_t r, uint8_t g, uint8_t b) {
  strip.setBrightness(140);
  for (int i = 0; i < LED_N; i++) strip.setPixelColor(i, strip.Color(r, g, b));
  strip.show();
}