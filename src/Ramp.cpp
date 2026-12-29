// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#include "Ramp.h"
#include <limits.h>

/*-----------------------------
 CLASS CONSTRUCTORS
 -----------------------------*/

template <class T, calc_mode CALC>
_ramp<T,CALC>::_ramp() {
    init((T)0);
}

template <class T, calc_mode CALC>
_ramp<T,CALC>::_ramp(T _val) {
    init(_val);
}

template <class T, calc_mode CALC>
void _ramp<T,CALC>::init(T _val) {
    A         = _val;
    B         = _val;
    val       = _val;
    mode      = NONE;
    t         = millis();
    dur       = 0;
    pos       = 0;
    excess    = 0;
    curve     = nullptr;
    grain     = 10;
    loop      = ONCEFORWARD;
    speed     = FORWARD;
    paused    = false;
    automated = true;
}

/*-----------------------------
 RAMP UPDATE
 -----------------------------*/

template <class T, calc_mode CALC>
T _ramp<T,CALC>::update() {
    bool doUpdate = true;
    unsigned long newTime = t;      // manual mode leaves t unchanged
    unsigned long delta = grain;
    
    if (automated) {
        newTime = millis();
        delta = newTime - t;
        doUpdate = delta >= grain;
    }
    
    if (mode != NONE && !paused && doUpdate) {

        t = newTime;

        if (isFinished()) {
            // loops: the excess of a round belongs to the next one
            switch (loop) {
                case LOOPFORWARD:
                    pos = excess;
                    break;
                case LOOPBACKWARD:
                    pos = dur - excess;
                    break;
                case FORTHANDBACK:
                case BACKANDFORTH:
                    switch (speed) {
                        case FORWARD:
                            speed = BACKWARD;
                            pos = dur - excess;
                            break;
                        case BACKWARD:
                            speed = FORWARD;
                            pos = excess;
                            break;
                    }
                    break;
                
                case ONCEBACKWARD:
                case ONCEFORWARD:
                default:
                    break;
            }
        }        

        // update ramp position within limits
        switch (speed) {
            case FORWARD:
                if (delta < dur - pos) {
                    pos += delta;
                }
                else {
                    excess = delta - (dur - pos);
                    pos = dur;
                }
                break;
            case BACKWARD:
                if (delta < pos) {
                    pos -= delta;
                }
                else {
                    excess = delta - pos;
                    pos = 0;
                }
                break;
        }

        // no catch-up after a whole round, nor in manual mode
        if (!automated or excess >= dur) excess = 0;

        // update value according to the new position, both ends are exact
        if (pos == dur or A == B) {
            val = B;
        }
        else if (pos == 0) {
            val = A;
        }
        else {
            number u = calc_progress(pos, dur, mode, curve);
            val = calc_value(A, B, u, calc_type<CALC>());
        }
    }
    
    return val;
}

/*-----------------------------
 TYPE ABSTRACTION
 -----------------------------*/

template<> float ramp_interp(float A, float B, float u) {
  return A + (B - A)*u;
}

template<> double ramp_interp(double A, double B, float u) {
  return A + (B - A)*u;
}

// interpolate as float or double, then stay within the limits of an integer type
template<typename T, typename N>
static T interp_within(T A, T B, N u, T low, T high) {
  N y = (N)A + ((N)B - (N)A)*u;
  if (y <= (N)low) return low;
  if (y >= (N)high) return high;    // (float)high can be rounded above high
  return (T)y;
}

template<> char ramp_interp(char A, char B, float u) {
  return interp_within<char>(A, B, u, CHAR_MIN, CHAR_MAX);
}

template<> int ramp_interp(int A, int B, float u) {
  return interp_within<int>(A, B, u, INT_MIN, INT_MAX);
}

template<> unsigned int ramp_interp(unsigned int A, unsigned int B, float u) {
  return interp_within<unsigned int>(A, B, u, 0, UINT_MAX);
}

template<> long ramp_interp(long A, long B, float u) {
  return interp_within<long>(A, B, u, LONG_MIN, LONG_MAX);
}

