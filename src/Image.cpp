#include "Image.h"

#include <utility>

namespace {

constexpr WORD BITS_PER_PIXEL = 32;
// Keeps sizeBytes() inside 32 bits (32767² × 4 < 2³²), which DIB headers and WIC require.
constexpr int MAX_SIDE = 32767;

}

Image::Image(UniqueBitmap bitmap, std::uint32_t* pixels, int width, int height)
    : m_bitmap(std::move(bitmap)), m_pixels(pixels), m_width(width), m_height(height)
{
}

Image::Image(Image&& other) noexcept
    : m_bitmap(std::move(other.m_bitmap)),
      m_pixels(std::exchange(other.m_pixels, nullptr)),
      m_width(std::exchange(other.m_width, 0)),
      m_height(std::exchange(other.m_height, 0))
{
}

Image& Image::operator=(Image&& other) noexcept
{
    m_bitmap = std::move(other.m_bitmap);
    m_pixels = std::exchange(other.m_pixels, nullptr);
    m_width = std::exchange(other.m_width, 0);
    m_height = std::exchange(other.m_height, 0);

    return *this;
}

Image Image::create(int width, int height)
{
    if (width <= 0 || height <= 0 || width > MAX_SIDE || height > MAX_SIDE) {
        return Image();
    }

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = BITS_PER_PIXEL;
    info.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    UniqueBitmap bitmap(CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0));

    if (!bitmap) {
        return Image();
    }

    return Image(std::move(bitmap), static_cast<std::uint32_t*>(bits), width, height);
}
