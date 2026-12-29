/*
  ramp_servo

  A servo follows a joystick, at the same speed for small and large moves.

  The circuit:
    signal wire of the servo on pin 9
    output of the joystick, or of a potentiometer, on pin A0

  On an ESP32, install the ESP32Servo library, and include ESP32Servo.h instead of Servo.h.
*/

#include <Arduino.h>            // needed for PlatformIO
#include <Servo.h>
#include <Ramp.h>

#define SPEED     60            // speed of the servo, in degrees per second

const int servoPin = 9;
const int joystickPin = A0;

Servo myServo;                  // the servo
rampInt myAngle;                // the ramp for its angle
int lastTarget;                 // the last angle asked by the joystick

void setup() {
  // the first angle is set directly
  lastTarget = readJoystick();
  myAngle.go(lastTarget);
  myServo.attach(servoPin);
  myServo.write(lastTarget);
}

void loop() {
  // start a new ramp only when the joystick moves: its value always trembles a little
  int target = readJoystick();
  if (abs(target - lastTarget) >= 2) {
    // a ramp takes a duration, so calculate it from the distance and the speed
    long distance = abs(target - myAngle.getValue());
    myAngle.go(target, distance * 1000 / SPEED);
    lastTarget = target;
  }

  // at every loop, update the ramp, then move the servo
  myServo.write(myAngle.update());
}

// angle asked by the joystick, from 0 to 180
int readJoystick() {
  return map(analogRead(joystickPin), 0, 1023, 0, 180);
}
