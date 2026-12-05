#ifndef CAPTURA_WIN32_CASTS_H
#define CAPTURA_WIN32_CASTS_H

#include <windows.h>

// Win32 passes pointers inside integer parameters (LPARAM, LONG_PTR). Every such conversion in the app
// goes through these two functions, so the unsafe cast lives in one reviewed place.

template <typename T>
LPARAM pointerToParam(T* pointer)
{
    return reinterpret_cast<LPARAM>(pointer);
}

// Precondition: value was produced from a T* (by pointerToParam or by Windows for that message).
template <typename T>
T* paramToPointer(LONG_PTR value)
{
    return reinterpret_cast<T*>(value);
}

#endif
