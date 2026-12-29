#include <Arduino.h>                        // needed for PlatformIO
#include <Ramp.h>                           // include library
ramp myRamp;                                // new ramp object, for values from 0 to 255

void setup() {
  Serial.begin(9600);                       // begin Serial communication
  
  Serial.print("Value start at: ");
  Serial.println(myRamp.getValue());        // a new ramp starts at 0

  Serial.println("Starting interpolation");
  myRamp.go(255, 30000);                    // start interpolation (value to go to, duration in ms)
}

void loop() {
  Serial.print("Actual value is: ");
  Serial.println(myRamp.update());          // update() returns the current value
  delay(100);
}
