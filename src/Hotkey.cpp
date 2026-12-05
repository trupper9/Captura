#include "Hotkey.h"

#include <algorithm>
#include <array>

#include <windows.h>
#include <commctrl.h>

namespace {

struct ModifierInfo {
    UINT modifier;
    BYTE controlFlag;
    const wchar_t* name;
};

constexpr std::array<ModifierInfo, 3> MODIFIERS{{
    {MOD_CONTROL, HOTKEYF_CONTROL, L"Ctrl"},
    {MOD_ALT, HOTKEYF_ALT, L"Alt"},
    {MOD_SHIFT, HOTKEYF_SHIFT, L"Shift"},
}};

constexpr const wchar_t* SEPARATOR = L" + ";
constexpr std::size_t KEY_NAME_LENGTH = 64;
constexpr int SCAN_CODE_SHIFT = 16;

std::wstring keyName(UINT key)
{
    const UINT scanCode = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
    std::array<wchar_t, KEY_NAME_LENGTH> name{};
    const int length = GetKeyNameTextW(static_cast<LONG>(scanCode << SCAN_CODE_SHIFT), name.data(),
                                       static_cast<int>(name.size()));

    return std::wstring(name.data(), static_cast<std::size_t>(std::max(length, 0)));
}

}

BYTE toHotkeyControlFlags(UINT modifiers)
{
    BYTE flags = 0;

    for (const ModifierInfo& info : MODIFIERS) {
        if ((modifiers & info.modifier) != 0) {
            flags |= info.controlFlag;
        }
    }

    return flags;
}

UINT fromHotkeyControlFlags(BYTE flags)
{
    UINT modifiers = 0;

    for (const ModifierInfo& info : MODIFIERS) {
        if ((flags & info.controlFlag) != 0) {
            modifiers |= info.modifier;
        }
    }

    return modifiers;
}

std::wstring describeHotkey(UINT modifiers, UINT key)
{
    if (key == 0) {
        return std::wstring();
    }

    std::wstring text;

    for (const ModifierInfo& info : MODIFIERS) {
        if ((modifiers & info.modifier) != 0) {
            text += info.name;
            text += SEPARATOR;
        }
    }

    return text + keyName(key);
}
