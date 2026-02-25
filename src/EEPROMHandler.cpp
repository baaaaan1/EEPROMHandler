#include "EEPROMHandler.h"

namespace {
const int kStoredIntBytes = 2;
const int kStoredLongBytes = 4;
const int kWriteCycleDelayMs = 5;

uint8_t bankBitsForSmallCapacity(uint32_t capacityBytes) {
    switch (capacityBytes) {
        case 128:  return 0; // AT24C01
        case 256:  return 0; // AT24C02
        case 512:  return 1; // AT24C04
        case 1024: return 2; // AT24C08
        case 2048: return 3; // AT24C16
        default:   return 0xFF;
    }
}

uint16_t defaultPageSizeForSmallCapacity(uint32_t capacityBytes) {
    switch (capacityBytes) {
        case 128:
        case 256:
            return 8;
        case 512:
        case 1024:
        case 2048:
            return 16;
        default:
            return 0;
    }
}

uint16_t defaultPageSizeForLargeCapacity(uint32_t capacityBytes) {
    switch (capacityBytes) {
        case 4096:  return 32;  // AT24C32
        case 8192:  return 32;  // AT24C64
        case 16384: return 64;  // AT24C128
        case 32768: return 64;  // AT24C256
        case 65536: return 128; // AT24C512
        default:    return 0;
    }
}
}

EEPROMHandler::EEPROMHandler(uint8_t deviceAddress, int baseAddr)
    : deviceAddress(deviceAddress),
      baseAddress(baseAddr),
      chipConfigured(false),
      chipGroup(AT24ChipGroup::Large2ByteAddress),
      chipConfigSource(AT24ConfigSource::Unset),
      chipCapacityBytes(0),
      chipPageSize(0),
      chipWordAddressBytes(0),
      chipBankBits(0) {}

bool EEPROMHandler::setChipType(AT24ChipType chip) {
    if (chipConfigured && chipConfigSource == AT24ConfigSource::ByChipGroup) {
        return false;
    }

    chipGroup = AT24ChipGroup::Large2ByteAddress;
    chipWordAddressBytes = 2;
    chipBankBits = 0;

    switch (chip) {
        case AT24ChipType::AT24C128:
            chipCapacityBytes = 16384;
            chipPageSize = 64;
            break;
        case AT24ChipType::AT24C256:
            chipCapacityBytes = 32768;
            chipPageSize = 64;
            break;
        default:
            return false;
    }

    chipConfigured = true;
    chipConfigSource = AT24ConfigSource::ByChipType;
    return true;
}

bool EEPROMHandler::setChipGroup(AT24ChipGroup group, uint32_t capacityBytes, uint16_t pageSize) {
    if (chipConfigured && chipConfigSource == AT24ConfigSource::ByChipType) {
        return false;
    }

    if (capacityBytes == 0) {
        return false;
    }

    chipGroup = group;
    chipCapacityBytes = capacityBytes;
    chipBankBits = 0;

    switch (group) {
        case AT24ChipGroup::Small1ByteAddress: {
            uint8_t bankBits = bankBitsForSmallCapacity(capacityBytes);
            if (bankBits == 0xFF) {
                return false;
            }
            chipWordAddressBytes = 1;
            chipBankBits = bankBits;
            chipPageSize = pageSize != 0 ? pageSize : defaultPageSizeForSmallCapacity(capacityBytes);
            if (chipPageSize == 0) {
                return false;
            }
            break;
        }
        case AT24ChipGroup::Large2ByteAddress: {
            if (capacityBytes < 4096 || capacityBytes > 65536) {
                return false;
            }
            chipWordAddressBytes = 2;
            chipPageSize = pageSize != 0 ? pageSize : defaultPageSizeForLargeCapacity(capacityBytes);
            if (chipPageSize == 0) {
                return false;
            }
            break;
        }
        default:
            return false;
    }

    chipConfigured = true;
    chipConfigSource = AT24ConfigSource::ByChipGroup;
    return true;
}

