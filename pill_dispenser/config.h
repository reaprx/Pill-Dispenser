#ifndef CONFIG_H
#define CONFIG_H

// ─────────────────────────────────────────────────────────────
//  I2C BUSES
// ─────────────────────────────────────────────────────────────
#define I2C0_SDA  21   // Wire  → PCF8574T motor expanders
#define I2C0_SCL  22
#define I2C1_SDA  17   // Wire1 → SSD1306 OLED + DS1307 RTC
#define I2C1_SCL  16

// ─────────────────────────────────────────────────────────────
//  DISPLAY  (128×64 two-tone SSD1306)
// ─────────────────────────────────────────────────────────────
#define SCREEN_W   128
#define SCREEN_H    64
#define OLED_ADDR  0x3C

#define YZ_H   16   // yellow zone height  (rows  0-15)
#define BZ_Y   16   // blue zone start row
#define BZ_H   48   // blue zone height

// ─────────────────────────────────────────────────────────────
//  GPIO – BUTTONS  (INPUT_PULLUP – active LOW)
//  UP=27  DOWN=32  LEFT=14  RIGHT=26  NEXT=12  BACK=33
// ─────────────────────────────────────────────────────────────
#define PIN_BTN_NEXT   12
#define PIN_BTN_LEFT   14
#define PIN_BTN_RIGHT  26
#define PIN_BTN_UP     27
#define PIN_BTN_DOWN   32
#define PIN_BTN_BACK   33

// ─────────────────────────────────────────────────────────────
//  GPIO – SENSORS / ACTUATORS
// ─────────────────────────────────────────────────────────────
#define PIN_BATT_ADC   34   // Battery voltage divider (analog, input-only)
#define PIN_IR_BEAM    39   // IR break-beam pill detection (interrupt, input-only)
#define PIN_BUCKET     36   // TCRT5000 bucket presence   (input-only)
#define PIN_BUZZER      4   // Passive buzzer

// ─────────────────────────────────────────────────────────────
//  GPIO – LEDs
// ─────────────────────────────────────────────────────────────
#define PIN_LED_RED    25
#define PIN_LED_BLUE    2
#define PIN_LED_GREEN  13

// ─────────────────────────────────────────────────────────────
//  MOTORS  (6 × 28BYJ-48 via 3 × PCF8574T on Wire bus)
// ─────────────────────────────────────────────────────────────
#define MOTOR_COUNT  6
#define EXP_ADDR_0   0x20
#define EXP_ADDR_1   0x21
#define EXP_ADDR_2   0x22

// ─────────────────────────────────────────────────────────────
//  BATTERY  –  2S LiPo, 3 × 5.6 kΩ series divider
//  R1=5.6k, R2=5.6k, R3=5.6k in series. ADC reads across R3.
//  V_batt = V_adc × 3
// ─────────────────────────────────────────────────────────────
#define BATT_DIVIDER_RATIO    3.0f
#define BATT_FULL_MV          8200   // 2 × 4100 mV
#define BATT_EMPTY_MV         5000   // 2 × 2500 mV
#define BATT_LOW_PCT            20
// Exponential Moving Average smoothing
#define BATT_EMA_ALPHA        0.05f
#define BATT_DISPLAY_HYST       2    // min change in % before UI update
#define BATT_UPDATE_INTERVAL  30000UL

// ─────────────────────────────────────────────────────────────
//  EEPROM
// ─────────────────────────────────────────────────────────────
#define EEPROM_SIZE        512
#define EEPROM_MAGIC       0xC3
#define EEPROM_ADDR_MAGIC    0
#define EEPROM_ADDR_SCHED    4
#define MAX_SCHEDULES       20

// ─────────────────────────────────────────────────────────────
//  DISPENSE TIMING
// ─────────────────────────────────────────────────────────────
#define IR_DEBOUNCE_MS          90
#define PILL_DETECT_TIMEOUT_MS 2000
#define PILL_GAP_MS             350
#define DISPENSE_TIMEOUT_MS   90000UL

// ─────────────────────────────────────────────────────────────
//  BUTTON / SLEEP
// ─────────────────────────────────────────────────────────────
#define BTN_DEBOUNCE_MS   180
#define SLEEP_TIMEOUT_MS  60000UL   // display off after 60 s inactivity

#endif // CONFIG_H
