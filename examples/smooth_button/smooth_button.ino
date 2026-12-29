#include <Arduino.h>                        // needed for PlatformIO
#include <RampSmooth.h>                     // include library

// An LED lights up gently while you hold a button, and goes out when you release it.
// Wire the button between its pin and GND, the LED and its resistor between its pin and GND.

const int buttonPin = 2;                    // 2 and 9 are for Uno and Mega, change them on another board
const int ledPin = 9;                       // this one must work with analogWrite()

smooth light;                               // new smooth object, from 0 to 255, it starts at 0

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);         // the pin is LOW when the button is pressed
  pinMode(ledPin, OUTPUT);
}

void loop() {
  // the button chooses the target, you can call go() as often as you want
  // go(target, speed, acceleration)
  if (digitalRead(buttonPin) == LOW) light.go(255, 200, 400);
  else light.go(0, 200, 400);

  // at every loop: update the light
  analogWrite(ledPin, light.update());
}
