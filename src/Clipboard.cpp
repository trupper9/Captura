#include "Clipboard.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

namespace {

constexpr int OPEN_ATTEMPTS = 10;
constexpr DWORD RETRY_DELAY_MS = 15;
constexpr WORD BITS_PER_PIXEL = 32;

// Another program may hold the clipboard open for a few milliseconds.
bool openClipboardWithRetry(HWND owner)
{
    for (int attempt = 0; attempt < OPEN_ATTEMPTS; ++attempt) {
        if (OpenClipboard(owner)) {
            return true;
        }

        Sleep(RETRY_DELAY_MS);
    }

    return false;
}

// Bottom-up DIB: the format every program reads correctly.
HGLOBAL createDib(const Image& image)
{
    const std::size_t rowBytes = image.strideBytes();
    const std::size_t pixelBytes = image.sizeBytes();
    const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + pixelBytes);

    if (memory == nullptr) {
        return nullptr;
    }

    void* locked = GlobalLock(memory);
    auto* header = static_cast<BITMAPINFOHEADER*>(locked);
    *header = BITMAPINFOHEADER{};
    header->biSize = sizeof(BITMAPINFOHEADER);
    header->biWidth = image.width();
    header->biHeight = image.height();
    header->biPlanes = 1;
    header->biBitCount = BITS_PER_PIXEL;
    header->biCompression = BI_RGB;
    header->biSizeImage = static_cast<DWORD>(pixelBytes);  // fits: Image limits its size

    const std::span<std::byte> pixels(static_cast<std::byte*>(locked) + sizeof(BITMAPINFOHEADER), pixelBytes);
    const int lastRow = image.height() - 1;

    for (int y = 0; y <= lastRow; ++y) {
        const std::span<const std::uint32_t> row(image.row(y), static_cast<std::size_t>(image.width()));
        const std::size_t targetOffset = static_cast<std::size_t>(lastRow - y) * rowBytes;
        std::ranges::copy(std::as_bytes(row), pixels.subspan(targetOffset, rowBytes).begin());
    }

    GlobalUnlock(memory);

    return memory;
}

}

bool copyImageToClipboard(HWND owner, const Image& image)
{
    const HGLOBAL dib = createDib(image);

    if (dib == nullptr) {
        return false;
    }

    if (!openClipboardWithRetry(owner)) {
        GlobalFree(dib);
        return false;
    }

    EmptyClipboard();
    const bool stored = SetClipboardData(CF_DIB, dib) != nullptr;
    CloseClipboard();

    if (!stored) {
        GlobalFree(dib);
    }

    return stored;
}
