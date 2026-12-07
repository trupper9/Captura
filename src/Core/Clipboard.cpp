#include "Clipboard.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include <windows.h>
#include <shlobj.h>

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

// DROPFILES followed by the path and an empty string: a list with one file.
HGLOBAL createFileList(const std::wstring& path)
{
    const std::size_t characters = path.size() + 2;
    const std::size_t bytes = sizeof(DROPFILES) + characters * sizeof(wchar_t);
    const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, bytes);

    if (memory == nullptr) {
        return nullptr;
    }

    void* locked = GlobalLock(memory);
    auto* header = static_cast<DROPFILES*>(locked);
    header->pFiles = sizeof(DROPFILES);
    header->fWide = TRUE;
    void* afterHeader = static_cast<std::byte*>(locked) + sizeof(DROPFILES);
    const std::span<wchar_t> names(static_cast<wchar_t*>(afterHeader), characters);
    std::ranges::copy(path, names.begin());
    GlobalUnlock(memory);

    return memory;
}

// The clipboard owns the memory once it accepts it; on any failure it is freed here.
bool storeOnClipboard(HWND owner, UINT format, HGLOBAL memory)
{
    if (memory == nullptr) {
        return false;
    }

    if (!openClipboardWithRetry(owner)) {
        GlobalFree(memory);
        return false;
    }

    EmptyClipboard();
    const bool stored = SetClipboardData(format, memory) != nullptr;
    CloseClipboard();

    if (!stored) {
        GlobalFree(memory);
    }

    return stored;
}

}

bool copyImageToClipboard(HWND owner, const Image& image)
{
    return storeOnClipboard(owner, CF_DIB, createDib(image));
}

bool copyFileToClipboard(HWND owner, const std::wstring& path)
{
    return storeOnClipboard(owner, CF_HDROP, createFileList(path));
}
