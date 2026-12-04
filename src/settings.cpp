#include "settings.h"
#include <Preferences.h>
#include <M5Unified.h>

static Preferences settingsPrefs;
static ReaderSettingsData currentSettings = {160, 1.0f, false};

static float normalizeScale(float value) {
    if (value < 1.05f) return 1.0f;
    if (value < 1.15f) return 1.1f;
    if (value < 1.25f) return 1.2f;
    return 1.3f;
}

void beginReaderSettings() {
    settingsPrefs.begin("txt-settings", false);
    currentSettings.brightness = settingsPrefs.getUChar("bright", 160);
    if (currentSettings.brightness < 30) currentSettings.brightness = 30;
    currentSettings.textScale = normalizeScale(settingsPrefs.getFloat("scale", 1.0f));
    currentSettings.darkPaper = settingsPrefs.getBool("dark", false);
    M5.Display.setBrightness(currentSettings.brightness);
}

ReaderSettingsData getReaderSettings() {
    return currentSettings;
}

bool updateReaderSettings(int brightness, float textScale, bool darkPaper) {
    if (brightness < 30 || brightness > 255) return false;
    currentSettings.brightness = static_cast<uint8_t>(brightness);
    currentSettings.textScale = normalizeScale(textScale);
    currentSettings.darkPaper = darkPaper;
    settingsPrefs.putUChar("bright", currentSettings.brightness);
    settingsPrefs.putFloat("scale", currentSettings.textScale);
    settingsPrefs.putBool("dark", currentSettings.darkPaper);
    M5.Display.setBrightness(currentSettings.brightness);
    return true;
}