template<> unsigned long ramp_interp(unsigned long A, unsigned long B, float u) {
  return interp_within<unsigned long>(A, B, u, 0, ULONG_MAX);
}

// plain overloads, so that ramp_interp(0, myByte, u) is accepted too
uint8_t ramp_interp(uint8_t A, uint8_t B, float u) {
  return interp_within<uint8_t>(A, B, u, 0, UINT8_MAX);
}

uint16_t ramp_interp(uint16_t A, uint16_t B, float u) {
  return interp_within<uint16_t>(A, B, u, 0, UINT16_MAX);
}

uint32_t ramp_interp(uint32_t A, uint32_t B, float u) {
  return interp_within<uint32_t>(A, B, u, 0, UINT32_MAX);
}

rgbColor ramp_interp(rgbColor A, rgbColor B, float u) {
  rgbColor output = 0;
  output.r = ramp_interp(A.r, B.r, u);
  output.g = ramp_interp(A.g, B.g, u);
  output.b = ramp_interp(A.b, B.b, u);
  return output;
}

/*-----------------------------
 CALCULATION MODES
 -----------------------------*/

// progress of the ramp once its curve is applied: 0 at the origin, 1 at the target
template <typename N>
static N calc_progress(unsigned long pos, unsigned long dur, ramp_mode mode, ramp_function<N> curve) {
    N k = (N)pos/(N)dur;
    return (k < 1) ? curve(k,mode) : k;             // k can be rounded to 1
}

// in fixed point, 65536 is 1
static int32_t calc_progress(unsigned long pos, unsigned long dur, ramp_mode mode, ramp_function<int32_t> curve) {
    int32_t k = 0;

    // long division, one bit after the other
    if (dur > 0x7FFFFFFF) {                         // leave room to double pos
        dur >>= 1;
        pos >>= 1;
    }
    for (uint8_t i = 0; i < 16; i++) {
        pos <<= 1;
        k <<= 1;
        if (pos >= dur) {
            pos -= dur;
            k++;
        }
    }
    if (pos >= dur - pos) k++;                      // round to the nearest

    if (k == 0) k = 1;                              // the ramp has already left its origin
    return (k < 65536) ? curve(k,mode) : k;
}

// limits of an integer type
template <typename T> static T lowest()  { return ((T)-1 < (T)1) ? (T)(1UL << (8*sizeof(T)-1)) : 0; }
template <typename T> static T highest() { return (T)~lowest<T>(); }

// part u of a distance, u is between 0 and 1, rest tells if a fractional part has been removed
static unsigned long calc_part(unsigned long distance, float u, bool &rest) {
    float part = distance*u;
    unsigned long whole = part;
    rest = (whole != part);
    return whole;
}

static unsigned long calc_part(unsigned long distance, int32_t u, bool &rest) {
    unsigned long low = (distance & 0xFFFF)*u;      // in two halves, to stay within 32 bits
    rest = (low & 0xFFFF) != 0;
    return (distance >> 16)*u + (low >> 16);
}

// start from an integer and only calculate the displacement
template <typename T, typename N>
static T calc_move(T A, T B, N u, N one) {
    bool up = B > A;
    unsigned long distance = up ? (unsigned long)B - (unsigned long)A : (unsigned long)A - (unsigned long)B;
    bool beyond = true;
    bool rest;

    if (u < 0) {                    // some curves first move away from the target
        u = -u;
        up = !up;
    }
    else if (u >= one) {            // or go past it
        u -= one;
        A = B;
    }
    else {
        beyond = false;
    }
    distance = calc_part(distance, u, rest);
    if (beyond) rest = false;       // less than one unit can come from the imprecision of the curve

    // stay within the type, and round towards 0 like a conversion from float does
    if (up) {
        if (distance >= (unsigned long)highest<T>() - (unsigned long)A) return highest<T>();
        A = (unsigned long)A + distance;
        if (rest && A < 0) A++;
    }
    else {
        if (distance >= (unsigned long)A - (unsigned long)lowest<T>()) return lowest<T>();
        A = (unsigned long)A - distance;
        if (rest && A > 0) A--;
    }
    return A;
}

