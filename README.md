# ESP8266 E-Paper Reader

Experimental B14 source for a 296 × 128 e-paper reader with an ESP8266 and 4 MB flash. Based on [weather-ink-screen](https://gitee.com/Lichengjiez/weather-ink-screen). Modified 2026-12-18.

## Reading

- English menus and Cyrillic book text.
- TXT and experimental text-only EPUB (DRM-free) and FB2 support. EPUB and FB2 need a writable microSD card for caching.
- Resume up to three unfinished books from the home screen. Progress is stored per book.
- Battery estimate and automatic sleep after 20 minutes of inactivity in the reader.

| Control | Action while reading |
| --- | --- |
| Middle | Previous page |
| Right | Next page |
| Hold middle | Reading menu |
| Middle + right | Home |
| Left | Hardware reset / wake |

## Development

Source snapshot only. No universal installer or prebuilt firmware. Verify display model, GPIO wiring, flash layout and backup before flashing. The development board uses GPIO0 for the middle button and display DC, GPIO3 for the right button, GPIO5 for SD chip select and GPIO12 for SPI MISO and battery sensing.

1. Copy `xz014_02A3/secrets.h.example` to `xz014_02A3/secrets.h`. Supply unique, private credentials. Never commit the populated file or upload it through the web UI.
2. Start with Arduino ESP8266 core 3.1.2 and the sketch `xz014_02A3/xz014_02A3.ino`. Dependencies include GxEPD2, Adafruit GFX, the upstream modified U8g2_for_Adafruit_GFX, BL8025_RTC, ArduinoJson 6, NTPClient, Time, ESP_EEPROM, ESP8266TimerInterrupt and ClosedCube SHT31D.
3. Refer to the supplied linker scripts for the development memory layout. The original build used a custom toolchain setup. This sanitized export has not been built independently. Optional upstream web assets and images are omitted. Use only on trusted networks.

## Credits and license

The upstream project includes the GNU GPL v3 license, reproduced in LICENSE. Retain upstream notices. Modified uzlib decompression code retains its license in inflate.inc. Reader changes include navigation, storage, pagination, battery sampling and sleep screens.
