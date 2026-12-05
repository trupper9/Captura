#ifndef CAPTURA_APP_H
#define CAPTURA_APP_H

#include <memory>
#include <random>

#include "PreviewPopup.h"
#include "PrintScreenHook.h"
#include "SaveQueue.h"
#include "SelectionOverlay.h"
#include "Settings.h"
#include "TrayIcon.h"

// Hidden window that owns the tray icon, the shortcuts and the capture → select → show cycle.
class App : NonCopyable {
public:
    explicit App(HINSTANCE instance);

    bool initialize();
    int run();

    LRESULT handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

private:
    void startCapture();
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
    Settings m_settings;
    UniqueIcon m_icon;
    TrayIcon m_tray;
    PrintScreenHook m_printScreenHook;
    std::unique_ptr<SelectionOverlay> m_overlay;
    std::unique_ptr<PreviewPopup> m_popup;
    WPARAM m_captureId = 0;
    bool m_settingsOpen = false;
    std::mt19937 m_random{std::random_device{}()};
    SaveQueue m_saveQueue;
};

#endif
