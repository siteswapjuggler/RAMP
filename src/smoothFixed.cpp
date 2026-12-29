// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#include "smoothFixed.h"

// the whole part and the decimals are calculated apart, so that large numbers do not overflow

smooth_fixed smooth_fixed::operator*(smooth_fixed b) const {
    return fromRaw((raw >> 16)*b.raw + (((raw & 0xFFFF)*b.raw) >> 16));
}

smooth_fixed smooth_fixed::operator/(smooth_fixed b) const {
    return fromRaw(raw/b.raw*65536 + raw%b.raw*65536/b.raw);
}
