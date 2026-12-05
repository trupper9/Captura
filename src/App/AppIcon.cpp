#include "AppIcon.h"

#include <algorithm>

#include "Image.h"

namespace {

constexpr COLORREF BACKGROUND_COLOR = RGB(37, 99, 235);
constexpr COLORREF MARK_COLOR = RGB(255, 255, 255);
constexpr std::uint32_t OPAQUE_ALPHA = 0xFF000000u;
constexpr int CORNER_DIVISOR = 4;
constexpr int INSET_DIVISOR = 5;
constexpr int ARM_DIVISOR = 4;
constexpr int STROKE_DIVISOR = 12;

void fill(HDC dc, const RECT& area, HBRUSH brush)
{
    FillRect(dc, &area, brush);
}

// Four white corner marks, like the corners of a selected area.
void drawSelectionMarks(HDC dc, int size, HBRUSH brush)
{
    const int inset = size / INSET_DIVISOR;
    const int arm = size / ARM_DIVISOR;
    const int stroke = std::max(1, size / STROKE_DIVISOR);
    const int outer = size - inset;

    fill(dc, RECT{inset, inset, inset + arm, inset + stroke}, brush);
    fill(dc, RECT{inset, inset, inset + stroke, inset + arm}, brush);
    fill(dc, RECT{outer - arm, inset, outer, inset + stroke}, brush);
    fill(dc, RECT{outer - stroke, inset, outer, inset + arm}, brush);
    fill(dc, RECT{inset, outer - stroke, inset + arm, outer}, brush);
    fill(dc, RECT{inset, outer - arm, inset + stroke, outer}, brush);
    fill(dc, RECT{outer - arm, outer - stroke, outer, outer}, brush);
    fill(dc, RECT{outer - stroke, outer - arm, outer, outer}, brush);
}

// GDI does not write alpha: every painted pixel becomes opaque, the rest stays transparent.
void makePaintedPixelsOpaque(Image& image)
{
    const std::size_t count = static_cast<std::size_t>(image.width()) * static_cast<std::size_t>(image.height());
    std::uint32_t* pixels = image.pixels();

    for (std::size_t i = 0; i < count; ++i) {
        if (pixels[i] != 0) {
            pixels[i] |= OPAQUE_ALPHA;
        }
    }
}

}

UniqueIcon createAppIcon(int size)
{
    Image color = Image::create(size, size);

    if (color.empty()) {
        return UniqueIcon();
    }

    {
        const MemoryCanvas canvas(color.bitmap());
        const UniqueBrush background(CreateSolidBrush(BACKGROUND_COLOR));
        const UniqueBrush mark(CreateSolidBrush(MARK_COLOR));
        const SelectedObject brush(canvas.get(), background.get());
        const SelectedObject pen(canvas.get(), GetStockObject(NULL_PEN));
        const int corner = size / CORNER_DIVISOR;
        RoundRect(canvas.get(), 0, 0, size + 1, size + 1, corner, corner);
        drawSelectionMarks(canvas.get(), size, mark.get());
        GdiFlush();
    }

    makePaintedPixelsOpaque(color);

    const UniqueBitmap mask(CreateBitmap(size, size, 1, 1, nullptr));
    ICONINFO info{};
    info.fIcon = TRUE;
    info.hbmMask = mask.get();
    info.hbmColor = color.bitmap();

    return UniqueIcon(CreateIconIndirect(&info));
}
