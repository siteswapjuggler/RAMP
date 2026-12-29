// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#ifndef RampSmooth_h
#define RampSmooth_h

#include "Arduino.h"

/*-----------------------------
 MODES ENUM
 -----------------------------*/

// what to do when the target is too close to stop in time
enum overshoot_mode : uint8_t {
    SMOOTH_ALLOW        = 0x00,                     // go past the target, then come back
    SMOOTH_BRAKE        = 0x01,                     // brake harder, to stop on the target
    SMOOTH_CLAMP        = 0x02                      // stop dead on the target
};

enum smooth_calc : uint8_t {
    SMOOTH_FLOAT        = 0x00,                     // everything in float
    SMOOTH_DOUBLE       = 0x01,                     // everything in double, for 32-bit boards
    SMOOTH_NOFLOAT      = 0x02                      // integers use fixed point, for 32-bit boards
};

// to choose another mode, define SMOOTH_CALC before including RampSmooth.h, in the same way in every file
#ifndef SMOOTH_CALC
#define SMOOTH_CALC SMOOTH_FLOAT
#endif

/*-----------------------------
 FIXED POINT NUMBER
 -----------------------------*/

// used by SMOOTH_NOFLOAT instead of a float
// it is an integer that counts 65536ths of a unit: 65536 is 1, 98304 is 1.5
// on AVR it is not smaller than a float, so it is left out

#ifndef __AVR__
struct fixed_number {
    int64_t raw;

    fixed_number() {}
    fixed_number(float _val)  : raw(fromDecimal(_val)) {}
    fixed_number(double _val) : raw(fromDecimal(_val)) {}
    template <class V> fixed_number(V _val) : raw((int64_t)_val*65536) {}       // any integer

    explicit operator uint32_t() const { return (uint32_t)(raw >> 16); }        // without the decimals
    explicit operator float() const { return (float)raw/65536; }

    // when a sketch gives constants, the compiler does this calculation itself
    template <class V> static int64_t fromDecimal(V _val) {
        if (_val >= (V)1e10) return (int64_t)10000000000*65536;
        if (_val <= (V)-1e10) return (int64_t)-10000000000*65536;
        return _val == _val ? (int64_t)(_val*65536) : 0;                        // 0 when it is not a number
    }

    static fixed_number fromRaw(int64_t _raw) {
        fixed_number number;
        number.raw = _raw;
        return number;
    }

    fixed_number operator*(fixed_number) const;
    fixed_number operator/(fixed_number) const;
    fixed_number operator+(fixed_number b) const { return fromRaw(raw + b.raw); }
    fixed_number operator-(fixed_number b) const { return fromRaw(raw - b.raw); }
    fixed_number operator-() const               { return fromRaw(-raw); }

    bool operator<(fixed_number b) const  { return raw < b.raw; }
    bool operator>(fixed_number b) const  { return raw > b.raw; }
    bool operator<=(fixed_number b) const { return raw <= b.raw; }
    bool operator>=(fixed_number b) const { return raw >= b.raw; }
    bool operator==(fixed_number b) const { return raw == b.raw; }
    bool operator!=(fixed_number b) const { return raw != b.raw; }
};
#endif

/*-----------------------------
 NUMBER TYPES
 -----------------------------*/

// for each calculation mode: number is used to calculate, given is what the sketch writes
template <class T, smooth_calc CALC> struct smooth_type { typedef float number;         typedef float given; };
template <class T> struct smooth_type<T,SMOOTH_DOUBLE>  { typedef double number;        typedef double given; };

#ifndef __AVR__
template <class T> struct smooth_type<T,SMOOTH_NOFLOAT> { typedef fixed_number number;  typedef double given; };
template <> struct smooth_type<float,SMOOTH_NOFLOAT>    { typedef float number;         typedef float given; };
template <> struct smooth_type<double,SMOOTH_NOFLOAT>   { typedef double number;        typedef double given; };
#endif

/*-----------------------------
 CLASS TEMPLATE
 -----------------------------*/

