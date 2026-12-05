#ifndef CAPTURA_SETTINGS_H
#define CAPTURA_SETTINGS_H

#include <string>

#include <windows.h>

#include "PopupMotion.h"

constexpr int MIN_DISPLAY_SECONDS = 1;
constexpr int MAX_DISPLAY_SECONDS = 60;
constexpr int DEFAULT_DISPLAY_SECONDS = 5;

struct Settings {
    int displaySeconds = DEFAULT_DISPLAY_SECONDS;
    UINT hotkeyModifiers = MOD_CONTROL | MOD_ALT;
    UINT hotkeyKey = 'S';
    bool usePrintScreen = true;
    int entryAnimation = 0;     // index into entryStyles() or RANDOM_MOTION_STYLE
    int exitAnimation = 0;      // index into exitStyles() or RANDOM_MOTION_STYLE
    bool autoSave = true;
    std::wstring saveFolder;
};

// Read from and written to %APPDATA%\Captura\settings.ini.
[[nodiscard]] Settings loadSettings();
[[nodiscard]] bool saveSettings(const Settings& settings);

#endif
