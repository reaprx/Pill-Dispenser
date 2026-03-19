// ─────────────────────────────────────────────────────────────
//  ui.ino  –  Display primitives, buttons, buzzer, sleep
// ─────────────────────────────────────────────────────────────

// Uses ledcAttach / ledcWriteTone (core 3.x pin-based API, no channel numbers)
#define BUZZER_LEDC_RES  8   // 8-bit resolution

void buzzerInit() {
    ledcAttach(PIN_BUZZER, 2000, BUZZER_LEDC_RES);
    ledcWrite(PIN_BUZZER, 0);   // silent
}

void beep(uint16_t f, uint16_t ms) {
    ledcWriteTone(PIN_BUZZER, f);   // set frequency
    delay(ms);
    ledcWrite(PIN_BUZZER, 0);       // force duty=0 to silence reliably
    delay(20);
}
void beepOk()    { beep(900, 80);  beep(1400, 120); }
void beepError() { beep(300, 180); delay(60); beep(300, 180); }
void beepAlert() { for (int i = 0; i < 3; i++) { beep(900, 90); delay(80); } }

// ── Sleep / Wake ──────────────────────────────────────────────
void sleepDisplay() {
    if (displayAsleep) return;
    Wire1.beginTransmission(OLED_ADDR);
    Wire1.write(0x00);
    Wire1.write(0xAE);   // display OFF
    Wire1.endTransmission();
    displayAsleep = true;
    Serial.println("[SLEEP] Display off");
}

void wakeDisplay() {
    if (!displayAsleep) { lastActivityMs = millis(); return; }
    Wire1.beginTransmission(OLED_ADDR);
    Wire1.write(0x00);
    Wire1.write(0xAF);   // display ON
    Wire1.endTransmission();
    displayAsleep  = false;
    lastActivityMs = millis();
    Serial.println("[SLEEP] Display on");
}

// ── Buttons ───────────────────────────────────────────────────
// Any press while display is asleep just wakes it
bool btnPressed(uint8_t b) {
    if (digitalRead(btnPins[b]) == LOW) {
        if (displayAsleep) {
            if (millis() - lastBtnTime[b] > BTN_DEBOUNCE_MS) {
                lastBtnTime[b] = millis();
                wakeDisplay();
            }
            return false;
        }
        if (millis() - lastBtnTime[b] > BTN_DEBOUNCE_MS) {
            lastBtnTime[b] = millis();
            lastActivityMs = millis();
            return true;
        }
    }
    return false;
}

// ── Yellow-zone header ────────────────────────────────────────
void drawYellowHeader(const char* title) {
    display.fillRect(0, 0, SCREEN_W, YZ_H, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_BLACK);
    int cx = (SCREEN_W - (int)strlen(title) * 6) / 2;
    display.setCursor(max(0, cx), 4);
    display.print(title);
    display.setTextColor(SSD1306_WHITE);
}

// ── Yellow-zone status bar (battery + time + separator) ───────
void drawYellowStatus(DateTime now) {
    drawBattIcon(battPercent, 1, 4);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(24, 4);
    display.printf("%d%%", battPercent);
    char t[6];
    snprintf(t, sizeof(t), "%02d:%02d", now.hour(), now.minute());
    display.setCursor(92, 4);
    display.print(t);
    display.drawFastHLine(0, 15, SCREEN_W, SSD1306_WHITE);
}

// ── Battery icon (18×8 px) ────────────────────────────────────
void drawBattIcon(uint8_t pct, int x, int y) {
    display.drawRect(x, y, 18, 8, SSD1306_WHITE);
    display.fillRect(x + 18, y + 2, 2, 4, SSD1306_WHITE);
    int fill = (int)(pct / 100.0f * 16);
    if (fill > 0) display.fillRect(x + 1, y + 1, fill, 6, SSD1306_WHITE);
}

// ── Centred text ──────────────────────────────────────────────
void drawCentred(const char* txt, int y, uint8_t sz) {
    display.setTextSize(sz);
    display.setTextColor(SSD1306_WHITE);
    int cx = (SCREEN_W - (int)strlen(txt) * 6 * sz) / 2;
    display.setCursor(max(0, cx), y);
    display.print(txt);
}
void drawCentred(const char* txt, int y) { drawCentred(txt, y, 1); }

// ── Thin horizontal rule ──────────────────────────────────────
void drawHRule(int y) { display.drawFastHLine(0, y, SCREEN_W, SSD1306_WHITE); }