// value of the ramp for a progress u, in each calculation mode

template <typename T>
static T calc_value(T A, T B, float u, calc_type<RAMP_FLOAT>) {
    return ramp_interp(A, B, u);
}

template <typename T>
static T calc_value(T A, T B, float u, calc_type<RAMP_DELTA>) {
    return calc_move(A, B, u, 1.0f);
}
static float calc_value(float A, float B, float u, calc_type<RAMP_DELTA>) {
    return ramp_interp(A, B, u);
}
static double calc_value(double A, double B, float u, calc_type<RAMP_DELTA>) {
    return ramp_interp(A, B, u);
}
static rgbColor calc_value(rgbColor A, rgbColor B, float u, calc_type<RAMP_DELTA>) {
    return ramp_interp(A, B, u);
}

template <typename T>
static T calc_value(T A, T B, double u, calc_type<RAMP_DOUBLE>) {
    return interp_within(A, B, u, lowest<T>(), highest<T>());
}
static float calc_value(float A, float B, double u, calc_type<RAMP_DOUBLE>) {
    return A + ((double)B - A)*u;
}
static double calc_value(double A, double B, double u, calc_type<RAMP_DOUBLE>) {
    return A + (B - A)*u;
}
static rgbColor calc_value(rgbColor A, rgbColor B, double u, calc_type<RAMP_DOUBLE>) {
    return ramp_interp(A, B, (float)u);             // float is enough for 8 bits
}

template <typename T>
static T calc_value(T A, T B, int32_t u, calc_type<RAMP_NOFLOAT>) {
    return calc_move(A, B, u, (int32_t)65536);
}
static float calc_value(float A, float B, int32_t u, calc_type<RAMP_NOFLOAT>) {
    return ramp_interp(A, B, u/65536.0f);
}
static double calc_value(double A, double B, int32_t u, calc_type<RAMP_NOFLOAT>) {
    return ramp_interp(A, B, u/65536.0f);
}
static rgbColor calc_value(rgbColor A, rgbColor B, int32_t u, calc_type<RAMP_NOFLOAT> calc) {
    rgbColor output = 0;
    output.r = calc_value(A.r, B.r, u, calc);
    output.g = calc_value(A.g, B.g, u, calc);
    output.b = calc_value(A.b, B.b, u, calc);
    return output;
}

/*-----------------------------
 RAMP ACTIONS
 -----------------------------*/

template <class T, calc_mode CALC>
__attribute__((noinline))       // a sketch with several go() stays small
T _ramp<T,CALC>::start(T _val, unsigned long _dur, ramp_mode _mode, loop_mode _loop, ramp_function<number> _curve) {
    A      = val;
    B      = _val;
    mode   = _mode;
    curve  = _curve;
    dur    = (_mode == NONE) ? 0 : _dur;    // NONE goes straight to the target
    t      = automated ? millis() : 0;
    excess = 0;
    
    if (dur == 0) val  = B;
    
    if (_loop < ONCEBACKWARD) {
        pos   = 0;
        speed = FORWARD;
    }
    else {
        pos   = dur;
        speed = BACKWARD;
    }
    loop   = _loop;
    paused = false;
    return val;
}

template <class T, calc_mode CALC>
void _ramp<T,CALC>::pause() {
    if (automated && !paused) t = millis() - t;     // stop the clock
    paused = true;
}

template <class T, calc_mode CALC>
void _ramp<T,CALC>::resume() {
    if (automated && paused) t = millis() - t;      // restart the clock
    paused = false;
}

/*-----------------------------
 RAMP STATES
 -----------------------------*/

template <class T, calc_mode CALC>
bool _ramp<T,CALC>::isFinished() {
    if (speed==FORWARD)
        return (pos==dur);
    if (speed==BACKWARD)
        return (pos==0);
    return false;
}

template <class T, calc_mode CALC>
bool _ramp<T,CALC>::isRunning() {
    return (!isFinished() && !paused);
}

template <class T, calc_mode CALC>
bool _ramp<T,CALC>::isPaused() {
    return (paused);
}

/*-----------------------------
 RAMP SETTERS
 -----------------------------*/

