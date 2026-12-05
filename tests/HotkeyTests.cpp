#include <string>

#include <windows.h>

#include "Hotkey.h"
#include "Tests.h"

namespace {

constexpr UINT KEY_S = 'S';
constexpr UINT KEY_Q = 'Q';

void noKeyMeansNoText(TestContext& context)
{
    context.check(describeHotkey(MOD_CONTROL, 0).empty(), "a shortcut without a key has no text");
}

void textListsTheModifiersFirst(TestContext& context)
{
    const std::wstring text = describeHotkey(MOD_CONTROL | MOD_ALT, KEY_S);
    context.check(text.starts_with(L"Ctrl + Alt + "), "modifiers come first, in a fixed order");
}

void winComesFirst(TestContext& context)
{
    const std::wstring text = describeHotkey(MOD_SHIFT | MOD_WIN, KEY_Q);
    context.check(text.starts_with(L"Win + Shift + "), "Win comes before the other modifiers, like Windows writes it");
}

void modifierKeysAreNotMainKeys(TestContext& context)
{
    context.check(isModifierKey(VK_CONTROL), "Ctrl");
    context.check(isModifierKey(VK_RMENU), "right Alt");
    context.check(isModifierKey(VK_LWIN) && isModifierKey(VK_RWIN), "both Win keys");
    context.check(!isModifierKey(KEY_S), "a letter");
}

void shortcutsNeedAModifierExceptFunctionKeys(TestContext& context)
{
    context.check(isAcceptableShortcut(MOD_CONTROL | MOD_ALT, KEY_S), "Ctrl + Alt + S");
    context.check(isAcceptableShortcut(MOD_WIN | MOD_SHIFT, KEY_Q), "Win + Shift + Q");
    context.check(!isAcceptableShortcut(0, KEY_S), "a letter alone would steal typing");
    context.check(isAcceptableShortcut(0, VK_F9), "a function key alone");
    context.check(!isAcceptableShortcut(MOD_CONTROL, VK_SHIFT), "a modifier is never the main key");
    context.check(!isAcceptableShortcut(MOD_CONTROL, 0), "no key");
}

}

TestList hotkeyTests()
{
    return {
        {"no key means no text", noKeyMeansNoText},
        {"the text lists the modifiers first", textListsTheModifiersFirst},
        {"Win comes first", winComesFirst},
        {"modifier keys are not main keys", modifierKeysAreNotMainKeys},
        {"shortcuts need a modifier except function keys", shortcutsNeedAModifierExceptFunctionKeys},
    };
}
