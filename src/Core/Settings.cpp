#include "Settings.h"

#include <algorithm>

#include "Paths.h"

namespace {

constexpr const wchar_t* SECTION = L"Captura";
constexpr const wchar_t* FILE_NAME = L"settings.ini";
constexpr const wchar_t* KEY_DISPLAY_SECONDS = L"DisplaySeconds";
constexpr const wchar_t* KEY_HOTKEY_MODIFIERS = L"HotkeyModifiers";
constexpr const wchar_t* KEY_HOTKEY_KEY = L"HotkeyKey";
constexpr const wchar_t* KEY_USE_PRINT_SCREEN = L"UsePrintScreen";
constexpr const wchar_t* KEY_AUTO_SAVE = L"AutoSave";
constexpr const wchar_t* KEY_ENTRY_ANIMATION = L"EntryAnimation";
constexpr const wchar_t* KEY_EXIT_ANIMATION = L"ExitAnimation";
constexpr const wchar_t* KEY_SAVE_FOLDER = L"SaveFolder";
constexpr const wchar_t* KEY_THEME = L"Theme";
constexpr const wchar_t* KEY_ACRYLIC = L"Acrylic";
constexpr const wchar_t* KEY_BACKGROUND_OPACITY = L"BackgroundOpacity";
constexpr const wchar_t* KEY_CHECK_UPDATES = L"CheckUpdates";
constexpr int LAST_THEME = static_cast<int>(AppTheme::Dark);
constexpr DWORD FOLDER_BUFFER_LENGTH = 32768;
constexpr UINT ALLOWED_MODIFIERS = MOD_ALT | MOD_CONTROL | MOD_SHIFT | MOD_WIN;
constexpr UINT MAX_VIRTUAL_KEY = 0xFE;

std::wstring settingsFile()
{
    return joinPath(appDataFolder(), FILE_NAME);
}

UINT readNumber(const std::wstring& file, const wchar_t* key, UINT fallback)
{
    return GetPrivateProfileIntW(SECTION, key, static_cast<INT>(fallback), file.c_str());
}

bool writeNumber(const std::wstring& file, const wchar_t* key, UINT value)
{
    return WritePrivateProfileStringW(SECTION, key, std::to_wstring(value).c_str(), file.c_str()) != FALSE;
}

int readStyle(const std::wstring& file, const wchar_t* key, int fallback)
{
    const auto value = static_cast<int>(GetPrivateProfileIntW(SECTION, key, fallback, file.c_str()));
    return std::clamp(value, RANDOM_MOTION_STYLE, MOTION_STYLE_COUNT - 1);
}

bool writeInteger(const std::wstring& file, const wchar_t* key, int value)
{
    return WritePrivateProfileStringW(SECTION, key, std::to_wstring(value).c_str(), file.c_str()) != FALSE;
}

std::wstring readText(const std::wstring& file, const wchar_t* key, const std::wstring& fallback)
{
    std::wstring value(FOLDER_BUFFER_LENGTH, L'\0');
    const DWORD length = GetPrivateProfileStringW(SECTION, key, fallback.c_str(), value.data(),
                                                  FOLDER_BUFFER_LENGTH, file.c_str());
    value.resize(length);

    return value;
}

}

Settings loadSettings()
{
    return loadSettings(settingsFile());
}

bool saveSettings(const Settings& settings)
{
    if (!ensureFolder(appDataFolder())) {
        return false;
    }

    return saveSettings(settings, settingsFile());
}

Settings loadSettings(const std::wstring& file)
{
    const Settings defaults;
    Settings settings;

    const auto seconds = static_cast<int>(readNumber(file, KEY_DISPLAY_SECONDS, defaults.displaySeconds));
    settings.displaySeconds = std::clamp(seconds, MIN_DISPLAY_SECONDS, MAX_DISPLAY_SECONDS);
    settings.hotkeyModifiers = readNumber(file, KEY_HOTKEY_MODIFIERS, defaults.hotkeyModifiers) & ALLOWED_MODIFIERS;
    settings.hotkeyKey = std::min(readNumber(file, KEY_HOTKEY_KEY, defaults.hotkeyKey), MAX_VIRTUAL_KEY);
    settings.usePrintScreen = readNumber(file, KEY_USE_PRINT_SCREEN, defaults.usePrintScreen) != 0;
    settings.autoSave = readNumber(file, KEY_AUTO_SAVE, defaults.autoSave) != 0;
    settings.entryAnimation = readStyle(file, KEY_ENTRY_ANIMATION, defaults.entryAnimation);
    settings.exitAnimation = readStyle(file, KEY_EXIT_ANIMATION, defaults.exitAnimation);
    settings.saveFolder = readText(file, KEY_SAVE_FOLDER, defaultCaptureFolder());
    const auto theme = static_cast<int>(readNumber(file, KEY_THEME, static_cast<UINT>(defaults.theme)));
    settings.theme = static_cast<AppTheme>(std::clamp(theme, 0, LAST_THEME));
    settings.acrylicEnabled = readNumber(file, KEY_ACRYLIC, defaults.acrylicEnabled) != 0;
    const auto opacity = static_cast<int>(readNumber(file, KEY_BACKGROUND_OPACITY,
                                                     static_cast<UINT>(defaults.backgroundOpacity)));
    settings.backgroundOpacity = std::clamp(opacity, MIN_BACKGROUND_OPACITY, MAX_BACKGROUND_OPACITY);
    settings.checkUpdates = readNumber(file, KEY_CHECK_UPDATES, defaults.checkUpdates) != 0;

    if (settings.saveFolder.empty()) {
        settings.saveFolder = defaultCaptureFolder();
    }

    return settings;
}

bool saveSettings(const Settings& settings, const std::wstring& file)
{
    const bool numbersSaved = writeNumber(file, KEY_DISPLAY_SECONDS, static_cast<UINT>(settings.displaySeconds)) &&
                              writeNumber(file, KEY_HOTKEY_MODIFIERS, settings.hotkeyModifiers) &&
                              writeNumber(file, KEY_HOTKEY_KEY, settings.hotkeyKey) &&
                              writeNumber(file, KEY_USE_PRINT_SCREEN, settings.usePrintScreen) &&
                              writeNumber(file, KEY_AUTO_SAVE, settings.autoSave) &&
                              writeInteger(file, KEY_ENTRY_ANIMATION, settings.entryAnimation) &&
                              writeInteger(file, KEY_EXIT_ANIMATION, settings.exitAnimation) &&
                              writeNumber(file, KEY_THEME, static_cast<UINT>(settings.theme)) &&
                              writeNumber(file, KEY_ACRYLIC, settings.acrylicEnabled) &&
                              writeInteger(file, KEY_BACKGROUND_OPACITY, settings.backgroundOpacity) &&
                              writeNumber(file, KEY_CHECK_UPDATES, settings.checkUpdates);

    return numbersSaved &&
           WritePrivateProfileStringW(SECTION, KEY_SAVE_FOLDER, settings.saveFolder.c_str(), file.c_str()) != FALSE;
}
