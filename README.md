# 💊 Smart Pill Dispenser

> An automated, schedule-driven pill dispenser for 6 different medicines — built on ESP32 with a clean OLED UI, real-time scheduling, motor-driven dispensing, and sensor-confirmed delivery.

| <img src="images/img4.jpg" width=80%> | <img src="images/img3.png" width=100%> |
|:---:|:---:|


## 🔍 Overview

The **Techtrix Smart Pill Dispenser** manages up to **6 different medicines** across 6 individual cylindrical compartments. Each compartment is driven by a dedicated motor — one full 360° rotation dispenses exactly one pill. Schedules are stored on-device and automatically triggered based on real-time clock data.

The system uses:
- A **0.96" 128×64 OLED** for all user interaction
- **6 push buttons** for full menu navigation
- An **IR beam-break sensor** to confirm each pill drops successfully
- A **TCRT5000 reflective IR sensor** to verify the collection bucket is in place
- An **RTC module** for accurate time-based scheduling
- **FreeRTOS dual-core** execution on the ESP32 to keep dispensing and UI non-blocking

---

## ✨ Features

- **Schedule management** — Add, edit, and delete up to 20 dispensing schedules
- **Real-time dispensing** — RTC-triggered, sequential motor activation at scheduled times
- **Pill drop confirmation** — IR beam-break sensor verifies each pill; alerts on failure
- **Bucket detection** — TCRT5000 sensor ensures collection bucket is seated before dispensing begins
- **Boot animation** — Custom pill dispenser graphic + "Techtrix" team name displayed on startup
- **Component self-test** — RTC, sensors, and IO expanders tested at boot with Serial output
- **Dispense confirmation prompt** — User must press OK before dispensing begins; buzzer alert included
- **Non-blocking architecture** — FreeRTOS tasks on both cores prevent UI freezes during dispensing

---

## 🔧 Hardware Components

| Component | Quantity | Purpose |
|-----------|----------|---------|
| ESP32 (38-pin dev board) | 1 | Main microcontroller  |
| PCF8574T I2C IO Expander | 3 | Motor control (2 motors per expander) |
| 28BYJ-48  stepper motor | 6 | One per medicine cylinder |
| ULN2003 Motor Driver | 6 | Interface between PCF8574T and motors |
| 0.96" SSD1306 OLED (I2C) | 1 | Display |
| DS1307 RTC Module | 1 | Real-time clock |
| IR Beam-Break Sensor | 1 | Pill drop confirmation |
| TCRT5000 IR Reflective Sensor | 1 | Collection bucket detection |
| Tactile Push Buttons | 6 | Up, Down, Left, Right, OK, Back |
| Passive Buzzer | 1 | Dispense alert sound |


---

## 📌 Pin & I2C Address Map

### ESP32 GPIO Assignments


| ESP32 Pin | Signal | Notes |
|--------|-----------|-------|
| GPIO 17 | OLED SDA, RTC SDA   | Shared I2C |
| GPIO 16 | OLED SCL, RTC SCL  | Shared I2C |
| GPIO 21 | PCF8574T Expansions SDA | Shared I2C |
| GPIO 22 | PCF8574T Expansions SCL | Shared I2C |
| GPIO 39 | IR Beam-Break | Digital input |
| GPIO 36 | TCRT5000 | Digital input |
| GPIO 34 | Battery ADC | Analog input |
| GPIO 25 | Buzzer | PWM / digital output |
| GPIO 27 | Button UP | INPUT_PULLUP |
| GPIO 32 | Button DOWN | INPUT_PULLUP |
| GPIO 14 | Button LEFT | INPUT_PULLUP |
| GPIO 26 | Button RIGHT | INPUT_PULLUP |
| GPIO 12 | Button NEXT | INPUT_PULLUP |
| GPIO 33 | Button BACK | INPUT_PULLUP |



### I2C Address Map

| Device | I2C Address |
|--------|-------------|
| SSD1306 OLED | `0x3C` |
| DS3231 RTC | `0x68` |
| PCF8574T Expander #1 (Motors 1–2) | `0x20` |
| PCF8574T Expander #2 (Motors 3–4) | `0x21` |
| PCF8574T Expander #3 (Motors 5–6) | `0x22` |


---

## 🔌 Wiring Diagram

<img src="images/WIRING_schem.png">

---

## 🏗 System Architecture

