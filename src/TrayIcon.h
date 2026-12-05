#ifndef CAPTURA_TRAY_ICON_H
#define CAPTURA_TRAY_ICON_H

#include <string>

#include <windows.h>
#include <shellapi.h>

// Icon in the notification area. Events arrive in callbackMessage in the NOTIFYICON_VERSION_4 format.
class TrayIcon {
public:
    TrayIcon() = default;
    ~TrayIcon();
    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    // If the taskbar is not ready yet, the icon appears when Explorer sends TaskbarCreated (restore()).
    void add(HWND window, UINT callbackMessage, HICON icon, const std::wstring& tip);
    void restore();
    void remove();
    void setTip(const std::wstring& tip);
    void showNotice(const std::wstring& title, const std::wstring& text);

private:
    NOTIFYICONDATAW m_data{};
    bool m_added = false;
};

#endif
