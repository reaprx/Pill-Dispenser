#include <Wire.h>
#include "Motor.h"
#include <RTClib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define MOTOR_COUNT 6

// Byte Seq.
byte m1[4] = {0x0C, 0x06, 0x03, 0x09};
byte m2[4] = {0xC0, 0x60, 0x30, 0x90};

byte expanders[3] = {0x20, 0x21, 0x22};

Motor motor[MOTOR_COUNT] = {};

#define I2C_SDA 21 
#define I2C_SCL 22 

// I2C Bus 1 Pins (RX2/TX2)
#define I2C1_SDA 17 
#define I2C1_SCL 16 

// OLED Setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire1, -1);

// RTC Setup
RTC_DS1307 rtc;


void setup() {
  Serial.begin(115200);
  
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire1.begin(I2C1_SDA, I2C1_SCL);
  
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C)
  rtc.begin(&Wire1)

  display.clearDisplay();
  display.display();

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

  DateTime now = rtc.now();

  display.clearDisplay();
  
  // --- Draw Header ---
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(25, 2);
  display.println("PILL DISPENSER");
  display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  // --- Show Time (Large) ---
  display.setTextSize(2);
  display.setCursor(15, 20);
  // Using printf to format with leading zeros (e.g., 01:05:09)
  display.printf("%02d:%02d:%02d", now.hour(), now.minute(), now.second());

  // --- Show Date (Small) ---
  display.setTextSize(1);
  display.setCursor(30, 45);
  display.printf("%02d/%02d/%04d", now.day(), now.month(), now.year());

  // Push buffer to the physical screen
  display.display();

  // Wait exactly 1 second before refreshing
  delay(1000);
  
}
