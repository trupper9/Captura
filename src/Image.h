#ifndef CAPTURA_IMAGE_H
#define CAPTURA_IMAGE_H

#include <cstddef>
#include <cstdint>

#include "Win32Handles.h"

// Top-down 32-bit BGRA bitmap with direct pixel access (DIB section).
class Image {
public:
    Image() = default;
    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;
    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;

    [[nodiscard]] static Image create(int width, int height);

    bool empty() const { return m_pixels == nullptr; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    HBITMAP bitmap() const { return m_bitmap.get(); }

    std::uint32_t* pixels() { return m_pixels; }
    const std::uint32_t* pixels() const { return m_pixels; }
    std::uint32_t* row(int y) { return m_pixels + rowOffset(y); }
    const std::uint32_t* row(int y) const { return m_pixels + rowOffset(y); }

    std::size_t strideBytes() const { return static_cast<std::size_t>(m_width) * sizeof(std::uint32_t); }
    std::size_t sizeBytes() const { return strideBytes() * static_cast<std::size_t>(m_height); }

private:
    Image(UniqueBitmap bitmap, std::uint32_t* pixels, int width, int height);

    std::size_t rowOffset(int y) const { return static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width); }

    UniqueBitmap m_bitmap;
    std::uint32_t* m_pixels = nullptr;
    int m_width = 0;
    int m_height = 0;
};

#endif
