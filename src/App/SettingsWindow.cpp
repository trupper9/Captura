#include "SettingsWindow.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <dwmapi.h>

#include "FolderPicker.h"
#include "PopupMotion.h"
#include "ShortcutConflicts.h"
#include "WindowStyle.h"
#include "XamlLoader.h"
#include "resource.h"

namespace {

namespace Xaml = winrt::Microsoft::UI::Xaml;
namespace Controls = winrt::Microsoft::UI::Xaml::Controls;

constexpr int WINDOW_WIDTH = 860;
constexpr int WINDOW_HEIGHT = 620;
// The first frames still show the old surface of a hidden window; uncover it after they pass.
constexpr int FIRST_SHOW_FRAMES = 3;
constexpr int TEST_HOTKEY_ID = 0xBFFF;
constexpr std::wstring_view PAGE_PREFIX = L"Page";
constexpr std::array<std::wstring_view, 7> PAGES{L"General",   L"Animations", L"Gif",    L"Files",
                                                 L"Conflicts", L"Appearance", L"Updates"};
constexpr double FULL_PERCENT = 100.0;

void setCloaked(HWND window, bool cloaked)
{
    const BOOL value = static_cast<BOOL>(cloaked);
    DwmSetWindowAttribute(window, DWMWA_CLOAK, &value, sizeof(value));
}

Xaml::Visibility visibleWhen(bool visible)
{
    if (visible) {
        return Xaml::Visibility::Visible;
    }

    return Xaml::Visibility::Collapsed;
}

std::vector<std::pair<std::wstring, int>> styleOptions(const std::array<MotionStyle, MOTION_STYLE_COUNT>& styles)
{
    std::vector<std::pair<std::wstring, int>> options{{L"Aleatória", RANDOM_MOTION_STYLE}};

    for (int i = 0; i < MOTION_STYLE_COUNT; ++i) {
        options.emplace_back(styles[static_cast<std::size_t>(i)].name, i);
    }

    return options;
}

std::vector<std::pair<std::wstring, AppTheme>> themeOptions()
{
    return {{L"O mesmo do Windows", AppTheme::System}, {L"Claro", AppTheme::Light}, {L"Escuro", AppTheme::Dark}};
}

std::vector<std::pair<std::wstring, GifQuality>> gifQualityOptions()
{
    return {{L"Máxima — 256 cores com pontilhado", GifQuality::Maximum},
            {L"Equilibrada — 256 cores", GifQuality::Balanced},
            {L"Pequena — 64 cores", GifQuality::Small}};
}

std::vector<std::pair<std::wstring, int>> gifScaleOptions()
{
    return {{L"100% — tamanho real", 100}, {L"75%", 75}, {L"50%", 50}, {L"25%", 25}};
}

// Tries the shortcut before accepting it, to warn right away when another program uses it.
bool isHotkeyFree(HWND window, UINT modifiers, UINT key)
{
    if (key == 0) {
        return true;
    }

    if (!RegisterHotKey(window, TEST_HOTKEY_ID, modifiers | MOD_NOREPEAT, key)) {
        return false;
    }

    UnregisterHotKey(window, TEST_HOTKEY_ID);

    return true;
}

// An empty box gives the default; anything else is kept inside the limits.
int numberOf(const Controls::NumberBox& box, int fallback, int minimum, int maximum)
{
    const double value = box.Value();

    if (std::isnan(value)) {
        return fallback;
    }

    return std::clamp(static_cast<int>(std::lround(value)), minimum, maximum);
}

bool isSameShortcut(UINT modifiers, UINT key, UINT otherModifiers, UINT otherKey)
{
    return key != 0 && key == otherKey && modifiers == otherModifiers;
}

}

SettingsWindow::SettingsWindow(HICON icon, const SettingsChoice& current, SettingsWindowCallbacks callbacks)
    : m_callbacks(std::move(callbacks)), m_draft(current.settings)
{
    m_root = loadXaml(IDR_SETTINGS_XAML);
    m_window.Content(m_root);
    setCloaked(windowHandle(m_window), true);
    configureWindow(icon);
    m_glass = std::make_unique<GlassBackdrop>(m_window, m_root);
    m_glass->apply(current.settings);
    bindControls();
    loadValues(current);

    // The X button counts as Cancel.
    m_window.Closed([this](auto&&, auto&&) {
        m_closing = true;

        if (m_callbacks.closed) {
            m_callbacks.closed();
        }
    });
}

