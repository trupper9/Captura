#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <thread>

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include "GifPlayer.h"
#include "GifWriter.h"
#include "Tests.h"
#include "Win32Handles.h"

using Microsoft::WRL::ComPtr;
using namespace std::chrono_literals;

namespace {

constexpr int FRAME_WIDTH = 16;
constexpr int FRAME_HEIGHT = 8;
constexpr std::uint32_t RED = 0xFFFF0000u;
constexpr std::uint32_t BLUE = 0xFF0000FFu;
constexpr std::uint32_t COLOR_MASK = 0x00FFFFFFu;
constexpr int GRADIENT_STEP = 4;
constexpr UINT SMALL_PALETTE_COLORS = 64;

// A GIF file in the temporary folder, removed when the test ends.
class TemporaryGif {
public:
    explicit TemporaryGif(const wchar_t* name) : m_path((std::filesystem::temp_directory_path() / name).wstring())
    {
        std::error_code error;
        std::filesystem::remove(m_path, error);
    }

    ~TemporaryGif()
    {
        std::error_code error;
        std::filesystem::remove(m_path, error);
    }

    TemporaryGif(const TemporaryGif&) = delete;
    TemporaryGif& operator=(const TemporaryGif&) = delete;

    const std::wstring& path() const { return m_path; }

private:
    std::wstring m_path;
};

Image solidFrame(std::uint32_t color)
{
    Image image = Image::create(FRAME_WIDTH, FRAME_HEIGHT);

    for (int y = 0; y < FRAME_HEIGHT; ++y) {
        for (int x = 0; x < FRAME_WIDTH; ++x) {
            image.row(y)[x] = color;
        }
    }

    return image;
}

// Many shades, so a small palette has to drop colors.
Image gradientFrame()
{
    Image image = Image::create(FRAME_WIDTH, FRAME_HEIGHT);

    for (int y = 0; y < FRAME_HEIGHT; ++y) {
        for (int x = 0; x < FRAME_WIDTH; ++x) {
            const auto red = static_cast<std::uint32_t>(x * FRAME_HEIGHT + y) * GRADIENT_STEP;
            const auto green = static_cast<std::uint32_t>(y * FRAME_WIDTH + x) * GRADIENT_STEP / 2;
            image.row(y)[x] = 0xFF000000u | (red << 16) | (green << 8) | (255 - red);
        }
    }

    return image;
}

struct DecodedGif {
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmapDecoder> decoder;
    UINT frameCount{};
};

DecodedGif decode(const std::wstring& path)
{
    DecodedGif gif;
    const bool isOpen =
        SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&gif.factory))) &&
        SUCCEEDED(gif.factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                         WICDecodeMetadataCacheOnLoad, &gif.decoder)) &&
        SUCCEEDED(gif.decoder->GetFrameCount(&gif.frameCount));

    if (!isOpen) {
        gif.frameCount = 0;
    }

    return gif;
}

// Null when the file could not be read: the checks then fail instead of crashing the whole run.
ComPtr<IWICBitmapFrameDecode> frameOf(const DecodedGif& gif, UINT index)
{
    ComPtr<IWICBitmapFrameDecode> frame;

    if (!gif.decoder || index >= gif.frameCount || FAILED(gif.decoder->GetFrame(index, &frame))) {
        return nullptr;
    }

    return frame;
}

int delayOf(const DecodedGif& gif, UINT index)
{
    const ComPtr<IWICBitmapFrameDecode> frame = frameOf(gif, index);
    ComPtr<IWICMetadataQueryReader> metadata;
    PROPVARIANT value{};

    if (!frame || FAILED(frame->GetMetadataQueryReader(&metadata)) ||
        FAILED(metadata->GetMetadataByName(L"/grctlext/Delay", &value)) || value.vt != VT_UI2) {
        return -1;
    }

    return value.uiVal;
}

