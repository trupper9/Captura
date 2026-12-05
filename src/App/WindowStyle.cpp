#include "WindowStyle.h"

#include <functional>
#include <memory>

namespace {

constexpr int BASE_DPI = USER_DEFAULT_SCREEN_DPI;

int scale(int logical, UINT dpi)
{
    return MulDiv(logical, static_cast<int>(dpi), BASE_DPI);
}

}

HWND windowHandle(const winrt::Microsoft::UI::Xaml::Window& window)
{
    return winrt::Microsoft::UI::GetWindowFromWindowId(window.AppWindow().Id());
}

void resizeForDpi(const winrt::Microsoft::UI::Xaml::Window& window, int width, int height)
{
    const UINT dpi = GetDpiForWindow(windowHandle(window));
    window.AppWindow().ResizeClient({scale(width, dpi), scale(height, dpi)});
}

void centerOnScreen(const winrt::Microsoft::UI::Xaml::Window& window)
{
    using winrt::Microsoft::UI::Windowing::DisplayArea;
    using winrt::Microsoft::UI::Windowing::DisplayAreaFallback;
    const auto appWindow = window.AppWindow();
    const auto area = DisplayArea::GetFromWindowId(appWindow.Id(), DisplayAreaFallback::Nearest).WorkArea();
    const auto size = appWindow.Size();
    appWindow.Move({area.X + (area.Width - size.Width) / 2, area.Y + (area.Height - size.Height) / 2});
}

void setWindowIcon(const winrt::Microsoft::UI::Xaml::Window& window, HICON icon)
{
    window.AppWindow().SetIcon(winrt::Microsoft::UI::GetIconIdFromIcon(icon));
}

void bringToFront(const winrt::Microsoft::UI::Xaml::Window& window)
{
    const HWND handle = windowHandle(window);
    window.AppWindow().Show();

    if (IsIconic(handle)) {
        ShowWindow(handle, SW_RESTORE);
    }

    window.Activate();
    SetForegroundWindow(handle);
}

// The Rendering event comes BEFORE the frame is presented, so the count always waits one frame more
// than it seems to need.
void afterFrames(int frames, std::function<void()> done)
{
    using winrt::Microsoft::UI::Xaml::Media::CompositionTarget;
    auto remaining = std::make_shared<int>(frames);
    auto token = std::make_shared<winrt::event_token>();
    *token = CompositionTarget::Rendering([remaining, token, done = std::move(done)](auto&&, auto&&) {
        --*remaining;

        if (*remaining > 0) {
            return;
        }

        CompositionTarget::Rendering(*token);
        done();
    });
}
