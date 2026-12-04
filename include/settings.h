#pragma once
#include <Arduino.h>

struct ReaderSettingsData {
    uint8_t brightness;
    float textScale;
    bool darkPaper;
};

void beginReaderSettings();
ReaderSettingsData getReaderSettings();
bool updateReaderSettings(int brightness, float textScale, bool darkPaper);