SettingsWindow::~SettingsWindow()
{
    m_callbacks.closed = nullptr;
    close();
}

void SettingsWindow::present()
{
    const bool firstShow = !m_window.Visible();

    if (firstShow) {
        centerOnScreen(m_window);
    }

    bringToFront(m_window);

    if (!firstShow) {
        return;
    }

    afterFrames(FIRST_SHOW_FRAMES, [this] {
        if (!m_closing) {
            setCloaked(windowHandle(m_window), false);
        }
    });
}

void SettingsWindow::configureWindow(HICON icon)
{
    m_window.Title(L"Captura — Configurações");
    m_window.ExtendsContentIntoTitleBar(true);
    m_window.SetTitleBar(element<Xaml::UIElement>(L"SettingsTitleBar"));
    const auto presenter = m_window.AppWindow().Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>();
    presenter.IsMaximizable(false);
    setWindowIcon(m_window, icon);
    resizeForDpi(m_window, WINDOW_WIDTH, WINDOW_HEIGHT);
}

void SettingsWindow::bindControls()
{
    element<Controls::NavigationView>(L"SettingsNav").SelectionChanged(
        [this](auto&&, const Controls::NavigationViewSelectionChangedEventArgs& args) {
            const auto item = args.SelectedItem().try_as<Controls::NavigationViewItem>();

            if (!item) {
                return;
            }

            showPage(winrt::unbox_value<winrt::hstring>(item.Tag()));
        });

    m_shortcut = ShortcutBox(element<Controls::TextBox>(L"ShortcutBox"));
    m_gifShortcut = ShortcutBox(element<Controls::TextBox>(L"GifShortcutBox"));
    m_gifQuality = Choice<GifQuality>(element<Controls::ComboBox>(L"GifQualityBox"), gifQualityOptions());
    m_gifScale = Choice<int>(element<Controls::ComboBox>(L"GifScaleBox"), gifScaleOptions());
    m_entry = Choice<int>(element<Controls::ComboBox>(L"EntryBox"), styleOptions(entryStyles()));
    m_exit = Choice<int>(element<Controls::ComboBox>(L"ExitBox"), styleOptions(exitStyles()));
    m_theme = Choice<AppTheme>(element<Controls::ComboBox>(L"ThemeBox"), themeOptions());

    element<Controls::Button>(L"SettingsSave").Click([this](auto&&, auto&&) { save(); });
    element<Controls::Button>(L"SettingsCancel").Click([this](auto&&, auto&&) { close(); });
    element<Controls::Button>(L"FolderBrowse").Click([this](auto&&, auto&&) { browseFolder(); });
    element<Controls::ToggleSwitch>(L"AutoSaveSwitch").Toggled([this](auto&&, auto&&) { updateFolderRow(); });
    element<Controls::Button>(L"OpenWindowsSettings").Click([](auto&&, auto&&) { openWindowsKeyboardSettings(); });
    element<Controls::Button>(L"RecheckConflicts").Click([this](auto&&, auto&&) { refreshConflicts(); });
    element<Controls::Button>(L"CheckUpdatesNow").Click([this](auto&&, auto&&) {
        if (m_callbacks.checkUpdates) {
            m_callbacks.checkUpdates();
        }
    });

    element<Controls::Button>(L"InstallUpdate").Click([this](auto&&, auto&&) {
        if (m_callbacks.installUpdate) {
            m_callbacks.installUpdate();
        }
    });

    element<Controls::Button>(L"PreviewButton").Click([this](auto&&, auto&&) {
        if (m_callbacks.preview) {
            m_callbacks.preview(m_entry.get(), m_exit.get());
        }
    });

    m_theme.box().SelectionChanged([this](auto&&, auto&&) { previewAppearance(); });
    element<Controls::ToggleSwitch>(L"AcrylicSwitch").Toggled([this](auto&&, auto&&) { previewAppearance(); });
    element<Controls::Slider>(L"OpacitySlider").ValueChanged([this](auto&&, auto&&) { previewAppearance(); });
}

