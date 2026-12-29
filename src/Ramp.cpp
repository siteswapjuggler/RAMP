// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#include "Ramp.h"
#include <limits.h>

/*-----------------------------
 CLASS CONSTRUCTORS
 -----------------------------*/

template <class T>
_ramp<T>::_ramp() {
    init((T)0);
}

template <class T>
_ramp<T>::_ramp(T _val) {
    init(_val);
}

template <class T>
void _ramp<T>::init(T _val) {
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

template <class T>
T _ramp<T>::update() {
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
            float u = (float)pos/(float)dur;
            if (u < 1) u = curve(u,mode);           // u can be rounded to 1
            val = ramp_interp(A, B, u);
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

// interpolate as float, then stay within the limits of an integer type
template<typename T>
static T interp_within(T A, T B, float u, T low, T high) {
  float y = ramp_interp((float)A, (float)B, u);
  if (y <= (float)low) return low;
  if (y >= (float)high) return high;    // (float)high can be rounded above high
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
 RAMP ACTIONS
 -----------------------------*/

template <class T>
__attribute__((noinline))       // a sketch with several go() stays small
T _ramp<T>::start(T _val, unsigned long _dur, ramp_mode _mode, loop_mode _loop, ramp_function _curve) {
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

template <class T>
void _ramp<T>::pause() {
    if (automated && !paused) t = millis() - t;     // stop the clock
    paused = true;
}

template <class T>
void _ramp<T>::resume() {
    if (automated && paused) t = millis() - t;      // restart the clock
    paused = false;
}

/*-----------------------------
 RAMP STATES
 -----------------------------*/

template <class T>
bool _ramp<T>::isFinished() {
    if (speed==FORWARD)
        return (pos==dur);
    if (speed==BACKWARD)
        return (pos==0);
    return false;
}

template <class T>
bool _ramp<T>::isRunning() {
    return (!isFinished() && !paused);
}

template <class T>
bool _ramp<T>::isPaused() {
    return (paused);
}

/*-----------------------------
 RAMP SETTERS
 -----------------------------*/

template <class T>
void _ramp<T>::setGrain(unsigned long _grain) {
    grain = _grain;
}

template <class T>
void _ramp<T>::setAutomation(bool _automated) {
    if (_automated != automated && !paused) t = millis() - t;       // stop or restart the clock
    automated = _automated;
}

/*-----------------------------
 RAMP GETTERS
 -----------------------------*/

template <class T>
float _ramp<T>::getCompletion() {
    if (dur == 0) return (float) 100.;
    unsigned long val = (uint64_t)pos*10000/dur;    // rounded down, 100 only at the end
    return val/100.0f;
}

template <class T>
unsigned long _ramp<T>::getDuration() {
    return dur;
}

template <class T>
unsigned long _ramp<T>::getPosition() {
    return pos;
}

template <class T>
T _ramp<T>::getValue() {
    return val;
}

template <class T>
T _ramp<T>::getOrigin() {
    return A;
}

template <class T>
T _ramp<T>::getTarget() {
    return B;
}


/*-----------------------------
 EXPLICIT DECLARATION
 -----------------------------*/

template class _ramp<char>;
template class _ramp<unsigned char>;
template class _ramp<int>;
template class _ramp<unsigned int>;
template class _ramp<long>;
template class _ramp<unsigned long>;
template class _ramp<float>;
template class _ramp<double>;
template class _ramp<rgbColor>;

/*-----------------------------
 GENERIC FUNCTIONS
 -----------------------------*/

float powin(float k, uint8_t p) {
    return powf(k,p);
}

// inlined in every curve, whereas powout is a public function
static inline __attribute__((always_inline)) float calc_powout(float k, uint8_t p) {
    return 1-powf(1-k,p);
}

float powout(float k, uint8_t p) {
    return calc_powout(k,p);
}

// on AVR, powf(k,2) and k*k are slightly different: the compiler must not choose
#ifdef __AVR__
__attribute__((noinline, noclone))
#endif
float powinout(float k, uint8_t p) {
    k *= 2;
    if (k<1)
        return 0.5f*powf(k,p);
    return 1-0.5f*fabsf(powf(2-k,p));
}

// on ESP8266, sinf and cosf take about 500 bytes of RAM more than sin and cos
#ifdef ESP8266
static float ramp_sin(float x) { return sin((double)x); }
static float ramp_cos(float x) { return cos((double)x); }
#else
static float ramp_sin(float x) { return sinf(x); }
static float ramp_cos(float x) { return cosf(x); }
#endif

// shared by the three BOUNCE modes
static float bounce_out(float k) {
    if (k < (1/2.75f))
        return 7.5625f*k*k;
    if (k < (2/2.75f)) {
        k -= 1.5f/2.75f;
        return 7.5625f*k*k+0.75f;
    }
    if (k < (2.5f/2.75f)) {
        k -= (2.25f/2.75f);
        return 7.5625f*k*k+0.9375f;
    }
    k -= (2.625f/2.75f);
    return 7.5625f*k*k+0.984375f;
}

// body of ramp_any_curve and of every ramp_curve
static inline __attribute__((always_inline)) float calc_curve(float k, ramp_mode m) {

    float a, p, s;
    
    switch (m) {
        case QUADRATIC_IN:
            return powin(k,2);
            
        case QUADRATIC_OUT:
            return calc_powout(k,2);
            
        case QUADRATIC_INOUT:
            return powinout(k,2);
            
        case CUBIC_IN:
            return powin(k,3);
            
        case CUBIC_OUT:
            return calc_powout(k,3);
            
        case CUBIC_INOUT:
            return powinout(k,3);
            
        case QUARTIC_IN:
            return powin(k,4);
            
        case QUARTIC_OUT:
            return calc_powout(k,4);
            
        case QUARTIC_INOUT:
            return powinout(k,4);
            
        case QUINTIC_IN:
            return powin(k,5);
            
        case QUINTIC_OUT:
            return calc_powout(k,5);
            
        case QUINTIC_INOUT:
            return powinout(k,5);
            
        case SINUSOIDAL_IN:
            return 1-ramp_cos(k*((float)M_PI/2));
            
        case SINUSOIDAL_OUT:
            return ramp_sin(k*((float)M_PI/2));
            
        case SINUSOIDAL_INOUT:
            return -0.5f*(ramp_cos((float)M_PI*k)-1);
            
        case EXPONENTIAL_IN:
            return powf(2,10*(k-1));
            
        case EXPONENTIAL_OUT:
            return (1-powf(2,-10*k));
            
        case EXPONENTIAL_INOUT:
            k *= 2.0f;
            if (k<1)
                return 0.5f*powf(2,10*(k-1));
            k--;
            return 0.5f*(2-powf(2,-10*k));
            
        case CIRCULAR_IN:
            return -(sqrtf(1-k*k)-1);
            
        case CIRCULAR_OUT:
            k--;
            return sqrtf(1-k*k);
            
        case CIRCULAR_INOUT:
            k *= 2;
            if (k<1)
                return -0.5f*(sqrtf(1-k*k)-1);
            k -= 2;
            return 0.5f*(sqrtf(1-k*k)+1);
            
        case ELASTIC_IN:
            k -= 1;
            a = 1;
            p = 0.3f*1.5f;
            s = p*asinf(1/a) / (2*(float)M_PI);
            return -a*powf(2,10*k)*ramp_sin((k-s)*(2*(float)M_PI)/p);
            
        case ELASTIC_OUT:
            a = 1;
            p = 0.3f;
            s = p*asinf(1/a) / (2*(float)M_PI);
            return (a*powf(2,-10*k)*ramp_sin((k-s)*(2*(float)M_PI)/p)+1);
            
            
        case ELASTIC_INOUT:
            k = k*2 - 1;
            a = 1;
            p = 0.3f*1.5f;
            s = p*asinf(1/a) / (2*(float)M_PI);
            if ((k + 1) < 1)
                return -0.5f*a*powf(2,10*k)*ramp_sin((k-s)*(2*(float)M_PI)/p);
            return a*powf(2,-10*k)*ramp_sin((k-s)*(2*(float)M_PI)/p)*0.5f+1;
            
        case BACK_IN:
            s = 1.70158f;
            return k*k*((s+1)*k-s);
            
        case BACK_OUT:
            k--;
            s = 1.70158f;
            return k*k*((s+1)*k+s)+1;
            
        case BACK_INOUT:
            k *= 2;
            s = 1.70158f;
            s *= 1.525f;
            if (k < 1)
                return 0.5f*k*k*((s+1)*k-s);
            k -= 2;
            return 0.5f*k*k*((s+1)*k+s)+1;
            
        case BOUNCE_IN:
            return 1-bounce_out(1-k);
            
        case BOUNCE_OUT:
            return bounce_out(k);
            
        case BOUNCE_INOUT:
            if (k < 0.5f) {
                return (1-bounce_out(1-k*2))*0.5f;
            }
            return bounce_out(k*2-1)*0.5f+0.5f;
            break;
            
        case LINEAR:
        default:
            return k;
    }
}

float ramp_calc(float k, ramp_mode m) {
    if (k == 0 || k == 1)
        return k;
    return ramp_any_curve(k,m);
}

float ramp_any_curve(float k, ramp_mode m) {
    return calc_curve(k,m);
}

// M is a constant: the compiler only keeps its own case
template <ramp_mode M>
float ramp_curve(float k, ramp_mode) {
    return calc_curve(k,M);
}

// on AVR, a section per curve lets the linker remove those that are not used
#ifdef __AVR__
#define RAMP_SECTION(M) __attribute__((section(".text.ramp_curve_" #M)))
#else
#define RAMP_SECTION(M)
#endif

#define RAMP_CURVE(M) template RAMP_SECTION(M) float ramp_curve<M>(float, ramp_mode);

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
