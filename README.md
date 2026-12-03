# M5StickS3 TXT Reader

**Version:** 1.0.0  
**Target:** M5Stack StickS3 / ESP32-S3-PICO-1-N8R8  
**Framework:** Arduino (PlatformIO)

A Russian/UTF-8 TXT reader with a local Wi-Fi upload library, paginated reading, book deletion, and automatic reading-position restore.

## Features

- Creates its own Wi-Fi access point: `StickS3-Reader`.
- Upload and manage one or several `.txt` files from a phone or computer at `http://192.168.4.1/`.
- UTF-8 text handling, including Russian, using a bundled compact Cyrillic bitmap font; word wrapping and paginated reading.
- Remembers the last opened book and page.
- KEY1: next page; KEY2: previous page; hold KEY2 for about one second to return to the library.
- Library screen: KEY1 moves selection; KEY2 opens the selected book.
- Internal LittleFS storage. An external SPI microSD module can be enabled in `include/config.h`.
- GitHub Actions builds app-only and full-flash `.bin` images.

## Wi-Fi setup

1. Flash the firmware and power on the StickS3.
2. Connect a phone or computer to Wi-Fi `StickS3-Reader`.
3. Password: `readbooks`.
4. Open `http://192.168.4.1/` in a browser.
5. Upload TXT files. Select **Открыть** in the web library; the device switches to that book.

The access point is local to the device and does not provide Internet access. Change the password in `include/config.h` before sharing the device.

## Storage notes

The StickS3 has 8 MiB Flash and 8 MiB PSRAM, but it does **not** have a built-in microSD slot. Internal LittleFS is enabled by default. To use an external SPI microSD module, wire a compatible module to the expansion interface, set the four SD pin constants in `include/config.h`, and rebuild. The application tries the external SD first and falls back to LittleFS if it is unavailable.

The custom partition layout allocates 3 MiB for the application and the remaining flash area for LittleFS. The M5Unified 0.2.27 and M5GFX 0.2.36 dependencies are pinned to compatible 0.2.x releases. This initial release uses a single application partition (no OTA slot); firmware updates are performed over USB using a full-flash image or the separate flash files.

## Build locally

Install PlatformIO Core, reconstruct and extract the source bundle, then run:

```bash
cat source_bundle/*.part | base64 -d > M5StickS3-TXT-Reader-source.tar.xz
tar -xJf M5StickS3-TXT-Reader-source.tar.xz
pio run -e m5stack-sticks3
```

The board profile follows the M5Stack StickS3 PlatformIO configuration: ESP32-S3 DevKitC board definition, Arduino framework, QIO/OPI memory, PSRAM enabled, and 8 MiB flash.

## Download compiled firmware

Every push to `main` runs **Actions → Build M5StickS3 TXT Reader** and publishes an artifact named `M5StickS3-TXT-Reader-v1.0.0`.

The artifact includes:

- `M5StickS3-TXT-Reader-full-8MB.bin` — full 8 MiB image, flash at offset `0x000000`.
- `M5StickS3-TXT-Reader-firmware.bin` — application only, flash at offset `0x010000` (not a complete factory image by itself).
- `bootloader.bin` — offset `0x000000`.
- `partitions.bin` — offset `0x008000`.
- `flash-layout.txt` — exact offsets.

Do not flash the app-only image at offset zero.

## Source files

The complete source snapshot is compressed into `M5StickS3-TXT-Reader-source.tar.xz` and stored as Base64 transport parts in `source_bundle/`. GitHub Actions concatenates the parts, checks the archive SHA-256, extracts the source, then compiles it. The commands in **Build locally** reconstruct the same source archive.

## Project layout

```text
include/       configuration, module interfaces, and Cyrillic font
src/           firmware source
scripts/       image packaging helper
.github/       CI build workflow
platformio.ini PlatformIO target
partitions_8mb.csv
```

## Current limitations

- TXT upload limit is 1 MiB per file.
- The first release uses a bundled DejaVu-derived Cyrillic bitmap font and a fixed page layout.
- microSD support requires a separately connected SPI module and pin configuration; the StickS3 itself has no card slot.
- This project has not yet been verified on a physical StickS3. GitHub Actions compile success is required before considering the `.bin` ready for device testing.

## License

MIT. See [LICENSE](LICENSE). The bundled bitmap font is derived from DejaVu Sans; its license is included in `include/fonts/NOTICE.txt`.
