#include "GlassBackdrop.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

namespace {

namespace Backdrops = winrt::Microsoft::UI::Composition::SystemBackdrops;
using winrt::Microsoft::UI::Xaml::ElementTheme;
using winrt::Windows::UI::Color;

// Colors and strengths taken from the Downloader: almost untinted glass, the tone comes from the top layer.
constexpr Color DARK_BASE{255, 12, 18, 24};
constexpr Color LIGHT_BASE{255, 244, 247, 250};
constexpr Color DARK_FALLBACK{255, 22, 30, 38};
constexpr float TINT_OPACITY = 0.0F;
constexpr float LUMINOSITY_OPACITY = 0.12F;
constexpr int OPAQUE_PERCENT = 100;
constexpr int MAX_ALPHA = 255;

constexpr std::array<std::pair<AppTheme, ElementTheme>, 3> THEMES{{
    {AppTheme::System, ElementTheme::Default},
    {AppTheme::Light, ElementTheme::Light},
    {AppTheme::Dark, ElementTheme::Dark},
}};

ElementTheme elementThemeOf(AppTheme theme)
{
    for (const auto& [appTheme, elementTheme] : THEMES) {
        if (appTheme == theme) {
            return elementTheme;
        }
    }

    return ElementTheme::Default;
}

Color withAlpha(Color color, int percent)
{
    color.A = static_cast<std::uint8_t>(std::clamp(percent, 0, OPAQUE_PERCENT) * MAX_ALPHA / OPAQUE_PERCENT);
    return color;
}

}

GlassBackdrop::GlassBackdrop(const winrt::Microsoft::UI::Xaml::Window& window,
                             const winrt::Microsoft::UI::Xaml::FrameworkElement& root)
    : m_window(window), m_root(root)
{
    m_themeToken = m_root.ActualThemeChanged([this](auto&&, auto&&) { updateTheme(); });

    if (!Backdrops::DesktopAcrylicController::IsSupported()) {
        return;
    }

    // The glass stays even when the window loses focus (Windows would switch it to a solid color).
    m_configuration = Backdrops::SystemBackdropConfiguration();
    m_configuration.IsInputActive(true);
    m_controller = Backdrops::DesktopAcrylicController();
    m_controller.TintOpacity(TINT_OPACITY);
    m_controller.LuminosityOpacity(LUMINOSITY_OPACITY);
    using winrt::Microsoft::UI::Composition::ICompositionSupportsSystemBackdrop;
    m_controller.AddSystemBackdropTarget(m_window.as<ICompositionSupportsSystemBackdrop>());
    m_controller.SetSystemBackdropConfiguration(m_configuration);
    // The glass has to be released while the window still exists (inside Closed); releasing it after
    // the window is gone brings XAML down.
    m_closedToken = m_window.Closed([this](auto&&, auto&&) { release(); });
}

GlassBackdrop::~GlassBackdrop()
{
    release();
    m_root.ActualThemeChanged(m_themeToken);
}

void GlassBackdrop::release()
{
    if (!m_controller) {
        return;
    }

    m_window.Closed(m_closedToken);
    m_controller.RemoveAllSystemBackdropTargets();
    m_controller.Close();
    m_controller = nullptr;
    m_configuration = nullptr;
}

void GlassBackdrop::apply(const Settings& settings)
{
    m_acrylic = settings.acrylicEnabled;
    m_opacity = settings.backgroundOpacity;
    m_root.RequestedTheme(elementThemeOf(settings.theme));
    updateTheme();
}

void GlassBackdrop::updateTheme()
{
    if (m_configuration) {
        m_configuration.Theme(Backdrops::SystemBackdropTheme::Light);
    }

    if (m_configuration && isDark()) {
        m_configuration.Theme(Backdrops::SystemBackdropTheme::Dark);
    }

    updateColors();
}

void GlassBackdrop::updateColors()
{
    Color base = LIGHT_BASE;
    Color fallback = LIGHT_BASE;

    if (isDark()) {
        base = DARK_BASE;
        fallback = DARK_FALLBACK;
    }

    int opacity = OPAQUE_PERCENT;

    if (m_controller && m_acrylic) {
        m_controller.TintColor(base);
        m_controller.FallbackColor(fallback);
        opacity = m_opacity;
    }

    m_root.as<winrt::Microsoft::UI::Xaml::Controls::Panel>().Background(
        winrt::Microsoft::UI::Xaml::Media::SolidColorBrush(withAlpha(base, opacity)));
}

bool GlassBackdrop::isDark() const
{
    return m_root.ActualTheme() == ElementTheme::Dark;
}
