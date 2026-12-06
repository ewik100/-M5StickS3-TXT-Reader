# M5StickS3 TXT Reader

**Version:** 1.8.1 · **Target:** M5Stack StickS3 · **Framework:** Arduino / PlatformIO

A compact, Russian-language TXT reader for M5Stack StickS3. Read UTF-8 books on the device display, keep them in built-in Flash, and manage your library from a phone through a local Wi-Fi page. An external SPI microSD module is optional; the reader works without one.

## Interface preview

![M5StickS3 TXT Reader interface preview](docs/ui-preview.svg)

## What's new in 1.8.1

- Uploads are sent one TXT file per request, with clearer error messages and automatic selection of an available storage device.
- Internal Flash and microSD availability are reflected in the upload destination selector; a mounted SD card can be used for uploads.
- Library scanning walks nested folders iteratively (up to a safety limit) and lists only `.txt` files; search also checks folder paths.

## What's new in 1.8.0

- Added periodic microSD presence checks using real filesystem access, not only a cached card-state flag.
- Removing microSD no longer leaves a stale mounted-filesystem pointer; SD-backed reading returns safely to the library with a clear notice.
- Re-inserting microSD is detected and its books are added back to the library without rebooting.
- Reading from internal LittleFS is not interrupted by microSD removal.
- The web panel now shows free and total internal Flash capacity.
- Added a CI syntax check for the embedded web-panel JavaScript.

## What's new in 1.7.1

- Added real Library / Settings / Wi-Fi tabs in the phone web panel.
- Added a Wi-Fi page showing the AP name, password, and local address, plus a copy-password action and a web control to stop the access point.
- Wi-Fi can be re-enabled from the device by holding KEY2 (B) for about one second while in the library.
- Full book management and reading use internal LittleFS Flash; microSD is optional and is detected only as an additional store.
- Wi-Fi AP startup status is now checked, and the password API response is marked no-store.
- Opening an invalid or unreadable book no longer closes the book that is already open.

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

- Wi-Fi access point: `StickS3-Reader`, password `readbooks`, local web panel at `http://192.168.4.1/`. The web panel includes a Wi-Fi page with the credentials and a disconnect control.
- Upload one or more TXT books from a phone or computer.
- Browse TXT files from internal Flash without a microSD card; an external microSD module is optional and adds a second storage location.
- Search, filter, sort, preview, download, open, and delete books from the web panel.
- Favorites are stored locally in the browser that marked them. Display brightness, text scale, and reader page theme are saved on the device.
- Remote page navigation and page jump from the phone.
- UTF-8 / Russian text, pagination, progress indicator, and remembered reading position.
- Maximum uploaded TXT size: 1 MiB per file.

## Quick start without microSD

1. Install the **M5Launcher app-only BIN** for the StickS3 (do not use the 8 MB full image as a Launcher application).
2. Turn on the device and wait for the library screen.
3. On the phone, connect to Wi-Fi `StickS3-Reader` using password `readbooks`. The access point is local-only; it does not provide internet access.
4. Open `http://192.168.4.1/` in the phone browser. Use the Library tab to upload TXT files to **Internal Flash**. The SD option remains disabled when no card is detected.
5. Open books from the library. Your reading position and display settings are stored on the device.
6. To stop the network, use **Wi-Fi & Network → Disable Wi-Fi**, or hold KEY2/B for about one second on the device while in the library. To turn it on again, hold KEY2/B again.

No microSD card or external SD module is needed for these steps.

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

The firmware attempts to mount microSD during startup and periodically checks for removal or reinsertion while running. If no card is connected or mounting fails, internal Flash (LittleFS) remains the primary storage and the complete library, upload, read, preview, download, and delete workflows remain available. Removing a card while reading a Flash book does not interrupt that book. If the currently open book is on the removed card, the reader returns safely to the library and preserves the saved reading position. The library walks nested folders iteratively, with safety limits of 4,096 scanned directories per filesystem and 2,048 TXT books total. The web panel allows uploads to either storage; new microSD uploads are placed in `/books`.

The SD card/module must be electrically compatible with the StickS3 interface. Do not connect a bare SD card directly to GPIO. For board pin references, see the official [M5Stack StickS3 documentation](https://docs.m5stack.com/en/core/StickS3).

## Install directly with M5Burner

For a clean, direct M5Burner installation, use the **complete 8 MiB image**:

`M5StickS3-TXT-Reader-v1.8.1-full-8MB.bin`

Select the **STICKS3 / StickS3** device type. This image is assembled for the ESP32-S3 flash layout and is written from offset `0x000000`.

> **Important:** a full 8 MiB flash replaces the entire device flash, including an existing M5Launcher installation, books stored in LittleFS, and saved settings. Back up important books before flashing. Do not upload the app-only M5Launcher BIN as a full M5Burner image.

The copy-ready listing text and publishing checklist are in [docs/M5BURNER-PUBLISH.md](docs/M5BURNER-PUBLISH.md). M5Burner publication itself must be submitted from a signed-in M5Burner application.

## Build and installation

```bash
pio run -e m5stack-sticks3
python scripts/package_firmware.py --build-dir .pio/build/m5stack-sticks3 --out-dir dist
```

GitHub Actions creates:
- `M5StickS3-TXT-Reader-v1.8.1-M5Launcher.bin` — app-only file for a compatible M5Launcher.
- `M5StickS3-TXT-Reader-v1.8.1-full-8MB.bin` — full-device image; do not install this as a Launcher app.
- A ZIP archive, SHA-256 checksums, and flash-layout notes.

## Verification

CI compilation and image validation verify the build and packaging, but do not replace testing on physical hardware. Confirm microSD detection with the actual module/card and check display readability and remote controls on the device.
