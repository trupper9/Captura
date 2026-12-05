#include "PrintScreenHook.h"

#include "Win32Casts.h"

namespace {

// Windows calls the hook without any context pointer, so its state has to live at file scope.
// Only the UI thread touches it: the hook runs on the thread that installed it.
struct HookState {
    HWND target{};
    UINT message{};
    bool isKeyDown{};
};

HookState g_hookState;

constexpr SHORT KEY_PRESSED_BIT = static_cast<SHORT>(0x8000);

bool isKeyPressed(int key)
{
    return (GetAsyncKeyState(key) & KEY_PRESSED_BIT) != 0;
}

bool isOtherModifierPressed()
{
    return isKeyPressed(VK_LWIN) || isKeyPressed(VK_RWIN) || isKeyPressed(VK_MENU);
}

bool isKeyDownMessage(WPARAM message)
{
    return message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
}

}

PrintScreenHook::~PrintScreenHook()
{
    uninstall();
}

bool PrintScreenHook::install(HWND target, UINT message)
{
    uninstall();
    g_hookState.target = target;
    g_hookState.message = message;
    g_hookState.isKeyDown = false;
    m_hook = SetWindowsHookExW(WH_KEYBOARD_LL, keyboardProc, GetModuleHandleW(nullptr), 0);

    return m_hook != nullptr;
}

void PrintScreenHook::uninstall()
{
    if (m_hook == nullptr) {
        return;
    }

    UnhookWindowsHookEx(m_hook);
    m_hook = nullptr;
}

// Must be fast: Windows removes slow hooks. It only posts a message and swallows the key.
LRESULT CALLBACK PrintScreenHook::keyboardProc(int code, WPARAM wParam, LPARAM lParam)
{
    if (code != HC_ACTION) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    // For WH_KEYBOARD_LL with HC_ACTION, Windows documents lParam as a KBDLLHOOKSTRUCT pointer.
    const auto* key = paramToPointer<const KBDLLHOOKSTRUCT>(lParam);

    if (key->vkCode != VK_SNAPSHOT || isOtherModifierPressed()) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    // Fires on the first key down and ignores auto-repeat. If only the key up arrives, fires on it.
    if (!g_hookState.isKeyDown) {
        PostMessageW(g_hookState.target, g_hookState.message, 0, 0);
    }

    g_hookState.isKeyDown = isKeyDownMessage(wParam);

    return 1;
}
