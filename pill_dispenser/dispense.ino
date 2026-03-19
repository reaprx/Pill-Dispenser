// ─────────────────────────────────────────────────────────────
//  dispense.ino  –  Motor control + FreeRTOS dispense task (Core 0)
//
//  Flow:
//    Core 1 (UI) queues one or more DispenseRequests at once.
//    Core 0 processes them sequentially, one cylinder at a time,
//    with full IR-beam confirmation between each pill.
//
//    Shared state written by Core 0, read by Core 1:
//      dispatchPending      – requests still in the queue / running
//      dispenseComplete     – true when ALL queued requests are done
//      dispenseSuccess      – true if zero IR misses across all
//      dispenseIRMissCount  – misses in the current cylinder
//      dispenseWaitingBucket – true while waiting for bucket insert
//      failCount / failLog  – per-cylinder failure records
// ─────────────────────────────────────────────────────────────

static bool dispenseCylinder(uint8_t cylinder, uint8_t pillCount) {
    dispenseIRMissCount   = 0;
    dispenseWaitingBucket = false;

    for (uint8_t p = 0; p < pillCount; p++) {

        // ── Wait for bucket ────────────────────────────────────
        if (!bucketInPlace()) {
            dispenseWaitingBucket = true;
            Serial.printf("[DISP] Bucket missing before pill %d – waiting\n", p + 1);
            while (!bucketInPlace()) {
                vTaskDelay(pdMS_TO_TICKS(200));
            }
            dispenseWaitingBucket = false;
            Serial.println("[DISP] Bucket re-inserted – continuing");
            delay(300);
        }

        // ── Clear stale IR flag BEFORE rotation ─────────────────
        irConsumePill();

        // ── Rotate motor ───────────────────────────────────────
        ledSet(PIN_LED_BLUE, true);
        if (xSemaphoreTake(xMotorMutex, pdMS_TO_TICKS(10000)) != pdTRUE) {
            Serial.printf("[DISP] Motor mutex timeout – skipping pill %d\n", p + 1);
            ledSet(PIN_LED_BLUE, false);
            dispenseIRMissCount++;
            continue;
        }
        motorRotate360(cylinder);
        xSemaphoreGive(xMotorMutex);
        ledSet(PIN_LED_BLUE, false);

        // ── IR confirmation ────────────────────────────────────
        // NOTE: Do NOT clear irPillFlag here. The pill may have
        // already fallen and set the flag during motor rotation.
        bool dropped = false;
        uint32_t t0  = millis();
        while (millis() - t0 < PILL_DETECT_TIMEOUT_MS) {
            if (irConsumePill()) { dropped = true; break; }
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        if (dropped) {
            Serial.printf("[DISP] Pill %d/%d confirmed (cyl %d)\n",
                          p + 1, pillCount, cylinder);
        } else {
            Serial.printf("[DISP] IR miss: pill %d/%d cyl %d\n",
                          p + 1, pillCount, cylinder);
            dispenseIRMissCount++;
        }

        vTaskDelay(pdMS_TO_TICKS(PILL_GAP_MS));
    }

    dispenseWaitingBucket = false;

    bool allOk = (dispenseIRMissCount == 0);
    if (allOk) {
        ledBlinkGreen(2, 200, 100);
    } else {
        ledBlinkRed(3, 150, 80);
    }
    Serial.printf("[DISP] Cyl %d done: %d/%d confirmed, %d missed\n",
                  cylinder, pillCount - dispenseIRMissCount,
                  pillCount, dispenseIRMissCount);
    return allOk;
}

// ─────────────────────────────────────────────────────────────
//  FreeRTOS task – Core 0
// ─────────────────────────────────────────────────────────────
void taskDispense(void* p) {
    Serial.println("[TASK-DISP] Core 0 ready");
    while (true) {
        DispenseRequest req;
        if (xQueueReceive(xDispenseQueue, &req, portMAX_DELAY) == pdTRUE) {
            Serial.printf("[DISP] Start: Cyl %d x%d pills  (pending=%d)\n",
                          req.cylinder, req.pillCount, (int)dispatchPending);

            bool ok = dispenseCylinder(req.cylinder, req.pillCount);

            // Record failure if any pills were unconfirmed
            if (!ok && failCount < MAX_SCHEDULES) {
                // Use critical section-safe indices – failCount written only here (Core 0)
                int fi = failCount;
                failLog[fi].cylinder = req.cylinder;
                failLog[fi].missed   = dispenseIRMissCount;
                failLog[fi].total    = req.pillCount;
                failCount = fi + 1;
            }

            // Decrement pending counter; signal UI when all done
            int remaining = dispatchPending - 1;
            dispatchPending = remaining;

            if (remaining <= 0) {
                dispenseSuccess  = (failCount == 0);
                dispenseComplete = true;
                Serial.printf("[DISP] All done. success=%d  fails=%d\n",
                              (int)dispenseSuccess, (int)failCount);
            }
        }
    }
}
