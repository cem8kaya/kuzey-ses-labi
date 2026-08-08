// leds.h — EduKit dahili 10x SK6812 (GPIO25) surucusu
#pragma once
#include <stdint.h>

class Leds {
public:
  void begin();
  void off();
  void vu(float level);                        // seviyeye gore VU (yesil->kirmizi)
  void rainbow(uint8_t phase, float bright);   // dans: gokkusagi
  void solid(uint8_t r, uint8_t g, uint8_t b); // sabit renk
  void flash(uint8_t r, uint8_t g, uint8_t b); // parlak flas
};