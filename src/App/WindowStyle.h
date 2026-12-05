#ifndef CAPTURA_WINDOW_STYLE_H
#define CAPTURA_WINDOW_STYLE_H

#include <functional>

#include "WinRt.h"

// Helpers for WinUI windows, the same behavior as the Downloader windows.

[[nodiscard]] HWND windowHandle(const winrt::Microsoft::UI::Xaml::Window& window);

// Size of the content area in logical pixels (96 DPI), scaled to the monitor.
void resizeForDpi(const winrt::Microsoft::UI::Xaml::Window& window, int width, int height);
void centerOnScreen(const winrt::Microsoft::UI::Xaml::Window& window);
void setWindowIcon(const winrt::Microsoft::UI::Xaml::Window& window, HICON icon);
void bringToFront(const winrt::Microsoft::UI::Xaml::Window& window);

// Runs `done` after `frames` frames were drawn, so a cloaked window is uncovered only once its new
// content is on screen (no flash of an empty window).
void afterFrames(int frames, std::function<void()> done);

#endif
