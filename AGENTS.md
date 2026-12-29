# Ramp: notes for AI assistants

For AI tools that write sketches with Ramp, or change the library. The list of functions and modes is in [README.md](README.md). If this file and the code disagree, the code is right.

## Writing a sketch

```cpp
#include <Ramp.h>

rampInt brightness;                       // one global object for each value

void setup() {
  brightness.go(255, 2000, CUBIC_OUT);    // go to 255 in 2 seconds
}

void loop() {
  analogWrite(9, brightness.update());    // at every loop
}
```

- `go(value, duration, curve, loop)`: only the value is required. Durations are in milliseconds.
- Call `go()` when something happens (a key, a button, a sensor), not only in `setup()`.
- Call `update()` at every `loop()`, and avoid long `delay()` calls: the value only moves in `update()`.
- Do not call `go()` of a ramp at every `loop()`: it starts a new ramp each time, from the current value.
- `ramp` and `rampByte` only hold 0 to 255. Use `rampInt`, `rampLong` or `rampFloat` for other numbers, `rampColor` for colors.
- Write the curve directly in `go()`. With a curve in a variable, the sketch keeps all 31 curves and gets bigger.
- With a loop mode, `isFinished()` is true at the end of each round, and the ramp goes on.
- `isPaused()` returned the opposite up to version 0.6.3. Do not write `!isPaused()` to work around it.
- For values above 16 million, write `#define RAMP_CALC RAMP_DELTA` before `#include <Ramp.h>`, in every file that includes it.
- `ESP8266SSDP.h` and `Ramp.h` cannot be in the same file: both define `NONE`.

### When the target changes on the way

Use `RampSmooth.h` instead of `Ramp.h`: the value has a speed and an acceleration, so it starts and stops gently.

```cpp
#include <RampSmooth.h>

smoothInt x;                              // a sprite, an LED, a servo...

void setup() {
  Serial.begin(9600);
}

void loop() {
  x.go(analogRead(A0), 200, 400);         // target, units per second, speed gained every second
  Serial.println(x.update());
}
```

- Here, `go()` can be called at every `loop()`, but never in an interrupt.
- `setScale(100)` comes first, before the speed. Then `go()` takes your unit, and `update()` returns 100 times more.
- `setOvershoot()` applies to the next `go()`. With `SMOOTH_ALLOW`, the value can go past the target: do not use it with a mechanical limit.
- After `stop()`, only `go()` starts a new move.
- One move must last less than 49 days.
- There are no curves, loops, pause or colors in `RampSmooth.h`.

## Changing the library

- `src/Ramp.h`: the class, the modes, and `go()`, which picks the curve.
- `src/Ramp.cpp`: everything else. `src/rgbColor.h`: the color type.
- `src/RampSmooth.h` and `src/RampSmooth.cpp`: independent of `Ramp.h`. A move is planned in `go()`, and `update()` only reads the clock. Read `millis()` once per function, or `go()` at every `loop()` loses time.
- `fixed_number`, in `RampSmooth.h`: the number that replaces `float` with `SMOOTH_NOFLOAT`. The formulas are written once, for all the types of number.
- No dynamic allocation: no `new`, `malloc`, `String` or `std::vector`.
- Existing sketches must still compile and give the same values. A renamed function keeps its old name too.
- Never test `RAMP_CALC` in `Ramp.cpp`, nor `SMOOTH_CALC` in `RampSmooth.cpp`: the Arduino IDE compiles them apart from the sketch. The `.h` reads it and passes it to the class as a template parameter.
- Each curve is written twice, in the two `calc_curve()` functions: once for `float` and `double`, once in fixed point. Change both.
- An `int` has 16 bits on Uno and 32 on ESP32. Cast before a product: `(uint32_t)a * b`.
- Write `(double)1e-9`, not `1e-9`: Teensy 3 and LC read a decimal constant as a `float`, and the library may no longer compile.
- Keep the same version in `library.properties` and `library.json`, and add a line to `CHANGELOG.md`.
- Examples follow the [Arduino style guide](https://docs.arduino.cc/learn/contributions/arduino-writing-style-guide): named `ramp_*` or `smooth_*`, a title block with the circuit, `Serial.begin(9600)`, braces after every `if`, settings to try at the top. Add a setting to an example rather than a new example.
- Follow the style of the file: `camelCase`, 4 spaces, short comments in simple English.

Compile for these boards at least, then try it on a real one:

```bash
arduino-cli compile -b arduino:avr:uno --library . examples/ramp_serial
arduino-cli compile -b esp32:esp32:esp32 --library . examples/ramp_serial
arduino-cli compile -b teensy:avr:teensy36 --library . examples/ramp_serial
```
