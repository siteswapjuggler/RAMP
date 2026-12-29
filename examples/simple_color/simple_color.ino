#include <Arduino.h>                          // needed for PlatformIO
#include <Ramp.h>                             // include library

rampColor myColor;                            // new color ramp object

void setup() {
  Serial.begin(115200);                       // begin Serial communication
  myColor.go(0xFF8000);                       // start from orange, colors are written 0xRRGGBB
  myColor.go(0x0040FF, 3000, LINEAR, FORTHANDBACK);   // fade to blue in 3 seconds, then back, and so on
}

void loop() {
  rgbColor color = myColor.update();          // store updated color

  Serial.print(color.r);                      // print red, green and blue, from 0 to 255
  Serial.print("\t");                         // to light an RGB LED, use analogWrite() on each of them instead
  Serial.print(color.g);
  Serial.print("\t");
  Serial.println(color.b);
  delay(100);
}
