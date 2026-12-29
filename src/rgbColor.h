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

// other types of numbers, the smaller ones such as uint8_t use the int version
inline rgbColor operator*(rgbColor c, int k) { return c * (float)k; }
inline rgbColor operator*(rgbColor c, unsigned int k) { return c * (float)k; }
inline rgbColor operator*(rgbColor c, long k) { return c * (float)k; }
inline rgbColor operator*(rgbColor c, unsigned long k) { return c * (float)k; }
inline rgbColor operator*(rgbColor c, double k) { return c * (float)k; }
inline rgbColor operator*(int k, rgbColor c) { return c * (float)k; }
inline rgbColor operator*(unsigned int k, rgbColor c) { return c * (float)k; }
inline rgbColor operator*(long k, rgbColor c) { return c * (float)k; }
inline rgbColor operator*(unsigned long k, rgbColor c) { return c * (float)k; }
inline rgbColor operator*(double k, rgbColor c) { return c * (float)k; }

inline rgbColor& operator*=(rgbColor& c, float k) {
  c = c * k;
  return c;
}

#endif /* rgbColor_h */