// ─────────────────────────────────────────────────────────────
//  leds.ino  –  Red / Blue / Green LED helpers
//  Red   : blinks on any error / low battery
//  Blue  : solid / blinks while motor is rotating
//  Green : blinks after a fully successful dispense
// ─────────────────────────────────────────────────────────────

void ledsInit() {
    pinMode(PIN_LED_RED,   OUTPUT);
    pinMode(PIN_LED_BLUE,  OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    digitalWrite(PIN_LED_RED,   LOW);
    digitalWrite(PIN_LED_BLUE,  LOW);
    digitalWrite(PIN_LED_GREEN, LOW);
    Serial.printf("[LEDS] RED=%d  BLUE=%d  GREEN=%d\n",
                  PIN_LED_RED, PIN_LED_BLUE, PIN_LED_GREEN);
}

void ledSet(int pin, bool on) {
    digitalWrite(pin, on ? HIGH : LOW);
}

void ledBlinkRed(int times, int onMs, int offMs) {
    for (int i = 0; i < times; i++) {
        digitalWrite(PIN_LED_RED, HIGH); delay(onMs);
        digitalWrite(PIN_LED_RED, LOW);
        if (i < times - 1) delay(offMs);
    }
}

void ledBlinkBlue(int times, int onMs, int offMs) {
    for (int i = 0; i < times; i++) {
        digitalWrite(PIN_LED_BLUE, HIGH); delay(onMs);
        digitalWrite(PIN_LED_BLUE, LOW);
        if (i < times - 1) delay(offMs);
    }
}

void ledBlinkGreen(int times, int onMs, int offMs) {
    for (int i = 0; i < times; i++) {
        digitalWrite(PIN_LED_GREEN, HIGH); delay(onMs);
        digitalWrite(PIN_LED_GREEN, LOW);
        if (i < times - 1) delay(offMs);
    }
}
