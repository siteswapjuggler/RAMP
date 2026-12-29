# Changelog

Changes that matter when you write a sketch with Ramp. Dates are those of the git tags. Versions 0.1 and 0.2 have no tag and no known date.

## 0.7.0 - Unreleased

### Added

- `rampColor`: a ramp for RGB colors. Red, green and blue are interpolated separately.
- `rgbColor`: a color type, written as `0xRRGGBB`. Read or set its channels with `.r`, `.g` and `.b`, or the whole color with `.value`.
- An `rgbColor` can be multiplied by a number to dim or brighten it: `color * 0.5` or `color *= 0.5`. Each channel stays between 0 and 255.
- `RAMP_CALC`: chooses how ramps are calculated. `RAMP_FLOAT` is the default, `RAMP_DELTA` is accurate on large numbers, `RAMP_DOUBLE` too on 32-bit boards, and `RAMP_NOFLOAT` is the smallest on 8-bit boards, and the fastest on boards that have no hardware for `float`. See [Calculation mode](README.md#calculation-mode) in the README.
- New example `simple_servo`: moves a servo back and forth between two angles.

### Changed

- `isPaused()` now returns `true` when the ramp is paused. It used to return the opposite: if your sketch uses `!isPaused()` to work around this, remove the `!`.
- Loops no longer drift: the time past the end of a round now counts for the next one. A sketch with a loop may run a little faster than before.
- `go(value, duration, NONE)` now goes straight to the value, and `getDuration()` then returns 0. Before, the value never changed.
- Curves are computed in a lighter way: a whole value may differ by 1 at rare points of a curve.
- Less flash: a sketch only keeps the curves it uses. `simple_test` goes from 7860 to 4256 bytes on Uno, and loses 5.7 to 15 KB on 32-bit boards.
- In RAM, a `ramp` goes from 25 to 30 bytes on Uno, from 24 to 32 on RP2040, Teensy 4.0 and Uno R4, and from 36 to 32 on ESP8266 and ESP32.
- `Ramp.h` now declares the types `rgbColor`, `rampColor`, `calc_mode`, `calc_type` and `ramp_function`, and the functions `rgb_scale8`, `ramp_interp`, `ramp_find`, `ramp_curve` and `ramp_any_curve`. A sketch that defines its own `rgbColor` type, for example, may no longer compile: rename yours.

### Fixed

- `getCompletion()` returns 100 when the duration is 0, instead of dividing by zero.
- `getCompletion()` is right on ramps longer than 429 seconds.
- After `pause()` and `resume()`, or after a switch to manual mode and back with `setAutomation()`, a ramp goes on from where it was instead of jumping ahead.
- A loop paused at the end of a round now stays there. Before, `update()` started the next round during the pause: with `LOOPFORWARD`, the position went back to 0.
- A ramp ends exactly on its target, even with large numbers: a `rampLong` from 0 to 123456789 used to end at 123456792.
- The `BACK` and `ELASTIC` modes no longer wrap around when the curve goes past the limits of an integer type: the value stays at the limit, with all integer types and on all boards.
- Ramps between two distant values no longer overflow: `rampInt` on AVR boards when they are more than 32767 apart, `rampLong` when they are more than 2147483647 apart.
- `setGrain()` accepts more than 65535 ms on AVR boards.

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
