#include "Window.h"

#include <windows.h>
#include <dwmapi.h>

namespace {

constexpr int DEFAULT_DPI = USER_DEFAULT_SCREEN_DPI;

}

bool ensureWindowClass(const WNDCLASSEXW& windowClass)
{
    if (RegisterClassExW(&windowClass) != 0) {
        return true;
    }

    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

void disableWindowTransitions(HWND window)
{
    const BOOL disabled = TRUE;
    DwmSetWindowAttribute(window, DWMWA_TRANSITIONS_FORCEDISABLED, &disabled, sizeof(disabled));
}

void setWindowCloaked(HWND window, bool cloaked)
{
    const BOOL value = static_cast<BOOL>(cloaked);
    DwmSetWindowAttribute(window, DWMWA_CLOAK, &value, sizeof(value));
}

void bringToForeground(HWND window)
{
    const DWORD currentThread = GetCurrentThreadId();
    const DWORD foregroundThread = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);
    const bool mustAttach = foregroundThread != 0 && foregroundThread != currentThread;

    if (mustAttach) {
        AttachThreadInput(currentThread, foregroundThread, TRUE);
    }

    SetForegroundWindow(window);
    SetFocus(window);

    if (mustAttach) {
        AttachThreadInput(currentThread, foregroundThread, FALSE);
    }
}

int scaleForDpi(int value, UINT dpi)
{
    return MulDiv(value, static_cast<int>(dpi), DEFAULT_DPI);
}
