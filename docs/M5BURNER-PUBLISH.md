# M5Burner listing — StickS3 TXT Reader 1.8.1

Use these values in the M5Burner **USER CUSTOM → Publish** form.

| Field | Value |
|---|---|
| Name | `StickS3 TXT Reader` |
| Version | `1.8.1` |
| Device Type | `STICKS3` / `StickS3` |
| GitHub | `https://github.com/ewik100/-M5StickS3-TXT-Reader` |
| Firmware | `M5StickS3-TXT-Reader-v1.8.1-full-8MB.bin` — complete image, written from offset `0x000000` |
| Cover | `M5Burner/StickS3-TXT-Reader-cover.jpg` from the prepared M5Burner kit |

## Description to paste

### English

Pocket TXT reader for M5Stack StickS3. Read UTF-8 and Russian/Cyrillic text on the device display, with paginated reading and saved progress. Upload and manage books from a phone through the device’s local Wi-Fi page. Built-in Flash works without a microSD card; optional external SPI microSD via Hat2 adds storage. Features include nested-folder scanning, search, preview, download, delete, browser-local favorites, brightness and text-size controls, warm-paper and dark themes, and remote page navigation. Russian-language interface. No internet or cloud account is required. TXT limit: 1 MiB per file.

### Русский

Карманная читалка TXT для M5Stack StickS3. Чтение UTF-8 и кириллицы, постраничная навигация и сохранение последней страницы. Загружайте и управляйте книгами с телефона через локальную Wi-Fi-сеть устройства. Встроенная Flash работает без microSD; внешний SPI-модуль microSD через Hat2 — опционально. Есть поиск по вложенным папкам, предпросмотр, скачивание, удаление, избранное в браузере, настройка яркости и размера текста, тёплая и тёмная темы, удалённое управление чтением. Интерфейс на русском. Интернет и облако не нужны. Ограничение: 1 МиБ на TXT-файл.

## Suggested keywords

`StickS3`, `TXT`, `eBook`, `Reader`, `UTF-8`, `Cyrillic`, `Wi-Fi`, `LittleFS`, `microSD`, `Arduino`

## Publishing steps

1. Sign in to M5Burner with an M5Stack Community account.
2. Open **USER CUSTOM → Publish**.
3. Enter the values above, attach the full image and cover, then click **Upload**.
4. Open the created entry's **Detail** page and verify the firmware, device type, description and cover.
5. Click the entry's **Publish** action to make it public. Use **Share** to create a Share Code.

## Which binary is correct?

- Use the full `...full-8MB.bin` file for a direct, complete M5Burner flash.
- Do not use the app-only `...M5Launcher.bin` file as the full image. That file is only for an already installed compatible M5Launcher.
- A full 8 MiB flash replaces the full flash contents. Existing M5Launcher, LittleFS books and saved settings are erased. Users should back up important books first.

## First-run instructions for the public listing

Connect to Wi-Fi `StickS3-Reader` (password `readbooks`), then open `http://192.168.4.1/`. The AP is local-only and does not provide internet access. Upload TXT files to internal Flash; an SD card is optional.

## Hardware and scope notes

- Target is M5Stack StickS3 (`STICKS3`), ESP32-S3 with 8 MiB Flash.
- StickS3 has no built-in microSD slot. Optional card storage requires a compatible external SPI module on Hat2.
- Russian-language interface; UTF-8 Cyrillic text support.
- Maximum TXT file size is 1 MiB.
- CI passed for release 1.8.1. Physical-device and external SD hot-plug testing have not been completed as part of this release preparation.

## Official M5Stack references

- [M5Burner publishing instructions](https://docs.m5stack.com/en/uiflow/m5burner/publish)
- [StickS3 hardware documentation](https://docs.m5stack.com/en/core/StickS3)
