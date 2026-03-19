// ─────────────────────────────────────────────────────────────
//  screens.ino  –  Boot animation, self-test, all UI pages
//
//  SCHEDULE ALERT:
//    pollScheduleAlert() must be called at the top of every
//    page's while-loop. If it sets scheduleAlertPending the
//    page immediately returns so taskUI can show the prompt.
// ─────────────────────────────────────────────────────────────

// ═════════════════════════════════════════════════════════════
//  SCHEDULE ALERT POLL
//  Call once per frame from any blocking page loop.
//  When due: fills alertDueIdx[], sets scheduleAlertPending,
//  beeps, and wakes the display – all before returning.
// ═════════════════════════════════════════════════════════════
void pollScheduleAlert() {
    static uint8_t lastAlertMinute = 255;
    DateTime now = rtc.now();
    if (now.minute() == lastAlertMinute) return;

    int count = 0;
    for (int i = 0; i < scheduleCount; i++) {
        if (schedules[i].active &&
            schedules[i].hour   == now.hour() &&
            schedules[i].minute == now.minute()) {
            alertDueIdx[count++] = i;
        }
    }

    if (count > 0) {
        alertDueCount         = count;
        scheduleAlertPending  = true;
        lastAlertMinute       = now.minute();
        wakeDisplay();
        beepAlert();   // immediate buzz even while inside a menu
        Serial.printf("[ALERT] %d schedule(s) due at %02d:%02d\n",
                      count, now.hour(), now.minute());
    }
}

// ═════════════════════════════════════════════════════════════
//  BOOT ANIMATION
//  Vertical capsule pill grows from the y=16 dividing line.
//  Top dome (rows 0-16) → YELLOW.  Bottom dome (rows 16-32) → BLUE.
//  No text inside the pill. TECHTRIX + tagline in blue zone.
// ═════════════════════════════════════════════════════════════
void showBootAnimation() {
    Serial.println("[BOOT] Animation start");

    const int CX    = 64;
    const int TOP_CY = 8;
    const int BOT_CY = 24;
    const int CAP_R  = 8;
    const int MID_Y  = 16;

    // Grow the pill symmetrically from y=16
    for (int r = 1; r <= CAP_R; r += 2) {
        display.clearDisplay();
        display.fillCircle(CX, TOP_CY, r, SSD1306_WHITE);
        display.fillCircle(CX, BOT_CY, r, SSD1306_WHITE);
        display.fillRect(CX - r, TOP_CY, r * 2, BOT_CY - TOP_CY, SSD1306_WHITE);
        display.drawFastHLine(CX - r, MID_Y, r * 2, SSD1306_BLACK);
        display.display();
        delay(70);
    }
    delay(200);

    // Full pill + text
    display.clearDisplay();
    display.fillCircle(CX, TOP_CY, CAP_R, SSD1306_WHITE);
    display.fillCircle(CX, BOT_CY, CAP_R, SSD1306_WHITE);
    display.fillRect(CX - CAP_R, TOP_CY, CAP_R * 2, BOT_CY - TOP_CY, SSD1306_WHITE);
    display.drawFastHLine(CX - CAP_R, MID_Y, CAP_R * 2, SSD1306_BLACK);

    // "TECHTRIX" textSize 2 (16 px) at y=36 -> rows 36-51 (blue zone)
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(16, 36);
    display.print("TECHTRIX");

    // Tagline textSize 1 (8 px) at y=54 -> rows 54-61 (blue zone)
    display.setTextSize(1);
    display.setCursor(4, 54);
    display.print("Smart Pill Dispenser");

    display.display();
    delay(2000);

    // Wipe down
    for (int y = 0; y <= SCREEN_H; y += 4) {
        display.fillRect(0, 0, SCREEN_W, y, SSD1306_BLACK);
        display.display();
        delay(18);
    }
    Serial.println("[BOOT] Animation done");
}

