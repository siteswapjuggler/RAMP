#include <Arduino.h>                    // needed for PlatformIO
#include <Servo.h>
#include <Ramp.h>

#define SERVO_PIN      9                // Servo motor PWM control pin
#define MIN_ANGLE     30                // degrees
#define MAX_ANGLE     90                // degrees
#define PAUSE       1000                // time spent at each end, in ms
#define DURATION    5000                // time to go from one end to the other, in ms

Servo myservo;                          // create servo object to control a servo
rampInt  myAngle;                       // create an int ramp object to interpolate servo position

int  previousAngle = -1;                // no angle sent to the servo yet

void setup() {
  myservo.attach(SERVO_PIN);            // attach the servo to its pin
  myAngle.go(MIN_ANGLE);                // set the first angle directly
}


void loop() {
  int newAngle = myAngle.update();      // update ramp value
  if (newAngle != previousAngle) {      // transmit it to the servo only when it changes
    myservo.write(newAngle);
    previousAngle = newAngle;
  }

  if (myAngle.isFinished()) {           // wait at each end, then go to the other one
    delay(PAUSE);
    if (myAngle.getTarget() == MAX_ANGLE) {
      myAngle.go(MIN_ANGLE, DURATION);
    } else {
      myAngle.go(MAX_ANGLE, DURATION);
    }
  }
}
