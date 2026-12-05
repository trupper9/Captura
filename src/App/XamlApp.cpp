#include "XamlApp.h"

#include "App.h"

namespace {

namespace Xaml = winrt::Microsoft::UI::Xaml;

// The default focus outline (thick and white) stands out too much over the glass. It still exists for
// keyboard users, only thin and translucent. Same values as the Downloader.
void softenFocusVisuals(const Xaml::ResourceDictionary& resources)
{
    constexpr winrt::Windows::UI::Color SOFT_FOCUS{0x70, 0x9A, 0x9A, 0x9A};
    constexpr winrt::Windows::UI::Color NO_FOCUS{0x00, 0x00, 0x00, 0x00};
    using Xaml::Media::SolidColorBrush;
    resources.Insert(winrt::box_value(L"SystemControlFocusVisualPrimaryBrush"), SolidColorBrush(SOFT_FOCUS));
    resources.Insert(winrt::box_value(L"SystemControlFocusVisualSecondaryBrush"), SolidColorBrush(NO_FOCUS));
}

}

XamlApp::XamlApp() = default;

XamlApp::~XamlApp() = default;

void XamlApp::OnLaunched(const Xaml::LaunchActivatedEventArgs&)
{
    // The app lives in the tray: closing the settings window (the only XAML window) must not end the
    // message loop that also serves the tray icon and the shortcuts. Only "Sair" ends it.
    DispatcherShutdownMode(Xaml::DispatcherShutdownMode::OnExplicitShutdown);
    Resources().MergedDictionaries().Append(Xaml::Controls::XamlControlsResources());
    softenFocusVisuals(Resources());
    m_app = std::make_unique<App>(GetModuleHandleW(nullptr), [] { Xaml::Application::Current().Exit(); });

    if (m_app->initialize()) {
        return;
    }

    Exit();
}

Xaml::Markup::IXamlType XamlApp::GetXamlType(const winrt::Windows::UI::Xaml::Interop::TypeName& type)
{
    return controlsProvider().GetXamlType(type);
}

Xaml::Markup::IXamlType XamlApp::GetXamlType(const winrt::hstring& fullName)
{
    return controlsProvider().GetXamlType(fullName);
}

winrt::com_array<Xaml::Markup::XmlnsDefinition> XamlApp::GetXmlnsDefinitions()
{
    return controlsProvider().GetXmlnsDefinitions();
}

Xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider& XamlApp::controlsProvider()
{
    if (!m_controlsProvider) {
        m_controlsProvider = Xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider();
    }

    return m_controlsProvider;
}