void SettingsWindow::loadValues(const SettingsChoice& current)
{
    const Settings& settings = current.settings;
    m_shortcut.set(settings.hotkeyModifiers, settings.hotkeyKey);
    element<Controls::ToggleSwitch>(L"PrintScreenSwitch").IsOn(settings.usePrintScreen);
    element<Controls::NumberBox>(L"SecondsBox").Value(settings.displaySeconds);
    element<Controls::ToggleSwitch>(L"StartupSwitch").IsOn(current.startWithWindows);
    m_entry.set(settings.entryAnimation);
    m_exit.set(settings.exitAnimation);
    element<Controls::ToggleSwitch>(L"AutoSaveSwitch").IsOn(settings.autoSave);
    element<Controls::TextBox>(L"FolderBox").Text(winrt::hstring(settings.saveFolder));
    m_theme.set(settings.theme);
    element<Controls::ToggleSwitch>(L"AcrylicSwitch").IsOn(settings.acrylicEnabled);
    element<Controls::Slider>(L"OpacitySlider").Value(settings.backgroundOpacity);
    element<Controls::ToggleSwitch>(L"CheckUpdatesSwitch").IsOn(settings.checkUpdates);
    m_gifShortcut.set(settings.gifHotkeyModifiers, settings.gifHotkeyKey);
    m_gifQuality.set(settings.gifQuality);
    element<Controls::NumberBox>(L"GifFramesBox").Value(settings.gifFramesPerSecond);
    m_gifScale.set(settings.gifScalePercent);
    element<Controls::NumberBox>(L"GifSecondsBox").Value(settings.gifMaxSeconds);
    element<Controls::ToggleSwitch>(L"GifCursorSwitch").IsOn(settings.gifShowsCursor);
    element<Controls::ToggleSwitch>(L"GifLoopSwitch").IsOn(settings.gifLoops);
    element<Controls::ToggleSwitch>(L"GifThumbnailSwitch").IsOn(settings.gifAnimatesThumbnail);
    updateFolderRow();
    updateOpacityText();
    refreshConflicts();
}

void SettingsWindow::showPage(std::wstring_view page)
{
    for (const std::wstring_view name : PAGES) {
        const std::wstring pageName = std::wstring(PAGE_PREFIX) + std::wstring(name);
        element<Xaml::UIElement>(pageName).Visibility(visibleWhen(name == page));
    }
}

// Selecting the item shows the page through the SelectionChanged handler.
void SettingsWindow::openPage(std::wstring_view page)
{
    if (page != L"Updates") {
        return;
    }

    const auto item = element<Controls::NavigationViewItem>(L"UpdatesNavItem");
    element<Controls::NavigationView>(L"SettingsNav").SelectedItem(item);
}

void SettingsWindow::showUpdateStatus(const UpdateStatus& status)
{
    const std::wstring version = std::format(L"Versão atual: {}", status.currentVersion);
    element<Controls::TextBlock>(L"VersionText").Text(winrt::hstring(version));
    element<Controls::TextBlock>(L"UpdateStatusText").Text(winrt::hstring(status.message));
    element<Controls::Button>(L"CheckUpdatesNow").IsEnabled(!status.isBusy);

    const Controls::Button install = element<Controls::Button>(L"InstallUpdate");
    install.Visibility(visibleWhen(!status.availableVersion.empty()));
    install.IsEnabled(!status.isBusy);

    const Controls::ProgressBar progress = element<Controls::ProgressBar>(L"UpdateProgress");
    progress.Visibility(visibleWhen(status.percent >= 0));
    progress.Value(std::clamp(static_cast<double>(status.percent), 0.0, FULL_PERCENT));
}

void SettingsWindow::refreshConflicts()
{
    const ShortcutConflicts conflicts = findPrintScreenConflicts();
    element<Controls::TextBlock>(L"ConflictsText").Text(winrt::hstring(describeConflicts(conflicts)));
    element<Controls::Button>(L"OpenWindowsSettings").IsEnabled(conflicts.snippingToolOnPrintScreen);
}

void SettingsWindow::updateFolderRow()
{
    const bool isSaving = element<Controls::ToggleSwitch>(L"AutoSaveSwitch").IsOn();
    element<Xaml::UIElement>(L"FolderRow").Visibility(visibleWhen(isSaving));
}

void SettingsWindow::updateOpacityText()
{
    const auto percent = static_cast<int>(element<Controls::Slider>(L"OpacitySlider").Value());
    element<Controls::TextBlock>(L"OpacityValue").Text(winrt::hstring(std::format(L"{}%", percent)));
    const bool hasGlass = element<Controls::ToggleSwitch>(L"AcrylicSwitch").IsOn();
    element<Xaml::UIElement>(L"OpacityPanel").Visibility(visibleWhen(hasGlass));
}

// Theme, glass and opacity change this window right away, before saving.
void SettingsWindow::previewAppearance()
{
    if (!m_glass) {
        return;
    }

    updateOpacityText();
    m_glass->apply(appearanceDraft());
}