```
┌────────────────────────────────────────────────────────┐
│                        ESP32                           │
│                                                        │
│  Core 0                    Core 1                      │
│  ─────────────────         ──────────────────          │
│  • UI rendering            • Schedule checker          │
│  • Button input            • Motor sequencing          │
│  • Battery display         • Sensor monitoring         │
│  • Menu navigation         • Buzzer alerts             │
└──────────────┬─────────────────────┬───────────────────┘
               │                     │
        I2C Bus (GPIO 21/22)         │ GPIO
               │                     │
   ┌───────────┴─────────────┐   ┌───┴─────────────────┐
   │  SSD1306 OLED  0x3C     │   │  IR Beam-Break      │
   │  DS3231 RTC    0x68     │   │  TCRT5000 Sensor    │
   │  PCF8574T #1   0x20     │   │  Battery ADC        │
   │  PCF8574T #2   0x21     │   │  6× Push Buttons    │
   │  PCF8574T #3   0x22     │   │  Buzzer             │
   └───────────┬─────────────┘   └────────────────────-┘
               │
   ┌───────────┴────────────────────┐
   │   PCF8574T outputs → Motor     │
   │   Drivers → 6× DC Motors       │
   └────────────────────────────────┘
```

---

## 🖥 UI & Menu Navigation

The display always shows a **battery icon** in the upper-left corner, mirroring a smartphone status bar.

### Button Reference

| Button | Function |
|--------|----------|
| **UP** | Scroll up / increase value |
| **DOWN** | Scroll down / decrease value |
| **LEFT** | Move left / previous field |
| **RIGHT** | Move right / next field |
| **OK** | Confirm / select / enter |
| **BACK** | Go back / cancel |

### Menu Tree

```
[MAIN MENU]
├── View Schedules
│   ├── Schedule 1: Cyl. X | HH:MM | N pills
│   │   ├── Edit Schedule
│   │   │   ├── Change Cylinder
│   │   │   ├── Change Time
│   │   │   └── Change Pill Count
│   │   └── Delete Schedule
│   └── Schedule 2 ...
├── Add Schedule
│   ├── Select Cylinder (1–6)
│   ├── Set Time (HH:MM)
│   └── Set Pill Count
└── [Battery % always visible top-left]
```

---

## ⚙️ Dispensing Logic

1. **RTC is polled** continuously on Core 1 against stored schedules.
2. When a match is found, the **TCRT5000** checks if the collection bucket is in place. If not, an alert is shown.
3. A **dispense confirmation prompt** appears on the OLED with a buzzer alert.
4. The user presses **OK** to confirm.
5. For each pill in the schedule:
   - The correct **PCF8574T expander** is selected (Expander 1 → Motors 1–2, Expander 2 → Motors 3–4, Expander 3 → Motors 5–6).
   - The **motor rotates exactly 360°**, dispensing one pill.
   - **Only one motor runs at a time** — the IR beam-break sensor monitors for a pill drop.
   - If the beam is broken (pill detected): ✅ success, continue.
   - If no pill detected within timeout: ⚠️ error message shown; dispensing halts.
6. After all pills are dispensed, a **"Dispensing Complete"** message is shown.

---

## 🚀 Boot Sequence & Self-Test

On power-on, the following sequence runs:

```
1. [ANIMATION]   Pill dispenser icon animates on OLED
                 "Techtrix" team name fades in

2. [SELF-TEST]   Scanning I2C bus...
                 ✓ SSD1306 OLED      found at 0x3C
                 ✓ DS3231 RTC        found at 0x68
                 ✓ PCF8574T #1       found at 0x20
                 ✓ PCF8574T #2       found at 0x21
                 ✓ PCF8574T #3       found at 0x22
                 ✓ IR Beam-Break     OK
                 ✓ TCRT5000          OK

3. [MAIN MENU]   Ready. Waiting for user input.
```

All self-test results are printed to **Serial (115200 baud)** for debugging. If a component is missing, an error is shown both on-screen and over Serial.

---

## 📚 Libraries Required


| Library | Purpose |
|---------|---------|
| `Adafruit SSD1306` | OLED display driver |
| `Adafruit GFX Library` | Graphics primitives |
| `RTClib` (Adafruit) | DS1307 RTC |
| `Wire` | I2C |
| `Arduino ESP32 FreeRTOS` | Dual-core tasks |

---


## 📄 License

This project is open-source. Feel free to use, modify, and build upon it.

