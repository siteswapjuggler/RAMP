/*
  smooth_serial

  Move a value with a speed and an acceleration, from your keyboard. There is nothing to wire.

  Open the Serial Monitor at 9600, then send:
    0 to 9   to go to 0, 10, 20... 90. Try to change your mind on the way
    s        to slow down and stop

  It prints the value and its speed. The Serial Plotter draws them.
*/

#include <Arduino.h>            // needed for PlatformIO
#include <RampSmooth.h>

// Change these settings, one at a time, to see what they do:
#define SPEED         30            // highest speed, in units per second
#define ACCELERATION  20            // speed gained every second
#define OVERSHOOT     SMOOTH_BRAKE  // when the target is too close, try SMOOTH_ALLOW or SMOOTH_CLAMP

smoothInt mySmooth;             // the smooth, it starts at 0
unsigned long lastPrint = 0;    // time of the last line printed

void setup() {
  Serial.begin(9600);
  mySmooth.setTargetSpeed(SPEED);
  mySmooth.setAcceleration(ACCELERATION);
  mySmooth.setOvershoot(OVERSHOOT);
}

void loop() {
  // when a key arrives, change the target
  char key = Serial.read();
  if (key >= '0' && key <= '9') {
    mySmooth.go((key - '0') * 10);
  }
  if (key == 's') {
    mySmooth.stop();
  }

  // at every loop, update the smooth, then use its value
  bool wasRunning = mySmooth.isRunning();
  int value = mySmooth.update();

  // print it 20 times per second while it moves, and once at the end
  if (wasRunning && (mySmooth.isFinished() || millis() - lastPrint >= 50)) {
    Serial.print(value);
    Serial.print("\t");
    Serial.println(mySmooth.getSpeed());
    lastPrint = millis();
  }
}