bool EEPROMHandler::isChipConfigured() const {
    return ensureChipConfigured();
}

void EEPROMHandler::clearChipConfig() {
    chipConfigured = false;
    chipConfigSource = AT24ConfigSource::Unset;
    chipCapacityBytes = 0;
    chipPageSize = 0;
    chipWordAddressBytes = 0;
    chipBankBits = 0;
}

bool EEPROMHandler::ensureChipConfigured() const {
    return chipConfigured && chipCapacityBytes > 0 && (chipWordAddressBytes == 1 || chipWordAddressBytes == 2);
}

bool EEPROMHandler::isAccessInRange(int address, int length) const {
    if (!ensureChipConfigured()) {
        return false;
    }
    if (address < 0 || length < 0) {
        return false;
    }
    if (length == 0) {
        return true;
    }

    long physicalStartSigned = (long)baseAddress + (long)address;
    if (physicalStartSigned < 0) {
        return false;
    }

    uint32_t physicalStart = (uint32_t)physicalStartSigned;
    uint32_t byteLength = (uint32_t)length;
    if (physicalStart > chipCapacityBytes) {
        return false;
    }
    return byteLength <= (chipCapacityBytes - physicalStart);
}

bool EEPROMHandler::resolvePhysicalAddress(int address, uint8_t &resolvedDeviceAddress, uint16_t &wordAddress, uint8_t &wordAddressLen) const {
    if (!ensureChipConfigured()) {
        return false;
    }

    long physicalAddressSigned = (long)baseAddress + (long)address;
    if (physicalAddressSigned < 0) {
        return false;
    }

    uint32_t physicalAddress = (uint32_t)physicalAddressSigned;

    if (chipGroup == AT24ChipGroup::Small1ByteAddress) {
        wordAddressLen = 1;
        wordAddress = (uint16_t)(physicalAddress & 0xFFu);

        if (chipBankBits == 0) {
            resolvedDeviceAddress = deviceAddress;
            return true;
        }

        uint8_t bankMask = (uint8_t)((1u << chipBankBits) - 1u);
        uint8_t bank = (uint8_t)((physicalAddress >> 8) & bankMask);
        resolvedDeviceAddress = (uint8_t)((deviceAddress & 0xF8u) | bank);
        return true;
    }

    wordAddressLen = 2;
    wordAddress = (uint16_t)(physicalAddress & 0xFFFFu);
    resolvedDeviceAddress = deviceAddress;
    return true;
}

bool EEPROMHandler::writeRaw(int address, const uint8_t *data, int length) {
    if (length == 0) {
        return true;
    }
    if (data == 0) {
        return false;
    }
    if (!isAccessInRange(address, length)) {
        return false;
    }

    for (int i = 0; i < length; i++) {
        uint8_t resolvedDeviceAddress = 0;
        uint16_t wordAddress = 0;
        uint8_t wordAddressLen = 0;
        if (!resolvePhysicalAddress(address + i, resolvedDeviceAddress, wordAddress, wordAddressLen)) {
            return false;
        }

        Wire.beginTransmission(resolvedDeviceAddress);
        if (wordAddressLen == 2) {
            Wire.write((uint8_t)((wordAddress >> 8) & 0xFF));
        }
        Wire.write((uint8_t)(wordAddress & 0xFF));
        Wire.write(data[i]);
        if (Wire.endTransmission() != 0) {
            return false;
        }
        delay(kWriteCycleDelayMs);
    }
    return true;
}

