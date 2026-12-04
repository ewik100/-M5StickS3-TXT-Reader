# M5StickS3 TXT Reader

**Version:** 1.6.0 · **Target:** M5Stack StickS3 · **Framework:** Arduino / PlatformIO

A Russian UTF-8 TXT reader with a local Wi-Fi library, paginated reading, internal Flash storage, and optional external SPI microSD storage.

## Interface preview

![M5StickS3 TXT Reader interface preview](docs/ui-preview.svg)

## What's new in 1.6.0

- First-install filesystem initialization formats only when no previous-install marker exists; later mount failures never trigger formatting. If Flash is unavailable but microSD is mounted, the reader can still start from the card.
- Upload responses report the actual number of successfully committed files, including partial batch failures.
- Settings endpoint validates brightness and text-scale values instead of silently accepting malformed input.
- Browser favorites recover safely if their local-storage data is malformed.

- Persistent screen settings from the web panel: brightness, four text sizes, and warm-paper / dark-page themes.
- Changing text size recalculates page layout and keeps the current reading position.
- Fixed a pagination edge case that could create a phantom blank page after a full page ending in a newline.
- Nested TXT folders are now scanned consistently on both internal Flash and microSD.
- Removed automatic LittleFS formatting on mount failure to avoid silently erasing books; a failed mount is reported instead.
- Display settings are stored in a separate NVS namespace and survive restart.

- Redesigned local web panel with responsive cards, live connection/storage status, and library counters.
- Search books by title; filter by Flash, microSD, or locally saved favorites.
- Sort the library by title or file size.
- Preview a TXT file in the browser and download a copy to the phone or computer.
- Control the device reader remotely: open a book, previous/next page, jump to a page, or return to the device library.
- Live reading status shows the current title, page count, and progress.
- Download and preview endpoints only serve TXT files currently present in the scanned library.
- On-device library cards show the storage source; the reading screen now displays a numeric progress percentage.
- Firmware package script verifies the partition-table magic and ZIP integrity in addition to the app/full-image checks.

## Features

- Wi-Fi access point: `StickS3-Reader`, password `readbooks`, local web panel at `http://192.168.4.1/`.
- Upload one or more TXT books from a phone or computer.
- Browse TXT files from both internal Flash and external microSD in one library.
- Search, filter, sort, preview, download, open, and delete books from the web panel.
- Favorites are stored locally in the browser that marked them. Display brightness, text scale, and reader page theme are saved on the device.
- Remote page navigation and page jump from the phone.
- UTF-8 / Russian text, pagination, progress indicator, and remembered reading position.
- Maximum uploaded TXT size: 1 MiB per file.

## Controls

- Library: KEY1 moves to the next book; KEY2 opens the selected book.
- Reader: KEY1 goes forward; KEY2 goes back.
- Hold KEY2 for about one second to return to the library.
- On an empty library, KEY1 retries the scan.
- The web panel can also control page navigation while the phone remains connected to the device Wi-Fi.

## External microSD

StickS3 has no built-in microSD slot. External storage requires a compatible SPI microSD module connected through the StickS3 Hat2 bus. The firmware uses these pins by default:

| Signal | StickS3 GPIO |
|---|---:|
| SCK | 5 |
| MISO | 4 |
| MOSI | 6 |
| CS | 7 |

The firmware attempts to mount microSD during startup. If no card is connected or mounting fails, the internal Flash library remains available. When both are mounted, the reader scans TXT files in the internal and external filesystems, including the root and user folders (up to four directory levels). The web panel allows uploads to either storage; new microSD uploads are placed in `/books`.

The SD card/module must be electrically compatible with the StickS3 interface. Do not connect a bare SD card directly to GPIO. For board pin references, see the official [M5Stack StickS3 documentation](https://docs.m5stack.com/en/core/StickS3).

## Build and installation

```bash
pio run -e m5stack-sticks3
python scripts/package_firmware.py --build-dir .pio/build/m5stack-sticks3 --out-dir dist
```

GitHub Actions creates:
- `M5StickS3-TXT-Reader-v1.6.0-M5Launcher.bin` — app-only file for a compatible M5Launcher.
- `M5StickS3-TXT-Reader-v1.6.0-full-8MB.bin` — full-device image; do not install this as a Launcher app.
- A ZIP archive, SHA-256 checksums, and flash-layout notes.

## Verification

CI compilation and image validation verify the build and packaging, but do not replace testing on physical hardware. Confirm microSD detection with the actual module/card and check display readability and remote controls on the device.