// ═════════════════════════════════════════════════════════════
//  SELF TEST  (results to Serial only)
// ═════════════════════════════════════════════════════════════
void selfTest() {
    Serial.println("[TEST] ------ Self-test ------");

    bool rtcOk   = rtc.begin(&Wire1) && rtc.isrunning();
    bool exp1ok, exp2ok, exp3ok;
    Wire.beginTransmission(0x20); exp1ok = (Wire.endTransmission() == 0);
    Wire.beginTransmission(0x21); exp2ok = (Wire.endTransmission() == 0);
    Wire.beginTransmission(0x22); exp3ok = (Wire.endTransmission() == 0);
    battPercent = readBatteryPercent();

    Serial.printf("[TEST] RTC  DS1307  %s\n", rtcOk  ? "OK" : "FAIL");
    Serial.printf("[TEST] EXP1 0x20    %s\n", exp1ok ? "OK" : "FAIL");
    Serial.printf("[TEST] EXP2 0x21    %s\n", exp2ok ? "OK" : "FAIL");
    Serial.printf("[TEST] EXP3 0x22    %s\n", exp3ok ? "OK" : "FAIL");
    Serial.printf("[TEST] Battery      %d%%\n", battPercent);
    Serial.println("[TEST] ------ Done ------");

    if (!rtcOk)            { ledBlinkRed(3, 150, 80); }
    if (!exp1ok || !exp2ok || !exp3ok) { ledBlinkRed(2, 150, 80); }
    if (battPercent < BATT_LOW_PCT)    { ledBlinkRed(4, 150, 80); }

    display.clearDisplay();
    drawYellowHeader("TECHTRIX v5.0");
    drawCentred("System Ready", 30);
    drawCentred("v5.0", 44);
    display.display();
    delay(800);
}

// ═════════════════════════════════════════════════════════════
//  UINT8 SPINNER  –  two-column layout
//  Left column  (x 0-62):   description text
//  Right column (x 64-127): UP arrow / large value / DN arrow
// ═════════════════════════════════════════════════════════════
uint8_t editUint8(const char* label, const char* unit,
                  uint8_t val, uint8_t lo, uint8_t hi) {
    char line1[16] = {}, line2[16] = {};
    const char* sp = strchr(unit, ' ');
    if (sp) {
        int len1 = (int)(sp - unit); if (len1 > 15) len1 = 15;
        strncpy(line1, unit, len1);
        strncpy(line2, sp + 1, 15);
    } else {
        strncpy(line1, unit, 15);
    }

    const int RC   = 96;
    const int VY   = 28;
    const int UA_Y = 20;
    const int DA_Y = 57;

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return val;

        display.clearDisplay();
        drawYellowHeader(label);

        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(3, 22); display.print(line1);
        if (line2[0]) { display.setCursor(3, 32); display.print(line2); }

        display.fillTriangle(RC - 5, UA_Y + 5, RC + 5, UA_Y + 5,
                             RC, UA_Y, SSD1306_WHITE);

        char vbuf[4]; snprintf(vbuf, sizeof(vbuf), "%d", val);
        display.setTextSize(3); display.setTextColor(SSD1306_WHITE);
        int vw = (int)strlen(vbuf) * 18;
        display.setCursor(RC - vw / 2, VY); display.print(vbuf);

        display.fillTriangle(RC - 5, DA_Y - 5, RC + 5, DA_Y - 5,
                             RC, DA_Y, SSD1306_WHITE);

        display.drawFastVLine(63, BZ_Y + 2, BZ_H - 4, SSD1306_WHITE);
        display.display();

        if (btnPressed(BTN_UP))   { val = (val < hi) ? val + 1 : lo;  delay(120); }
        if (btnPressed(BTN_DOWN)) { val = (val > lo) ? val - 1 : hi;  delay(120); }
        if (btnPressed(BTN_NEXT)) { beep(1200, 50); return val; }
        if (btnPressed(BTN_BACK)) { beep(600,  50); return val; }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}

