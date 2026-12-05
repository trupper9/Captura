#include "ShortcutBox.h"

#include <array>
#include <utility>

#include "Hotkey.h"

namespace {

using winrt::Windows::System::VirtualKey;

constexpr SHORT KEY_PRESSED_BIT = static_cast<SHORT>(0x8000);

struct ModifierKey {
    int key;
    UINT modifier;
};

constexpr std::array<ModifierKey, 5> MODIFIER_KEYS{{
    {VK_CONTROL, MOD_CONTROL},
    {VK_MENU, MOD_ALT},
    {VK_SHIFT, MOD_SHIFT},
    {VK_LWIN, MOD_WIN},
    {VK_RWIN, MOD_WIN},
}};

constexpr std::array<VirtualKey, 3> CLEAR_KEYS{VirtualKey::Back, VirtualKey::Delete, VirtualKey::Escape};

UINT pressedModifiers()
{
    UINT modifiers = 0;

    for (const ModifierKey& entry : MODIFIER_KEYS) {
        if ((GetKeyState(entry.key) & KEY_PRESSED_BIT) != 0) {
            modifiers |= entry.modifier;
        }
    }

    return modifiers;
}

bool isClearKey(VirtualKey key)
{
    for (const VirtualKey clear : CLEAR_KEYS) {
        if (clear == key) {
            return true;
        }
    }

    return false;
}

}

ShortcutBox::ShortcutBox(winrt::Microsoft::UI::Xaml::Controls::TextBox box) : m_box(std::move(box))
{
    m_box.IsReadOnly(true);
    m_box.PreviewKeyDown([this](auto&&, const winrt::Microsoft::UI::Xaml::Input::KeyRoutedEventArgs& args) {
        onKeyDown(args);
    });
}

void ShortcutBox::set(UINT modifiers, UINT key)
{
    m_modifiers = modifiers;
    m_key = key;
    refresh();
}

void ShortcutBox::onKeyDown(const winrt::Microsoft::UI::Xaml::Input::KeyRoutedEventArgs& args)
{
    const VirtualKey key = args.Key();

    if (key == VirtualKey::Tab) {
        return;
    }

    args.Handled(true);
    const UINT modifiers = pressedModifiers();

    if (modifiers == 0 && isClearKey(key)) {
        set(0, 0);
        return;
    }

    // A combination still being pressed (only Ctrl so far, for example) waits for its main key.
    const auto virtualKey = static_cast<UINT>(key);

    if (!isAcceptableShortcut(modifiers, virtualKey)) {
        return;
    }

    set(modifiers, virtualKey);
}

void ShortcutBox::refresh()
{
    m_box.Text(winrt::hstring(describeHotkey(m_modifiers, m_key)));
}
