#include "RecordingIndicator.h"

#include <algorithm>
#include <format>
#include <utility>

#include "Window.h"
#include "WindowStyle.h"
#include "XamlLoader.h"
#include "resource.h"

namespace {

namespace Xaml = winrt::Microsoft::UI::Xaml;
namespace Controls = winrt::Microsoft::UI::Xaml::Controls;
using std::chrono::milliseconds;

constexpr const wchar_t* FRAME_CLASS = L"Captura.RecordingFrame";
constexpr COLORREF FRAME_COLOR = RGB(229, 72, 77);
constexpr int FRAME_THICKNESS = 3;
constexpr int BAR_WIDTH = 300;
constexpr int BAR_HEIGHT = 48;
constexpr int BAR_GAP = 10;
constexpr BYTE OPAQUE_ALPHA = 255;
constexpr milliseconds TICK_INTERVAL{500};
constexpr long long SECONDS_PER_MINUTE = 60;
constexpr double HIDDEN = 0.0;
constexpr double SHOWN = 1.0;

std::wstring clockText(milliseconds elapsed)
{
    const long long seconds = std::chrono::duration_cast<std::chrono::seconds>(elapsed).count();
    return std::format(L"{:02}:{:02}", seconds / SECONDS_PER_MINUTE, seconds % SECONDS_PER_MINUTE);
}

void excludeFromCapture(HWND window)
{
    SetWindowDisplayAffinity(window, WDA_EXCLUDEFROMCAPTURE);
}

}

RecordingIndicator::RecordingIndicator(HINSTANCE instance, const RECT& area, const Settings& settings,
                                       RecordingIndicatorCallbacks callbacks)
    : m_callbacks(std::move(callbacks)), m_frameBrush(CreateSolidBrush(FRAME_COLOR))
{
    createFrame(instance, area);
    createBar(area, settings);
}

RecordingIndicator::~RecordingIndicator()
{
    m_isClosing = true;

    if (m_timer) {
        m_timer.Stop();
    }

    if (m_bar) {
        m_bar.Close();
    }

    if (m_frame != nullptr) {
        DestroyWindow(m_frame);
    }
}

void RecordingIndicator::showSaving()
{
    if (m_timer) {
        m_timer.Stop();
    }

    findElement<Controls::TextBlock>(m_root, L"StatusText").Text(L"Salvando o GIF…");
    findElement<Controls::Button>(m_root, L"StopButton").IsEnabled(false);
    findElement<Xaml::UIElement>(m_root, L"RecordingDot").Opacity(SHOWN);
}

// A ring around the area: the window region leaves the inside out, so clicks there reach the apps below.
void RecordingIndicator::createFrame(HINSTANCE instance, const RECT& area)
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = routeWindowMessage<RecordingIndicator>;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = FRAME_CLASS;

    if (!ensureWindowClass(windowClass)) {
        return;
    }

    const UINT dpi = GetDpiForSystem();
    const int thickness = std::max(1, scaleForDpi(FRAME_THICKNESS, dpi));
    RECT outer = area;
    InflateRect(&outer, thickness, thickness);
    const int width = outer.right - outer.left;
    const int height = outer.bottom - outer.top;
    constexpr DWORD EX_STYLE = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT;
    m_frame = CreateWindowExW(EX_STYLE, FRAME_CLASS, L"Captura", WS_POPUP, outer.left, outer.top, width, height,
                              nullptr, nullptr, instance, this);

    if (m_frame == nullptr) {
        return;
    }

    const HRGN ring = CreateRectRgn(0, 0, width, height);
    const HRGN inside = CreateRectRgn(thickness, thickness, width - thickness, height - thickness);
    CombineRgn(ring, ring, inside, RGN_DIFF);
    DeleteObject(inside);

    if (SetWindowRgn(m_frame, ring, FALSE) == 0) {
        DeleteObject(ring);
    }

    SetLayeredWindowAttributes(m_frame, 0, OPAQUE_ALPHA, LWA_ALPHA);
    excludeFromCapture(m_frame);
    ShowWindow(m_frame, SW_SHOWNOACTIVATE);
}

void RecordingIndicator::createBar(const RECT& area, const Settings& settings)
{
    m_root = loadXaml(IDR_RECORDING_BAR_XAML);
    m_bar = Xaml::Window();
    m_bar.Content(m_root);
    m_bar.Title(L"Captura — Gravando GIF");

    const auto presenter = m_bar.AppWindow().Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>();
    presenter.SetBorderAndTitleBar(true, false);
    presenter.IsResizable(false);
    presenter.IsMaximizable(false);
    presenter.IsMinimizable(false);
    presenter.IsAlwaysOnTop(true);

    m_glass = std::make_unique<GlassBackdrop>(m_bar, m_root);
    m_glass->apply(settings);
    excludeFromCapture(windowHandle(m_bar));
    placeBar(area);

    findElement<Controls::Button>(m_root, L"StopButton").Click([this](auto&&, auto&&) {
        if (m_callbacks.stop) {
            m_callbacks.stop();
        }
    });

    // Closing the bar (Alt+F4) also stops the recording.
    m_bar.Closed([this](auto&&, auto&&) {
        if (m_isClosing || !m_callbacks.stop) {
            return;
        }

        m_callbacks.stop();
    });

    m_timer = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
    m_timer.Interval(TICK_INTERVAL);
    m_timer.Tick([this](auto&&, auto&&) { tick(); });
    m_timer.Start();
    m_bar.AppWindow().Show(false);
}

// Centered over the area, just above it; below it when there is no room above; inside its top edge when the
// area fills the screen.
void RecordingIndicator::placeBar(const RECT& area)
{
    const HMONITOR monitor = MonitorFromRect(&area, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(monitor, &info);
    const UINT dpi = GetDpiForWindow(windowHandle(m_bar));
    resizeForDpi(m_bar, BAR_WIDTH, BAR_HEIGHT);

    const auto size = m_bar.AppWindow().Size();
    const int gap = scaleForDpi(BAR_GAP, dpi);
    const RECT& work = info.rcWork;
    const int centered = area.left + (area.right - area.left - size.Width) / 2;
    const int x = std::clamp(centered, static_cast<int>(work.left), static_cast<int>(work.right) - size.Width);
    int y = area.top - gap - size.Height;

    if (y < work.top) {
        y = area.bottom + gap;
    }

    if (y + size.Height > work.bottom) {
        y = area.top + gap;
    }

    m_bar.AppWindow().Move({x, y});
}

void RecordingIndicator::tick()
{
    if (m_callbacks.elapsed) {
        findElement<Controls::TextBlock>(m_root, L"ElapsedText").Text(winrt::hstring(clockText(m_callbacks.elapsed())));
    }

    m_isDotVisible = !m_isDotVisible;
    double opacity = HIDDEN;

    if (m_isDotVisible) {
        opacity = SHOWN;
    }

    findElement<Xaml::UIElement>(m_root, L"RecordingDot").Opacity(opacity);
}

LRESULT RecordingIndicator::handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_PAINT:
        paintFrame();

        return 0;
    case WM_ERASEBKGND:
        return 1;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void RecordingIndicator::paintFrame() const
{
    PAINTSTRUCT paint{};
    const HDC dc = BeginPaint(m_frame, &paint);
    RECT client{};
    GetClientRect(m_frame, &client);
    FillRect(dc, &client, m_frameBrush.get());
    EndPaint(m_frame, &paint);
}
