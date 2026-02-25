#include <Wire.h>
#include "EEPROMHandler.h"

EEPROMHandler eeprom(0x50);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    if (!eeprom.setChipType(AT24ChipType::AT24C256)) {
        Serial.println("Chip config failed");
        return;
    }

    const int ADDR_INT_VALUE = 0;
    const int ADDR_BOOL_VALUE = 2;
    const int ADDR_ARRAY = 10;
    const int ADDR_BYTES = 40;

    int numbers[5] = {10, 20, 30, 40, 50};
    int readNumbers[5] = {0, 0, 0, 0, 0};
    uint8_t defaultBytes[4] = {1, 2, 3, 4};

    eeprom.saveInt(ADDR_INT_VALUE, 9999);
    eeprom.validateInt(ADDR_INT_VALUE, 0, 200, 100);

    eeprom.saveBool(ADDR_BOOL_VALUE, true);
    eeprom.validateBool(ADDR_BOOL_VALUE);

    eeprom.saveIntArray(ADDR_ARRAY, numbers, 5);
    eeprom.readIntArray(ADDR_ARRAY, readNumbers, 5);

    eeprom.validateBytes(ADDR_BYTES, defaultBytes, 4);

    Serial.print("Validated int = ");
    Serial.println(eeprom.readInt(ADDR_INT_VALUE));

    Serial.print("Bool = ");
    Serial.println(eeprom.readBool(ADDR_BOOL_VALUE) ? "true" : "false");

    Serial.print("Int array = ");
    for (int i = 0; i < 5; i++) {
        Serial.print(readNumbers[i]);
        Serial.print(' ');
    }
    Serial.println();
}

void loop() {}
