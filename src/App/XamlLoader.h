#ifndef CAPTURA_XAML_LOADER_H
#define CAPTURA_XAML_LOADER_H

#include <string_view>

#include "WinRt.h"

// Reads a XAML file embedded as RCDATA and builds its element tree with XamlReader. No XAML compiler
// is needed: the events are connected in code.
[[nodiscard]] winrt::Microsoft::UI::Xaml::FrameworkElement loadXaml(int resourceId);

template <typename Element>
Element findElement(const winrt::Microsoft::UI::Xaml::FrameworkElement& root, std::wstring_view name)
{
    return root.FindName(winrt::hstring(name)).as<Element>();
}

#endif
