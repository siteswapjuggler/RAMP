// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#ifndef smoothFixed_h
#define smoothFixed_h

#include "Arduino.h"

// Number in fixed point, used by SMOOTH_NOFLOAT instead of a float.
// It is an integer that counts 65536ths of a unit: 65536 is 1, 98304 is 1.5

struct smooth_fixed {
    int64_t raw;

    smooth_fixed() {}
    smooth_fixed(float _val)  : raw(fromDecimal(_val)) {}
    smooth_fixed(double _val) : raw(fromDecimal(_val)) {}
    template <class V> smooth_fixed(V _val) : raw((int64_t)_val*65536) {}       // any integer

    explicit operator uint32_t() const { return (uint32_t)(raw >> 16); }        // without the decimals
    explicit operator float() const { return (float)raw/65536; }

    // when a sketch gives constants, the compiler does this calculation itself
    template <class V> static int64_t fromDecimal(V _val) {
        if (_val >= (V)1e10) return (int64_t)10000000000*65536;
        if (_val <= (V)-1e10) return (int64_t)-10000000000*65536;
        return _val == _val ? (int64_t)(_val*65536) : 0;                        // 0 when it is not a number
    }

    static smooth_fixed fromRaw(int64_t _raw) {
        smooth_fixed number;
        number.raw = _raw;
        return number;
    }

    smooth_fixed operator*(smooth_fixed) const;
    smooth_fixed operator/(smooth_fixed) const;
    smooth_fixed operator+(smooth_fixed b) const { return fromRaw(raw + b.raw); }
    smooth_fixed operator-(smooth_fixed b) const { return fromRaw(raw - b.raw); }
    smooth_fixed operator-() const               { return fromRaw(-raw); }

    bool operator<(smooth_fixed b) const  { return raw < b.raw; }
    bool operator>(smooth_fixed b) const  { return raw > b.raw; }
    bool operator<=(smooth_fixed b) const { return raw <= b.raw; }
    bool operator>=(smooth_fixed b) const { return raw >= b.raw; }
    bool operator==(smooth_fixed b) const { return raw == b.raw; }
    bool operator!=(smooth_fixed b) const { return raw != b.raw; }
};

#endif /* smoothFixed_h */
