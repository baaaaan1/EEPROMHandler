#include <Wire.h>
#include "EEPROMHandler.h"

EEPROMHandler eeprom(0x50);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    if (!eeprom.setChipType(AT24ChipType::AT24C256)) {
        Serial.println("setChipType failed");
        return;
    }

    eeprom.saveInt(0, 1234);
    int value = eeprom.readInt(0);

    Serial.print("readInt(0) = ");
    Serial.println(value);
}

void loop() {}
