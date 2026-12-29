# RAMP
Arduino Interpolation Library

A ramp takes a number from one value to another, little by little. Use it to fade an LED or to move a servo smoothly.

## Examples

This sketch slowly turns on an LED on pin 9:

	#include <Ramp.h>

	ramp myRamp;                            // create a ramp, it starts at 0

	void setup() {
	  myRamp.go(255, 2000);                 // go to 255 in 2 seconds
	}

	void loop() {
	  analogWrite(9, myRamp.update());      // update the ramp and use its value
	}

You can give more details to `go()`. All times are in milliseconds.

	myRamp.go(255);                                 // go to 255 right now
	myRamp.go(255, 2000);                           // go to 255 in 2 seconds
	myRamp.go(255, 2000, CUBIC_IN);                 // the same, with a slow start
	myRamp.go(255, 2000, CUBIC_IN, LOOPFORWARD);    // the same, again and again

`go()` is not only for `setup()`. Call it each time something happens, even if the ramp is still moving. `update()` stays in `loop()`:

	void loop() {
	  if (Serial.read() == 'x') {
	    myRamp.go(0, 500);                  // the key x turns off the LED in half a second
	  }
	  analogWrite(9, myRamp.update());      // at every loop
	}

You will find other sketches in the Arduino IDE, in the menu File > Examples > Ramp. Start with `ramp_serial`: you control a ramp with your keyboard.

## New objects

Choose the ramp that matches the type of your variable:

* **ramp** for a `byte`, from 0 to 255
* **rampByte** the same as **ramp**
* **rampUnsignedChar** the same as **ramp**
* **rampChar** for a `char`
* **rampInt** for an `int`
* **rampUnsignedInt** for an `unsigned int`
* **rampLong** for a `long`
* **rampUnsignedLong** for an `unsigned long`
* **rampFloat** for a `float`
* **rampDouble** for a `double`
* **rampColor** for a color, see [Colors](#colors)

## Methods

* **go()** go to a new value
* **update()** calculate the current value and return it
* **pause()** stop the ramp where it is
* **resume()** go on after a pause

* **getValue()** get the current value, without an update
* **getOrigin()** get the value before `go()`
* **getTarget()** get the value given to `go()`
* **getDuration()** get the duration of the ramp
* **getPosition()** get the position in the ramp, from 0 to its duration
* **getCompletion()** get the position in the ramp, from 0 to 100 %

* **isRunning()** `true` while the ramp is moving
* **isPaused()** `true` while the ramp is paused
* **isFinished()** `true` at the end of the ramp, or of each round of a loop

* **setGrain()** `setGrain(1)` calculates a value every 1 ms, instead of every 10 ms
* **setAutomation()** `setAutomation(false)` ignores the clock: each `update()` moves the ramp by one grain

## Interpolation mode

**_IN** modes start slowly, **_OUT** modes end slowly, and **_INOUT** modes do both.

* **NONE** goes straight to the value, without any duration
* **LINEAR** constant speed, this is the default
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

On ESP8266, `Ramp.h` and `ESP8266SSDP.h` cannot be in the same file, because both use the name `NONE`.

## Loop mode

A is the value before `go()`, B is the value you give to `go()`. The duration is the time between A and B.

* **ONCEFORWARD** `A → B` once, this is the default
* **LOOPFORWARD** `A → B, A → B…` always in the same direction
* **FORTHANDBACK** `A → B → A → B…` back and forth
* **ONCEBACKWARD** `B → A` once
* **LOOPBACKWARD** `B → A, B → A…` always in the same direction
* **BACKANDFORTH** `B → A → B → A…` back and forth

If your loop is shorter than 20 ms, use `setGrain(1)` to see the end of each round with `isFinished()`.

## Colors

A color is written `0xRRGGBB`: two digits for red, two for green and two for blue. This sketch goes from red to blue on an RGB LED:

	#include <Ramp.h>

	rampColor myRamp;

	void setup() {
	  myRamp.go(0xFF0000);                  // start with red
	  myRamp.go(0x0000FF, 2000);            // go to blue in 2 seconds
	}

	void loop() {
	  rgbColor color = myRamp.update();
	  analogWrite(9, color.r);              // red
	  analogWrite(10, color.g);             // green
	  analogWrite(11, color.b);             // blue
	}

* **.r**, **.g** and **.b** are the red, the green and the blue, from 0 to 255
* **.value** is the whole color, for example `0xFF0000`
* `color * 0.5` gives a darker color

## Calculation mode

You can choose how the library calculates, with one line before the `#include`:

	#define RAMP_CALC RAMP_NOFLOAT
	#include <Ramp.h>

| Mode | When to choose it |
|---|---|
| **RAMP_FLOAT** | the default, good for most sketches |
| **RAMP_DELTA** | values above 16 million |
| **RAMP_DOUBLE** | distances above 16 million, on a 32-bit board such as ESP32 or Pico |
| **RAMP_NOFLOAT** | a smaller sketch on Uno or Mega, and a faster one on Uno, Mega or ESP32-C3 |

* Write the same line in all the files of your sketch, or your ramps may give wrong values.
* **RAMP_NOFLOAT** is a little less accurate: 0.6 % of the distance at worst.
* On ESP32-C3, an `update()` in **CUBIC_INOUT** mode takes 4 µs with **RAMP_NOFLOAT**, instead of 78.

## Large numbers

Ramps are calculated with `float` numbers, which only have room for about 7 digits. Above 16 million, the values between the start and the target are rounded.

For example, from 1000000030 to 1000000090, a value can be wrong by 60. The solution is **RAMP_DELTA**:

	#define RAMP_CALC RAMP_DELTA
	#include <Ramp.h>

## Memory

A sketch only stores the curves it uses. If the mode is in a variable, it stores them all.

	myRamp.go(255, 1000, CUBIC_IN);         // stores one curve
	myRamp.go(255, 1000, myMode);           // stores all the curves
