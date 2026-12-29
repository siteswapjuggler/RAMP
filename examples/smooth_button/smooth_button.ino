#include <Arduino.h>                        // needed for PlatformIO
#include <Smooth.h>                         // include library

// An LED lights up gently while you hold a button, and goes out when you release it.
// Wire the button between its pin and GND, the LED and its resistor between its pin and GND.

const int buttonPin = 2;                    // change these pins to match your board
const int ledPin = 9;                       // this one must work with analogWrite()

smooth light;                               // new smooth object, from 0 to 255, it starts at 0

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);         // the pin is LOW when the button is pressed
  pinMode(ledPin, OUTPUT);
}

void loop() {
  // the button chooses the target, you can call go() as often as you want
  if (digitalRead(buttonPin) == LOW) light.go(255, 200, 400);     // target, speed, acceleration
  else light.go(0, 200, 400);

  // at every loop: update the light
  analogWrite(ledPin, light.update());
}
