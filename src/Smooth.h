// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#ifndef Smooth_h
#define Smooth_h

#include "Arduino.h"
#include "smoothFixed.h"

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

// to choose another mode, define SMOOTH_CALC before including Smooth.h, in the same way in every file
#ifndef SMOOTH_CALC
#define SMOOTH_CALC SMOOTH_FLOAT
#endif

// type of the numbers used in each calculation mode
template <class T, smooth_calc CALC> struct smooth_type { typedef float number; };
template <class T> struct smooth_type<T,SMOOTH_DOUBLE>  { typedef double number; };

// on AVR, fixed point is not smaller than float
#ifndef __AVR__
template <class T> struct smooth_type<T,SMOOTH_NOFLOAT> { typedef smooth_fixed number; };
template <> struct smooth_type<float,SMOOTH_NOFLOAT>    { typedef float number; };
template <> struct smooth_type<double,SMOOTH_NOFLOAT>   { typedef double number; };
#endif

/*-----------------------------
 CLASS TEMPLATE
 -----------------------------*/

template <class T = unsigned char, smooth_calc CALC = SMOOTH_CALC>
class _smooth {
private:
    typedef typename smooth_type<T,CALC>::number number;
    uint32_t t;                                     // start time of the move
    T val, A, B;                                    // actual, origin and destination values
    T edge;                                         // value not to pass while turning back
    T next;                                         // target to reach after a stop at the edge
    bool turning;                                   // is there a next target
    number rest;                                    // decimal part of the origin
    number speed, speed0, cruise, last;             // speed: actual, at the origin, on the way, at the end
    number time1, time3, total;                     // seconds to change speed, to brake, and for the whole move
    number slow;                                    // speed lost every second while braking
    number tspeed, accel;                           // target speed and acceleration
    number scale;                                   // what update() returns for 1 in go()
    enum overshoot_mode mode;                       // overshoot mode
    void init(T);                                   // init smooth
    T toValue(T, number);                           // apply the scale to a value, given without and with its decimals
    number toSpeed(number);                         // apply the scale to a speed or an acceleration
    void start(T, number, number);                  // start a move, called by go()
    void restart();                                 // make the actual position the new origin
    void plan();                                    // calculate the move to B
    void brake(T, bool);                            // slow down from now to a value, with a dead stop or not
    void finish();                                  // end the move on B
    number elapsed();                               // seconds since the start of the move
    number locate(T&);                              // exact position, as a distance from A or B
    number ahead(T);                                // distance to a value, negative if it is behind
    number stopping();                              // distance needed to stop, always positive

public:
    _smooth();                                      // default constructor
    _smooth(T);                                     // constructor with initial value
    T update();                                     // update values

    template <class V> void go(V);                  // go to a new value with actual speed and acceleration
    template <class V> void go(V, number);          // go to a new value at speed with actual acceleration
    template <class V> void go(V, number, number);  // go to a new value at speed with specified acceleration
    void stop();                                    // slow down, then stop

    T getValue();                                   // get current value
    T getTarget();                                  // get target value

    float getSpeed();                               // get current speed, negative when the value goes down
    float getTargetSpeed();                         // get target speed
    float getAcceleration();                        // get acceleration

    bool isRunning();                               // is the value moving
    bool isFinished();                              // is the move finished

    void setTargetSpeed(number);                    // set the target speed, 0 is the same as stop()
    void setAcceleration(number);                   // set the acceleration
    void setScale(number);                          // set the scale, for the next go()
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
inline void _smooth<T,CALC>::go(V _val, number _tspeed) {
    start(toValue((T)_val,_val), toSpeed(_tspeed), accel);
}

template <class T, smooth_calc CALC>
template <class V>
inline void _smooth<T,CALC>::go(V _val, number _tspeed, number _accel) {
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

#endif /* Smooth_h */
