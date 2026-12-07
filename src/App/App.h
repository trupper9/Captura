#ifndef CAPTURA_APP_H
#define CAPTURA_APP_H

#include <functional>
#include <memory>
#include <random>

#include "PreviewPopup.h"
#include "PrintScreenHook.h"
#include "RecordingIndicator.h"
#include "SaveQueue.h"
#include "ScreenRecorder.h"
#include "SelectionOverlay.h"
#include "SettingsWindow.h"
#include "Settings.h"
#include "TrayIcon.h"
#include "UpdateController.h"

// Class of the hidden window, so a second launch can find the running app.
constexpr const wchar_t* APP_WINDOW_CLASS = L"Captura.App";
// Registered message a second launch posts to the running app: it opens the settings window.
constexpr const wchar_t* SHOW_SETTINGS_MESSAGE = L"Captura.ShowSettings";

// Hidden window that owns the tray icon, the shortcuts and the capture → select → show cycle.
class App : NonCopyable {
public:
    // `exitApplication` ends the WinUI message loop; App calls it from the tray menu "Sair".
    App(HINSTANCE instance, std::function<void()> exitApplication);

    [[nodiscard]] bool initialize();

    LRESULT handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

private:
    enum class SelectionPurpose { Screenshot, Gif };

    void onHotkey(int id);
    void startCapture();
    void toggleRecording();
    void startSelection(SelectionPurpose purpose);
    void startRecording(const RECT& area);
    void stopRecording();
    void onRecordingFinished(LPARAM lParam);
    void showRecordingPopup(const RecordingResult& result);
    void onTrayClicked();
    void registerShortcut(int id, UINT modifiers, UINT key);
    void scheduleCapture();
    void onSelectionFinished();
    void showPopup(PopupSettings settings);
    void startPreview(int entryStyle, int exitStyle);
    void hidePopup();
    int resolveStyle(int style);
    void onPopupClosed(WPARAM id);
    void onFileSaved(LPARAM result);
    void onTrayEvent(WPARAM wParam, LPARAM lParam);
    void showTrayMenu(POINT anchor);
    void executeMenuCommand(UINT command);
    void openSettings();
    void applySettings(const SettingsChoice& choice);
    void startUpdateChecks();
    void onNoticeClicked();
    void onSettingsClosed();
    void openCaptureFolder();
    void exitApp();
    void warnAboutPrintScreenConflicts();
    void applyInputBindings();
    void releaseInputBindings();
    std::wstring captureFolder() const;
    std::wstring trayTip() const;

    HINSTANCE m_instance{};
    HWND m_window = nullptr;
    UINT m_taskbarCreatedMessage = 0;
    UINT m_showSettingsMessage = 0;
    Settings m_settings;
    UniqueIcon m_icon;
    TrayIcon m_tray;
    PrintScreenHook m_printScreenHook;
    std::unique_ptr<SelectionOverlay> m_overlay;
    std::unique_ptr<PreviewPopup> m_popup;
    WPARAM m_captureId = 0;
    SelectionPurpose m_selectionPurpose{SelectionPurpose::Screenshot};
    // The recorder is destroyed before the indicator that reads its clock.
    std::unique_ptr<RecordingIndicator> m_recordingIndicator;
    std::unique_ptr<ScreenRecorder> m_recorder;
    RECT m_recordingArea{};
    bool m_settingsOpen = false;
    std::mt19937 m_random{std::random_device{}()};
    SaveQueue m_saveQueue;
    std::function<void()> m_exitApplication;
    HICON m_windowIcon{};
    std::unique_ptr<SettingsWindow> m_settingsWindow;
    std::unique_ptr<UpdateController> m_updates;
    bool m_isUpdateNoticeShown{};
};

#endif