// ═════════════════════════════════════════════════════════════
//  TIME EDITOR  –  digit-by-digit HH:MM
//  d[0]=H tens(0-2)  d[1]=H units(0-9)
//  d[2]=M tens(0-5)  d[3]=M units(0-9)
//  LEFT/RIGHT: move cursor.  UP/DN: change digit.
//  NEXT: validate & save.    BACK: cancel.
// ═════════════════════════════════════════════════════════════
bool editTime(uint8_t& hour, uint8_t& minute) {
    uint8_t d[4] = {
        (uint8_t)(hour / 10), (uint8_t)(hour % 10),
        (uint8_t)(minute / 10), (uint8_t)(minute % 10)
    };
    const uint8_t dMax[4] = { 2, 9, 5, 9 };
    uint8_t sel = 0;

    // Time is rendered at TY=27 (moved down per user request)
    // textSize 3: chars are 18 px wide, 24 px tall -> rows 27-50
    const int TX   = 19;
    const int TY   = 27;
    const int DX[4] = { TX, TX + 18, TX + 54, TX + 72 };
    const int UL_Y  = TY + 26;   // underline at row 53

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return false;

        display.clearDisplay();
        drawYellowHeader("SET TIME");

        char tbuf[6];
        snprintf(tbuf, sizeof(tbuf), "%d%d:%d%d", d[0], d[1], d[2], d[3]);
        display.setTextSize(3); display.setTextColor(SSD1306_WHITE);
        display.setCursor(TX, TY); display.print(tbuf);

        display.fillRect(DX[sel], UL_Y, 18, 2, SSD1306_WHITE);

        // Hint line at bottom row 57
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(2, 57);
        display.print("L/R:digit  UP/DN:val");

        display.display();

        if (btnPressed(BTN_LEFT))  { sel = (sel + 3) % 4; delay(130); }
        if (btnPressed(BTN_RIGHT)) { sel = (sel + 1) % 4; delay(130); }
        if (btnPressed(BTN_UP)) {
            d[sel] = (d[sel] < dMax[sel]) ? d[sel] + 1 : 0; delay(120);
        }
        if (btnPressed(BTN_DOWN)) {
            d[sel] = (d[sel] > 0) ? d[sel] - 1 : dMax[sel]; delay(120);
        }
        if (btnPressed(BTN_NEXT)) {
            uint8_t h = d[0] * 10 + d[1];
            uint8_t m = d[2] * 10 + d[3];
            if (h > 23) {
                display.clearDisplay();
                drawYellowHeader("INVALID TIME");
                display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
                drawCentred("Hour cannot be > 23", 26);
                char ebuf[20];
                snprintf(ebuf, sizeof(ebuf), "You entered: %d%d:%d%d",
                         d[0], d[1], d[2], d[3]);
                drawCentred(ebuf, 38);
                drawCentred("Fix the hour.", 52);
                display.display();
                beepError(); delay(2000);
                d[0] = 0; sel = 0;
            } else {
                beep(1200, 50); hour = h; minute = m; return true;
            }
        }
        if (btnPressed(BTN_BACK)) { beep(600, 50); return false; }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}

