#include <Arduino.h>                        // needed for PlatformIO
#include <Smooth.h>                         // include library

// Open the Serial Monitor at 115200, then send:
//   0 to 9   to go to 0, 10, 20... 90. Try to change your mind while the value is moving
//   s        to slow down and stop

smoothInt mySmooth;                         // new smooth object, it starts at 0
int lastValue = 0;                          // last value printed

void setup() {
  Serial.begin(115200);                     // begin Serial communication
  mySmooth.setTargetSpeed(30);              // move at 30 per second
  mySmooth.setAcceleration(20);             // gain 20 of speed every second
}

void loop() {
  // only when a key arrives: change the target
  char key = Serial.read();
  if (key >= '0' && key <= '9') mySmooth.go((key - '0') * 10);
  if (key == 's') mySmooth.stop();

  // at every loop: update the value, then use it for an LED, a sprite, a servo...
  int value = mySmooth.update();
  if (value != lastValue) {
    Serial.println(value);
    lastValue = value;
  }
}
