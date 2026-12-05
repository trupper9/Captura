#include "Hotkey.h"

#include <algorithm>
#include <array>

namespace {

struct ModifierInfo {
    UINT modifier;
    const wchar_t* name;
};

// The order Windows itself uses when it writes shortcuts.
constexpr std::array<ModifierInfo, 4> MODIFIERS{{
    {MOD_WIN, L"Win"},
    {MOD_CONTROL, L"Ctrl"},
    {MOD_ALT, L"Alt"},
    {MOD_SHIFT, L"Shift"},
}};

constexpr std::array<UINT, 10> MODIFIER_KEYS{
    VK_CONTROL, VK_LCONTROL, VK_RCONTROL, VK_MENU, VK_LMENU, VK_RMENU, VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_LWIN,
};

constexpr const wchar_t* SEPARATOR = L" + ";
constexpr std::size_t KEY_NAME_LENGTH = 64;
constexpr int SCAN_CODE_SHIFT = 16;
constexpr UINT ALL_MODIFIERS = MOD_WIN | MOD_CONTROL | MOD_ALT | MOD_SHIFT;

std::wstring keyName(UINT key)
{
    const UINT scanCode = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
    std::array<wchar_t, KEY_NAME_LENGTH> name{};
    const int length = GetKeyNameTextW(static_cast<LONG>(scanCode << SCAN_CODE_SHIFT), name.data(),
                                       static_cast<int>(name.size()));

    return std::wstring(name.data(), static_cast<std::size_t>(std::max(length, 0)));
}

bool isFunctionKey(UINT key)
{
    return key >= VK_F1 && key <= VK_F24;
}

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

bool isModifierKey(UINT key)
{
    return key == VK_RWIN || std::ranges::find(MODIFIER_KEYS, key) != MODIFIER_KEYS.end();
}

bool isAcceptableShortcut(UINT modifiers, UINT key)
{
    if (key == 0 || isModifierKey(key)) {
        return false;
    }

    return (modifiers & ALL_MODIFIERS) != 0 || isFunctionKey(key);
}
