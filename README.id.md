# EEPROMHandler (Bahasa Indonesia)

Dokumentasi utama (English): [`README.md`](README.md)

`EEPROMHandler` adalah library helper I2C untuk EEPROM eksternal seri AT24Cxx pada board kompatibel Arduino.
Library ini menyediakan fungsi simpan/baca/validasi untuk `int`, `long`, `float`, `double`, `char`, `bool`, `String`, byte array, dan int array.

## Penting (v2.x)

- Konfigurasi chip sekarang **wajib** sebelum operasi baca/tulis.
- Anda harus memilih **salah satu**:
  - `setChipType(...)`
  - `setChipGroup(...)`
- Jika salah satu mode sudah dipilih, mode lainnya akan mengembalikan `false`.

## Fokus Dukungan Saat Ini

- Fokus pengujian: `AT24C128`, `AT24C256`
- Konfigurasi generic group tersedia untuk:
  - `AT24ChipGroup::Large2ByteAddress`
  - `AT24ChipGroup::Small1ByteAddress` (dengan kapasitas custom)

## Instalasi

Install dari Arduino Library Manager atau salin repository ini ke folder library Arduino:

```text
Documents/Arduino/libraries/EEPROMHandler
```

## Quick Start (Disarankan: `setChipType`)

```cpp
#include <Wire.h>
#include "EEPROMHandler.h"

EEPROMHandler eeprom(0x50);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    if (!eeprom.setChipType(AT24ChipType::AT24C256)) {
        Serial.println("Konfigurasi chip gagal");
        return;
    }

    eeprom.saveInt(0, 1234);
    int value = eeprom.readInt(0);
    Serial.println(value);
}

void loop() {}
```

## Alternatif Konfigurasi (`setChipGroup`)

Contoh untuk AT24C256 (32 KB, alamat word 2 byte):

```cpp
eeprom.setChipGroup(AT24ChipGroup::Large2ByteAddress, 32768);
```

## Catatan API

- `saveInt()` / `readInt()` menyimpan **signed 16-bit** (2 byte) agar konsisten lintas board.
- `saveLong()` / `readLong()` menyimpan **signed 32-bit** (4 byte).
- `double` disimpan sesuai `sizeof(double)` native board (`4` atau `8` byte).
- `String` disimpan sebagai header panjang 2 byte + karakter mentah.
- Semua operasi membutuhkan konfigurasi chip yang berhasil terlebih dahulu.

## Catatan Kompatibilitas

- Library ini luas secara kompatibilitas kompilasi (`architectures=*`), tetapi perilaku tergantung implementasi `Wire` dan konfigurasi chip/addressing.
- Data `double` **tidak dijamin kompatibel lintas board** (mis. AVR vs STM32/ESP) karena ukuran bisa berbeda.
- Untuk layout EEPROM portable lintas board, lebih aman pakai `int` (format 16-bit), `long` (format 32-bit), `float`, dan buffer byte.

## Contoh (Examples)

Folder `examples/` dipisah berdasarkan level/fungsi:

- `01_Basic_SetChipType`
- `02_Basic_SetChipGroup`
- `03_PrimitiveTypes`
- `04_String_And_Bytes`
- `05_Array_And_Validation`
- `06_AddressMap_Layout`
- `07_ChipConfigRequired`

## Lisensi

Proyek ini menggunakan lisensi GPL-3.0.

