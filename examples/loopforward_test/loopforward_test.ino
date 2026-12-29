#include <Arduino.h>                      // needed for PlatformIO
#include <Ramp.h>                         // include library

rampInt r;                                // new int ramp object
int oldVal = -1;                          // last printed value

void setup() {
  Serial.begin(115200);                   // begin Serial communication
  r.setGrain(0);                          // update the value at each call of update()
  r.go(255, 5000, LINEAR, LOOPFORWARD);   // go from 0 to 255 in 5 seconds, then start again from 0
}

void loop() {
  int newVal = r.update();                // store updated value
  if (newVal != oldVal) {                 // print position (in ms) and value when it changes
      Serial.print(r.getPosition());
      Serial.print(" ");
      Serial.print(newVal);
      Serial.println();
      oldVal = newVal;
    }
}
