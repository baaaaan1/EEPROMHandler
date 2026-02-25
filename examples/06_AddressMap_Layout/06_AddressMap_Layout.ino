#include <Wire.h>
#include "EEPROMHandler.h"

EEPROMHandler eeprom(0x50);

// Example memory layout (AT24C256, offsets in bytes)
const int ADDR_DEVICE_ID = 0;      // int16 (2 bytes)
const int ADDR_BOOT_COUNT = 2;     // int32 via saveLong (4 bytes)
const int ADDR_ENABLED = 6;        // bool (1 byte)
const int ADDR_NAME = 16;          // String (2-byte length + data)
const int ADDR_CALIB = 64;         // float (4 bytes on common cores)

void setup() {
    Serial.begin(115200);
    Wire.begin();

    if (!eeprom.setChipType(AT24ChipType::AT24C256)) {
        Serial.println("Chip config failed");
        return;
    }

    eeprom.saveInt(ADDR_DEVICE_ID, 42);
    eeprom.saveLong(ADDR_BOOT_COUNT, eeprom.readLong(ADDR_BOOT_COUNT) + 1);
    eeprom.saveBool(ADDR_ENABLED, true);
    eeprom.saveString(ADDR_NAME, "T210");
    eeprom.saveFloat(ADDR_CALIB, 1.2345f);

    Serial.println("Address map readback:");
    Serial.print("deviceId = "); Serial.println(eeprom.readInt(ADDR_DEVICE_ID));
    Serial.print("bootCount = "); Serial.println(eeprom.readLong(ADDR_BOOT_COUNT));
    Serial.print("enabled = "); Serial.println(eeprom.readBool(ADDR_ENABLED) ? "true" : "false");
    Serial.print("name = "); Serial.println(eeprom.readString(ADDR_NAME));
    Serial.print("calib = "); Serial.println(eeprom.readFloat(ADDR_CALIB), 4);
}

void loop() {}
