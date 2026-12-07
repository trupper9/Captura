#include "GifPlayer.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <utility>

#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace {

// Frames decoded ahead of the one on screen: enough to absorb a slow frame, little memory.
constexpr std::size_t FRAMES_AHEAD = 3;
constexpr long long MILLISECONDS_PER_CENTISECOND = 10;
// Browsers show frames without a usable delay for a tenth of a second; so does this player.
constexpr std::chrono::milliseconds DEFAULT_FRAME_DELAY{100};
constexpr USHORT MIN_FRAME_CENTISECONDS = 2;

std::optional<std::vector<std::uint8_t>> readFile(const std::wstring& path)
{
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        return std::nullopt;
    }

    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};

    if (bytes.empty()) {
        return std::nullopt;
    }

    return bytes;
}

std::optional<USHORT> readShort(IWICMetadataQueryReader* metadata, const wchar_t* name)
{
    PROPVARIANT value;
    PropVariantInit(&value);

    if (FAILED(metadata->GetMetadataByName(name, &value))) {
        return std::nullopt;
    }

    const bool isShort = value.vt == VT_UI2;
    const USHORT result = value.uiVal;
    PropVariantClear(&value);

    if (!isShort) {
        return std::nullopt;
    }

    return result;
}

std::chrono::milliseconds delayOf(IWICMetadataQueryReader* metadata)
{
    const std::optional<USHORT> centiseconds = readShort(metadata, L"/grctlext/Delay");

    if (!centiseconds || *centiseconds < MIN_FRAME_CENTISECONDS) {
        return DEFAULT_FRAME_DELAY;
    }

    return std::chrono::milliseconds(static_cast<long long>(*centiseconds) * MILLISECONDS_PER_CENTISECOND);
}

// Decoder over the bytes in memory; it lives on the thread that uses it.
class GifDecoder : NonCopyable {
public:
    bool open(std::vector<std::uint8_t>& bytes)
    {
        return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                          IID_PPV_ARGS(&m_factory))) &&
               SUCCEEDED(m_factory->CreateStream(&m_stream)) &&
               SUCCEEDED(m_stream->InitializeFromMemory(bytes.data(),
                                                        static_cast<DWORD>(bytes.size()))) &&
               SUCCEEDED(m_factory->CreateDecoderFromStream(m_stream.Get(), &GUID_ContainerFormatGif,
                                                            WICDecodeMetadataCacheOnDemand, &m_decoder));
    }

    int frameCount() const
    {
        UINT count = 0;

        if (FAILED(m_decoder->GetFrameCount(&count))) {
            return 0;
        }

        return static_cast<int>(count);
    }

    // The size of the whole animation, from the logical screen; the first frame when it is missing.
    bool readCanvasSize(int& width, int& height) const
    {
        ComPtr<IWICMetadataQueryReader> metadata;

        if (SUCCEEDED(m_decoder->GetMetadataQueryReader(&metadata))) {
            const std::optional<USHORT> screenWidth = readShort(metadata.Get(), L"/logscrdesc/Width");
            const std::optional<USHORT> screenHeight = readShort(metadata.Get(), L"/logscrdesc/Height");

            if (screenWidth && screenHeight && *screenWidth > 0 && *screenHeight > 0) {
                width = *screenWidth;
                height = *screenHeight;

                return true;
            }
        }

        ComPtr<IWICBitmapFrameDecode> frame;
        UINT frameWidth = 0;
        UINT frameHeight = 0;

        if (FAILED(m_decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&frameWidth, &frameHeight))) {
            return false;
        }

        width = static_cast<int>(frameWidth);
        height = static_cast<int>(frameHeight);

        return width > 0 && height > 0;
    }

    // Draws frame `index` over the canvas, at its place; transparent pixels keep what is below.
    bool paint(int index, Image& canvas, std::chrono::milliseconds& delay)
    {
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> converter;
        ComPtr<IWICMetadataQueryReader> metadata;
        UINT width = 0;
        UINT height = 0;

        const bool isDecoded =
            SUCCEEDED(m_decoder->GetFrame(static_cast<UINT>(index), &frame)) &&
            SUCCEEDED(frame->GetSize(&width, &height)) && SUCCEEDED(m_factory->CreateFormatConverter(&converter)) &&
            SUCCEEDED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone,
                                            nullptr, 0.0, WICBitmapPaletteTypeCustom)) &&
            SUCCEEDED(frame->GetMetadataQueryReader(&metadata));

        if (!isDecoded) {
            return false;
        }

        m_pixels.resize(static_cast<std::size_t>(width) * height);
        const UINT stride = width * static_cast<UINT>(sizeof(std::uint32_t));
        const UINT size = stride * height;

        if (FAILED(converter->CopyPixels(nullptr, stride, size, reinterpretAsBytes(m_pixels)))) {
            return false;
        }

        const int left = readShort(metadata.Get(), L"/imgdesc/Left").value_or(0);
        const int top = readShort(metadata.Get(), L"/imgdesc/Top").value_or(0);
        paste(canvas, static_cast<int>(width), static_cast<int>(height), left, top);
        delay = delayOf(metadata.Get());

        return true;
    }

    // Shrinks (or stretches) the canvas into the output, with a high quality filter.
    bool scale(Image& canvas, Image& output) const
    {
        ComPtr<IWICBitmap> bitmap;
        ComPtr<IWICBitmapScaler> scaler;
        const auto stride = static_cast<UINT>(canvas.strideBytes());

        return SUCCEEDED(m_factory->CreateBitmapFromMemory(
                   static_cast<UINT>(canvas.width()), static_cast<UINT>(canvas.height()),
                   GUID_WICPixelFormat32bppBGRA, stride, static_cast<UINT>(canvas.sizeBytes()),
                   reinterpretAsBytes(canvas), &bitmap)) &&
               SUCCEEDED(m_factory->CreateBitmapScaler(&scaler)) &&
               SUCCEEDED(scaler->Initialize(bitmap.Get(), static_cast<UINT>(output.width()),
                                            static_cast<UINT>(output.height()),
                                            WICBitmapInterpolationModeHighQualityCubic)) &&
               SUCCEEDED(scaler->CopyPixels(nullptr, static_cast<UINT>(output.strideBytes()),
                                            static_cast<UINT>(output.sizeBytes()), reinterpretAsBytes(output)));
    }

