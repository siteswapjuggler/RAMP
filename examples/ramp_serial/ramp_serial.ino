#include <Arduino.h>                        // needed for PlatformIO
#include <Ramp.h>                           // include library

// Open the Serial Monitor at 115200, then send:
//   0 to 9   to go to 0, 10, 20... 90 in 3 seconds. Try to change your mind on the way
//   p        to pause
//   r        to resume

rampInt myRamp;                             // new ramp object, it starts at 0
int lastValue = 0;                          // last value printed

void setup() {
  Serial.begin(115200);                     // begin Serial communication
}

void loop() {
  // only when a key arrives: start a new ramp, from the current value
  char key = Serial.read();
  if (key >= '0' && key <= '9') myRamp.go((key - '0') * 10, 3000);
  if (key == 'p') myRamp.pause();
  if (key == 'r') myRamp.resume();

  // at every loop: update the value, then use it for an LED, a sprite, a servo...
  int value = myRamp.update();
  if (value != lastValue) {
    Serial.println(value);
    lastValue = value;
  }
}
