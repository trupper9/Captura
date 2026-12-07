#ifndef CAPTURA_RECORDING_INDICATOR_H
#define CAPTURA_RECORDING_INDICATOR_H

#include <chrono>
#include <functional>
#include <memory>

#include "GlassBackdrop.h"
#include "Settings.h"
#include "Win32Handles.h"
#include "WinRt.h"

struct RecordingIndicatorCallbacks {
    std::function<std::chrono::milliseconds()> elapsed;
    std::function<void()> stop;  // the Stop button
};

// Shows what is being recorded: a red frame around the area and a small bar with the time and a Stop
// button. Both are left out of every screen capture (WDA_EXCLUDEFROMCAPTURE), so they never show in the GIF.
class RecordingIndicator : NonCopyable {
public:
    RecordingIndicator(HINSTANCE instance, const RECT& area, const Settings& settings,
                       RecordingIndicatorCallbacks callbacks);
    ~RecordingIndicator();

    // The recording stopped and the GIF is being finished.
    void showSaving();

    LRESULT handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

private:
    void createFrame(HINSTANCE instance, const RECT& area);
    void createBar(const RECT& area, const Settings& settings);
    void placeBar(const RECT& area);
    void tick();
    void paintFrame() const;

    RecordingIndicatorCallbacks m_callbacks;
    HWND m_frame{};
    UniqueBrush m_frameBrush;
    winrt::Microsoft::UI::Xaml::Window m_bar{nullptr};
    winrt::Microsoft::UI::Xaml::FrameworkElement m_root{nullptr};
    std::unique_ptr<GlassBackdrop> m_glass;
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{nullptr};
    bool m_isDotVisible{true};
    bool m_isClosing{};
};

#endif
