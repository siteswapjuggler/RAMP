// RAMP library for Arduino
// initial release by Sylvain GARNAVAULT - 2016/08/07

#ifndef Ramp_h
#define Ramp_h

#include "Arduino.h"
#include "rgbColor.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/*-----------------------------
 MODES ENUM
 -----------------------------*/

enum ramp_mode : uint8_t {
    NONE                = 0x00,
    LINEAR              = 0x01,
    QUADRATIC_IN        = 0x02,
    QUADRATIC_OUT       = 0x03,
    QUADRATIC_INOUT     = 0x04,
    CUBIC_IN            = 0x05,
    CUBIC_OUT           = 0x06,
    CUBIC_INOUT         = 0x07,
    QUARTIC_IN          = 0x08,
    QUARTIC_OUT         = 0x09,
    QUARTIC_INOUT       = 0x0A,
    QUINTIC_IN          = 0x0B,
    QUINTIC_OUT         = 0x0C,
    QUINTIC_INOUT       = 0x0D,
    SINUSOIDAL_IN       = 0x0E,
    SINUSOIDAL_OUT      = 0x0F,
    SINUSOIDAL_INOUT    = 0x10,
    EXPONENTIAL_IN      = 0x11,
    EXPONENTIAL_OUT     = 0x12,
    EXPONENTIAL_INOUT   = 0x13,
    CIRCULAR_IN         = 0x14,
    CIRCULAR_OUT        = 0x15,
    CIRCULAR_INOUT      = 0x16,
    ELASTIC_IN          = 0x17,
    ELASTIC_OUT         = 0x18,
    ELASTIC_INOUT       = 0x19,
    BACK_IN             = 0x1A,
    BACK_OUT            = 0x1B,
    BACK_INOUT          = 0x1C,
    BOUNCE_IN           = 0x1D,
    BOUNCE_OUT          = 0x1E,
    BOUNCE_INOUT        = 0x1F
};

enum speed_mode : uint8_t {
    FORWARD             = 0x00,
    BACKWARD            = 0x01
};

enum loop_mode : uint8_t {
    ONCEFORWARD         = 0x00,
    LOOPFORWARD         = 0x01,
    FORTHANDBACK        = 0x02,
    ONCEBACKWARD        = 0x03,
    LOOPBACKWARD        = 0x04,
    BACKANDFORTH        = 0x05
};

enum calc_mode : uint8_t {
    RAMP_FLOAT          = 0x00,     // everything in float
    RAMP_DELTA          = 0x01,     // integers only use float for the displacement, large values stay accurate
    RAMP_DOUBLE         = 0x02,     // everything in double, for 32-bit boards
    RAMP_NOFLOAT        = 0x03      // integers and colors only use fixed point, the smallest on 8-bit boards
};

// to choose another mode, define RAMP_CALC before including Ramp.h, in the same way in every file
#ifndef RAMP_CALC
#define RAMP_CALC RAMP_FLOAT
#endif

/*-----------------------------
 GENERIC FUNCTIONS
 -----------------------------*/

float powin(float, unsigned char);
float powout(float, unsigned char);
float powinout(float, unsigned char);
float ramp_calc(float, ramp_mode);

template<typename T>
T ramp_interp(T, T, float);
template<> char ramp_interp(char, char, float);
template<> int ramp_interp(int, int, float);
template<> unsigned int ramp_interp(unsigned int, unsigned int, float);
template<> long ramp_interp(long, long, float);
template<> unsigned long ramp_interp(unsigned long, unsigned long, float);
template<> float ramp_interp(float, float, float);
template<> double ramp_interp(double, double, float);
rgbColor ramp_interp(rgbColor, rgbColor, float);
uint8_t ramp_interp(uint8_t, uint8_t, float);
uint16_t ramp_interp(uint16_t, uint16_t, float);
uint32_t ramp_interp(uint32_t, uint32_t, float);

/*-----------------------------
 CURVES
 -----------------------------*/

// type of the numbers used by the curves in each calculation mode
template <calc_mode CALC> struct calc_type { typedef float number; };
template <> struct calc_type<RAMP_DOUBLE>  { typedef double number; };
template <> struct calc_type<RAMP_NOFLOAT> { typedef int32_t number; };     // fixed point, 65536 is 1

// N is this type of number, the position is between 0 and 1, both excluded
template <typename N> N ramp_any_curve(N, ramp_mode);                   // all the curves in a single function
template <ramp_mode M, typename N> N ramp_curve(N, ramp_mode);          // only the curve of the mode M
template <typename N> using ramp_function = N (*)(N, ramp_mode);        // address of one of these functions

