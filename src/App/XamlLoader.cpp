#include "XamlLoader.h"

#include <stdexcept>
#include <string>

namespace {

std::string_view resourceBytes(int resourceId)
{
    const HMODULE module = GetModuleHandleW(nullptr);
    const HRSRC info = FindResourceW(module, MAKEINTRESOURCEW(resourceId), RT_RCDATA);

    if (info == nullptr) {
        throw std::runtime_error("Embedded XAML not found");
    }

    const HGLOBAL data = LoadResource(module, info);
    const auto* bytes = static_cast<const char*>(LockResource(data));

    return std::string_view(bytes, SizeofResource(module, info));
}

std::wstring fromUtf8(std::string_view text)
{
    const auto size = static_cast<int>(text.size());
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), size, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), size, result.data(), length);

    return result;
}

}

winrt::Microsoft::UI::Xaml::FrameworkElement loadXaml(int resourceId)
{
    const std::wstring markup = fromUtf8(resourceBytes(resourceId));

    return winrt::Microsoft::UI::Xaml::Markup::XamlReader::Load(winrt::hstring(markup))
        .as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
}