template <class T, calc_mode CALC>
void _ramp<T,CALC>::setGrain(unsigned long _grain) {
    grain = _grain;
}

template <class T, calc_mode CALC>
void _ramp<T,CALC>::setAutomation(bool _automated) {
    if (_automated != automated && !paused) t = millis() - t;       // stop or restart the clock
    automated = _automated;
}

/*-----------------------------
 RAMP GETTERS
 -----------------------------*/

template <class T, calc_mode CALC>
float _ramp<T,CALC>::getCompletion() {
    if (dur == 0) return (float) 100.;
    unsigned long val = (uint64_t)pos*10000/dur;    // rounded down, 100 only at the end
    return val/100.0f;
}

template <class T, calc_mode CALC>
unsigned long _ramp<T,CALC>::getDuration() {
    return dur;
}

template <class T, calc_mode CALC>
unsigned long _ramp<T,CALC>::getPosition() {
    return pos;
}

template <class T, calc_mode CALC>
T _ramp<T,CALC>::getValue() {
    return val;
}

template <class T, calc_mode CALC>
T _ramp<T,CALC>::getOrigin() {
    return A;
}

template <class T, calc_mode CALC>
T _ramp<T,CALC>::getTarget() {
    return B;
}


/*-----------------------------
 EXPLICIT DECLARATION
 -----------------------------*/

#define RAMP_TYPE(T) \
    template class _ramp<T,RAMP_FLOAT>; \
    template class _ramp<T,RAMP_DELTA>; \
    template class _ramp<T,RAMP_DOUBLE>; \
    template class _ramp<T,RAMP_NOFLOAT>;

RAMP_TYPE(char)
RAMP_TYPE(unsigned char)
RAMP_TYPE(int)
RAMP_TYPE(unsigned int)
RAMP_TYPE(long)
RAMP_TYPE(unsigned long)
RAMP_TYPE(float)
RAMP_TYPE(double)
RAMP_TYPE(rgbColor)

/*-----------------------------
 GENERIC FUNCTIONS
 -----------------------------*/

// same names for float and double
static inline float  ramp_pow(float x, float y)   { return powf(x,y); }
static inline double ramp_pow(double x, double y) { return pow(x,y); }
static inline float  ramp_sqrt(float x)           { return sqrtf(x); }
static inline double ramp_sqrt(double x)          { return sqrt(x); }
static inline float  ramp_asin(float x)           { return asinf(x); }
static inline double ramp_asin(double x)          { return asin(x); }
static inline float  ramp_abs(float x)            { return fabsf(x); }
static inline double ramp_abs(double x)           { return fabs(x); }
static inline double ramp_sin(double x)           { return sin(x); }
static inline double ramp_cos(double x)           { return cos(x); }

// on ESP8266, sinf and cosf take about 500 bytes of RAM more than sin and cos
#ifdef ESP8266
static float ramp_sin(float x) { return sin((double)x); }
static float ramp_cos(float x) { return cos((double)x); }
#else
static float ramp_sin(float x) { return sinf(x); }
static float ramp_cos(float x) { return cosf(x); }
#endif

// inlined in every curve
template <typename N>
static inline __attribute__((always_inline)) N calc_powin(N k, uint8_t p) {
    return ramp_pow(k,p);
}

template <typename N>
static inline __attribute__((always_inline)) N calc_powout(N k, uint8_t p) {
    return 1-ramp_pow(1-k,p);
}

// on AVR, powf(k,2) and k*k are slightly different: the compiler must not choose
template <typename N>
#ifdef __AVR__
__attribute__((noinline, noclone))
#endif
static N calc_powinout(N k, uint8_t p) {
    k *= 2;
    if (k<1)
        return (N)0.5*ramp_pow(k,p);
    return 1-(N)0.5*ramp_abs(ramp_pow(2-k,p));
}

float powin(float k, uint8_t p) {
    return calc_powin(k,p);
}

float powout(float k, uint8_t p) {
    return calc_powout(k,p);
}

float powinout(float k, uint8_t p) {
    return calc_powinout(k,p);
}

