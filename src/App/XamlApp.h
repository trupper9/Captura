#ifndef CAPTURA_XAML_APP_H
#define CAPTURA_XAML_APP_H

#include <memory>

#include "WinRt.h"

class App;

// WinUI Application without the XAML compiler: the windows are loaded with XamlReader, and the
// metadata provider forwards to the WinUI controls one, which is what XamlReader needs.
// The tray app itself (App) runs on this same thread: the WinUI message loop also delivers the
// Win32 messages of its hidden window, tray icon and keyboard hook.
struct XamlApp
    : winrt::Microsoft::UI::Xaml::ApplicationT<XamlApp, winrt::Microsoft::UI::Xaml::Markup::IXamlMetadataProvider> {
    XamlApp();
    ~XamlApp();

    void OnLaunched(const winrt::Microsoft::UI::Xaml::LaunchActivatedEventArgs& args);

    winrt::Microsoft::UI::Xaml::Markup::IXamlType GetXamlType(const winrt::Windows::UI::Xaml::Interop::TypeName& type);
    winrt::Microsoft::UI::Xaml::Markup::IXamlType GetXamlType(const winrt::hstring& fullName);
    winrt::com_array<winrt::Microsoft::UI::Xaml::Markup::XmlnsDefinition> GetXmlnsDefinitions();

private:
    winrt::Microsoft::UI::Xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider& controlsProvider();

    winrt::Microsoft::UI::Xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider m_controlsProvider{nullptr};
    std::unique_ptr<App> m_app;
};

#endif