// ═════════════════════════════════════════════════════════════
//  MAIN PAGE  –  two menu items with rounded-rect rows
// ═════════════════════════════════════════════════════════════
void pageMain() {
    const char* labels[2] = { "View Schedules", "Add Schedule" };
    int sel = 0;

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return;
        if (millis() - lastActivityMs > SLEEP_TIMEOUT_MS) return;

        DateTime now = rtc.now();
        display.clearDisplay();
        drawYellowStatus(now);

        for (int i = 0; i < 2; i++) {
            int y = 19 + i * 24;
            uint16_t fg;
            if (i == sel) {
                display.fillRoundRect(2, y, SCREEN_W - 4, 22, 3, SSD1306_WHITE);
                fg = SSD1306_BLACK;
            } else {
                display.drawRoundRect(2, y, SCREEN_W - 4, 22, 3, SSD1306_WHITE);
                fg = SSD1306_WHITE;
            }
            int ix = 8, iy = y + 7;
            if (i == 0) {
                // List icon
                display.drawFastHLine(ix, iy,     9, fg);
                display.drawFastHLine(ix, iy + 3, 9, fg);
                display.drawFastHLine(ix, iy + 6, 9, fg);
            } else {
                // Plus icon
                display.drawFastHLine(ix,     iy + 3, 9, fg);
                display.drawFastVLine(ix + 4, iy,     9, fg);
            }
            display.setTextColor(fg);
            display.setTextSize(1);
            display.setCursor(22, y + 7);
            display.print(labels[i]);
        }
        display.display();

        if (btnPressed(BTN_UP))   { if (sel > 0) sel--; delay(130); }
        if (btnPressed(BTN_DOWN)) { if (sel < 1) sel++; delay(130); }
        if (btnPressed(BTN_NEXT)) {
            beep(1200, 50);
            if (sel == 0) pageViewSchedules();
            else          pageAddSchedule();
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ═════════════════════════════════════════════════════════════
//  SCHEDULES LIST  –  scrollable, 4 rows visible
// ═════════════════════════════════════════════════════════════
void pageViewSchedules() {
    if (scheduleCount == 0) {
        display.clearDisplay();
        drawYellowHeader("SCHEDULES");
        drawCentred("No schedules saved.", 26);
        drawCentred("Add one from main menu.", 38);
        drawCentred("[ BACK ]", 53);
        display.display();
        while (!btnPressed(BTN_BACK) && !btnPressed(BTN_NEXT)) {
            pollScheduleAlert(); if (scheduleAlertPending) return;
            vTaskDelay(pdMS_TO_TICKS(40));
        }
        return;
    }

    int sel = 0;
    const int ROWS  = 4;
    const int ROW_H = 12;

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return;

        display.clearDisplay();
        drawYellowHeader("SCHEDULES");

        int start = max(0, sel - ROWS + 1);
        for (int i = start; i < min(scheduleCount, start + ROWS); i++) {
            Schedule& s = schedules[i];
            int y = BZ_Y + (i - start) * ROW_H;

            if (i == sel) {
                display.fillRect(0, y, SCREEN_W, ROW_H, SSD1306_WHITE);
                display.setTextColor(SSD1306_BLACK);
            } else {
                display.setTextColor(SSD1306_WHITE);
            }

            char row[24];
            // Compact: HH:MM  Cy:X  xN  [ON/OFF]
            snprintf(row, sizeof(row), "%02d:%02d Cy:%d x%d %s",
                     s.hour, s.minute, s.cylinder, s.pillCount,
                     s.active ? "ON" : "OFF");
            display.setTextSize(1);
            display.setCursor(3, y + 2);
            display.print(row);
        }

        // Scroll indicator
        if (scheduleCount > ROWS) {
            display.setTextColor(SSD1306_WHITE);
            display.setTextSize(1);
            display.setCursor(120, BZ_Y);
            display.print(sel < scheduleCount - 1 ? "v" : "^");
        }

        display.display();

        if (btnPressed(BTN_UP))   { if (sel > 0) sel--; delay(130); }
        if (btnPressed(BTN_DOWN)) { if (sel < scheduleCount - 1) sel++; delay(130); }
        if (btnPressed(BTN_NEXT)) {
            beep(1200, 50);
            pageViewDetail(sel);
            // refresh after returning
        }
        if (btnPressed(BTN_BACK)) return;
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ═════════════════════════════════════════════════════════════
//  SCHEDULE DETAIL  –  shows one schedule, edit / delete options
//  Uses "Cy" abbreviation to keep time and count on same line.
// ═════════════════════════════════════════════════════════════
void pageViewDetail(int idx) {
    if (idx < 0 || idx >= scheduleCount) return;

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return;

        Schedule& s = schedules[idx];
        display.clearDisplay();
        drawYellowHeader("SCHEDULE DETAIL");

        // Large time: textSize 2, y=18 -> rows 18-33
        char timebuf[6];
        snprintf(timebuf, sizeof(timebuf), "%02d:%02d", s.hour, s.minute);
        display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
        int tw = (int)strlen(timebuf) * 12;
        display.setCursor((SCREEN_W - tw) / 2, 18);
        display.print(timebuf);

        // Compact details: "Cy:X  x N pills" at y=36
        // "Cy" saves enough space to keep everything on one line
        char det[22];
        snprintf(det, sizeof(det), "Cy:%d   x %d pill%s",
                 s.cylinder, s.pillCount, s.pillCount > 1 ? "s" : "");
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        int dw = (int)strlen(det) * 6;
        display.setCursor((SCREEN_W - dw) / 2, 36);
        display.print(det);

        // Active badge at y=46
        const char* badge = s.active ? "[ ACTIVE ]" : "[INACTIVE]";
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        int bw = (int)strlen(badge) * 6;
        display.setCursor((SCREEN_W - bw) / 2, 46);
        display.print(badge);

        // Action hints at y=57: LEFT=Edit  RIGHT=Delete  BACK=Return
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 57);  display.print("NX:Edit");
        display.setCursor(50, 57); display.print("RT:Del");
        display.setCursor(95, 57); display.print("BK:Back");

        display.display();

        if (btnPressed(BTN_NEXT)) {
            beep(1200, 50);
            pageEditSchedule(idx);
            return;
        }
        if (btnPressed(BTN_RIGHT)) {
            beep(600, 50);
            if (pageDeleteConfirm(idx)) return;
        }
        if (btnPressed(BTN_BACK)) return;
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ═════════════════════════════════════════════════════════════
//  ADD SCHEDULE  –  3-step wizard: time → cylinder → pills
// ═════════════════════════════════════════════════════════════
void pageAddSchedule() {
    if (scheduleCount >= MAX_SCHEDULES) {
        display.clearDisplay();
        drawYellowHeader("ADD SCHEDULE");
        drawCentred("Schedule list full!", 30);
        char buf[22]; snprintf(buf, sizeof(buf), "Max %d schedules.", MAX_SCHEDULES);
        drawCentred(buf, 44);
        display.display();
        delay(2500); return;
    }

    Schedule ns;
    ns.active    = true;
    ns.hour      = 8;
    ns.minute    = 0;
    ns.cylinder  = 1;
    ns.pillCount = 1;

    // Step 1: time
    if (!editTime(ns.hour, ns.minute)) return;
    // Step 2: cylinder
    ns.cylinder = editUint8("CYLINDER", "Cylinder (1-6)", 1, 1, 6);
    if (scheduleAlertPending) return;
    // Step 3: pill count
    ns.pillCount = editUint8("PILL COUNT", "Pills (1-10)", 1, 1, 10);
    if (scheduleAlertPending) return;

    // Confirm save
    display.clearDisplay();
    drawYellowHeader("SAVE SCHEDULE?");
    char line1[20], line2[20];
    snprintf(line1, sizeof(line1), "Time: %02d:%02d", ns.hour, ns.minute);
    snprintf(line2, sizeof(line2), "Cy:%d  x%d pill%s",
             ns.cylinder, ns.pillCount, ns.pillCount > 1 ? "s" : "");
    drawCentred(line1, 22);
    drawCentred(line2, 33);

    // NEXT=Save (left filled), BACK=Cancel (right outline)
    display.fillRect(2,  47, 58, 13, SSD1306_WHITE);
    display.drawRect(68, 47, 58, 13, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(9, 51); display.print("NEXT=Save");
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(72, 51); display.print("BACK=No");
    display.display();

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return;
        if (btnPressed(BTN_BACK)) { beep(600, 50); return; }
        if (btnPressed(BTN_NEXT)) {
            schedules[scheduleCount++] = ns;
            eepromSave();
            beepOk();
            display.clearDisplay();
            drawYellowHeader("SAVED!");
            drawCentred("Schedule saved.", 34);
            display.display();
            delay(1200);
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ═════════════════════════════════════════════════════════════
//  EDIT SCHEDULE  –  select field to edit then use spinners
// ═════════════════════════════════════════════════════════════
void pageEditSchedule(int idx) {
    if (idx < 0 || idx >= scheduleCount) return;
    Schedule& s = schedules[idx];

    // 4 editable fields: Time / Cylinder / Pills / Active
    const char* fieldNames[4] = { "Time", "Cylinder", "Pill Count", "Active" };
    int sel = 0;

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return;

        display.clearDisplay();
        drawYellowHeader("EDIT SCHEDULE");

        for (int i = 0; i < 4; i++) {
            int y = BZ_Y + i * 12;
            if (i == sel) {
                display.fillRect(0, y, SCREEN_W, 12, SSD1306_WHITE);
                display.setTextColor(SSD1306_BLACK);
            } else {
                display.setTextColor(SSD1306_WHITE);
            }
            display.setTextSize(1);
            display.setCursor(4, y + 2);
            display.print(fieldNames[i]);

            // Current value on right
            char val[12] = {};
            if (i == 0) snprintf(val, sizeof(val), "%02d:%02d", s.hour, s.minute);
            if (i == 1) snprintf(val, sizeof(val), "Cy:%d", s.cylinder);
            if (i == 2) snprintf(val, sizeof(val), "x%d", s.pillCount);
            if (i == 3) snprintf(val, sizeof(val), s.active ? "ON" : "OFF");
            int vw = (int)strlen(val) * 6;
            display.setCursor(SCREEN_W - vw - 4, y + 2);
            display.print(val);
        }

        display.display();

        if (btnPressed(BTN_UP))   { if (sel > 0) sel--; delay(130); }
        if (btnPressed(BTN_DOWN)) { if (sel < 3) sel++; delay(130); }
        if (btnPressed(BTN_BACK)) return;
        if (btnPressed(BTN_NEXT)) {
            beep(1200, 50);
            if (sel == 0) {
                editTime(s.hour, s.minute);
                if (scheduleAlertPending) return;
            } else if (sel == 1) {
                s.cylinder = editUint8("CYLINDER", "Cylinder (1-6)",
                                       s.cylinder, 1, 6);
                if (scheduleAlertPending) return;
            } else if (sel == 2) {
                s.pillCount = editUint8("PILL COUNT", "Pills (1-10)",
                                        s.pillCount, 1, 10);
                if (scheduleAlertPending) return;
            } else {
                s.active = !s.active;
            }
            eepromSave();
            beepOk();
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ═════════════════════════════════════════════════════════════
//  DELETE CONFIRM
//  BACK=Cancel (left), NEXT=Delete (right, filled red style)
// ═════════════════════════════════════════════════════════════
bool pageDeleteConfirm(int idx) {
    if (idx < 0 || idx >= scheduleCount) return false;
    Schedule& s = schedules[idx];

    display.clearDisplay();
    drawYellowHeader("DELETE?");

    char line[22];
    snprintf(line, sizeof(line), "%02d:%02d  Cy:%d  x%d",
             s.hour, s.minute, s.cylinder, s.pillCount);
    drawCentred(line, 24);
    drawCentred("This cannot be undone.", 36);

    // NEXT=Delete (left filled), BACK=Cancel (right outline)
    display.fillRect(2,  47, 58, 13, SSD1306_WHITE);
    display.drawRect(68, 47, 58, 13, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(9, 51); display.print("NEXT=Del");
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(72, 51); display.print("BACK=No");
    display.display();

    while (true) {
        pollScheduleAlert(); if (scheduleAlertPending) return false;
        if (btnPressed(BTN_BACK)) { beep(600, 50); return false; }
        if (btnPressed(BTN_NEXT)) {
            // Shift array
            for (int i = idx; i < scheduleCount - 1; i++)
                schedules[i] = schedules[i + 1];
            scheduleCount--;
            eepromSave();
            beepOk();
            display.clearDisplay();
            drawYellowHeader("DELETED");
            drawCentred("Schedule removed.", 34);
            display.display();
            delay(1200);
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ═════════════════════════════════════════════════════════════
//  DISPENSING ANIMATION  –  simple pulsing pill + progress dots
//  Call from a loop; pass incrementing frame counter.
//  If dispenseWaitingBucket is true, shows bucket warning instead.
// ═════════════════════════════════════════════════════════════
static void showDispensingScreen(uint8_t frame) {
    display.clearDisplay();

    if (dispenseWaitingBucket) {
        drawYellowHeader("INSERT BUCKET");
        drawCentred("Place collection", 26);
        drawCentred("bucket to continue.", 38);
        // Blinking exclamation
        if (frame % 2 == 0) drawCentred("!", 52, 2);
    } else {
        drawYellowHeader("DISPENSING");

        // Pulsing vertical pill centred at x=64
        // Top dome centre (24), bottom dome centre (40), r=8
        const int CX = 64, TOP = 24, BOT = 40, R = 8;
        display.fillCircle(CX, TOP, R, SSD1306_WHITE);
        display.fillCircle(CX, BOT, R, SSD1306_WHITE);
        display.fillRect(CX - R, TOP, R * 2, BOT - TOP, SSD1306_WHITE);
        // Animated dividing line (blinks)
        if (frame % 2 == 0) {
            display.drawFastHLine(CX - R, (TOP + BOT) / 2, R * 2, SSD1306_BLACK);
        }

        // Rotating progress dots at y=57
        for (int i = 0; i < 4; i++) {
            int dx = 44 + i * 14;
            if (i == (frame % 4)) display.fillCircle(dx, 57, 3, SSD1306_WHITE);
            else                  display.drawCircle(dx, 57, 3, SSD1306_WHITE);
        }
    }
    display.display();
}

// ═════════════════════════════════════════════════════════════
//  DISPENSE PROMPT  –  called by taskUI when scheduleAlertPending
//  Shows simplified "Medicine Time" prompt with no cylinder details.
//  On confirm: queues ALL due schedules, animates, shows result.
// ═════════════════════════════════════════════════════════════
void pageDispensePrompt() {
    // Show the prompt
    display.clearDisplay();
    drawYellowHeader("MEDICINE TIME!");
    drawCentred("It's time to take", 24);
    drawCentred("your medication.", 36);

    // NEXT=Take (left filled), BACK=Skip (right outline)
    display.fillRect(2,  47, 58, 13, SSD1306_WHITE);
    display.drawRect(68, 47, 58, 13, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(7,  51); display.print("NEXT=Take");
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(73, 51); display.print("BACK=Skip");
    display.display();

    // Beep alert to draw attention
    beepAlert();

    uint32_t showTime = millis();
    bool confirmed = false;

    while (true) {
        // Re-beep every 15 seconds while waiting for response
        if (millis() - showTime > 3000)  { beepAlert(); showTime = millis(); }

        if (btnPressed(BTN_BACK)) { beep(600, 50); return; }   // skip dispense
        if (btnPressed(BTN_NEXT)) { beep(1200, 50); confirmed = true; break; }
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    if (!confirmed) return;

    // Check bucket before queuing
    if (!bucketInPlace()) {
        display.clearDisplay();
        drawYellowHeader("NO BUCKET!");
        drawCentred("Insert collection", 26);
        drawCentred("bucket first!", 38);
        drawCentred("[ BACK = Cancel ]", 52);
        display.display();
        beepError();
        ledBlinkRed(3, 150, 80);
        uint32_t t0 = millis();
        while (!bucketInPlace() && millis() - t0 < 30000) {
            if (btnPressed(BTN_BACK)) return;
            vTaskDelay(pdMS_TO_TICKS(200));
        }
        if (!bucketInPlace()) return;   // gave up
    }

    // Queue all due schedules
    int due = alertDueCount;
    dispenseComplete = false;
    dispenseSuccess  = false;
    failCount        = 0;
    dispatchPending  = due;

    for (int i = 0; i < due; i++) {
        int si = alertDueIdx[i];
        DispenseRequest req;
        req.cylinder  = schedules[si].cylinder;
        req.pillCount = schedules[si].pillCount;
        xQueueSend(xDispenseQueue, &req, 0);
        Serial.printf("[UI] Queued: Cyl %d x%d\n", req.cylinder, req.pillCount);
    }

    // Animate while dispensing
    uint8_t frame = 0;
    uint32_t tStart = millis();
    while (!dispenseComplete) {
        if (millis() - tStart > DISPENSE_TIMEOUT_MS) {
            Serial.println("[UI] Dispense timeout!");
            beepError(); ledBlinkRed(3, 150, 80);
            break;
        }
        showDispensingScreen(frame++);
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    // Show result
    pageDispenseResult();
}

// ═════════════════════════════════════════════════════════════
//  DISPENSE RESULT  –  success message OR per-cylinder failures
// ═════════════════════════════════════════════════════════════
void pageDispenseResult() {
    display.clearDisplay();

    if (failCount == 0) {
        // All good
        drawYellowHeader("SUCCESS");
        drawCentred("Dispense", 24, 2);      // textSize 2, y=24 -> rows 24-39
        drawCentred("successful!", 42);       // textSize 1, y=42
        display.display();
        ledBlinkGreen(4, 200, 100);
        beepOk();
        delay(3000);
    } else {
        // Show which cylinders could not be confirmed
        drawYellowHeader("CHECK PILLS");

        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);

        int y = BZ_Y + 2;
        display.setCursor(2, y);
        display.print("Unconfirmed pills:");
        y += 10;

        for (int i = 0; i < failCount && y < 52; i++) {
            char buf[24];
            snprintf(buf, sizeof(buf), "  Cy%d: %d of %d unconfirmd",
                     (int)failLog[i].cylinder,
                     (int)failLog[i].missed,
                     (int)failLog[i].total);
            display.setCursor(2, y); display.print(buf);
            y += 10;
        }

        // Hint at bottom
        display.setCursor(2, 56);
        display.print("Check & dispense again?");
        display.display();

        ledBlinkRed(4, 150, 80);
        beepError();
        delay(500);

        // Wait for any button
        while (!btnPressed(BTN_BACK) && !btnPressed(BTN_NEXT))
            vTaskDelay(pdMS_TO_TICKS(50));
    }
}
