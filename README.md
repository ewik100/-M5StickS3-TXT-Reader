# M5StickS3 TXT Reader

**Version:** 1.1.0  
**Target:** M5Stack StickS3 / ESP32-S3-PICO-1-N8R8  
**Framework:** Arduino (PlatformIO)

A compact Russian/UTF-8 TXT reader with a Wi-Fi upload library, paginated reading, book management, and automatic reading-position restore.

## What's new in 1.1.0

- Reworked device UI: clearer library cards, four visible book entries, selection indicator, and book counter.
- Reader screen now has a clearer page counter, progress bar, and more readable control hints.
- Header displays the number of connected Wi-Fi clients.
- Layout adapts to the display dimensions and truncates long book titles without cutting UTF-8 characters.

## Features

- Creates its own Wi-Fi access point: `StickS3-Reader`.
- Upload and manage one or several `.txt` files from a phone or computer at `http://192.168.4.1/`.
- UTF-8 text handling, including Russian, using a bundled compact Cyrillic bitmap font; word wrapping and paginated reading.
- Remembers the last opened book and page.
- KEY1: next page; KEY2: previous page; hold KEY2 for about one second to return to the library.
- Library screen: KEY1 moves selection; KEY2 opens the selected book.
- Internal LittleFS storage. An external SPI microSD module can be enabled in `include/config.h`.

## Wi-Fi setup

1. Start the firmware and connect to Wi-Fi `StickS3-Reader`.
2. Password: `readbooks`.
3. Open `http://192.168.4.1/` in a browser.
4. Upload TXT files. Select **Открыть** in the web library; the device switches to that book.

The access point is local to the device and does not provide Internet access. Change the password in `include/config.h` before sharing the device.

## M5Launcher

The build produces a dedicated application image named `M5StickS3-TXT-Reader-v1.1.0-M5Launcher.bin`. Use this app-only file when installing the reader as an application through a compatible M5Launcher build.

The full 8 MiB image is for a full-device flash operation, not for the Launcher's application-install action. Do not select the full image in place of the M5Launcher app image.

Launcher compatibility depends on its StickS3 target and partition layout. The app image must fit the active application partition.

## Storage notes

The StickS3 has 8 MiB Flash and 8 MiB PSRAM, but it does **not** have a built-in microSD slot. Internal LittleFS is enabled by default. To use an external SPI microSD module, wire a compatible module to the expansion interface, set the four SD pin constants in `include/config.h`, and rebuild. The application tries the external SD first and falls back to LittleFS if it is unavailable.

The custom partition layout allocates 3 MiB for the application and the remaining flash area for LittleFS. The M5Unified 0.2.27 and M5GFX 0.2.36 dependencies are pinned for the ESP32 Arduino toolchain used by the StickS3 PlatformIO profile.

## Build locally

Install PlatformIO Core, then run:

```bash
pio run -e m5stack-sticks3
```

## Download compiled firmware

Every push to `main` runs **Actions → Build M5StickS3 TXT Reader** and publishes an artifact named `M5StickS3-TXT-Reader-v1.1.0`.

The artifact contains:
- `M5StickS3-TXT-Reader-v1.1.0-M5Launcher.bin` — app-only image for a compatible M5Launcher installation.
- `M5StickS3-TXT-Reader-v1.1.0-full-8MB.bin` — full flash image, offset `0x000000`.
- `bootloader.bin`, `partitions.bin`, and `flash-layout.txt`.

## Current limitations

- TXT upload limit is 1 MiB per file.
- microSD support requires a separately connected SPI module and pin configuration; the StickS3 itself has no card slot.
- The firmware is compile-tested in GitHub Actions; physical device behavior still requires confirmation on the actual StickS3 hardware.

## License

MIT. See [LICENSE](LICENSE). The bundled bitmap font is derived from DejaVu Sans; its license is included in `include/fonts/NOTICE.txt`.