bool hasLoopExtension(const DecodedGif& gif)
{
    ComPtr<IWICMetadataQueryReader> metadata;
    PROPVARIANT value{};

    if (!gif.decoder || FAILED(gif.decoder->GetMetadataQueryReader(&metadata)) ||
        FAILED(metadata->GetMetadataByName(L"/appext/Application", &value))) {
        return false;
    }

    PropVariantClear(&value);

    return true;
}

std::uint32_t firstPixelOf(const DecodedGif& gif, UINT index)
{
    const ComPtr<IWICBitmapFrameDecode> frame = frameOf(gif, index);
    ComPtr<IWICFormatConverter> converter;
    std::array<BYTE, sizeof(std::uint32_t)> pixel{};
    const bool isRead = frame && SUCCEEDED(gif.factory->CreateFormatConverter(&converter)) &&
                        SUCCEEDED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
                                                        WICBitmapDitherTypeNone, nullptr, 0.0,
                                                        WICBitmapPaletteTypeCustom));
    const WICRect corner{0, 0, 1, 1};

    const auto size = static_cast<UINT>(pixel.size());

    if (!isRead || FAILED(converter->CopyPixels(&corner, size, size, pixel.data()))) {
        return 0;
    }

    return std::bit_cast<std::uint32_t>(pixel);
}

UINT paletteColorsOf(const DecodedGif& gif, UINT index)
{
    const ComPtr<IWICBitmapFrameDecode> frame = frameOf(gif, index);
    ComPtr<IWICPalette> palette;
    UINT colors{};

    if (!frame || FAILED(gif.factory->CreatePalette(&palette)) || FAILED(frame->CopyPalette(palette.Get())) ||
        FAILED(palette->GetColorCount(&colors))) {
        return 0;
    }

    return colors;
}

void repeatedFramesBecomeOneLongerFrame(TestContext& context)
{
    const ComScope com(COINIT_MULTITHREADED);
    const TemporaryGif file(L"captura-test-repeated.gif");
    auto writer = GifWriter::create(file.path(), GifOptions{});
    context.check(writer != nullptr, "the file opens");

    if (!writer) {
        return;
    }

    const Image red = solidFrame(RED);
    const Image blue = solidFrame(BLUE);
    context.check(writer->addFrame(red, 0ms), "first frame");
    context.check(writer->addFrame(red, 40ms), "the same frame again");
    context.check(writer->addFrame(blue, 100ms), "a different frame");
    context.check(writer->finish(300ms), "finish");
    context.check(writer->writtenFrames() == 2, "two frames written");
    // The writer holds the file until it is gone.
    writer.reset();

    const DecodedGif gif = decode(file.path());
    context.check(gif.frameCount == 2, "two frames read back");
    context.checkNear(delayOf(gif, 0), 10, "the first frame lasts until the second one starts");
    context.checkNear(delayOf(gif, 1), 20, "the last frame lasts until the end");
    context.check(hasLoopExtension(gif), "it loops forever");
    context.check((firstPixelOf(gif, 0) & COLOR_MASK) == (RED & COLOR_MASK), "red stays red");
    context.check((firstPixelOf(gif, 1) & COLOR_MASK) == (BLUE & COLOR_MASK), "blue stays blue");
}

void roundingNeverAddsUp(TestContext& context)
{
    const ComScope com(COINIT_MULTITHREADED);
    const TemporaryGif file(L"captura-test-timing.gif");
    auto writer = GifWriter::create(file.path(), GifOptions{});

    if (!writer) {
        context.check(false, "the file opens");
        return;
    }

    // 30 frames per second is 33.3 ms per frame: single delays round, the total must still be exact.
    constexpr int FRAMES = 30;
    int total = 0;

    for (int i = 0; i < FRAMES; ++i) {
        const auto time = std::chrono::milliseconds(i * 1000 / FRAMES);
        context.check(writer->addFrame(solidFrame(0xFF000000u | static_cast<std::uint32_t>(i)), time), "frame");
    }

    context.check(writer->finish(1000ms), "finish");
    writer.reset();
    const DecodedGif gif = decode(file.path());

    for (UINT i = 0; i < gif.frameCount; ++i) {
        total += delayOf(gif, i);
    }

    context.checkNear(total, 100, "one second of frames lasts one second");
}

