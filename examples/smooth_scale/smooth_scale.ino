/*
  smooth_scale

  You think in centimeters, a motor counts in steps: the scale translates.
  There is nothing to wire, you can try it without a motor.

  Open the Serial Monitor at 9600, then send 0 to 9 to go to 0, 1, 2... 9 cm.
  It prints the position in steps.
*/

#include <Arduino.h>            // needed for PlatformIO
#include <RampSmooth.h>

#define STEPS_PER_CM  100       // steps of the motor to move by 1 cm

smoothLong motor;               // the position of the motor, it starts at 0
long lastSteps = 0;             // the last position printed

void setup() {
  Serial.begin(9600);
  motor.setScale(STEPS_PER_CM); // give the scale first
  motor.setTargetSpeed(1.5);    // 1.5 cm per second
  motor.setAcceleration(1);     // gain 1 cm per second, every second
}

void loop() {
  // when a key arrives, change the target: what you write is in centimeters
  char key = Serial.read();
  if (key >= '0' && key <= '9') {
    motor.go(key - '0');
  }

  // at every loop, update the position: what you read is in steps
  long steps = motor.update();
  if (steps != lastSteps) {
    Serial.println(steps);
    lastSteps = steps;
  }
}
