#include <array>

#include <windows.h>
#include <commctrl.h>

#include "Hotkey.h"
#include "Tests.h"

namespace {

constexpr std::array<UINT, 5> MODIFIER_SETS{
    0u, MOD_CONTROL, MOD_ALT | MOD_SHIFT, MOD_CONTROL | MOD_ALT, MOD_CONTROL | MOD_ALT | MOD_SHIFT,
};

void modifiersSurviveTheRoundTrip(TestContext& context)
{
    for (const UINT modifiers : MODIFIER_SETS) {
        const UINT back = fromHotkeyControlFlags(toHotkeyControlFlags(modifiers));
        context.check(back == modifiers, "modifiers converted to the control flags and back");
    }
}

void controlFlagsMatchWindows(TestContext& context)
{
    context.check(toHotkeyControlFlags(MOD_CONTROL) == HOTKEYF_CONTROL, "control");
    context.check(toHotkeyControlFlags(MOD_ALT) == HOTKEYF_ALT, "alt");
    context.check(toHotkeyControlFlags(MOD_SHIFT) == HOTKEYF_SHIFT, "shift");
}

void noKeyMeansNoText(TestContext& context)
{
    context.check(describeHotkey(MOD_CONTROL, 0).empty(), "a shortcut without a key has no text");
}

void textListsTheModifiersFirst(TestContext& context)
{
    const std::wstring text = describeHotkey(MOD_CONTROL | MOD_ALT, 'S');
    context.check(text.starts_with(L"Ctrl + Alt + "), "modifiers come first, in a fixed order");
}

}

TestList hotkeyTests()
{
    return {
        {"modifiers survive the round trip", modifiersSurviveTheRoundTrip},
        {"control flags match Windows", controlFlagsMatchWindows},
        {"no key means no text", noKeyMeansNoText},
        {"the text lists the modifiers first", textListsTheModifiersFirst},
    };
}
