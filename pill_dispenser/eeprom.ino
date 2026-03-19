// ─────────────────────────────────────────────────────────────
//  eeprom_mgr.ino  –  Schedule persistence
// ─────────────────────────────────────────────────────────────

void eepromLoad() {
    if (EEPROM.read(EEPROM_ADDR_MAGIC) != EEPROM_MAGIC) {
        Serial.println("[EEPROM] Fresh start – no saved schedules");
        scheduleCount = 0;
        return;
    }
    scheduleCount = constrain(EEPROM.read(EEPROM_ADDR_MAGIC + 1),
                              0, MAX_SCHEDULES);
    int addr = EEPROM_ADDR_SCHED;
    for (int i = 0; i < scheduleCount; i++) {
        EEPROM.get(addr, schedules[i]);
        addr += sizeof(Schedule);
    }
    Serial.printf("[EEPROM] Loaded %d schedule(s)\n", scheduleCount);
}

void eepromSave() {
    EEPROM.write(EEPROM_ADDR_MAGIC,     EEPROM_MAGIC);
    EEPROM.write(EEPROM_ADDR_MAGIC + 1, (uint8_t)scheduleCount);
    int addr = EEPROM_ADDR_SCHED;
    for (int i = 0; i < scheduleCount; i++) {
        EEPROM.put(addr, schedules[i]);
        addr += sizeof(Schedule);
    }
    EEPROM.commit();
    Serial.printf("[EEPROM] Saved %d schedule(s)\n", scheduleCount);
}