// shared by the three BOUNCE modes
template <typename N>
static N bounce_out(N k) {
    if (k < (1/(N)2.75))
        return (N)7.5625*k*k;
    if (k < (2/(N)2.75)) {
        k -= (N)1.5/(N)2.75;
        return (N)7.5625*k*k+(N)0.75;
    }
    if (k < ((N)2.5/(N)2.75)) {
        k -= ((N)2.25/(N)2.75);
        return (N)7.5625*k*k+(N)0.9375;
    }
    k -= ((N)2.625/(N)2.75);
    return (N)7.5625*k*k+(N)0.984375;
}

// body of ramp_any_curve and of every ramp_curve, in float or double
template <typename N>
static inline __attribute__((always_inline)) N calc_curve(N k, ramp_mode m) {

    N a, p, s;
    
    switch (m) {
        case QUADRATIC_IN:
            return calc_powin(k,2);
            
        case QUADRATIC_OUT:
            return calc_powout(k,2);
            
        case QUADRATIC_INOUT:
            return calc_powinout(k,2);
            
        case CUBIC_IN:
            return calc_powin(k,3);
            
        case CUBIC_OUT:
            return calc_powout(k,3);
            
        case CUBIC_INOUT:
            return calc_powinout(k,3);
            
        case QUARTIC_IN:
            return calc_powin(k,4);
            
        case QUARTIC_OUT:
            return calc_powout(k,4);
            
        case QUARTIC_INOUT:
            return calc_powinout(k,4);
            
        case QUINTIC_IN:
            return calc_powin(k,5);
            
        case QUINTIC_OUT:
            return calc_powout(k,5);
            
        case QUINTIC_INOUT:
            return calc_powinout(k,5);
            
        case SINUSOIDAL_IN:
            return 1-ramp_cos(k*((N)M_PI/2));
            
        case SINUSOIDAL_OUT:
            return ramp_sin(k*((N)M_PI/2));
            
        case SINUSOIDAL_INOUT:
            return -(N)0.5*(ramp_cos((N)M_PI*k)-1);
            
        case EXPONENTIAL_IN:
            return ramp_pow(2,10*(k-1));
            
        case EXPONENTIAL_OUT:
            return (1-ramp_pow(2,-10*k));
            
        case EXPONENTIAL_INOUT:
            k *= (N)2.0;
            if (k<1)
                return (N)0.5*ramp_pow(2,10*(k-1));
            k--;
            return (N)0.5*(2-ramp_pow(2,-10*k));
            
        case CIRCULAR_IN:
            return -(ramp_sqrt(1-k*k)-1);
            
        case CIRCULAR_OUT:
            k--;
            return ramp_sqrt(1-k*k);
            
        case CIRCULAR_INOUT:
            k *= 2;
            if (k<1)
                return -(N)0.5*(ramp_sqrt(1-k*k)-1);
            k -= 2;
            return (N)0.5*(ramp_sqrt(1-k*k)+1);
            
        case ELASTIC_IN:
            k -= 1;
            a = 1;
            p = (N)0.3*(N)1.5;
            s = p*ramp_asin(1/a) / (2*(N)M_PI);
            return -a*ramp_pow(2,10*k)*ramp_sin((k-s)*(2*(N)M_PI)/p);
            
        case ELASTIC_OUT:
            a = 1;
            p = (N)0.3;
            s = p*ramp_asin(1/a) / (2*(N)M_PI);
            return (a*ramp_pow(2,-10*k)*ramp_sin((k-s)*(2*(N)M_PI)/p)+1);
            
            
        case ELASTIC_INOUT:
            k = k*2 - 1;
            a = 1;
            p = (N)0.3*(N)1.5;
            s = p*ramp_asin(1/a) / (2*(N)M_PI);
            if ((k + 1) < 1)
                return -(N)0.5*a*ramp_pow(2,10*k)*ramp_sin((k-s)*(2*(N)M_PI)/p);
            return a*ramp_pow(2,-10*k)*ramp_sin((k-s)*(2*(N)M_PI)/p)*(N)0.5+1;
            
        case BACK_IN:
            s = (N)1.70158;
            return k*k*((s+1)*k-s);
            
        case BACK_OUT:
            k--;
            s = (N)1.70158;
            return k*k*((s+1)*k+s)+1;
            
        case BACK_INOUT:
            k *= 2;
            s = (N)1.70158;
            s *= (N)1.525;
            if (k < 1)
                return (N)0.5*k*k*((s+1)*k-s);
            k -= 2;
            return (N)0.5*k*k*((s+1)*k+s)+1;
            
        case BOUNCE_IN:
            return 1-bounce_out(1-k);
            
        case BOUNCE_OUT:
            return bounce_out(k);
            
        case BOUNCE_INOUT:
            if (k < (N)0.5) {
                return (1-bounce_out(1-k*2))*(N)0.5;
            }
            return bounce_out(k*2-1)*(N)0.5+(N)0.5;
            break;
            
        case LINEAR:
        default:
            return k;
    }
}

