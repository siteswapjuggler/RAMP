// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#include "RampSmooth.h"

/*-----------------------------
 NUMBERS
 -----------------------------*/

// the same functions for each type of number

template <class N>
static N absolute(N _val) {
    return _val < 0 ? -_val : _val;
}

// speed or acceleration within limits where the calculation cannot overflow
template <class N>
static N within(N _val, N _low, N _high) {
    _val = absolute(_val);
    if (!(_val > 0)) return 0;                      // 0, or not a number
    if (_val < _low) return _low;
    if (_val > _high) return _high;
    return _val;
}

static float keep(float _val)   { return within(_val, 1e-9f, 1e9f); }
static double keep(double _val) { return within(_val, (double)1e-9, (double)1e9); }     // some Teensy read 1e-9 as a float

static float half(float _val)   { return _val*0.5f; }
static double half(double _val) { return _val*0.5f; }

// square root of a product, rounding can make it a tiny negative number
static float root(float a, float b)    { return b > 0 ? sqrtf(a*b) : 0; }
static double root(double a, double b) { return b > 0 ? sqrt(a*b) : 0; }

static void toSeconds(uint32_t _ms, float& _time)  { _time = _ms*0.001f; }
static void toSeconds(uint32_t _ms, double& _time) { _time = _ms*(1/(double)1000); }

static uint32_t toMillis(float _time)  { return (uint32_t)(_time*1000); }
static uint32_t toMillis(double _time) { return (uint32_t)(_time*1000); }

#ifndef __AVR__

// the whole part and the decimals are calculated apart, so that large numbers do not overflow

fixed_number fixed_number::operator*(fixed_number b) const {
    return fromRaw((raw >> 16)*b.raw + (((raw & 0xFFFF)*b.raw) >> 16));
}

fixed_number fixed_number::operator/(fixed_number b) const {
    return fromRaw(raw/b.raw*65536 + raw%b.raw*65536/b.raw);
}

static fixed_number keep(fixed_number _val) {
    return within(_val, fixed_number::fromRaw(256), fixed_number(500000));
}

static fixed_number half(fixed_number _val) {
    return fixed_number::fromRaw(_val.raw/2);
}

static fixed_number root(fixed_number a, fixed_number b) {
    if (b <= 0) return 0;
    uint8_t shift = 0;                              // keep room for the product
    while (a.raw >> 31) { a.raw >>= 2; shift++; }
    while (b.raw >> 31) { b.raw >>= 2; shift++; }
    uint64_t product = (uint64_t)a.raw*b.raw;
    uint32_t result = 0;                            // find the binary digits one by one
    for (uint32_t digit = (uint32_t)1 << 31; digit; digit >>= 1) {
        uint64_t next = result | digit;
        if (next*next <= product) result = next;
    }
    return fixed_number::fromRaw((int64_t)result << shift);
}

// 68719477 is 65536 * 2^20 / 1000
static void toSeconds(uint32_t _ms, fixed_number& _time) {
    _time.raw = ((uint64_t)_ms*68719477) >> 20;
}

static uint32_t toMillis(fixed_number _time) {
    return (uint32_t)((_time.raw*1000) >> 16);
}

#endif

/*-----------------------------
 DISTANCES
 -----------------------------*/

// signed distance between two values, without overflow
template <class N, class T>
static N distance(T _from, T _to) {
    if (_to >= _from) return (N)((uint32_t)_to - (uint32_t)_from);
    return -(N)((uint32_t)_from - (uint32_t)_to);
}

template <class N> static N distance(float _from, float _to)   { return (N)(_to - _from); }
template <class N> static N distance(double _from, double _to) { return (N)(_to - _from); }

// value at a distance from another one, kept within the limits of the type
template <class T, class N>
static T shift(T _from, N _dist) {
    const bool isSigned = (T)-1 < (T)1;
    const T low  = isSigned ? (T)((uint32_t)1 << (8*sizeof(T)-1)) : (T)0;
    const T high = (T)~low;
    if (_dist >= distance<N>(_from, high)) return high;
    if (_dist <= distance<N>(_from, low)) return low;
    if (_dist >= 0) return (T)((uint32_t)_from + (uint32_t)_dist);
    return (T)((uint32_t)_from - (uint32_t)-_dist);
}

template <class N> static float shift(float _from, N _dist)   { return _from + _dist; }
template <class N> static double shift(double _from, N _dist) { return _from + _dist; }

// what to add before the decimals are cut, to get the nearest value
// above 8388608, a 4-byte number has no decimals: adding 0.5 would change it
template <class T, class N>
static N rounding(T, N _val) {
    if (sizeof(N) == 4 && absolute(_val) >= 8388608) return 0;
    return _val < 0 ? -0.5f : 0.5f;
}

template <class N> static N rounding(float, N)  { return 0; }
template <class N> static N rounding(double, N) { return 0; }

