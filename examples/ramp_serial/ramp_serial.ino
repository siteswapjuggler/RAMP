/*
  ramp_serial

  Play with a ramp from your keyboard. There is nothing to wire.

  Open the Serial Monitor at 9600, then send:
    0 to 9   to go to 0, 10, 20... 90. Try to change your mind on the way
    p        to pause
    r        to resume

  It prints the value, and how much of the way is done, from 0 to 100.
  The Serial Plotter draws them.
*/

#include <Arduino.h>            // needed for PlatformIO
#include <Ramp.h>

// Change these settings, one at a time, to see what they do:
#define DURATION  3000          // time to reach the value, in milliseconds
#define CURVE     LINEAR        // shape of the move, try CUBIC_IN, BOUNCE_OUT or ELASTIC_OUT
#define LOOP_MODE ONCEFORWARD   // what to do at the end, try LOOPFORWARD or FORTHANDBACK
#define GRAIN     10            // time between two values, in milliseconds, try 500

rampInt myRamp;                 // the ramp, it starts at 0
unsigned long lastPrint = 0;    // time of the last line printed

void setup() {
  Serial.begin(9600);
  myRamp.setGrain(GRAIN);
}

void loop() {
  // when a key arrives, start a new ramp from the current value
  char key = Serial.read();
  if (key >= '0' && key <= '9') {
    myRamp.go((key - '0') * 10, DURATION, CURVE, LOOP_MODE);
  }
  if (key == 'p') {
    myRamp.pause();
  }
  if (key == 'r') {
    myRamp.resume();
  }

  // at every loop, update the ramp, then use its value
  bool wasRunning = myRamp.isRunning();
  int value = myRamp.update();

  // print it 20 times per second while it moves, and once at the end
  if (wasRunning && (myRamp.isFinished() || millis() - lastPrint >= 50)) {
    Serial.print(value);
    Serial.print("\t");
    Serial.println(myRamp.getCompletion());
    lastPrint = millis();
  }
}
