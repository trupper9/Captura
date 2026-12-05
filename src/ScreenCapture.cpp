#include "ScreenCapture.h"

#include <cstdint>

namespace {

constexpr std::uint32_t OPAQUE_ALPHA = 0xFF000000u;

}

CapturedScreen captureVirtualScreen()
{
    CapturedScreen result;
    const int left = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int top = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    result.bounds = RECT{left, top, left + width, top + height};

    result.image = Image::create(width, height);

    if (result.image.empty()) {
        return result;
    }

    const ScreenDc screen;
    const MemoryCanvas canvas(result.image.bitmap());
    BitBlt(canvas.get(), 0, 0, width, height, screen.get(), left, top, SRCCOPY | CAPTUREBLT);
    GdiFlush();

    return result;
}

Image cropImage(const Image& source, const RECT& area)
{
    const bool isInside = area.left >= 0 && area.top >= 0 && area.left < area.right && area.top < area.bottom &&
                          area.right <= source.width() && area.bottom <= source.height();

    if (!isInside) {
        return Image();
    }

    const int width = area.right - area.left;
    const int height = area.bottom - area.top;
    Image result = Image::create(width, height);

    if (result.empty()) {
        return result;
    }

    for (int y = 0; y < height; ++y) {
        const std::uint32_t* from = source.row(area.top + y) + area.left;
        std::uint32_t* to = result.row(y);

        for (int x = 0; x < width; ++x) {
            to[x] = from[x] | OPAQUE_ALPHA;
        }
    }

    return result;
}
