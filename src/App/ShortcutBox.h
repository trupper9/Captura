#ifndef CAPTURA_SHORTCUT_BOX_H
#define CAPTURA_SHORTCUT_BOX_H

#include "WinRt.h"

// A read-only TextBox that records a key combination: the user presses it and the box shows
// "Ctrl + Alt + S". Backspace, Delete or Esc alone clear it; Tab still moves the focus.
class ShortcutBox {
public:
    ShortcutBox() = default;
    explicit ShortcutBox(winrt::Microsoft::UI::Xaml::Controls::TextBox box);

    void set(UINT modifiers, UINT key);
    UINT modifiers() const { return m_modifiers; }
    UINT key() const { return m_key; }

private:
    void onKeyDown(const winrt::Microsoft::UI::Xaml::Input::KeyRoutedEventArgs& args);
    void refresh();

    winrt::Microsoft::UI::Xaml::Controls::TextBox m_box{nullptr};
    UINT m_modifiers{};
    UINT m_key{};
};

#endif
