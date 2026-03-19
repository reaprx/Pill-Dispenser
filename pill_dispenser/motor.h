#ifndef MOTOR_H
#define MOTOR_H

#include <Arduino.h>
#include <Wire.h>

class Motor {
  private:
    byte _steps[4] = {0x0C, 0x06, 0x03, 0x09};
    byte expanderAddr;
    int  speed_delay_ms = 5;

  public:
    Motor() {}

    void changeByteSeq(byte* b) {
      for (int i = 0; i < 4; i++) _steps[i] = b[i];
    }

    void setExpanderAddress(byte addr) {
      expanderAddr = addr;
    }

    // dir: 1 = forward, 0 = backward
    void steps(int count, int dir) {
      int c = (dir == 1) ? 3 : 0;

      for (int i = 0; i < count; i++) {
        sendData(_steps[c & 3]);

        if (dir == 0) { c++; if (c == 4)  c = 0; }
        else          { c--; if (c == -1) c = 3; }

        delay(speed_delay_ms);
      }
      sendData(0x00);   // power off coils
    }

    // Rotate by angle degrees in given direction
    void stepAngle(int angle, int dir) {
      int stp = (angle * 2048) / 360;
      steps(stp, dir);
    }

    void sendData(byte data) {
      Wire.beginTransmission(expanderAddr);
      Wire.write(data);
      Wire.endTransmission();
    }

    void change_Speed(int ms) {
      speed_delay_ms = ms;
    }
};

#endif