template <class T = unsigned char, smooth_calc CALC = SMOOTH_CALC>
class _smooth {
private:
    typedef typename smooth_type<T,CALC>::number number;
    typedef typename smooth_type<T,CALC>::given given;
    uint32_t t;                                     // start time of the move
    T val, A, B;                                    // actual, origin and destination values
    T edge;                                         // value not to pass while turning back
    T next;                                         // target to reach after a stop at the edge
    bool turning;                                   // is there a next target
    bool halted;                                    // was stop() called during this move
    number rest;                                    // decimal part of the origin
    number speed, speed0, cruise, last;             // speed: actual, at the origin, on the way, at the end
    number time1, time3, total;                     // seconds to change speed, to brake, and for the whole move
    number slow;                                    // speed lost every second while braking
    number tspeed, accel;                           // target speed and acceleration
    given scale;                                    // what update() returns for 1 in go()
    enum overshoot_mode mode;                       // overshoot mode
    void init(T);                                   // init smooth
    T toValue(T, given);                            // apply the scale to a value, given without and with its decimals
    number toSpeed(given);                          // apply the scale to a speed or an acceleration
    void start(T, number, number);                  // start a move, called by go()
    void change(number, number);                    // give a new speed and acceleration to the actual move
    void restart();                                 // make the actual position the new origin
    void plan();                                    // calculate the move to B
    void brake(T, bool);                            // slow down from now to a value, with a dead stop or not
    void halt();                                    // slow down from now, and stop where it leads
    void finish();                                  // end the move on B
    number elapsed(uint32_t);                       // seconds from the start of the move to a time
    number locate(T&, uint32_t);                    // exact position at a time, as a distance from A or B
    number ahead(T);                                // distance to a value, negative if it is behind
    number stopping();                              // distance needed to stop, always positive

public:
    _smooth();                                      // default constructor
    _smooth(T);                                     // constructor with initial value
    T update();                                     // update values

    template <class V> void go(V);                  // go to a new value with the last speed and acceleration
    template <class V> void go(V, given);           // go to a new value at speed with the last acceleration
    template <class V> void go(V, given, given);    // go to a new value at speed with specified acceleration
    void stop();                                    // slow down, then stop

    T getValue();                                   // get current value
    T getTarget();                                  // get target value

    float getSpeed();                               // get current speed, negative when the value goes down
    float getTargetSpeed();                         // get target speed
    float getAcceleration();                        // get acceleration

    bool isRunning();                               // is the value moving
    bool isFinished();                              // is the move finished

    void setTargetSpeed(given);                     // set the target speed, 0 is the same as stop()
    void setAcceleration(given);                    // set the acceleration
    void setScale(given);                           // set the scale, before the speed and the acceleration
    void setOvershoot(enum overshoot_mode);         // set the overshoot mode, for the next go()
};

/*-----------------------------
 SMOOTH ACTIONS
 -----------------------------*/

// V is the type written in the sketch, so that go(12.5) keeps its decimals for the scale

template <class T, smooth_calc CALC>
template <class V>
inline void _smooth<T,CALC>::go(V _val) {
    start(toValue((T)_val,_val), tspeed, accel);
}

template <class T, smooth_calc CALC>
template <class V>
inline void _smooth<T,CALC>::go(V _val, given _tspeed) {
    start(toValue((T)_val,_val), toSpeed(_tspeed), accel);
}

template <class T, smooth_calc CALC>
template <class V>
inline void _smooth<T,CALC>::go(V _val, given _tspeed, given _accel) {
    start(toValue((T)_val,_val), toSpeed(_tspeed), toSpeed(_accel));
}

/*-----------------------------
 CLASS ALIAS
 -----------------------------*/

typedef _smooth<> smooth;
typedef _smooth<> smoothByte;
typedef _smooth<> smoothUnsignedChar;
typedef _smooth<char> smoothChar;
typedef _smooth<int> smoothInt;
typedef _smooth<unsigned int> smoothUnsignedInt;
typedef _smooth<long> smoothLong;
typedef _smooth<unsigned long> smoothUnsignedLong;
typedef _smooth<float> smoothFloat;
typedef _smooth<double> smoothDouble;

#endif /* RampSmooth_h */
