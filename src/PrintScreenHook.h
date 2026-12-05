#ifndef CAPTURA_PRINT_SCREEN_HOOK_H
#define CAPTURA_PRINT_SCREEN_HOOK_H

#include <windows.h>

// Low-level keyboard hook that takes the Print Screen key for the app (before the Windows Snipping Tool).
// Win + PrtSc and Alt + PrtSc stay with Windows.
class PrintScreenHook {
public:
    PrintScreenHook() = default;
    ~PrintScreenHook();
    PrintScreenHook(const PrintScreenHook&) = delete;
    PrintScreenHook& operator=(const PrintScreenHook&) = delete;

    [[nodiscard]] bool install(HWND target, UINT message);
    void uninstall();

private:
    static LRESULT CALLBACK keyboardProc(int code, WPARAM wParam, LPARAM lParam);

    HHOOK m_hook = nullptr;
};

#endif
