# RAMP
Arduino Interpolation Library

## New objects

The library add a class template to manage interpolation beetween values of various data types.  

* **ramp** default ramp object for "byte" interpolation
* **rampByte** ramp object for "byte" interpolation
* **rampUnsignedChar** ramp object for "unsigned char" interpolation
* **rampChar** ramp object for "char" interpolation
* **rampInt** ramp object for "int" interpolation
* **rampUnsignedInt** ramp object for "unsigned int" interpolation
* **rampLong** ramp object for "long" interpolation
* **rampUnsignedLong** ramp object for "unsigned long" interpolation
* **rampFloat** ramp object for "float" interpolation
* **rampDouble** ramp object for "double" interpolation

## Methods

* **go()** go to a new value
* **pause()** pause the interpolation
* **resume()** resume from pause
* **update()** update value of the interpolation according to its parameters

* **getValue()** get actual value of the interpolation
* **getOrigin()** get last origin value of the interpolation
* **getTarget()** get last target value of the interpolation
* **getCompletion()** get the completion percentage of the interpolation
* **getDuration()** get last duration of the interpolation / milliseconds

* **setGrain()** set interpolation grain
* **setAutomation()** set automation mode

* **isPaused()** pause state
* **isRunning()** running state
* **isFinished()** finish state

## Examples

First you need to instanciate the object as a global variable :

	ramp myRamp;

Then you need to a new value to reach : 

	myRamp.go(new_value, (ramp_duration_in_ms), (ramp_mode), (loop_mode));

At least you'll need to update to get the actual interpolation value :

	myInterpolationValue = myRamp.update();
	
Unless mentionned all time/duration values are in ms.

## Interpolation mode

* **NONE**
* **LINEAR**
* **QUADRATIC_IN**
* **QUADRATIC_OUT**
* **QUADRATIC_INOUT**
* **CUBIC_IN**
* **CUBIC_OUT**
* **CUBIC_INOUT**
* **QUARTIC_IN**
* **QUARTIC_OUT**
* **QUARTIC_INOUT**
* **QUINTIC_IN**
* **QUINTIC_OUT**
* **QUINTIC_INOUT**
* **SINUSOIDAL_IN**
* **SINUSOIDAL_OUT**
* **SINUSOIDAL_INOUT**
* **EXPONENTIAL_IN**
* **EXPONENTIAL_OUT**
* **EXPONENTIAL_INOUT**
* **CIRCULAR_IN**
* **CIRCULAR_OUT**
* **CIRCULAR_INOUT**
* **ELASTIC_IN**
* **ELASTIC_OUT**
* **ELASTIC_INOUT**
* **BACK_IN**
* **BACK_OUT**
* **BACK_INOUT**
* **BOUNCE_IN**
* **BOUNCE_OUT**
* **BOUNCE_INOUT**

## Loop mode

* **ONCEFORWARD**
* **LOOPFORWARD**
* **FORTHANDBACK**
* **ONCEBACKWARD**
* **LOOPBACKWARD**
* **BACKANDFORTH**

## Calculation mode

By default, ramps are calculated with `float` numbers. Define **RAMP_CALC** before you include the library to choose another way:

	#define RAMP_CALC RAMP_NOFLOAT
	#include <Ramp.h>

| Mode | What it does | When to use it | Flash on Uno |
|---|---|---|---|
| **RAMP_FLOAT** | everything in `float`, this is the default | most sketches | 3318 bytes |
| **RAMP_DELTA** | starts from an integer, only the distance covered is in `float` | large numbers | 3496 bytes |
| **RAMP_DOUBLE** | everything in `double` | large numbers and large distances, on a 32-bit board | 3318 bytes |
| **RAMP_NOFLOAT** | integers and colors without any `float` | when flash or time is short, on a board such as Uno | 2518 bytes |

Sizes are those of a sketch with one `rampInt` in **LINEAR** mode.

* Write the `#define` line before each `#include <Ramp.h>`, with the same mode in all the files of your sketch. If two files share a ramp but not the mode, the values are wrong and there is no error message. A build option such as `-DRAMP_CALC=RAMP_NOFLOAT` sets the mode everywhere at once.
* **RAMP_DOUBLE** changes nothing on AVR boards, where a `double` is a `float`.
* **RAMP_NOFLOAT** is also the fastest on boards that have no hardware for `float`, such as Mega 2560 or ESP32-C3. Measured with a `rampInt` in **CUBIC_INOUT** mode, an `update()` takes 77 µs instead of 457 on a Mega 2560, and 4 µs instead of 78 on an ESP32-C3.
* With **RAMP_NOFLOAT**, `rampFloat`, `rampDouble` and `getCompletion()` still work, but they bring back the `float` code and its size.
* **RAMP_NOFLOAT** cuts the distance into 65536 steps. On ramps of one minute or less, an integer is less than 0.02 % of the distance away from the exact value, plus one unit at most. With the **CIRCULAR** modes, this can reach 0.12 % where the curve is vertical. On longer ramps, count 0.1 %, and 0.6 % with the **CIRCULAR** modes.

## Large numbers

A `float` only keeps 24 bits. Integers are exact up to 16 777 216, then a `float` can only hold one integer out of 2, and one out of 64 near one billion.

Both ends of a ramp are always exact. But between two large numbers, the values of a `rampLong` may go back or go past the target on the way. For example, from 1000000030 to 1000000090, they are up to 60 away from the right value.

To avoid this, use **RAMP_DELTA**: its accuracy depends on the distance, not on the position. If the distance itself is more than 16 million, use **RAMP_DOUBLE** on a 32-bit board.

## Memory

Your sketch only keeps the curves whose mode is written in `go()`. With a mode in a variable, it keeps them all:

	myRamp.go(255, 1000, CUBIC_IN);         // keeps one curve
	myRamp.go(255, 1000, myMode);           // keeps all the curves

On Uno, a sketch with one `rampInt` takes 3318 bytes of flash in **LINEAR** mode, and 6778 bytes with a mode chosen while running.
