/*
  ramp_servo

  A servo follows a joystick, at the same speed for small and large moves.

  The circuit:
    signal wire of the servo on pin 9
    output of the joystick, or of a potentiometer, on pin A0

  These pins are for Uno and Mega. Change them on another board.

  Library to install:
    Uno R4   Servo, version 1.2.0 or later
    ESP32    ESP32Servo
    Teensy   nothing, PWMServo comes with the boards
*/

#include <Arduino.h>            // needed for PlatformIO
#include <Ramp.h>

// the library to move a servo depends on the board
#if defined(ESP32)
#include <ESP32Servo.h>
#elif defined(TEENSYDUINO)
#include <PWMServo.h>
typedef PWMServo Servo;
#else
#include <Servo.h>
#endif

// highest value of analogRead()
#ifdef ESP32
#define JOYSTICK_MAX  4095
#else
#define JOYSTICK_MAX  1023
#endif

#define SPEED         60        // speed of the servo, in degrees per second

const int servoPin = 9;         // signal wire of the servo
const int joystickPin = A0;     // output of the joystick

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
  return map(analogRead(joystickPin), 0, JOYSTICK_MAX, 0, 180);
}
