#include <filesystem>
#include <string>

#include <windows.h>

#include "Settings.h"
#include "Tests.h"

namespace {

constexpr int CHANGED_OPACITY = 55;
constexpr int CHANGED_SECONDS = 12;
constexpr int TOO_HIGH = 999;
constexpr int CHANGED_FRAMES_PER_SECOND = 30;
constexpr int CHANGED_SCALE = 50;
constexpr int CHANGED_GIF_SECONDS = 90;

// A settings file in the temporary folder, removed when the test ends.
class TemporarySettingsFile {
public:
    TemporarySettingsFile()
        : m_path((std::filesystem::temp_directory_path() / L"captura-settings-test.ini").wstring())
    {
        std::filesystem::remove(m_path);
    }

    ~TemporarySettingsFile()
    {
        std::error_code error;
        std::filesystem::remove(m_path, error);
    }

    TemporarySettingsFile(const TemporarySettingsFile&) = delete;
    TemporarySettingsFile& operator=(const TemporarySettingsFile&) = delete;

    const std::wstring& path() const { return m_path; }

private:
    std::wstring m_path;
};

void savedSettingsComeBackTheSame(TestContext& context)
{
    const TemporarySettingsFile file;
    Settings settings;
    settings.theme = AppTheme::Dark;
    settings.acrylicEnabled = false;
    settings.backgroundOpacity = CHANGED_OPACITY;
    settings.displaySeconds = CHANGED_SECONDS;
    settings.hotkeyModifiers = MOD_WIN | MOD_SHIFT;
    settings.hotkeyKey = 'Q';
    settings.saveFolder = L"D:\\Prints";
    settings.checkUpdates = false;

    context.check(saveSettings(settings, file.path()), "the file is written");
    const Settings loaded = loadSettings(file.path());
    context.check(loaded.theme == AppTheme::Dark, "theme");
    context.check(!loaded.acrylicEnabled, "acrylic");
    context.check(loaded.backgroundOpacity == CHANGED_OPACITY, "opacity");
    context.check(loaded.displaySeconds == CHANGED_SECONDS, "seconds");
    context.check(loaded.hotkeyModifiers == (MOD_WIN | MOD_SHIFT) && loaded.hotkeyKey == 'Q', "shortcut with Win");
    context.check(loaded.saveFolder == L"D:\\Prints", "folder");
    context.check(!loaded.checkUpdates, "automatic update checks");
}

void missingFileGivesTheDefaults(TestContext& context)
{
    const TemporarySettingsFile file;
    const Settings defaults;
    const Settings loaded = loadSettings(file.path());
    context.check(loaded.theme == defaults.theme, "theme");
    context.check(loaded.acrylicEnabled == defaults.acrylicEnabled, "acrylic");
    context.check(loaded.backgroundOpacity == DEFAULT_BACKGROUND_OPACITY, "opacity");
    context.check(loaded.displaySeconds == DEFAULT_DISPLAY_SECONDS, "seconds");
    context.check(loaded.checkUpdates, "automatic update checks start on");
    context.check(loaded.gifHotkeyModifiers == (MOD_ALT | MOD_SHIFT) && loaded.gifHotkeyKey == 'G',
                  "GIF shortcut is Alt + Shift + G");
    context.check(loaded.gifQuality == GifQuality::Maximum, "GIF quality starts at the maximum");
    context.check(loaded.gifFramesPerSecond == DEFAULT_GIF_FRAMES_PER_SECOND, "GIF frame rate");
    context.check(loaded.gifScalePercent == MAX_GIF_SCALE_PERCENT, "GIF keeps the full size");
    context.check(loaded.gifShowsCursor && loaded.gifLoops, "cursor shown and looping on");
    context.check(loaded.gifAnimatesThumbnail, "the thumbnail plays the GIF");
}

void gifSettingsComeBackTheSame(TestContext& context)
{
    const TemporarySettingsFile file;
    Settings settings;
    settings.gifHotkeyModifiers = MOD_WIN | MOD_SHIFT;
    settings.gifHotkeyKey = 'R';
    settings.gifQuality = GifQuality::Small;
    settings.gifFramesPerSecond = CHANGED_FRAMES_PER_SECOND;
    settings.gifScalePercent = CHANGED_SCALE;
    settings.gifMaxSeconds = CHANGED_GIF_SECONDS;
    settings.gifShowsCursor = false;
    settings.gifLoops = false;
    settings.gifAnimatesThumbnail = false;

    context.check(saveSettings(settings, file.path()), "the file is written");
    const Settings loaded = loadSettings(file.path());
    context.check(loaded.gifHotkeyModifiers == (MOD_WIN | MOD_SHIFT) && loaded.gifHotkeyKey == 'R', "shortcut");
    context.check(loaded.gifQuality == GifQuality::Small, "quality");
    context.check(loaded.gifFramesPerSecond == CHANGED_FRAMES_PER_SECOND, "frame rate");
    context.check(loaded.gifScalePercent == CHANGED_SCALE, "scale");
    context.check(loaded.gifMaxSeconds == CHANGED_GIF_SECONDS, "maximum length");
    context.check(!loaded.gifShowsCursor && !loaded.gifLoops, "cursor and looping off");
    context.check(!loaded.gifAnimatesThumbnail, "the thumbnail stays still");
}

void valuesOutOfRangeAreClamped(TestContext& context)
{
    const TemporarySettingsFile file;
    const std::wstring tooHigh = std::to_wstring(TOO_HIGH);
    WritePrivateProfileStringW(L"Captura", L"BackgroundOpacity", tooHigh.c_str(), file.path().c_str());
    WritePrivateProfileStringW(L"Captura", L"Theme", tooHigh.c_str(), file.path().c_str());
    WritePrivateProfileStringW(L"Captura", L"DisplaySeconds", tooHigh.c_str(), file.path().c_str());

    const Settings loaded = loadSettings(file.path());
    context.check(loaded.backgroundOpacity == MAX_BACKGROUND_OPACITY, "opacity stops at 100%");
    context.check(loaded.theme == AppTheme::Dark, "an unknown theme becomes the last valid one");
    context.check(loaded.displaySeconds == MAX_DISPLAY_SECONDS, "seconds stop at the maximum");

    WritePrivateProfileStringW(L"Captura", L"GifFramesPerSecond", tooHigh.c_str(), file.path().c_str());
    WritePrivateProfileStringW(L"Captura", L"GifQuality", tooHigh.c_str(), file.path().c_str());
    WritePrivateProfileStringW(L"Captura", L"GifScalePercent", L"1", file.path().c_str());
    const Settings gif = loadSettings(file.path());
    context.check(gif.gifFramesPerSecond == MAX_GIF_FRAMES_PER_SECOND, "a GIF never goes past 50 frames per second");
    context.check(gif.gifQuality == GifQuality::Small, "an unknown quality becomes the last valid one");
    context.check(gif.gifScalePercent == MIN_GIF_SCALE_PERCENT, "the scale never goes under 25%");
}

}

TestList settingsTests()
{
    return {
        {"saved settings come back the same", savedSettingsComeBackTheSame},
        {"a missing file gives the defaults", missingFileGivesTheDefaults},
        {"values out of range are clamped", valuesOutOfRangeAreClamped},
        {"GIF settings come back the same", gifSettingsComeBackTheSame},
    };
}
