#ifndef CAPTURA_SETTINGS_WINDOW_H
#define CAPTURA_SETTINGS_WINDOW_H

#include <functional>
#include <memory>
#include <string_view>

#include "Choice.h"
#include "GlassBackdrop.h"
#include "Settings.h"
#include "ShortcutBox.h"
#include "UpdateController.h"
#include "WinRt.h"

struct SettingsChoice {
    Settings settings;
    bool startWithWindows = false;
};

struct SettingsWindowCallbacks {
    std::function<void(const SettingsChoice& choice)> saved;
    std::function<void()> closed;                              // after Save, Cancel or the X button
    std::function<void(int entryStyle, int exitStyle)> preview;  // RANDOM_MOTION_STYLE allowed
    std::function<void()> checkUpdates;
    std::function<void()> installUpdate;
};

// Settings window in WinUI 3, in the same style as the Downloader: own title bar, glass background,
// navigation on the left and one card per group of options.
class SettingsWindow : NonCopyable {
public:
    SettingsWindow(HICON icon, const SettingsChoice& current, SettingsWindowCallbacks callbacks);
    ~SettingsWindow();

    void present();
    void openPage(std::wstring_view page);
    void showUpdateStatus(const UpdateStatus& status);

private:
    template <typename Element>
    Element element(std::wstring_view name) const
    {
        return m_root.FindName(winrt::hstring(name)).as<Element>();
    }

    void configureWindow(HICON icon);
    void bindControls();
    void loadValues(const SettingsChoice& current);
    void showPage(std::wstring_view page);
    void refreshConflicts();
    void updateFolderRow();
    void updateOpacityText();
    void previewAppearance();
    void browseFolder();
    void save();
    void readGifValues(Settings& settings) const;
    void close();
    void showError(std::wstring_view message);
    Settings appearanceDraft() const;

    SettingsWindowCallbacks m_callbacks;
    Settings m_draft;
    winrt::Microsoft::UI::Xaml::Window m_window;
    winrt::Microsoft::UI::Xaml::FrameworkElement m_root{nullptr};
    std::unique_ptr<GlassBackdrop> m_glass;
    ShortcutBox m_shortcut;
    ShortcutBox m_gifShortcut;
    Choice<GifQuality> m_gifQuality;
    Choice<int> m_gifScale;
    Choice<int> m_entry;
    Choice<int> m_exit;
    Choice<AppTheme> m_theme;
    bool m_closing = false;
};

#endif
