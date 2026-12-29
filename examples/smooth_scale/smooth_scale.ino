#include <Arduino.h>                        // needed for PlatformIO
#include <RampSmooth.h>                     // include library

// You think in centimeters, a motor counts in steps: the scale translates.
// Open the Serial Monitor at 115200, then send 0 to 9 to go to 0, 1, 2... 9 cm.
// You can try it without a motor.

smoothLong motor;                           // new smooth object, it starts at 0
long lastSteps = 0;                         // last position printed

void setup() {
  Serial.begin(115200);                     // begin Serial communication
  motor.setScale(100);                      // 1 cm is 100 steps, give the scale first
  motor.setTargetSpeed(2);                  // 2 cm per second
  motor.setAcceleration(1.5);               // gain 1.5 cm per second, every second
}

void loop() {
  // what you write is in centimeters
  char key = Serial.read();
  if (key >= '0' && key <= '9') motor.go(key - '0');

  // what you read is in steps
  long steps = motor.update();
  if (steps != lastSteps) {
    Serial.println(steps);
    lastSteps = steps;
  }
}
