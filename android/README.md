# Marauder Connect (Android)

USB OTG control app for the customized ESP32 Marauder firmware.

## Requirements

- Android Studio Ladybug or newer, or just Gradle 8.7 + JDK 17
- Android SDK 34
- A data-capable USB OTG cable

## Build

```bash
cd android
gradle assembleDebug
```

The APK lands in `app/build/outputs/apk/debug/app-debug.apk`.

In Android Studio, just open the `android` folder and press Run. The SDK path is
resolved from `ANDROID_HOME`, so no `local.properties` is needed on CI.

## Project layout

| Path | What it does |
|---|---|
| `app/src/main/java/com/marauder/connect/MainActivity.kt` | Activity, USB permission flow, Compose UI with four tabs |
| `.../UsbSerialManager.kt` | Wraps usb-serial-for-android: open port, reader thread, send |
| `.../EspFlasher.kt` | esptool protocol: SLIP, SYNC, FLASH_BEGIN/DATA/END |
| `.../MarauderParser.kt` | Turns serial lines into NET / DEV / ATK / ERR entries |
| `app/src/main/res/xml/device_filter.xml` | USB vendor IDs that trigger the attach intent |

## Where to change things

- Baud rate: `UsbSerialManager.BAUD` (default 115200)
- Flash block size: `EspFlasher.BLOCK_SIZE` (default 0x4000)
- Quick command buttons: `QuickCommands()` in `MainActivity.kt`
- Colour scheme: `MarauderColors` in `MainActivity.kt`
- Parsing rules: `MarauderParser.kt`

## Flashing notes

`EspFlasher` implements the serial bootloader protocol directly:

1. DTR/RTS pulse to reset the ESP32 into download mode
2. SYNC (up to 7 attempts)
3. SPI_FLASH_BEGIN with the image size and offset
4. SPI_FLASH_DATA in 16 KB blocks, progress reported per block
5. SPI_FLASH_END

There is no baud change and no MD5 verify in this version, so it is slower than
esptool.py but needs no extra protocol support. A 1.7 MB image takes roughly
4-6 minutes at 115200.

The flasher has not been exercised against real hardware yet. If a flash fails,
the Flash tab log names the step that failed.

## Dependencies

- AndroidX Compose BOM 2024.06.00, Material 3
- `com.github.mik3y:usb-serial-for-android:3.7.0` (JitPack)

## Licence

App code here is yours to modify. The firmware it talks to is MIT, upstream
copyright Just Call Me Koko.
