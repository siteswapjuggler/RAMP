/*
  smooth_button

  An LED lights up gently while you hold a button, and goes out when you release it.

  The circuit:
    button between pin 2 and GND
    LED and its resistor between pin 9 and GND

  Pins 2 and 9 are for Uno and Mega. Change them on another board.
*/

#include <Arduino.h>            // needed for PlatformIO
#include <RampSmooth.h>

// There are two ways to give the speed and the acceleration. Choose 1 or 2:
//   1   once in setup(), for all the moves
//   2   in go(), to turn on quickly and turn off slowly
#define VARIANT   1

const int buttonPin = 2;        // the button
const int ledPin = 9;           // the LED, this pin must work with analogWrite()

smooth light;                   // the brightness, from 0 to 255, it starts at 0

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);   // the pin is LOW while the button is pressed
  pinMode(ledPin, OUTPUT);

#if VARIANT == 1
  light.setTargetSpeed(200);
  light.setAcceleration(400);
#endif
}

void loop() {
  bool isPressed = digitalRead(buttonPin) == LOW;

  // the button chooses the target
#if VARIANT == 1
  if (isPressed) {
    light.go(255);
  } else {
    light.go(0);
  }
#else
  if (isPressed) {
    light.go(255, 500, 2000);   // target, speed, acceleration
  } else {
    light.go(0, 80, 2000);
  }
#endif

  // at every loop, update the smooth, then light the LED
  analogWrite(ledPin, light.update());
}
