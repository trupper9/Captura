#include "TrayIcon.h"

#include <algorithm>
#include <span>
#include <string_view>

namespace {

constexpr UINT ICON_ID = 1;

// NOTIFYICONDATA keeps text in fixed arrays: copy what fits and always end with a null character.
void copyText(std::span<wchar_t> target, std::wstring_view text)
{
    const std::size_t count = std::min(text.size(), target.size() - 1);
    std::ranges::copy_n(text.begin(), static_cast<std::ptrdiff_t>(count), target.begin());
    target[count] = L'\0';
}

}

TrayIcon::~TrayIcon()
{
    remove();
}

void TrayIcon::add(HWND window, UINT callbackMessage, HICON icon, const std::wstring& tip)
{
    m_data = NOTIFYICONDATAW{};
    m_data.cbSize = sizeof(m_data);
    m_data.hWnd = window;
    m_data.uID = ICON_ID;
    m_data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    m_data.uCallbackMessage = callbackMessage;
    m_data.hIcon = icon;
    copyText(m_data.szTip, tip);
    restore();
}

// Also used when Explorer restarts and the taskbar loses its icons.
void TrayIcon::restore()
{
    m_added = Shell_NotifyIconW(NIM_ADD, &m_data) != FALSE;

    if (!m_added) {
        return;
    }

    m_data.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &m_data);
}

void TrayIcon::remove()
{
    if (!m_added) {
        return;
    }

    Shell_NotifyIconW(NIM_DELETE, &m_data);
    m_added = false;
}

void TrayIcon::setTip(const std::wstring& tip)
{
    copyText(m_data.szTip, tip);
    NOTIFYICONDATAW update = m_data;
    update.uFlags = NIF_TIP | NIF_SHOWTIP;
    Shell_NotifyIconW(NIM_MODIFY, &update);
}

void TrayIcon::showNotice(const std::wstring& title, const std::wstring& text)
{
    NOTIFYICONDATAW notice = m_data;
    notice.uFlags = NIF_INFO;
    notice.dwInfoFlags = NIIF_INFO;
    copyText(notice.szInfoTitle, title);
    copyText(notice.szInfo, text);
    Shell_NotifyIconW(NIM_MODIFY, &notice);
}
