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

    const int ADDR_TEXT = 0;
    const int ADDR_BYTES = 40;

    String text = "Hello AT24Cxx";
    uint8_t tx[6] = {0x10, 0x20, 0x30, 0xAA, 0xBB, 0xCC};
    uint8_t rx[6] = {0};

    // saveString stores 2-byte length header + text bytes.
    eeprom.saveString(ADDR_TEXT, text);
    eeprom.saveBytes(ADDR_BYTES, tx, 6);

    String outText = eeprom.readString(ADDR_TEXT);
    eeprom.readBytes(ADDR_BYTES, rx, 6);

    Serial.print("String: ");
    Serial.println(outText);

    Serial.print("Bytes: ");
    for (int i = 0; i < 6; i++) {
        if (rx[i] < 16) Serial.print('0');
        Serial.print(rx[i], HEX);
        Serial.print(' ');
    }
    Serial.println();
}

void loop() {}
