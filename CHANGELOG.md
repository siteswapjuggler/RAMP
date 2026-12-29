# Changelog

Changes that matter when you write a sketch with Ramp. Dates are those of the git tags. Versions 0.1 and 0.2 have no tag and no known date.

## 0.9.0 - 2026-12-29

### Added

- `RampSmooth.h`, to move a value with a speed and an acceleration. The target can change at any time. See [Smooth](README.md#smooth).
- With `RampSmooth.h`, `setScale()` lets you write in centimeters and read in steps, for example. `SMOOTH_CALC` chooses how it calculates.
- New examples to play with, from the keyboard or a button: `ramp_serial`, `ramp_color`, `smooth_serial`, `smooth_button` and `smooth_scale`.

### Changed

- `ramp_serial` replaces `simple_test`, `grain_test` and `loopforward_test`: change the settings at the top of the file. `ramp_color` replaces `simple_color`. `simple_servo` is gone, see `ramp_servo`.
- The examples that use the serial port are at 9600, the speed of the Serial Monitor when you open it.
- `ramp_servo` chooses the library to move the servo: ESP32Servo on ESP32, PWMServo on Teensy, and Servo on the other boards.

## 0.8.0 - 2026-12-29

### Added

- `RAMP_CALC`, to choose how ramps are calculated. See [Calculation mode](README.md#calculation-mode).
- `color * 0.5` gives a darker `rgbColor`.
- New example `simple_color`: fades between two colors on the serial port.
- `library.json` for PlatformIO, and `AGENTS.md` for AI assistants.

### Changed

- Loops no longer drift, so yours may run a little faster than before.
- `go(value, duration, NONE)` goes straight to the value, with a duration of 0. Before, the value never changed.
- A value may differ by 1 at rare points of a curve.
- `Ramp.h` adds names such as `calc_mode` and `ramp_curve`. If your sketch already uses one and no longer compiles, rename yours.
- Sketches are smaller: `simple_test` takes 4256 bytes of flash on Uno, instead of 7860 with 0.6.3.
- Compared with 0.6.3, a `ramp` takes 5 more bytes of RAM on Uno, 8 more on RP2040, Teensy 4.0 and Uno R4, and 4 less on ESP8266 and ESP32.

### Fixed

- `getCompletion()` is right on ramps longer than 429 seconds.
- A ramp no longer jumps ahead after `resume()` or `setAutomation(true)`.
- A loop paused at the end of a round stays there.
- A ramp ends exactly on its target, even with large numbers.
- With the `BACK` and `ELASTIC` modes, integers stay within the limits of their type.
- Ramps between two distant values no longer overflow, such as -20000 to 20000 with `rampInt` on Uno.
- `setGrain()` accepts more than 65535 ms on AVR boards such as Uno.

## 0.7.0 - 2026-02-22

- Added `rampColor`, a ramp for RGB colors, and `rgbColor`, the type of a color, written `0xRRGGBB`. If your sketch already has a type named `rgbColor`, rename yours.

## 0.6.4 - 2026-02-21

- `isPaused()` used to return the opposite of the real state. If your sketch uses `!isPaused()`, remove the `!`.
- `getCompletion()` returns 100 when the duration is 0, instead of dividing by zero.
- New example `simple_servo`: moves a servo back and forth.

## 0.6.3 - 2024-12-26

- With the loop modes, `isFinished()`, `getPosition()` and `getCompletion()` now show the end of each cycle before the next one starts. New example `loopforward_test`.

## 0.6.2 - 2023-08-05

- The README and the examples now say that durations are in milliseconds. No change in the code.

## 0.6.1 - 2022-10-16

- New example `ramp_servo`, and examples ready for PlatformIO. No change in the code.

## 0.6.0 - 2021-05-01

- Fixed ramps going down with `rampUnsignedInt` and `rampUnsignedLong`, and ramps with a duration of 0 and an interpolation mode.

## 0.5.0 - 2020-02-05

- `value()`, `origin()`, `target()` and `duration()` are renamed `getValue()`, `getOrigin()`, `getTarget()` and `getDuration()`; `setInterval()` is removed, use `setGrain()`; added `getCompletion()` and `getPosition()`; a late `update()` no longer goes past the target.

## 0.4.3 - 2019-09-29

- Added `duration()`, `origin()` and `target()`.

## 0.4.2 - 2019-09-03

- `isFinished()` now returns `true` when a late `update()` takes the ramp past its duration.

## 0.4.1 - 2018-09-16

- Ramps now follow the real time between two calls to `update()`; the library is open to all architectures; added the GPL v3 license.

## 0.4.0 - 2017-11-14

- Durations are now in milliseconds instead of a number of updates; added `go(value, duration)`, `setGrain()`, `setInterval()` and `setAutomation()`; `ramp` is now a type for bytes and no longer a template; added SAMD boards.

## 0.3.1 - 2017-09-07

- Types are renamed, for example `rampInt` instead of `rInt`; added types for `long`, `float` and `double`; `go()` no longer accepts a mode given as a plain number.

## 0.3 - 2017-09-06

- First version in this repository, with more interpolation modes and the loop modes.

## 0.2

- A class for RGB values. The state flags, the setter and the getter are removed.

## 0.1

- First version: one class for `uint8_t` values, with a setter, a getter and a speed setting.
