/*
 * ============================================================
 *                  TECHTRIX PILL DISPENSER
 * ============================================================
 *
 *  Sketch files:
 *    pill_dispenser_firmware.ino  <- globals, setup, taskUI
 *    screens.ino                  <- boot animation, all UI pages
 *    dispense.ino                 <- motor control, taskDispense (Core 0)
 *    sensors.ino                  <- IR ISR, TCRT5000, battery ADC
 *    leds.ino                     <- LED helpers
 *    eeprom_mgr.ino               <- Schedule load/save
 *    ui.ino                       <- display primitives, buttons, buzzer, sleep
 *
 *  Headers:
 *    config.h  - All pins and tuning constants
 *    types.h   - Schedule, DispenseRequest, DispenseError, FailRecord, BtnId
 *    Motor.h   - 28BYJ-48 stepper via PCF8574T
 *
 *  HARDWARE PINS
 *  ----------------------------------------------------------
 *  I2C Bus 0  Wire  SDA=21 SCL=22  ->  PCF8574T expanders (motors)
 *  I2C Bus 1  Wire1 SDA=17 SCL=16  ->  SSD1306 OLED + DS1307 RTC
 *
 *  OLED (128x64 two-tone):
 *    Rows  0-15  YELLOW  (headers / status bar)
 *    Rows 16-63  BLUE    (content)
 *
 *  Buttons  UP=27  DOWN=32  LEFT=14  RIGHT=26  NEXT=12  BACK=33
 *  IR beam  GPIO 39  (interrupt, FALLING edge)
 *  Bucket   GPIO 36  (TCRT5000, HIGH = bucket present)
 *  Battery  GPIO 34  (ADC, 3x5.6kO divider, 2S LiPo: V_batt = V_tap x 3)
 *  Buzzer   GPIO 4
 *  LED Red  GPIO 25  Blue GPIO 2  Green GPIO 13
 *  Motors   6x28BYJ-48 via PCF8574T @ 0x20/0x21/0x22 (Bus 0)
 *
 *  SCHEDULE ALERT LOGIC
 *  ----------------------------------------------------------
 *  pollScheduleAlert() is called on every page loop frame.
 *  When a schedule is due it:
 *    1. Wakes the display and beeps (even if UI is inside a sub-menu)
 *    2. Sets scheduleAlertPending = true + fills alertDueIdx[]
 *    3. All active pages return immediately on seeing this flag
 *  taskUI then calls pageDispensePrompt() with the pending set.
 *
 *  MULTI-CYLINDER DISPENSE
 *  ----------------------------------------------------------
 *  All schedules due at the same minute are queued in one batch.
 *  taskDispense processes them sequentially (full IR confirmation
 *  per cylinder).  dispatchPending counts remaining jobs;
 *  dispenseComplete is set when the last job finishes.
 * ============================================================
 */

#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>

#include "config.h"
#include "types.h"
#include "Motor.h"

// ─────────────────────────────────────────────────────────────
//  DISPLAY & RTC  (Wire1 bus)
// ─────────────────────────────────────────────────────────────
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire1, -1);
RTC_DS1307       rtc;

// ─────────────────────────────────────────────────────────────
//  MOTORS  (Wire bus)
// ─────────────────────────────────────────────────────────────
static Motor motor[MOTOR_COUNT];
static const byte _expanders[3] = { EXP_ADDR_0, EXP_ADDR_1, EXP_ADDR_2 };
static byte _m1[4] = { 0x0C, 0x06, 0x03, 0x09 };
static byte _m2[4] = { 0xC0, 0x60, 0x30, 0x90 };

void motorsInit() {
    for (int i = 0; i < MOTOR_COUNT; i++) {
        motor[i].setExpanderAddress(_expanders[i / 2]);
        motor[i].changeByteSeq((i % 2 == 0) ? _m1 : _m2);
        motor[i].sendData(0x00);
    }
    Serial.println("[MOTOR] 6 motors init on EXP 0x20/0x21/0x22");
}

void motorRotate360(uint8_t cyl) {
    if (cyl < 1 || cyl > 6) return;
    Serial.printf("[MOTOR] Rotating cylinder %d (360deg)\n", cyl);
    motor[cyl - 1].stepAngle(360, 1);
}

// ─────────────────────────────────────────────────────────────
//  SCHEDULE STORAGE
// ─────────────────────────────────────────────────────────────
Schedule schedules[MAX_SCHEDULES];
int      scheduleCount = 0;

// ─────────────────────────────────────────────────────────────
//  BUTTON ARRAYS
//  BtnId order: UP=0  DOWN=1  LEFT=2  RIGHT=3  NEXT=4  BACK=5
// ─────────────────────────────────────────────────────────────
const uint8_t btnPins[6] = {
    PIN_BTN_UP,    // 27
    PIN_BTN_DOWN,  // 32
    PIN_BTN_LEFT,  // 14
    PIN_BTN_RIGHT, // 26
    PIN_BTN_NEXT,  // 12
    PIN_BTN_BACK   // 33
};
volatile uint32_t lastBtnTime[6] = { 0 };