Settings SettingsWindow::appearanceDraft() const
{
    Settings settings = m_draft;
    settings.theme = m_theme.get();
    settings.acrylicEnabled = element<Controls::ToggleSwitch>(L"AcrylicSwitch").IsOn();
    settings.backgroundOpacity = static_cast<int>(element<Controls::Slider>(L"OpacitySlider").Value());

    return settings;
}

void SettingsWindow::browseFolder()
{
    const Controls::TextBox box = element<Controls::TextBox>(L"FolderBox");
    const std::optional<std::wstring> folder = pickFolder(windowHandle(m_window), std::wstring(box.Text()));

    if (!folder) {
        return;
    }

    box.Text(winrt::hstring(*folder));
}

void SettingsWindow::save()
{
    SettingsChoice choice;
    choice.settings = appearanceDraft();
    Settings& settings = choice.settings;
    settings.hotkeyModifiers = m_shortcut.modifiers();
    settings.hotkeyKey = m_shortcut.key();
    settings.usePrintScreen = element<Controls::ToggleSwitch>(L"PrintScreenSwitch").IsOn();
    settings.displaySeconds = numberOf(element<Controls::NumberBox>(L"SecondsBox"), DEFAULT_DISPLAY_SECONDS,
                                       MIN_DISPLAY_SECONDS, MAX_DISPLAY_SECONDS);
    settings.entryAnimation = m_entry.get();
    settings.exitAnimation = m_exit.get();
    settings.autoSave = element<Controls::ToggleSwitch>(L"AutoSaveSwitch").IsOn();
    settings.saveFolder = std::wstring(element<Controls::TextBox>(L"FolderBox").Text());
    settings.checkUpdates = element<Controls::ToggleSwitch>(L"CheckUpdatesSwitch").IsOn();
    choice.startWithWindows = element<Controls::ToggleSwitch>(L"StartupSwitch").IsOn();
    readGifValues(settings);

    if (!isHotkeyFree(windowHandle(m_window), settings.hotkeyModifiers, settings.hotkeyKey)) {
        showError(L"Esse atalho já está sendo usado por outro programa. Escolha outro.");
        return;
    }

    if (isSameShortcut(settings.hotkeyModifiers, settings.hotkeyKey, settings.gifHotkeyModifiers,
                       settings.gifHotkeyKey)) {
        showError(L"O atalho do GIF precisa ser diferente do atalho da captura.");
        return;
    }

    if (!isHotkeyFree(windowHandle(m_window), settings.gifHotkeyModifiers, settings.gifHotkeyKey)) {
        showError(L"O atalho do GIF já está sendo usado por outro programa. Escolha outro.");
        return;
    }

    if (settings.autoSave && settings.saveFolder.empty()) {
        showError(L"Escolha a pasta onde as capturas serão salvas.");
        return;
    }

    if (m_callbacks.saved) {
        m_callbacks.saved(choice);
    }

    close();
}

void SettingsWindow::readGifValues(Settings& settings) const
{
    settings.gifHotkeyModifiers = m_gifShortcut.modifiers();
    settings.gifHotkeyKey = m_gifShortcut.key();
    settings.gifQuality = m_gifQuality.get();
    settings.gifFramesPerSecond = numberOf(element<Controls::NumberBox>(L"GifFramesBox"),
                                           DEFAULT_GIF_FRAMES_PER_SECOND, MIN_GIF_FRAMES_PER_SECOND,
                                           MAX_GIF_FRAMES_PER_SECOND);
    settings.gifScalePercent = m_gifScale.get();
    settings.gifMaxSeconds = numberOf(element<Controls::NumberBox>(L"GifSecondsBox"), DEFAULT_GIF_SECONDS,
                                      MIN_GIF_SECONDS, MAX_GIF_SECONDS);
    settings.gifShowsCursor = element<Controls::ToggleSwitch>(L"GifCursorSwitch").IsOn();
    settings.gifLoops = element<Controls::ToggleSwitch>(L"GifLoopSwitch").IsOn();
    settings.gifAnimatesThumbnail = element<Controls::ToggleSwitch>(L"GifThumbnailSwitch").IsOn();
}

void SettingsWindow::close()
{
    if (m_closing) {
        return;
    }

    m_closing = true;
    m_window.Close();
}

void SettingsWindow::showError(std::wstring_view message)
{
    const Controls::InfoBar bar = element<Controls::InfoBar>(L"ErrorBar");
    bar.Message(winrt::hstring(message));
    bar.IsOpen(true);
}