// with a constant mode, the compiler only keeps the line of this mode,
// so the sketch only stores the curves it uses
template <typename N>
inline __attribute__((always_inline)) ramp_function<N> ramp_find(ramp_mode _mode) {
    if (!__builtin_constant_p(_mode)) return ramp_any_curve;    // mode chosen while running
    switch (_mode) {
        case QUADRATIC_IN:        return ramp_curve<QUADRATIC_IN>;
        case QUADRATIC_OUT:       return ramp_curve<QUADRATIC_OUT>;
        case QUADRATIC_INOUT:     return ramp_curve<QUADRATIC_INOUT>;
        case CUBIC_IN:            return ramp_curve<CUBIC_IN>;
        case CUBIC_OUT:           return ramp_curve<CUBIC_OUT>;
        case CUBIC_INOUT:         return ramp_curve<CUBIC_INOUT>;
        case QUARTIC_IN:          return ramp_curve<QUARTIC_IN>;
        case QUARTIC_OUT:         return ramp_curve<QUARTIC_OUT>;
        case QUARTIC_INOUT:       return ramp_curve<QUARTIC_INOUT>;
        case QUINTIC_IN:          return ramp_curve<QUINTIC_IN>;
        case QUINTIC_OUT:         return ramp_curve<QUINTIC_OUT>;
        case QUINTIC_INOUT:       return ramp_curve<QUINTIC_INOUT>;
        case SINUSOIDAL_IN:       return ramp_curve<SINUSOIDAL_IN>;
        case SINUSOIDAL_OUT:      return ramp_curve<SINUSOIDAL_OUT>;
        case SINUSOIDAL_INOUT:    return ramp_curve<SINUSOIDAL_INOUT>;
        case EXPONENTIAL_IN:      return ramp_curve<EXPONENTIAL_IN>;
        case EXPONENTIAL_OUT:     return ramp_curve<EXPONENTIAL_OUT>;
        case EXPONENTIAL_INOUT:   return ramp_curve<EXPONENTIAL_INOUT>;
        case CIRCULAR_IN:         return ramp_curve<CIRCULAR_IN>;
        case CIRCULAR_OUT:        return ramp_curve<CIRCULAR_OUT>;
        case CIRCULAR_INOUT:      return ramp_curve<CIRCULAR_INOUT>;
        case ELASTIC_IN:          return ramp_curve<ELASTIC_IN>;
        case ELASTIC_OUT:         return ramp_curve<ELASTIC_OUT>;
        case ELASTIC_INOUT:       return ramp_curve<ELASTIC_INOUT>;
        case BACK_IN:             return ramp_curve<BACK_IN>;
        case BACK_OUT:            return ramp_curve<BACK_OUT>;
        case BACK_INOUT:          return ramp_curve<BACK_INOUT>;
        case BOUNCE_IN:           return ramp_curve<BOUNCE_IN>;
        case BOUNCE_OUT:          return ramp_curve<BOUNCE_OUT>;
        case BOUNCE_INOUT:        return ramp_curve<BOUNCE_INOUT>;
        default:                  return ramp_curve<LINEAR>;
    }
}

/*-----------------------------
 CLASS TEMPLATE
 -----------------------------*/

template <class T = unsigned char, calc_mode CALC = RAMP_CALC>
class _ramp {
private:
    typedef typename calc_type<CALC>::number number;
    unsigned long pos, dur, t;                 		// ramp position, duration and time of the last update,
                                                    // or time already elapsed while paused or in manual mode
	unsigned long grain;							// grain
    unsigned long excess;                           // time elapsed after the end of a round
    ramp_function<number> curve;                    // function that calculates the ramp mode
    T val, A, B;                            		// actual, origin and destination values
    bool automated;                                 // automatic update or not
    bool paused;                            		// paused or not
    enum loop_mode loop;                    		// loop mode
    enum ramp_mode mode;                    		// ramp mode
    enum speed_mode speed;                  		// speed mode
    void init(T);                                   // init ramp
    T start(T, unsigned long, ramp_mode, loop_mode, ramp_function<number>);     // start ramp, called by go()
    
public:
    _ramp();                                        // default constructor
    _ramp(T);                                       // constructor with initial value
    T update();                             		// update values

    T go(T);                                        // go directly to a new value
    T go(T, unsigned long);                         // ramp to _val, within _dur
    T go(T, unsigned long, ramp_mode);              // ramp to _val, within _dur with ramp_mode
    T go(T, unsigned long, ramp_mode, loop_mode);   // ramp to _val, within _dur with ramp_mode and loop_mode

    T getValue();                                   // get current interpolated value
    T getOrigin();                                  // get origin value of the interpolation
    T getTarget();                                  // get target value of the interpolation
    float getCompletion();                          // get current ramp completion percentage [0.-100.]
    unsigned long getDuration();                    // get duration of the interpolation
    unsigned long getPosition();                    // get current position of the interpolation
    
    bool isFinished();                      		// is the ramp finished
    bool isRunning();                       		// is the ramp running
    bool isPaused();                        		// is the ramp paused
    void pause();                           		// pause the ramp
    void resume();                          		// resume the ramp

    void setAutomation(bool);                       // set the automation mode
    void setGrain(unsigned long);                   // set the grain (interval beetween updates)
};

/*-----------------------------
 RAMP ACTIONS
 -----------------------------*/

// always inlined in the sketch, where the compiler can see that the mode is a constant

template <class T, calc_mode CALC>
inline __attribute__((always_inline)) T _ramp<T,CALC>::go(T _val) {
    return go(_val,0,NONE);
}

template <class T, calc_mode CALC>
inline __attribute__((always_inline)) T _ramp<T,CALC>::go(T _val, unsigned long _dur) {
    return go(_val,_dur,LINEAR);
}

template <class T, calc_mode CALC>
inline __attribute__((always_inline)) T _ramp<T,CALC>::go(T _val, unsigned long _dur, ramp_mode _mode) {
    return go(_val,_dur,_mode,ONCEFORWARD);
}

template <class T, calc_mode CALC>
inline __attribute__((always_inline)) T _ramp<T,CALC>::go(T _val, unsigned long _dur, ramp_mode _mode, loop_mode _loop) {
    return start(_val,_dur,_mode,_loop,ramp_find<number>(_mode));
}

/*-----------------------------
 CLASS ALIAS
 -----------------------------*/

typedef _ramp<> ramp;
typedef _ramp<> rampByte;
typedef _ramp<> rampUnsignedChar;
typedef _ramp<char> rampChar;
typedef _ramp<int> rampInt;
typedef _ramp<unsigned int> rampUnsignedInt;
typedef _ramp<long> rampLong;
typedef _ramp<unsigned long> rampUnsignedLong;
typedef _ramp<float> rampFloat;
typedef _ramp<double> rampDouble;
typedef _ramp<rgbColor> rampColor;

#endif /* Ramp_h */
