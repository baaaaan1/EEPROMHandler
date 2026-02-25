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

    int addr = 0;
    const int ADDR_INT = addr; addr += 2;                 // saveInt stores 2 bytes
    const int ADDR_LONG = addr; addr += 4;                // saveLong stores 4 bytes
    const int ADDR_FLOAT = addr; addr += (int)sizeof(float);
    const int ADDR_DOUBLE = addr; addr += (int)sizeof(double);
    const int ADDR_CHAR = addr; addr += 1;
    const int ADDR_BOOL = addr; addr += 1;

    eeprom.saveInt(ADDR_INT, -1234);
    eeprom.saveLong(ADDR_LONG, 123456789L);
    eeprom.saveFloat(ADDR_FLOAT, 3.14159f);
    eeprom.saveDouble(ADDR_DOUBLE, 2.718281828);
    eeprom.saveChar(ADDR_CHAR, 'Z');
    eeprom.saveBool(ADDR_BOOL, true);

    Serial.println("Primitive readback:");
    Serial.print("int = "); Serial.println(eeprom.readInt(ADDR_INT));
    Serial.print("long = "); Serial.println(eeprom.readLong(ADDR_LONG));
    Serial.print("float = "); Serial.println(eeprom.readFloat(ADDR_FLOAT), 6);
    Serial.print("double = "); Serial.println(eeprom.readDouble(ADDR_DOUBLE), 9);
    Serial.print("char = "); Serial.println(eeprom.readChar(ADDR_CHAR));
    Serial.print("bool = "); Serial.println(eeprom.readBool(ADDR_BOOL) ? "true" : "false");
}

void loop() {}