/*-----------------------------
 FIXED POINT CURVES
 -----------------------------*/

// 65536 is 1, and the constants were chosen for the smallest error: 0.011 % at worst

// product of two numbers between 0 and 1, but 1*1 would exceed 32 bits
static inline uint32_t fixed_mul(uint32_t a, uint32_t b) {
    return (a*b + 32768) >> 16;
}

static uint32_t fixed_pow(uint32_t k, uint8_t p) {
    uint32_t y = k;
    while (--p) y = fixed_mul(y,k);
    return y;
}

// k*(1-k)*(a-b*k), bends a line while keeping both ends
static uint32_t fixed_bend(uint32_t k, uint16_t a, uint16_t b) {
    return fixed_mul(fixed_mul(k, 65536-k), a - fixed_mul(b,k));
}

// 1-cos(k), where 1 is a quarter turn
static uint32_t fixed_sine(uint32_t k) {
    k = fixed_mul(k,k);
    return k + fixed_bend(k, 15304, 1251);
}

// 2^(-10*k)
static uint32_t fixed_exp(uint32_t k) {
    k *= 10;
    uint32_t part = k & 0xFFFF;
    return (65536 - part/2 - fixed_bend(part, 12562, 2597)) >> (k >> 16);
}

// square root of a number multiplied by 65536, found bit after bit
static uint32_t fixed_sqrt(uint32_t x) {
    uint32_t root = 0;
    for (uint32_t bit = 0x8000; bit; bit >>= 1) {
        uint32_t test = root | bit;
        if (test*test <= x) root = test;
    }
    return root;
}

// 2^(-10*k)*cos(k), the cosine makes turns/4096 quarter turns
static int32_t fixed_elastic(uint32_t k, uint16_t turns) {
    uint32_t angle = k*turns >> 12;
    uint8_t quarter = angle >> 16;
    angle &= 0xFFFF;
    if (quarter & 1) angle = 0xFFFF - angle;
    int32_t y = fixed_mul(fixed_exp(k), 65536 - fixed_sine(angle));
    return ((quarter + 1) & 2) ? -y : y;            // the cosine is negative in the quarters 1 and 2
}

static uint32_t fixed_bounce(uint32_t k) {
    uint16_t start = 0;
    int32_t top = 0;
    if (k > 59578)      { top = 62557; start = 64512; }
    else if (k > 47662) { top = 53620; start = 61440; }
    else if (k > 23831) { top = 35747; start = 49152; }
    top -= k;
    return start + (((uint32_t)(top*top)/16*121) >> 16);    // 121/16 is 7.5625
}