bool EEPROMHandler::readRaw(int address, uint8_t *data, int length) {
    if (length == 0) {
        return true;
    }
    if (data == 0) {
        return false;
    }
    if (!isAccessInRange(address, length)) {
        return false;
    }

    for (int i = 0; i < length; i++) {
        uint8_t resolvedDeviceAddress = 0;
        uint16_t wordAddress = 0;
        uint8_t wordAddressLen = 0;
        if (!resolvePhysicalAddress(address + i, resolvedDeviceAddress, wordAddress, wordAddressLen)) {
            return false;
        }

        Wire.beginTransmission(resolvedDeviceAddress);
        if (wordAddressLen == 2) {
            Wire.write((uint8_t)((wordAddress >> 8) & 0xFF));
        }
        Wire.write((uint8_t)(wordAddress & 0xFF));
        if (Wire.endTransmission() != 0) {
            return false;
        }

        Wire.requestFrom(resolvedDeviceAddress, (uint8_t)1);
        if (Wire.available() < 1) {
            return false;
        }
        data[i] = (uint8_t)Wire.read();
    }
    return true;
}

void EEPROMHandler::saveInt(int address, int value) {
    int16_t storedValue = (int16_t)value;
    uint16_t raw = (uint16_t)storedValue;
    uint8_t bytes[kStoredIntBytes];
    bytes[0] = (uint8_t)((raw >> 8) & 0xFF);
    bytes[1] = (uint8_t)(raw & 0xFF);
    writeRaw(address, bytes, kStoredIntBytes);
}

