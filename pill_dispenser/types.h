#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

// ─────────────────────────────────────────────────────────────
//  SCHEDULE
// ─────────────────────────────────────────────────────────────
struct Schedule {
    bool    active;
    uint8_t hour;
    uint8_t minute;
    uint8_t cylinder;   // 1-6
    uint8_t pillCount;  // 1-10
};

// ─────────────────────────────────────────────────────────────
//  DISPENSE REQUEST  (posted to FreeRTOS queue by UI task)
// ─────────────────────────────────────────────────────────────
struct DispenseRequest {
    uint8_t cylinder;
    uint8_t pillCount;
};

// ─────────────────────────────────────────────────────────────
//  BUTTON IDs
// ─────────────────────────────────────────────────────────────
enum BtnId { BTN_UP = 0, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_NEXT, BTN_BACK };

// ─────────────────────────────────────────────────────────────
//  DISPENSE RESULT
// ─────────────────────────────────────────────────────────────
enum DispenseError {
    DISP_OK             = 0,
    DISP_ERR_NO_BUCKET  = 1,   // TCRT5000: bucket not detected
    DISP_ERR_IR_MISS    = 2,   // IR beam:  pill not confirmed after rotation
    DISP_ERR_TIMEOUT    = 3,   // overall dispense timed out
    DISP_ERR_MUTEX      = 4,   // could not acquire motor mutex
};

// ─────────────────────────────────────────────────────────────
//  FAIL LOG ENTRY
// ─────────────────────────────────────────────────────────────
struct FailRecord {
    uint8_t cylinder;
    uint8_t missed;    // pills NOT confirmed by IR beam
    uint8_t total;     // pills requested for this cylinder
};

#endif // TYPES_H
