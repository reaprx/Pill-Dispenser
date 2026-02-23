#include <Wire.h>
#include "Motor.h"

#define MOTOR_COUNT 6

// Byte Seq.
byte m1[4] = {0x0C, 0x06, 0x03, 0x09};
byte m2[4] = {0xC0, 0x60, 0x30, 0x90};

byte expanders[3] = {0x20, 0x21, 0x22};

Motor motor[MOTOR_COUNT] = {};

void setup() {
  Wire.begin();
  Serial.begin(9600);
  
  for (int i=0; i < MOTOR_COUNT; i++){
    motor[i].setExpanderAddress(expanders[i/2]);
    if (i%2 == 0)
      motor[i].changeByteSeq(m1);
    else
      motor[i].changeByteSeq(m2);
  }
}

void loop() {
  motor[0].steps(1000, 1);
  motor[2].stepAngle(10000, 0);
  motor[0].stepAngle(10000, 0);

}