// ─────────────────────────────────────────────────────────────
//  SHARED STATE
// ─────────────────────────────────────────────────────────────
volatile uint8_t       battPercent           = 100;
volatile bool          dispenseComplete      = false;
volatile bool          dispenseSuccess       = false;
volatile DispenseError dispenseLastError     = DISP_OK;
volatile uint8_t       dispenseIRMissCount   = 0;
volatile bool          dispenseWaitingBucket = false;
volatile int           dispatchPending       = 0;

// Per-cylinder fail records (written by Core 0, read by Core 1 after complete)
volatile FailRecord failLog[MAX_SCHEDULES];
volatile int        failCount = 0;

// ─────────────────────────────────────────────────────────────
//  SCHEDULE ALERT
// ─────────────────────────────────────────────────────────────
volatile bool scheduleAlertPending = false;
int           alertDueIdx[MAX_SCHEDULES];
volatile int  alertDueCount = 0;

// ─────────────────────────────────────────────────────────────
//  SLEEP STATE
// ─────────────────────────────────────────────────────────────
volatile bool     displayAsleep  = false;
volatile uint32_t lastActivityMs = 0;

// ─────────────────────────────────────────────────────────────
//  FREERTOS
// ─────────────────────────────────────────────────────────────
SemaphoreHandle_t xMotorMutex;
QueueHandle_t     xDispenseQueue;

// ─────────────────────────────────────────────────────────────
//  UI TASK  (Core 1)
// ─────────────────────────────────────────────────────────────
void taskUI(void* p) {
    Serial.println("[TASK-UI] Core 1 ready");
    lastActivityMs = millis();

    showBootAnimation();
    selfTest();

    while (true) {
        pollScheduleAlert();   // check for due schedules even while display sleeps
        updateBatteryEMA();

        // Idle sleep check
        if (!displayAsleep && millis() - lastActivityMs > SLEEP_TIMEOUT_MS) {
            sleepDisplay();
        }

        // Handle pending schedule alert (set by pollScheduleAlert inside any page)
        if (scheduleAlertPending) {
            scheduleAlertPending = false;
            wakeDisplay();
            pageDispensePrompt();
        }
        else if (displayAsleep) {
            // Raw GPIO scan so we can wake from any button
            for (uint8_t b = 0; b < 6; b++) {
                if (digitalRead(btnPins[b]) == LOW &&
                    millis() - lastBtnTime[b] > BTN_DEBOUNCE_MS) {
                    lastBtnTime[b] = millis();
                    wakeDisplay();
                    break;
                }
            }
        } else {
            pageMain();
        }

        vTaskDelay(pdMS_TO_TICKS(80));
    }
}

// ─────────────────────────────────────────────────────────────
//  SETUP
// ─────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    Serial.println("\n[BOOT] TECHTRIX Pill Dispenser");

    EEPROM.begin(EEPROM_SIZE);
    eepromLoad();

    Wire.begin(I2C0_SDA,  I2C0_SCL);
    Wire1.begin(I2C1_SDA, I2C1_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
        Serial.println("[ERROR] OLED init failed!");
    else
        Serial.println("[BOOT] OLED OK");
    display.clearDisplay();
    display.display();

    if (!rtc.begin(&Wire1))
        Serial.println("[ERROR] DS1307 not found!");
    else {
        Serial.println("[BOOT] DS1307 OK");
        if (!rtc.isrunning()) {
            Serial.println("[WARN] RTC stopped - setting compile time");
            rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        }
    }

    motorsInit();

    for (int i = 0; i < 6; i++) pinMode(btnPins[i], INPUT_PULLUP);

    sensorsInit();

    buzzerInit();   // LEDC-based buzzer – replaces pinMode(PIN_BUZZER, OUTPUT)
    ledsInit();

    battPercent = readBatteryPercent();
    Serial.printf("[BOOT] Battery: %d%%\n", battPercent);
    if (battPercent < BATT_LOW_PCT) {
        Serial.println("[WARN] Battery LOW - charge soon!");
        ledBlinkRed(4, 150, 80);
    }

    xMotorMutex    = xSemaphoreCreateMutex();
    xDispenseQueue = xQueueCreate(8, sizeof(DispenseRequest));

    xTaskCreatePinnedToCore(taskDispense, "Dispense", 4096, NULL, 2, NULL, 0);
    xTaskCreatePinnedToCore(taskUI,       "UI",       8192, NULL, 1, NULL, 1);

    vTaskDelete(NULL);
}

void loop() { /* FreeRTOS tasks handle everything */ }
