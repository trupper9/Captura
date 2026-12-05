#ifndef CAPTURA_GLASS_BACKDROP_H
#define CAPTURA_GLASS_BACKDROP_H

#include "Settings.h"
#include "Win32Handles.h"
#include "WinRt.h"

// Glass background in the Windows Terminal style, the same as the Downloader windows: very light
// system acrylic underneath and, on top, a solid layer with the opacity the user picks. The Windows
// compositor draws the glass, so it costs the app nothing.
class GlassBackdrop : NonCopyable {
public:
    GlassBackdrop(const winrt::Microsoft::UI::Xaml::Window& window,
                  const winrt::Microsoft::UI::Xaml::FrameworkElement& root);
    ~GlassBackdrop();

    void apply(const Settings& settings);

private:
    void release();
    void updateTheme();
    void updateColors();
    bool isDark() const;

    winrt::Microsoft::UI::Xaml::Window m_window;
    winrt::Microsoft::UI::Xaml::FrameworkElement m_root;
    winrt::Microsoft::UI::Composition::SystemBackdrops::DesktopAcrylicController m_controller{nullptr};
    winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropConfiguration m_configuration{nullptr};
    winrt::event_token m_themeToken{};
    winrt::event_token m_closedToken{};
    bool m_acrylic = true;
    int m_opacity = DEFAULT_BACKGROUND_OPACITY;
};

#endif