// body of ramp_any_curve and of every ramp_curve, in fixed point
static inline __attribute__((always_inline)) int32_t calc_curve(int32_t k, ramp_mode m) {

    if (m < QUADRATIC_IN || m > BOUNCE_INOUT)       // LINEAR
        return k;

    // an OUT curve is the IN curve seen from its other end, and INOUT is one after the other
    uint8_t rank = m - QUADRATIC_IN;
    uint8_t side = rank % 3;
    bool out   = (side == 1);
    bool inout = (side == 2);
    bool flip  = out || (inout && k > 32768);
    int32_t y;

    if (flip) k = 65536 - k;
    if (inout) k *= 2;
    if (k == 65536) return 32768;                   // middle of an INOUT curve

    switch (m - side) {
        case SINUSOIDAL_IN:
            y = fixed_sine(k);
            break;

        case EXPONENTIAL_IN:
            y = fixed_exp(65536-k);
            break;

        case CIRCULAR_IN:
            y = 65536 - fixed_sqrt((uint32_t)(65536-k)*(65536+k));
            break;

        case ELASTIC_IN:
            y = fixed_elastic(65536-k, out ? 54613 : 36409);
            break;

        case BACK_IN:
            y = fixed_mul(k,k);
            y = fixed_mul(y,k) - fixed_mul(fixed_mul(y, 65536-k), inout ? 170060 : 111515);
            break;

        case BOUNCE_IN:
            y = 65536 - fixed_bounce(65536-k);
            break;

        default:                                    // QUADRATIC_IN to QUINTIC_IN
            y = fixed_pow(k, rank/3 + 2);
            break;
    }

    if (inout) y >>= 1;
    return flip ? 65536 - y : y;
}

/*-----------------------------
 CHOICE OF THE CURVE
 -----------------------------*/

float ramp_calc(float k, ramp_mode m) {
    if (k == 0 || k == 1)
        return k;
    return ramp_any_curve(k,m);
}

template <typename N>
N ramp_any_curve(N k, ramp_mode m) {
    return calc_curve(k,m);
}

template float ramp_any_curve(float, ramp_mode);
template double ramp_any_curve(double, ramp_mode);
template int32_t ramp_any_curve(int32_t, ramp_mode);

// M is a constant: the compiler only keeps its own case
template <ramp_mode M, typename N>
N ramp_curve(N k, ramp_mode) {
    return calc_curve(k,M);
}

// on AVR, a section per curve lets the linker remove those that are not used
#ifdef __AVR__
#define RAMP_SECTION(M,N) __attribute__((section(".text.ramp_curve_" #M "_" #N)))
#else
#define RAMP_SECTION(M,N)
#endif

#define RAMP_CURVE(M) \
    template RAMP_SECTION(M,float) float ramp_curve<M>(float, ramp_mode); \
    template RAMP_SECTION(M,double) double ramp_curve<M>(double, ramp_mode); \
    template RAMP_SECTION(M,int32_t) int32_t ramp_curve<M>(int32_t, ramp_mode);

RAMP_CURVE(LINEAR)
RAMP_CURVE(QUADRATIC_IN)
RAMP_CURVE(QUADRATIC_OUT)
RAMP_CURVE(QUADRATIC_INOUT)
RAMP_CURVE(CUBIC_IN)
RAMP_CURVE(CUBIC_OUT)
RAMP_CURVE(CUBIC_INOUT)
RAMP_CURVE(QUARTIC_IN)
RAMP_CURVE(QUARTIC_OUT)
RAMP_CURVE(QUARTIC_INOUT)
RAMP_CURVE(QUINTIC_IN)
RAMP_CURVE(QUINTIC_OUT)
RAMP_CURVE(QUINTIC_INOUT)
RAMP_CURVE(SINUSOIDAL_IN)
RAMP_CURVE(SINUSOIDAL_OUT)
RAMP_CURVE(SINUSOIDAL_INOUT)
RAMP_CURVE(EXPONENTIAL_IN)
RAMP_CURVE(EXPONENTIAL_OUT)
RAMP_CURVE(EXPONENTIAL_INOUT)
RAMP_CURVE(CIRCULAR_IN)
RAMP_CURVE(CIRCULAR_OUT)
RAMP_CURVE(CIRCULAR_INOUT)
RAMP_CURVE(ELASTIC_IN)
RAMP_CURVE(ELASTIC_OUT)
RAMP_CURVE(ELASTIC_INOUT)
RAMP_CURVE(BACK_IN)
RAMP_CURVE(BACK_OUT)
RAMP_CURVE(BACK_INOUT)
RAMP_CURVE(BOUNCE_IN)
RAMP_CURVE(BOUNCE_OUT)
RAMP_CURVE(BOUNCE_INOUT)
