#ifndef CAPTURA_MESSAGE_OWNERSHIP_H
#define CAPTURA_MESSAGE_OWNERSHIP_H

#include <memory>

#include <windows.h>

#include "Win32Casts.h"

// Window messages carry only integers. These helpers move ownership of a heap object through LPARAM.

// Hands the object to the window. On failure the object is freed here, so nothing leaks.
template <typename T>
bool postOwned(HWND window, UINT message, std::unique_ptr<T> object)
{
    const LPARAM value = pointerToParam(object.get());

    if (!PostMessageW(window, message, 0, value)) {
        return false;
    }

    object.release();

    return true;
}

// Precondition: lParam came from postOwned<T> with the same T.
template <typename T>
std::unique_ptr<T> takeOwned(LPARAM lParam)
{
    return std::unique_ptr<T>(paramToPointer<T>(lParam));
}

#endif
