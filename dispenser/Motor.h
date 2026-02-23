#ifndef MOTOR_H
#define MOTOR_H

#include <Arduino.h>


class Motor{
  private:
    byte _steps[4] = {0x0C, 0x06, 0x03, 0x09};
    byte expanderAddr;
    int speed_delay_sec = 5;
    
  public:
    Motor(){}
    
    void changeByteSeq(byte *b){
      for (int i=0; i < 4; i++){
        _steps[i] = b[i];
      }
    }

    void setExpanderAddress(byte addr){
      expanderAddr = addr;
    }
    
    void steps(int count, int dir){ // dir; 0-backward | 1-forward
      int c = 0;

      if (dir == 1)
        c = 3;

      for (int i = 0; i < count; i++){
        switch (c){
          case 0:{
            sendData(_steps[0]);
            break;
          };
          case 1:{
            sendData(_steps[1]);
            break;
          };
          case 2:{
            sendData(_steps[2]);
            break;
          };
          case 3:{
            sendData(_steps[3]);
            break;
          };
        }

        if (dir == 0) 
          c++; 
        else 
          c--;

        if (c == 4)
          c = 0;
        else if(c == -1)
          c = 3;

        delay(speed_delay_sec);
        //delayMicroseconds(speed_delay_microsec)
      }

      sendData(0x00); 
    }

    void stepAngle(int angle, int dir){
      int stp=0;
      stp = (angle * 2048) / 360;
      steps(stp, dir);
    }
    
    void sendData(byte data){
      Wire.beginTransmission(expanderAddr);
      Wire.write(data);
      Wire.endTransmission();
    }

    void change_Speed(int _delay){
      speed_delay_sec = _delay;
    }
};

#endif