private:
    static BYTE* reinterpretAsBytes(std::vector<std::uint32_t>& pixels)
    {
        return static_cast<BYTE*>(static_cast<void*>(pixels.data()));
    }

    static BYTE* reinterpretAsBytes(Image& image) { return static_cast<BYTE*>(static_cast<void*>(image.pixels())); }

    void paste(Image& canvas, int width, int height, int left, int top) const
    {
        const int right = std::min(canvas.width(), left + width);
        const int bottom = std::min(canvas.height(), top + height);

        for (int y = top; y < bottom; ++y) {
            const std::uint32_t* source = m_pixels.data() + static_cast<std::size_t>(y - top) * width;
            std::uint32_t* target = canvas.row(y);

            for (int x = left; x < right; ++x) {
                const std::uint32_t pixel = source[x - left];

                if ((pixel >> 24) != 0) {
                    target[x] = pixel;
                }
            }
        }
    }

    ComPtr<IWICImagingFactory> m_factory;
    ComPtr<IWICStream> m_stream;
    ComPtr<IWICBitmapDecoder> m_decoder;
    std::vector<std::uint32_t> m_pixels;
};

}

std::unique_ptr<GifPlayer> GifPlayer::open(const std::wstring& path, int width, int height)
{
    if (width <= 0 || height <= 0) {
        return nullptr;
    }

    std::optional<std::vector<std::uint8_t>> bytes = readFile(path);

    if (!bytes) {
        return nullptr;
    }

    const ComScope com(COINIT_MULTITHREADED);
    GifDecoder decoder;

    if (!decoder.open(*bytes)) {
        return nullptr;
    }

    const int frameCount = decoder.frameCount();

    if (frameCount <= 0) {
        return nullptr;
    }

    return std::make_unique<GifPlayer>(ConstructionKey{}, std::move(*bytes), frameCount, width, height);
}

GifPlayer::GifPlayer(ConstructionKey, std::vector<std::uint8_t> bytes, int frameCount, int width, int height)
    : m_bytes(std::move(bytes)), m_frameCount(frameCount), m_width(width), m_height(height)
{
    m_decoder = std::jthread([this](const std::stop_token& stopToken) { run(stopToken); });
}

GifPlayer::~GifPlayer() = default;

std::optional<GifFrame> GifPlayer::takeFrame()
{
    std::optional<GifFrame> frame;

    {
        const std::scoped_lock lock(m_mutex);

        if (m_ready.empty()) {
            return std::nullopt;
        }

        frame = std::move(m_ready.front());
        m_ready.pop_front();
    }

    m_frameTaken.notify_one();

    return frame;
}

bool GifPlayer::waitForRoom(const std::stop_token& stopToken)
{
    std::unique_lock lock(m_mutex);
    return m_frameTaken.wait(lock, stopToken, [this] { return m_ready.size() < FRAMES_AHEAD; });
}

void GifPlayer::run(const std::stop_token& stopToken)
{
    const ComScope com(COINIT_MULTITHREADED);
    GifDecoder decoder;
    int canvasWidth = 0;
    int canvasHeight = 0;

    if (!decoder.open(m_bytes) || !decoder.readCanvasSize(canvasWidth, canvasHeight)) {
        return;
    }

    Image canvas = Image::create(canvasWidth, canvasHeight);

    if (canvas.empty()) {
        return;
    }

    for (int index = 0; !stopToken.stop_requested(); index = (index + 1) % m_frameCount) {
        // Every loop starts again from an empty canvas, as the first time.
        if (index == 0) {
            std::fill_n(canvas.pixels(), canvas.sizeBytes() / sizeof(std::uint32_t), 0u);
        }

        GifFrame frame;
        frame.image = Image::create(m_width, m_height);

        if (frame.image.empty() || !decoder.paint(index, canvas, frame.delay) ||
            !decoder.scale(canvas, frame.image)) {
            return;
        }

        if (!waitForRoom(stopToken)) {
            return;
        }

        const std::scoped_lock lock(m_mutex);
        m_ready.push_back(std::move(frame));
    }
}