int EEPROMHandler::readInt(int address) {
    uint8_t bytes[kStoredIntBytes];
    if (!readRaw(address, bytes, kStoredIntBytes)) {
        return 0;
    }

    uint16_t raw = (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
    int16_t storedValue = (int16_t)raw;
    return (int)storedValue;
}

void EEPROMHandler::validateInt(int address, int minValue, int maxValue, int defaultValue) {
    int value = readInt(address);
    if (value < minValue || value > maxValue) {
        saveInt(address, defaultValue);
    }
}

void EEPROMHandler::validateInt(int address, int minValue, int maxValue) {
    int value = readInt(address);
    if (value < minValue || value > maxValue) {
        int defaultValue = (minValue + maxValue) / 2;
        saveInt(address, defaultValue);
    }
}

void EEPROMHandler::saveLong(int address, long value) {
    int32_t storedValue = (int32_t)value;
    uint32_t raw = (uint32_t)storedValue;
    uint8_t bytes[kStoredLongBytes];
    bytes[0] = (uint8_t)((raw >> 24) & 0xFF);
    bytes[1] = (uint8_t)((raw >> 16) & 0xFF);
    bytes[2] = (uint8_t)((raw >> 8) & 0xFF);
    bytes[3] = (uint8_t)(raw & 0xFF);
    writeRaw(address, bytes, kStoredLongBytes);
}

long EEPROMHandler::readLong(int address) {
    uint8_t bytes[kStoredLongBytes];
    if (!readRaw(address, bytes, kStoredLongBytes)) {
        return 0;
    }

    uint32_t raw = ((uint32_t)bytes[0] << 24) |
                   ((uint32_t)bytes[1] << 16) |
                   ((uint32_t)bytes[2] << 8) |
                   (uint32_t)bytes[3];
    int32_t storedValue = (int32_t)raw;
    return (long)storedValue;
}

void EEPROMHandler::validateLong(int address, long minValue, long maxValue, long defaultValue) {
    long value = readLong(address);
    if (value < minValue || value > maxValue) {
        saveLong(address, defaultValue);
    }
}

void EEPROMHandler::validateLong(int address, long minValue, long maxValue) {
    long value = readLong(address);
    if (value < minValue || value > maxValue) {
        long defaultValue = (minValue + maxValue) / 2;
        saveLong(address, defaultValue);
    }
}

void EEPROMHandler::saveFloat(int address, float value) {
    writeRaw(address, reinterpret_cast<const uint8_t*>(&value), (int)sizeof(value));
}

float EEPROMHandler::readFloat(int address) {
    float value = 0.0f;
    readRaw(address, reinterpret_cast<uint8_t*>(&value), (int)sizeof(value));
    return value;
}

void EEPROMHandler::validateFloat(int address, float minValue, float maxValue, float defaultValue) {
    float value = readFloat(address);
    if (value < minValue || value > maxValue) {
        saveFloat(address, defaultValue);
    }
}

void EEPROMHandler::validateFloat(int address, float minValue, float maxValue) {
    float value = readFloat(address);
    if (value < minValue || value > maxValue) {
        float defaultValue = (minValue + maxValue) / 2.0f;
        saveFloat(address, defaultValue);
    }
}

void EEPROMHandler::saveDouble(int address, double value) {
    writeRaw(address, reinterpret_cast<const uint8_t*>(&value), (int)sizeof(value));
}

double EEPROMHandler::readDouble(int address) {
    double value = 0.0;
    readRaw(address, reinterpret_cast<uint8_t*>(&value), (int)sizeof(value));
    return value;
}

void EEPROMHandler::validateDouble(int address, double minValue, double maxValue, double defaultValue) {
    double value = readDouble(address);
    if (value < minValue || value > maxValue) {
        saveDouble(address, defaultValue);
    }
}

void EEPROMHandler::validateDouble(int address, double minValue, double maxValue) {
    double value = readDouble(address);
    if (value < minValue || value > maxValue) {
        double defaultValue = (minValue + maxValue) / 2.0;
        saveDouble(address, defaultValue);
    }
}

void EEPROMHandler::saveChar(int address, char value) {
    uint8_t raw = (uint8_t)value;
    writeRaw(address, &raw, 1);
}

char EEPROMHandler::readChar(int address) {
    uint8_t raw = 0;
    if (!readRaw(address, &raw, 1)) {
        return 0;
    }
    return (char)raw;
}

void EEPROMHandler::validateChar(int address, char defaultValue) {
    char value = readChar(address);
    if (value < 32 || value > 126) { // Printable ASCII range
        saveChar(address, defaultValue);
    }
}

void EEPROMHandler::validateChar(int address) {
    char value = readChar(address);
    if (value < 32 || value > 126) { // Printable ASCII range
        saveChar(address, 'A'); // Default to 'A'
    }
}

void EEPROMHandler::saveBool(int address, bool value) {
    uint8_t raw = value ? 1 : 0;
    writeRaw(address, &raw, 1);
}

bool EEPROMHandler::readBool(int address) {
    uint8_t raw = 0;
    if (!readRaw(address, &raw, 1)) {
        return false;
    }
    return raw != 0;
}

void EEPROMHandler::validateBool(int address, bool defaultValue) {
    uint8_t raw = 0;
    if (!readRaw(address, &raw, 1)) {
        return;
    }
    if (raw > 1) {
        saveBool(address, defaultValue);
    }
}

void EEPROMHandler::validateBool(int address) {
    uint8_t raw = 0;
    if (!readRaw(address, &raw, 1)) {
        return;
    }
    if (raw > 1) {
        saveBool(address, false); // Default to false
    }
}

void EEPROMHandler::saveString(int address, const String &value) {
    int len = (int)value.length();
    if (len < 0) {
        return;
    }
    if (!isAccessInRange(address, kStoredIntBytes + len)) {
        return;
    }

    saveInt(address, len);
    if (len > 0) {
        writeRaw(address + kStoredIntBytes, reinterpret_cast<const uint8_t*>(value.c_str()), len);
    }
}

String EEPROMHandler::readString(int address) {
    int len = readInt(address);
    if (len <= 0) {
        return "";
    }
    if (!isAccessInRange(address + kStoredIntBytes, len)) {
        return "";
    }

    String value = "";
    value.reserve((unsigned int)len);
    for (int i = 0; i < len; i++) {
        value += readChar(address + kStoredIntBytes + i);
    }
    return value;
}

void EEPROMHandler::validateString(int address, int maxLength, const String &defaultValue) {
    String value = readString(address);
    if (maxLength < 0 || value.length() == 0 || value.length() > (unsigned int)maxLength) {
        saveString(address, defaultValue);
    }
}

void EEPROMHandler::validateString(int address, int maxLength) {
    String value = readString(address);
    if (maxLength < 0 || value.length() == 0 || value.length() > (unsigned int)maxLength) {
        String defaultValue = "Default";
        saveString(address, defaultValue);
    }
}

void EEPROMHandler::saveBytes(int startAddress, const uint8_t* data, int length) {
    writeRaw(startAddress, data, length);
}

void EEPROMHandler::readBytes(int startAddress, uint8_t* data, int length) {
    readRaw(startAddress, data, length);
}

void EEPROMHandler::validateBytes(int address, const uint8_t* defaultData, int length) {
    if (defaultData == 0 || length <= 0) {
        return;
    }

    uint8_t* data = new uint8_t[length];
    if (data == 0) {
        return;
    }

    bool canRead = readRaw(address, data, length);
    bool isValid = canRead;
    if (canRead) {
        for (int i = 0; i < length; i++) {
            if (data[i] != defaultData[i]) {
                isValid = false;
                break;
            }
        }
    }

    if (!isValid) {
        saveBytes(address, defaultData, length);
    }
    delete[] data;
}

void EEPROMHandler::validateBytes(int address, int length) {
    if (length <= 0) {
        return;
    }

    uint8_t* data = new uint8_t[length];
    if (data == 0) {
        return;
    }

    bool canRead = readRaw(address, data, length);
    delete[] data;
    if (canRead) {
        return;
    }

    uint8_t* defaultData = new uint8_t[length];
    if (defaultData == 0) {
        return;
    }
    for (int i = 0; i < length; i++) {
        defaultData[i] = 0;
    }
    saveBytes(address, defaultData, length);
    delete[] defaultData;
}

void EEPROMHandler::saveIntArray(int startAddress, int values[], int size) {
    if (values == 0 || size <= 0) {
        return;
    }
    if (!isAccessInRange(startAddress, size * kStoredIntBytes)) {
        return;
    }

    for (int i = 0; i < size; i++) {
        saveInt(startAddress + i * kStoredIntBytes, values[i]);
    }
}

void EEPROMHandler::readIntArray(int startAddress, int values[], int size) {
    if (values == 0 || size <= 0) {
        return;
    }
    if (!isAccessInRange(startAddress, size * kStoredIntBytes)) {
        return;
    }

    for (int i = 0; i < size; i++) {
        values[i] = readInt(startAddress + i * kStoredIntBytes);
    }
}

void EEPROMHandler::validateIntArray(int startAddress, int values[], int size, int defaultValues[]) {
    if (values == 0 || defaultValues == 0 || size <= 0) {
        return;
    }
    readIntArray(startAddress, values, size);
    bool isValid = true;
    for (int i = 0; i < size; i++) {
        if (values[i] < 0 || values[i] > 100) { // Example range check
            isValid = false;
            break;
        }
    }
    if (!isValid) {
        saveIntArray(startAddress, defaultValues, size);
    }
}

void EEPROMHandler::validateIntArray(int startAddress, int values[], int size) {
    if (values == 0 || size <= 0) {
        return;
    }
    readIntArray(startAddress, values, size);
    bool isValid = true;
    for (int i = 0; i < size; i++) {
        if (values[i] < 0 || values[i] > 100) { // Example range check
            isValid = false;
            break;
        }
    }
    if (!isValid) {
        int* defaultValues = new int[size];
        if (defaultValues == 0) {
            return;
        }
        for (int i = 0; i < size; i++) {
            defaultValues[i] = 50; // Example default value
        }
        saveIntArray(startAddress, defaultValues, size);
        delete[] defaultValues;
    }
}

void EEPROMHandler::clearEEPROM(int length) {
    if (length <= 0) {
        return;
    }
    for (int i = 0; i < length; i++) {
        saveChar(i, 0);
    }
}
