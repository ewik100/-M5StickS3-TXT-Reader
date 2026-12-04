#pragma once

#include <Arduino.h>

namespace AppConfig {
static constexpr char APP_NAME[] = "M5 TXT Reader";
static constexpr char APP_VERSION[] = "1.6.2";
static constexpr char WIFI_SSID[] = "StickS3-Reader";
static constexpr char WIFI_PASSWORD[] = "readbooks"; // Change before sharing the device with others.
static constexpr char WIFI_IP[] = "192.168.4.1";
static constexpr uint8_t WIFI_CHANNEL = 6;
static constexpr uint8_t WIFI_MAX_CLIENTS = 2;

static constexpr char BOOKS_DIR[] = "/books";
static constexpr size_t MAX_BOOK_BYTES = 1024 * 1024; // 1 MiB per TXT file.
static constexpr uint16_t WEB_PORT = 80;
static constexpr uint8_t DISPLAY_ROTATION = 0;
static constexpr uint8_t BODY_FONT_SIZE = 16;
static constexpr uint8_t SMALL_FONT_SIZE = 1;

// Dark interface with a warm paper-like reading surface.
static constexpr uint16_t UI_BG = 0x0861;
static constexpr uint16_t UI_PANEL = 0x10A3;
static constexpr uint16_t UI_PANEL_ALT = 0x1927;
static constexpr uint16_t UI_ACCENT = 0x5F5B;
static constexpr uint16_t UI_ACCENT_2 = 0xFDB4;
static constexpr uint16_t UI_TEXT = 0xFFFF;
static constexpr uint16_t UI_MUTED = 0x9D3A;
static constexpr uint16_t UI_LINE = 0x2948;
static constexpr uint16_t UI_PAPER = 0xEF5D;
static constexpr uint16_t UI_INK = 0x18C3;
static constexpr uint16_t UI_PAPER_LINE = 0xD6B6;

// Optional external microSD module on the StickS3 Hat2 SPI bus.
// SCK=GPIO5, MISO=GPIO4, MOSI=GPIO6, CS=GPIO7. If no card is connected,
// the reader continues using internal LittleFS.
static constexpr int8_t SD_CS_PIN = 7;
static constexpr int8_t SD_SCK_PIN = 5;
static constexpr int8_t SD_MISO_PIN = 4;
static constexpr int8_t SD_MOSI_PIN = 6;
}
