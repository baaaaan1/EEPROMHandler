#include <Wire.h>
#include "EEPROMHandler.h"

EEPROMHandler eeprom(0x50);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // AT24C256 = 32768 bytes, 2-byte word address group
    if (!eeprom.setChipGroup(AT24ChipGroup::Large2ByteAddress, 32768)) {
        Serial.println("setChipGroup failed");
        return;
    }

    // Choosing the other config mode afterward is not allowed.
    bool switchedMode = eeprom.setChipType(AT24ChipType::AT24C256);
    Serial.print("setChipType after setChipGroup = ");
    Serial.println(switchedMode ? "true" : "false");

    eeprom.saveLong(10, 987654321L);
    Serial.print("readLong(10) = ");
    Serial.println(eeprom.readLong(10));
}

void loop() {}
