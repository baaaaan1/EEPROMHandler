#ifndef EEPROMHANDLER_H
#define EEPROMHANDLER_H

#include <Wire.h>

enum class AT24ChipGroup : uint8_t {
    Small1ByteAddress = 0,
    Large2ByteAddress = 1
};

enum class AT24ChipType : uint8_t {
    AT24C128 = 0,
    AT24C256 = 1
};

enum class AT24ConfigSource : uint8_t {
    Unset = 0,
    ByChipType = 1,
    ByChipGroup = 2
};

class EEPROMHandler {
private:
    uint8_t deviceAddress;
    int baseAddress;
    bool chipConfigured;
    AT24ChipGroup chipGroup;
    AT24ConfigSource chipConfigSource;
    uint32_t chipCapacityBytes;
    uint16_t chipPageSize;
    uint8_t chipWordAddressBytes;
    uint8_t chipBankBits;

    bool ensureChipConfigured() const;
    bool isAccessInRange(int address, int length) const;
    bool resolvePhysicalAddress(int address, uint8_t &resolvedDeviceAddress, uint16_t &wordAddress, uint8_t &wordAddressLen) const;
    bool writeRaw(int address, const uint8_t *data, int length);
    bool readRaw(int address, uint8_t *data, int length);

public:
    EEPROMHandler(uint8_t deviceAddress, int baseAddr = 0x0000);

    bool setChipType(AT24ChipType chip);
    bool setChipGroup(AT24ChipGroup group, uint32_t capacityBytes, uint16_t pageSize = 0);
    bool isChipConfigured() const;
    void clearChipConfig();

    void saveInt(int address, int value);
    int readInt(int address);
    void validateInt(int address, int minValue, int maxValue, int defaultValue);
    void validateInt(int address, int minValue, int maxValue);

    void saveLong(int address, long value);
    long readLong(int address);
    void validateLong(int address, long minValue, long maxValue, long defaultValue);
    void validateLong(int address, long minValue, long maxValue);

    void saveFloat(int address, float value);
    float readFloat(int address);
    void validateFloat(int address, float minValue, float maxValue, float defaultValue);
    void validateFloat(int address, float minValue, float maxValue);

    void saveDouble(int address, double value);
    double readDouble(int address);
    void validateDouble(int address, double minValue, double maxValue, double defaultValue);
    void validateDouble(int address, double minValue, double maxValue);

    void saveChar(int address, char value);
    char readChar(int address);
    void validateChar(int address, char defaultValue);
    void validateChar(int address);

    void saveBool(int address, bool value);
    bool readBool(int address);
    void validateBool(int address, bool defaultValue);
    void validateBool(int address);

    void saveString(int address, const String &value);
    String readString(int address);
    void validateString(int address, int maxLength, const String &defaultValue);
    void validateString(int address, int maxLength);

    void saveBytes(int address, const uint8_t *data, int length);
    void readBytes(int address, uint8_t *data, int length);
    void validateBytes(int address, const uint8_t *defaultData, int length);
    void validateBytes(int address, int length);

    void saveIntArray(int startAddress, int values[], int size);
    void readIntArray(int startAddress, int values[], int size);
    void validateIntArray(int startAddress, int values[], int size, int defaultValues[]);
    void validateIntArray(int startAddress, int values[], int size);

    void clearEEPROM(int length);
};

#endif
