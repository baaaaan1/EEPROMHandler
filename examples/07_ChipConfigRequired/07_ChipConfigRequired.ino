#include <Wire.h>
#include "EEPROMHandler.h"

EEPROMHandler eeprom(0x50);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    Serial.print("Configured? ");
    Serial.println(eeprom.isChipConfigured() ? "yes" : "no");

    // No-op because chip is not configured yet.
    eeprom.saveInt(0, 1234);
    Serial.print("Read before config = ");
    Serial.println(eeprom.readInt(0)); // returns default (0)

    bool okType = eeprom.setChipType(AT24ChipType::AT24C128);
    bool okGroupAfterType = eeprom.setChipGroup(AT24ChipGroup::Large2ByteAddress, 16384);

    Serial.print("setChipType = ");
    Serial.println(okType ? "true" : "false");
    Serial.print("setChipGroup after setChipType = ");
    Serial.println(okGroupAfterType ? "true" : "false");

    eeprom.saveInt(0, 4321);
    Serial.print("Read after config = ");
    Serial.println(eeprom.readInt(0));

    eeprom.clearChipConfig();
    Serial.print("Configured after clear? ");
    Serial.println(eeprom.isChipConfigured() ? "yes" : "no");
}

void loop() {}
