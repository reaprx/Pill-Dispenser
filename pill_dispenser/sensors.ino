// ─────────────────────────────────────────────────────────────
//  sensors.ino
//  IR break-beam  (GPIO 39, interrupt-driven, FALLING edge)
//  TCRT5000 bucket presence (GPIO 36, HIGH = bucket present)
//  Battery ADC (GPIO 34) – 2S LiPo, 3 × 5.6 kΩ series divider
// ─────────────────────────────────────────────────────────────

volatile bool     irPillFlag      = false;
volatile uint32_t irLastTriggerMs = 0;
volatile int      irTotalCount    = 0;

// EMA state – seeded on first call
static float    battEma_mv       = -1.0f;
static uint32_t battLastUpdateMs =  0;

// ─────────────────────────────────────────────────────────────
//  IR ISR  – debounced, IRAM_ATTR to survive cache miss
// ─────────────────────────────────────────────────────────────
void IRAM_ATTR irBeamISR() {
    uint32_t now = millis();
    if (now - irLastTriggerMs > IR_DEBOUNCE_MS) {
        irPillFlag = true;
        irTotalCount++;
        irLastTriggerMs = now;
    }
}

void sensorsInit() {
    pinMode(PIN_IR_BEAM, INPUT);
    attachInterrupt(digitalPinToInterrupt(PIN_IR_BEAM), irBeamISR, FALLING);
    pinMode(PIN_BUCKET, INPUT);
    analogSetPinAttenuation(PIN_BATT_ADC, ADC_11db);
    Serial.println("[SENSORS] IR=39(INT)  BUCKET=36  BATT=34");
}

// Returns true once per pill (clears flag after read)
bool irConsumePill() {
    if (irPillFlag) { irPillFlag = false; return true; }
    return false;
}

// HIGH = reflection = bucket present
bool bucketInPlace() { return digitalRead(PIN_BUCKET) == HIGH; }

// ─────────────────────────────────────────────────────────────
//  RAW BATTERY READ  (averages 16 ADC samples)
// ─────────────────────────────────────────────────────────────
static float rawBatteryMv() {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) { sum += analogRead(PIN_BATT_ADC); delay(2); }
    float vtap = (sum / 16.0f / 4095.0f) * 3.3f;
    return vtap * BATT_DIVIDER_RATIO * 1000.0f;
}

// ─────────────────────────────────────────────────────────────
//  EMA BATTERY UPDATE  – call periodically; only updates the
//  global battPercent if the change is >= BATT_DISPLAY_HYST pp.
// ─────────────────────────────────────────────────────────────
void updateBatteryEMA() {
    uint32_t now = millis();
    if (now - battLastUpdateMs < BATT_UPDATE_INTERVAL && battEma_mv >= 0) return;
    battLastUpdateMs = now;

    float raw = rawBatteryMv();
    battEma_mv = (battEma_mv < 0)
                 ? raw
                 : BATT_EMA_ALPHA * raw + (1.0f - BATT_EMA_ALPHA) * battEma_mv;

    int newPct = (int)(((battEma_mv - BATT_EMPTY_MV) /
                        (float)(BATT_FULL_MV - BATT_EMPTY_MV)) * 100.0f);
    newPct = constrain(newPct, 0, 100);

    if (abs(newPct - (int)battPercent) >= BATT_DISPLAY_HYST) {
        battPercent = (uint8_t)newPct;
        Serial.printf("[BATT] EMA=%.0f mV  ->  %d%%\n", battEma_mv, battPercent);
    }
}

// Single-shot read for boot / self-test
uint8_t readBatteryPercent() {
    float mv  = rawBatteryMv();
    int   pct = (int)(((mv - BATT_EMPTY_MV) /
                       (float)(BATT_FULL_MV - BATT_EMPTY_MV)) * 100.0f);
    return (uint8_t)constrain(pct, 0, 100);
}
