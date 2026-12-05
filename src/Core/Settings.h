#ifndef CAPTURA_SETTINGS_H
#define CAPTURA_SETTINGS_H

#include <string>

#include <windows.h>

#include "PopupMotion.h"

constexpr int MIN_DISPLAY_SECONDS = 1;
constexpr int MAX_DISPLAY_SECONDS = 60;
constexpr int DEFAULT_DISPLAY_SECONDS = 5;
constexpr int MIN_BACKGROUND_OPACITY = 0;
constexpr int MAX_BACKGROUND_OPACITY = 100;
// Percentage of the solid layer drawn over the acrylic glass (the same default as the Downloader).
constexpr int DEFAULT_BACKGROUND_OPACITY = 30;

enum class AppTheme { System, Light, Dark };

struct Settings {
    int displaySeconds = DEFAULT_DISPLAY_SECONDS;
    UINT hotkeyModifiers = MOD_CONTROL | MOD_ALT;
    UINT hotkeyKey = 'S';
    bool usePrintScreen = true;
    int entryAnimation = 0;     // index into entryStyles() or RANDOM_MOTION_STYLE
    int exitAnimation = 0;      // index into exitStyles() or RANDOM_MOTION_STYLE
    bool autoSave = true;
    std::wstring saveFolder;
    AppTheme theme = AppTheme::System;
    bool acrylicEnabled = true;
    int backgroundOpacity = DEFAULT_BACKGROUND_OPACITY;
    bool checkUpdates = true;  // look for new versions on GitHub by itself
};

// Read from and written to %APPDATA%\Captura\settings.ini.
[[nodiscard]] Settings loadSettings();
[[nodiscard]] bool saveSettings(const Settings& settings);

// The same, with an explicit file (the tests use a temporary one). Missing values get the defaults.
[[nodiscard]] Settings loadSettings(const std::wstring& file);
[[nodiscard]] bool saveSettings(const Settings& settings, const std::wstring& file);

#endif
