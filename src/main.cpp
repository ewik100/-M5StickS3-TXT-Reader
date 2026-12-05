#include <Arduino.h>
#include <M5Unified.h>
#include "config.h"
#include "storage.h"
#include "reader.h"
#include "web.h"
#include "ui.h"
#include "settings.h"

static uint32_t keyBPressedAt = 0;
static bool keyBTracking = false;
static bool keyBLongHandled = false;
static uint32_t storagePollAt = 0;

void setup() {
    Serial.begin(115200);
    delay(150);

    M5.begin();
    beginReaderSettings();
    M5.Display.setRotation(AppConfig::DISPLAY_ROTATION);
    M5.Power.setExtOutput(true);
    drawSplashScreen();

    if (!Storage.begin()) {
        showNotice("Память", "Ошибка LittleFS", AppConfig::UI_ACCENT_2);
        while (true) delay(1000);
    }

    refreshBookList();
    startWiFiAndWeb();

    String remembered = Storage.lastBook();
    if (!remembered.isEmpty() && Storage.exists(remembered) && Reader.open(remembered)) {
        drawReaderScreen();
    } else {
        drawLibraryScreen();
    }
}

void loop() {
    M5.update();

    // Poll the optional SPI card periodically. A removed card must never
    // affect a book stored in LittleFS; a card-backed book exits gracefully.
    if (millis() - storagePollAt >= 250) {
        storagePollAt = millis();
        if (Storage.pollExternalStorage()) {
            refreshBookList();
            if (!Storage.externalMounted() && isReaderScreen() &&
                Reader.currentPath().startsWith("/sd/")) {
                Reader.close();
                returnToLibrary();
                showNotice("Карта SD", "Карта извлечена", AppConfig::UI_ACCENT_2);
            } else if (!isReaderScreen()) {
                drawLibraryScreen();
            }
        }
    }

    handleWebServer();

    String requestedBook;
    if (takePendingBook(requestedBook)) {
        if (Reader.open(requestedBook)) drawReaderScreen();
        else showNotice("Не открыть", "Ошибка TXT", AppConfig::UI_ACCENT_2);
    }

    if (M5.BtnA.wasClicked()) {
        if (isReaderScreen()) {
            Reader.nextPage();
            drawReaderScreen();
        } else {
            moveBookSelection(1);
        }
    }

    // KEY2 actions are handled on release so a long press cannot also trigger
    // the short-press action or leave a stale click flag after returning home.
    if (M5.BtnB.isPressed()) {
        if (!keyBTracking) {
            keyBTracking = true;
            keyBPressedAt = millis();
            keyBLongHandled = false;
        } else if (!keyBLongHandled && millis() - keyBPressedAt >= 900) {
            keyBLongHandled = true;
            if (isReaderScreen()) {
                Reader.close();
                returnToLibrary();
            } else {
                toggleWiFi();
                drawLibraryScreen();
            }
        }
    } else if (keyBTracking) {
        if (!keyBLongHandled) {
            if (isReaderScreen()) {
                Reader.previousPage();
                drawReaderScreen();
            } else {
                openSelectedBook();
            }
        }
        keyBTracking = false;
        keyBLongHandled = false;
    }

    delay(4);
}
