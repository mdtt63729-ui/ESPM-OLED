# What was customised in this source tree

Base: ESP32Marauder v1.21.1 by Just Call Me Koko (MIT licence, see LICENSE).
Target hardware: classic ESP32 (ESP32-WROOM-32 / ESP32-D0WD-V3, 4 MB flash,
no PSRAM) with a 1.3" SH1106 I2C OLED, 128x64, address 0x3C.

Everything below is the complete list of changes. The Wi-Fi and Bluetooth
engine, the menus and the CLI are untouched upstream code.

## 1. New display driver

`esp32_marauder/Sh1106Display.h`
`esp32_marauder/Sh1106Display.cpp`

An SH1106 driver that exposes the subset of the TFT_eSPI API the firmware
calls, so the existing 128x64 (`HAS_MINI_SCREEN`) UI runs unchanged.

- Adafruit-compatible SH1106 init: DC-DC on (`0xAD 0x8B`), `0xD9 0xF1`
  pre-charge, `0xDB 0x40` VCOMH.
- 132-column RAM, so each page write starts at column 2.
- Per-page dirty tracking: only changed pages are pushed over I2C, so a
  status-bar update costs one page (~2 ms) instead of a full frame (~25 ms).
- I2C address auto-detect: 0x3C, then 0x3D; falls back to 100 kHz if the
  panel does not acknowledge at 400 kHz.
- `setContrast()`, `setInverted()`, `setFlip()`; rotation 2 or 3 flips 180°.

`esp32_marauder/Display.h` selects this driver for the new board target.

## 2. New board target

`esp32_marauder/configs.h` adds `MARAUDER_ESP32_SH1106`:

- Defines `MARAUDER_POOM` internally so the existing 128x64 OLED screen,
  menu and status-bar code is reused, while the POOM ESP32-C5 feature and
  pin blocks are excluded for this target.
- Features enabled: `HAS_BT`, `HAS_BUTTONS`, `HAS_MINI_KB`, `HAS_SCREEN`,
  `HAS_MINI_SCREEN`, `HAS_NIMBLE_2`, `HAS_IDF_3`, `HAS_DIRECT_UPLOAD`,
  `HAS_SD`, `USE_SD`.
  Disabled: `HAS_PSRAM`, `HAS_DUAL_BAND`, `HAS_C5_SD`, touch, GPS, battery,
  NeoPixel.
- SD is compiled in so the shared `sd_obj` links; with no card inserted
  `initSD()` returns false and the SD menus report no card.
- SD pins: CS 5, MISO 19, MOSI 23, SCK 18.
- Screen geometry: 128x64, status bar 8 px, 6 px char cell.

## 3. Button pins

In `configs.h`, search for `EDIT THESE SIX NUMBERS`:

```c
#define L_BTN 25
#define C_BTN 27
#define U_BTN 32
#define R_BTN 26
#define D_BTN 33
#define B_BTN 14
```

Each button connects the GPIO to GND; internal pull-ups are enabled.
`-1` disables a button.

## 4. Boot behaviour fix

`esp32_marauder/esp32_marauder.ino`

- `display_obj.init()` is called early in `setup()`, before the slower init
  steps, so the panel is ready for the boot splash.
- `display_obj.headless_mode` is forced to `false` for this target. Upstream
  reads the centre button at boot and, if it looks pressed, sets headless
  mode and calls `backlightOff()`, which blanks the only display this board
  has. An unwired GPIO27 floated and triggered exactly that.
- Four `bootTrace()` markers paint `BOOT 1..4` during setup. They are
  diagnostic text that flashes past in about a second. A build without them
  stayed black on this hardware, so they were kept.

## 5. Build

`platformio.ini` is upstream and unused for this target. The build is done by
GitHub Actions in `.github/workflows/build-sh1106.yml`:

- ESP32 Arduino core 3.3.4
- FQBN `esp32:esp32:d32:PartitionScheme=min_spiffs`
- `-DMARAUDER_ESP32_SH1106`
- Libraries: LinkedList 1.3.3, AsyncTCP 3.4.8, ESPAsyncWebServer 3.8.1,
  NimBLE-Arduino 2.3.8, ArduinoJson 6.18.2, EspSoftwareSerial 8.1.0,
  ESP32Ping 1.6, MicroNMEA 2.0.6, Adafruit BusIO 1.15.0,
  Adafruit MAX1704X 1.0.2, Adafruit NeoPixel 1.12.0, Adafruit_TCA8418 (bundled)
- Result: 1,687,731 bytes of app (85% of the 1.9 MB slot),
  80,744 bytes of static RAM (24%).

Flashing: write the merged image at `0x0` with a 4 MB flash size.

## 6. Diagnostic sketches

- `test/sh1106_test/` - draws a test frame and prints an I2C scan.
- `test/finder/` - tries 14 I2C pin pairs, draws the pins and address it
  found, and uses the onboard LED to report success.

## Licence

Upstream is MIT. This tree keeps `LICENSE` unchanged. If you redistribute a
binary, keep the copyright notice.