/*-----------------------------
 CLASS CONSTRUCTORS
 -----------------------------*/

template <class T, smooth_calc CALC>
_smooth<T,CALC>::_smooth() {
    init((T)0);
}

template <class T, smooth_calc CALC>
_smooth<T,CALC>::_smooth(T _val) {
    init(_val);
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::init(T _val) {
    t       = 0;
    val     = _val;
    A       = _val;
    B       = _val;
    edge    = _val;
    next    = _val;
    turning = false;
    halted  = false;
    rest    = 0;
    speed   = 0;
    speed0  = 0;
    cruise  = 0;
    last    = 0;
    time1   = 0;
    time3   = 0;
    total   = 0;
    slow    = 0;
    tspeed  = 0;
    accel   = 0;
    scale   = 1;
    mode    = SMOOTH_BRAKE;
}

/*-----------------------------
 SMOOTH UPDATE
 -----------------------------*/

template <class T, smooth_calc CALC>
T _smooth<T,CALC>::update() {
    if (!isFinished()) {
        T from;
        number dist = locate(from, millis());
        val = shift(from, dist);
    }
    return val;
}

template <class T, smooth_calc CALC>
typename _smooth<T,CALC>::number _smooth<T,CALC>::elapsed(uint32_t _now) {
    number time;
    toSeconds(_now - t, time);
    return time;
}

// The position is calculated from the start of the move, never from the last update().
// Rare or irregular updates give the same move.
template <class T, smooth_calc CALC>
typename _smooth<T,CALC>::number _smooth<T,CALC>::locate(T& _from, uint32_t _now) {
    number time = elapsed(_now);
    number left = total - time;

    if (left <= 0 && turning) {                     // stopped at the edge: leave for the real target
        t += toMillis(total);
        A = B;
        B = next;
        rest = 0;
        speed = 0;
        turning = false;
        plan();
        time = elapsed(_now);
        left = total - time;
    }

    _from = B;
    if (left <= 0) {
        finish();
        return 0;
    }
    if (left < time3) {                             // braking
        speed = last + slow*left;
        return -(half(speed + last)*left);
    }

    _from = A;
    if (time < time1) {                             // changing speed
        speed = accel*time;
        speed = cruise > speed0 ? speed0 + speed : speed0 - speed;
        return rest + half(speed0 + speed)*time;
    }
    speed = cruise;
    return rest + half(speed0 + cruise)*time1 + cruise*(time - time1);
}

/*-----------------------------
 SMOOTH SCALE
 -----------------------------*/

template <class T, smooth_calc CALC>
T _smooth<T,CALC>::toValue(T _val, given _exact) {
    if (scale == 1) return _val;
    _exact = _exact*scale;
    return shift((T)0, _exact + rounding(_val, _exact));
}

template <class T, smooth_calc CALC>
typename _smooth<T,CALC>::number _smooth<T,CALC>::toSpeed(given _val) {
    return keep((number)(_val*scale));
}

/*-----------------------------
 SMOOTH CALCULATION
 -----------------------------*/

template <class T, smooth_calc CALC>
typename _smooth<T,CALC>::number _smooth<T,CALC>::ahead(T _val) {
    number dist = distance<number>(A, _val) - rest;
    return speed < 0 ? -dist : dist;
}

template <class T, smooth_calc CALC>
typename _smooth<T,CALC>::number _smooth<T,CALC>::stopping() {
    number actual = absolute(speed);
    return half(actual)*(actual/accel);
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::restart() {
    uint32_t now = millis();                        // read once: no time is lost between two moves
    T from = val;
    number dist = 0;
    if (!isFinished()) dist = locate(from, now);
    val  = shift(from, dist);
    rest = dist - distance<number>(from, val);
    A = val;
    if (speed == 0 || ahead(B) >= 0) edge = B;      // otherwise already turning back
    turning = false;
    t = now;
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::plan() {
    number dist = distance<number>(A, B) - rest;
    speed0 = speed;
    last   = 0;
    time1  = 0;
    time3  = 0;
    number time2 = 0;                               // seconds at constant speed

    if (tspeed > 0 && accel > 0) {
        number brake = stopping();
        bool down = dist < (speed < 0 ? -brake : brake);    // way to go, once the actual speed is stopped
        cruise = down ? -tspeed : tspeed;
        time1  = absolute(cruise - speed0)/accel;
        time3  = tspeed/accel;
        time2  = (dist - half(speed0 + cruise)*time1 - half(cruise)*time3)/cruise;

        if (!(time2 >= 0)) {                        // too short to reach the target speed
            number peak = root(accel, (down ? -dist : dist) + brake);
            cruise = down ? -peak : peak;
            time1  = (peak - (down ? -speed0 : speed0))/accel;
            time2  = 0;
            time3  = peak/accel;
            if (time1 < 0) time1 = 0;
        }
        slow = down ? -accel : accel;
    }
    else if (tspeed > 0) {                          // no acceleration: constant speed
        cruise = dist < 0 ? -tspeed : tspeed;
        speed0 = cruise;
        time2  = dist/cruise;
    }

    total = time1 + time2 + time3;
    if (!(total > 0)) finish();
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::brake(T _end, bool _dead) {
    number room = ahead(_end);
    B      = _end;
    speed0 = speed;
    cruise = speed;
    last   = 0;
    time1  = 0;

    if (_dead) {
        last  = root(accel, (stopping() - room)*2);
        if (speed < 0) last = -last;
    }
    time3 = absolute(room*2/(speed + last));
    total = time3;
    if (time3 > 0) slow = (speed - last)/time3;
    else if (!turning) finish();
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::halt() {
    number need = 0;
    if (accel > 0 && speed != 0) {
        number room = ahead(edge);
        need = stopping();
        if (mode != SMOOTH_ALLOW && room >= 0 && need > room) {     // too close to stop in time
            brake(edge, mode == SMOOTH_CLAMP);
            return;
        }
    }
    B      = shift(A, speed < 0 ? rest - need : rest + need);
    speed0 = speed;
    cruise = 0;
    time1  = need > 0 ? absolute(speed)/accel : need;
    time3  = 0;
    total  = time1;
    if (!(total > 0)) finish();
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::finish() {
    val   = B;
    speed = 0;
    total = 0;
}

/*-----------------------------
 SMOOTH ACTIONS
 -----------------------------*/

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::start(T _val, number _tspeed, number _accel) {
    restart();
    halted = false;
    tspeed = _tspeed;
    accel  = _accel;

    if (mode != SMOOTH_ALLOW && speed != 0 && tspeed > 0 && accel > 0) {
        T end = ahead(_val) < 0 ? edge : _val;      // to turn back, stop at the edge first
        number room = ahead(end);
        if (room >= 0 && stopping() > room) {       // too close to stop in time
            next    = _val;
            turning = end != _val;
            brake(end, mode == SMOOTH_CLAMP);
            return;
        }
    }
    B = _val;
    plan();
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::change(number _tspeed, number _accel) {
    if (!halted) {
        start(getTarget(), _tspeed, _accel);
        return;
    }
    restart();                                      // after stop(), keep stopping
    tspeed = _tspeed;
    accel  = _accel;
    halt();
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::stop() {
    if (isFinished()) return;
    halted = true;
    change(tspeed, accel);
}

/*-----------------------------
 SMOOTH GETTERS
 -----------------------------*/

template <class T, smooth_calc CALC>
T _smooth<T,CALC>::getValue() {
    return val;
}

template <class T, smooth_calc CALC>
T _smooth<T,CALC>::getTarget() {
    return turning ? next : B;
}

template <class T, smooth_calc CALC>
float _smooth<T,CALC>::getSpeed() {
    return (float)speed;
}

template <class T, smooth_calc CALC>
float _smooth<T,CALC>::getTargetSpeed() {
    return (float)tspeed;
}

template <class T, smooth_calc CALC>
float _smooth<T,CALC>::getAcceleration() {
    return (float)accel;
}

/*-----------------------------
 SMOOTH STATES
 -----------------------------*/

template <class T, smooth_calc CALC>
bool _smooth<T,CALC>::isFinished() {
    return !turning && total == 0;
}

template <class T, smooth_calc CALC>
bool _smooth<T,CALC>::isRunning() {
    return !isFinished();
}

/*-----------------------------
 SMOOTH SETTERS
 -----------------------------*/

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::setTargetSpeed(given _tspeed) {
    if (_tspeed == 0) stop();
    else change(toSpeed(_tspeed), accel);
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::setAcceleration(given _accel) {
    change(tspeed, toSpeed(_accel));
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::setScale(given _scale) {
    if (_scale != 0) scale = _scale;
}

template <class T, smooth_calc CALC>
void _smooth<T,CALC>::setOvershoot(enum overshoot_mode _mode) {
    mode = _mode;
}

/*-----------------------------
 EXPLICIT DECLARATION
 -----------------------------*/

// the linker only keeps what the sketch uses
#define SMOOTH_CLASS(T) \
    template class _smooth<T,SMOOTH_FLOAT>; \
    template class _smooth<T,SMOOTH_DOUBLE>; \
    template class _smooth<T,SMOOTH_NOFLOAT>;

SMOOTH_CLASS(unsigned char)
SMOOTH_CLASS(char)
SMOOTH_CLASS(int)
SMOOTH_CLASS(unsigned int)
SMOOTH_CLASS(long)
SMOOTH_CLASS(unsigned long)
SMOOTH_CLASS(float)
SMOOTH_CLASS(double)
