/*
  ramp_color

  Fade from one color to another. There is nothing to wire.

  Open the Serial Monitor at 9600, then send:
    r, g or b   to go to red, green or blue
    w           to go to white
    0           to go to black

  It prints red, green and blue, from 0 to 255.
  To light an RGB LED, use analogWrite() on each of them.
*/

#include <Arduino.h>            // needed for PlatformIO
#include <Ramp.h>

#define DURATION  2000          // time to reach the color, in milliseconds
#define GRAIN     50            // time between two colors, in milliseconds

rampColor myColor;              // the color ramp, it starts at black
rgbColor lastColor;             // the last color printed

void setup() {
  Serial.begin(9600);
  myColor.setGrain(GRAIN);
}

void loop() {
  // when a key arrives, fade to a new color, written 0xRRGGBB
  char key = Serial.read();
  if (key == 'r') {
    myColor.go(0xFF0000, DURATION);
  }
  if (key == 'g') {
    myColor.go(0x00FF00, DURATION);
  }
  if (key == 'b') {
    myColor.go(0x0000FF, DURATION);
  }
  if (key == 'w') {
    myColor.go(0xFFFFFF, DURATION);
  }
  if (key == '0') {
    myColor.go(0x000000, DURATION);
  }

  // at every loop, update the ramp, then use its color
  rgbColor color = myColor.update();
  if (color != lastColor) {
    Serial.print(color.r);
    Serial.print("\t");
    Serial.print(color.g);
    Serial.print("\t");
    Serial.println(color.b);
    lastColor = color;
  }
}
