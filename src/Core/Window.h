#ifndef CAPTURA_WINDOW_H
#define CAPTURA_WINDOW_H

#include <windows.h>

#include "Win32Casts.h"

// Registers the class once; registering it again is not an error.
[[nodiscard]] bool ensureWindowClass(const WNDCLASSEXW& windowClass);

// Links the HWND to the object that controls it and forwards messages to Owner::handleMessage.
template <typename Owner>
LRESULT CALLBACK routeWindowMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE) {
        const auto* create = paramToPointer<const CREATESTRUCTW>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA, pointerToParam(create->lpCreateParams));
    }

    auto* owner = paramToPointer<Owner>(GetWindowLongPtrW(window, GWLP_USERDATA));

    if (owner == nullptr) {
        return DefWindowProcW(window, message, wParam, lParam);
    }

    if (message == WM_NCDESTROY) {
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        return DefWindowProcW(window, message, wParam, lParam);
    }

    return owner->handleMessage(window, message, wParam, lParam);
}

void disableWindowTransitions(HWND window);
void setWindowCloaked(HWND window, bool cloaked);

// Brings the window to the front even when the process is in the background.
void bringToForeground(HWND window);

int scaleForDpi(int value, UINT dpi);

#endif