void smallQualityLimitsTheColors(TestContext& context)
{
    const ComScope com(COINIT_MULTITHREADED);
    const TemporaryGif file(L"captura-test-small.gif");
    auto writer = GifWriter::create(file.path(), GifOptions{GifQuality::Small, false});

    if (!writer) {
        context.check(false, "the file opens");
        return;
    }

    context.check(writer->addFrame(gradientFrame(), 0ms), "frame");
    context.check(writer->finish(100ms), "finish");
    writer.reset();
    const DecodedGif gif = decode(file.path());
    context.check(paletteColorsOf(gif, 0) <= SMALL_PALETTE_COLORS, "at most 64 colors");
    context.check(!hasLoopExtension(gif), "plays once when looping is off");
}

void nothingRecordedIsNotAGif(TestContext& context)
{
    const ComScope com(COINIT_MULTITHREADED);
    const TemporaryGif file(L"captura-test-empty.gif");
    auto writer = GifWriter::create(file.path(), GifOptions{});
    context.check(writer && !writer->finish(1s), "finishing without frames fails");
}


// The player decodes on its own thread; give it a moment before calling a frame missing.
std::optional<GifFrame> waitForFrame(GifPlayer& player)
{
    constexpr int ATTEMPTS = 200;

    for (int attempt = 0; attempt < ATTEMPTS; ++attempt) {
        std::optional<GifFrame> frame = player.takeFrame();

        if (frame) {
            return frame;
        }

        std::this_thread::sleep_for(5ms);
    }

    return std::nullopt;
}

bool isColor(const std::optional<GifFrame>& frame, std::uint32_t color)
{
    return frame && !frame->image.empty() && (frame->image.pixels()[0] & COLOR_MASK) == (color & COLOR_MASK);
}

void playerLoopsThroughTheFrames(TestContext& context)
{
    const ComScope com(COINIT_MULTITHREADED);
    const TemporaryGif file(L"captura-test-player.gif");
    auto writer = GifWriter::create(file.path(), GifOptions{});

    if (!writer) {
        context.check(false, "the file opens");
        return;
    }

    context.check(writer->addFrame(solidFrame(RED), 0ms), "red frame");
    context.check(writer->addFrame(solidFrame(BLUE), 100ms), "blue frame");
    context.check(writer->finish(300ms), "finish");
    writer.reset();

    const auto player = GifPlayer::open(file.path(), FRAME_WIDTH / 2, FRAME_HEIGHT / 2);
    context.check(player != nullptr, "the player opens the GIF");

    if (!player) {
        return;
    }

    context.check(player->frameCount() == 2, "two frames");
    const std::optional<GifFrame> first = waitForFrame(*player);
    const std::optional<GifFrame> second = waitForFrame(*player);
    const std::optional<GifFrame> again = waitForFrame(*player);
    context.check(isColor(first, RED) && first->delay == 100ms, "red first, for its own time");
    context.check(isColor(second, BLUE) && second->delay == 200ms, "then blue");
    context.check(isColor(again, RED), "and back to the start");
    context.check(first && first->image.width() == FRAME_WIDTH / 2 && first->image.height() == FRAME_HEIGHT / 2,
                  "frames come at the size asked for");
}

void playerRefusesWhatIsNotAGif(TestContext& context)
{
    const ComScope com(COINIT_MULTITHREADED);
    context.check(GifPlayer::open(L"Z:/captura-does-not-exist.gif", 10, 10) == nullptr, "missing file");
}

}

TestList gifTests()
{
    return {
        {"repeated frames become one longer frame", repeatedFramesBecomeOneLongerFrame},
        {"rounding never adds up", roundingNeverAddsUp},
        {"small quality limits the colors", smallQualityLimitsTheColors},
        {"nothing recorded is not a GIF", nothingRecordedIsNotAGif},
        {"player loops through the frames", playerLoopsThroughTheFrames},
        {"player refuses what is not a GIF", playerRefusesWhatIsNotAGif},
    };
}
