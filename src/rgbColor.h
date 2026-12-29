// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#ifndef rgbColor_h
#define rgbColor_h

#include "Arduino.h"

/*-----------------------------
 COLOR STRUCTURE
 -----------------------------*/

union rgbColor {
  uint32_t value;
  struct {
    uint8_t b;
    uint8_t g;
    uint8_t r;
    uint8_t _;
  };
  rgbColor(uint32_t v=0) : value(v & 0x00FFFFFF) {}
  operator uint32_t() const { return value & 0x00FFFFFF; }
};

inline uint8_t rgb_scale8(uint8_t c, float k) {
  float y = (float)c * k;
  y = (y >= 0.0f) ? (y + 0.5f) : 0.0f;
  if (y > 255.0f) return 255;
  return (uint8_t)y;
}

inline rgbColor operator*(rgbColor c, float k) {
  rgbColor out = 0;
  out.r = rgb_scale8(c.r, k);
  out.g = rgb_scale8(c.g, k);
  out.b = rgb_scale8(c.b, k);
  return out;
}

inline rgbColor operator*(float k, rgbColor c) {
  return c * k;
}

inline rgbColor& operator*=(rgbColor& c, float k) {
  c = c * k;
  return c;
}

#endif /* rgbColor_h */