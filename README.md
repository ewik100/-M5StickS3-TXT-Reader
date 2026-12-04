# M5StickS3 TXT Reader

**Version:** 1.3.0 · **Target:** M5Stack StickS3 · **Framework:** Arduino / PlatformIO

A Russian UTF-8 TXT reader with a local Wi-Fi library, paginated reading, internal Flash storage, and optional external SPI microSD storage.

## Interface preview

![M5StickS3 TXT Reader 1.3.0 interface preview](docs/ui-preview.svg)

## What's new in 1.3.0

- Main-screen typography enlarged; tiny fractional text scaling removed.
- The library scans internal Flash (LittleFS) and external microSD independently, then combines their TXT files into one list.
- Each book reports its source. Identical filenames on Flash and microSD remain separate entries.
- The web panel lets you choose where uploaded books are saved. The microSD option activates only after the card is detected.
- Existing internal books remain at their original paths; external books use the virtual `/sd/books/` namespace.
- The device caches the library while navigating, instead of rescanning both filesystems after every button press.
- Sorting now uses `std::sort`.

## Features

- Wi-Fi access point: `StickS3-Reader`, password `readbooks`, local web panel at `http://192.168.4.1/`.
- Upload, open and delete TXT books from a phone or computer.
- Browse TXT files from both internal Flash and external microSD in one library.
- UTF-8 / Russian text, pagination, progress indicator and remembered reading position.
- Maximum uploaded TXT size: 1 MiB per file.

## Controls

- Library: KEY1 moves to the next book; KEY2 opens the selected book.
- Reader: KEY1 goes forward; KEY2 goes back.
- Hold KEY2 for about one second to return to the library.
- On an empty library, KEY1 retries the scan.

## External microSD

StickS3 has no built-in microSD slot. External storage requires a compatible SPI microSD module connected through the StickS3 Hat2 bus. The firmware uses these pins by default:

| Signal | StickS3 GPIO |
|---|---:|
| SCK | 5 |
| MISO | 4 |
| MOSI | 6 |
| CS | 7 |

The firmware attempts to mount microSD during startup. If no card is connected or mounting fails, the internal Flash library remains available. When both are mounted, the reader combines TXT files from the internal library and scans the external card for TXT files in its root and user folders (up to four directory levels). The web panel allows uploads to either storage; new microSD uploads are placed in /books.

The SD card/module must be electrically compatible with the StickS3 interface. Do not connect a bare SD card directly to GPIO. For board pin references, see the official [M5Stack StickS3 documentation](https://docs.m5stack.com/en/core/StickS3).

## Build and installation

```bash
pio run -e m5stack-sticks3
python scripts/package_firmware.py --build-dir .pio/build/m5stack-sticks3 --out-dir dist
```

GitHub Actions creates:
- `M5StickS3-TXT-Reader-v1.3.0-M5Launcher.bin` — app-only file for a compatible M5Launcher.
- `M5StickS3-TXT-Reader-v1.3.0-full-8MB.bin` — full-device image; do not install this as a Launcher app.

## Verification

CI compilation and image validation verify the build and packaging, but do not replace testing on physical hardware. Confirm microSD detection with the actual module/card and check display readability on the device.
