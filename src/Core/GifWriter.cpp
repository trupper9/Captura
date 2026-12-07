#include "GifWriter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <span>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace {

struct QualityRecipe {
    UINT colors;
    WICBitmapDitherType dither;
};

constexpr std::array<QualityRecipe, 3> QUALITY_RECIPES{{
    {256, WICBitmapDitherTypeErrorDiffusion},  // Maximum
    {256, WICBitmapDitherTypeNone},            // Balanced
    {64, WICBitmapDitherTypeNone},             // Small
}};

// GIF counts time in hundredths of a second. Browsers stretch delays under 2 to 10, so 2 is the floor.
constexpr long long MILLISECONDS_PER_CENTISECOND = 10;
constexpr long long MIN_DELAY_CENTISECONDS = 2;
constexpr long long MAX_DELAY_CENTISECONDS = std::numeric_limits<unsigned short>::max();

// NETSCAPE2.0 application extension: sub-block of 3 bytes, id 1, loop count 0 (forever).
constexpr std::array<unsigned char, 11> LOOP_APPLICATION{'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0'};
constexpr std::array<unsigned char, 5> LOOP_FOREVER_DATA{3, 1, 0, 0, 0};

const QualityRecipe& recipeFor(GifQuality quality)
{
    return QUALITY_RECIPES[static_cast<std::size_t>(quality)];
}

long long toCentiseconds(std::chrono::milliseconds time)
{
    return std::llround(static_cast<double>(time.count()) / MILLISECONDS_PER_CENTISECOND);
}

// The PROPVARIANT points at a local copy; SetMetadataByName copies it again, so it is never freed here.
bool setBytes(IWICMetadataQueryWriter* writer, const wchar_t* name, std::span<const unsigned char> bytes)
{
    std::vector<unsigned char> buffer(bytes.begin(), bytes.end());
    PROPVARIANT value{};
    value.vt = VT_UI1 | VT_VECTOR;
    value.caub.cElems = static_cast<ULONG>(buffer.size());
    value.caub.pElems = buffer.data();

    return SUCCEEDED(writer->SetMetadataByName(name, &value));
}

bool samePixels(const Image& first, const Image& second)
{
    if (first.width() != second.width() || first.height() != second.height()) {
        return false;
    }

    const std::size_t count = static_cast<std::size_t>(first.width()) * static_cast<std::size_t>(first.height());

    return std::equal(first.pixels(), first.pixels() + count, second.pixels());
}

Image copyOf(const Image& source)
{
    Image copy = Image::create(source.width(), source.height());

    if (copy.empty()) {
        return copy;
    }

    const std::size_t count = static_cast<std::size_t>(source.width()) * static_cast<std::size_t>(source.height());
    std::copy_n(source.pixels(), count, copy.pixels());

    return copy;
}

}

GifWriter::GifWriter(ConstructionKey)
{
}

std::unique_ptr<GifWriter> GifWriter::create(const std::wstring& path, const GifOptions& options)
{
    auto writer = std::make_unique<GifWriter>(ConstructionKey{});
    writer->m_options = options;

    if (!writer->open(path)) {
        return nullptr;
    }

    return writer;
}

GifWriter::~GifWriter() = default;

bool GifWriter::open(const std::wstring& path)
{
    const bool isOpen =
        SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&m_factory))) &&
        SUCCEEDED(m_factory->CreateStream(&m_stream)) &&
        SUCCEEDED(m_stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
        SUCCEEDED(m_factory->CreateEncoder(GUID_ContainerFormatGif, nullptr, &m_encoder)) &&
        SUCCEEDED(m_encoder->Initialize(m_stream.Get(), WICBitmapEncoderNoCache));

    if (!isOpen) {
        return false;
    }

    if (!m_options.loopsForever) {
        return true;
    }

    return writeLoopExtension();
}

bool GifWriter::writeLoopExtension()
{
    ComPtr<IWICMetadataQueryWriter> metadata;

    if (FAILED(m_encoder->GetMetadataQueryWriter(&metadata))) {
        return false;
    }

    return setBytes(metadata.Get(), L"/appext/Application", LOOP_APPLICATION) &&
           setBytes(metadata.Get(), L"/appext/Data", LOOP_FOREVER_DATA);
}

bool GifWriter::addFrame(const Image& frame, std::chrono::milliseconds time)
{
    if (m_finished || frame.empty()) {
        return false;
    }

    // Nothing moved on screen: the frame already waiting just lasts longer.
    if (m_hasPending && samePixels(frame, m_pending)) {
        return true;
    }

    if (m_hasPending && !writePending(time)) {
        return false;
    }

    return keepAsPending(frame, time);
}

bool GifWriter::finish(std::chrono::milliseconds endTime)
{
    if (m_finished) {
        return false;
    }

    m_finished = true;

    if (m_hasPending && !writePending(endTime)) {
        return false;
    }

    return m_writtenFrames > 0 && SUCCEEDED(m_encoder->Commit());
}

bool GifWriter::keepAsPending(const Image& frame, std::chrono::milliseconds time)
{
    m_pending = copyOf(frame);
    m_pendingTime = time;
    m_hasPending = !m_pending.empty();

    return m_hasPending;
}

// Each frame ends where the next one starts, counted from the start of the GIF: rounding never adds up.
bool GifWriter::writePending(std::chrono::milliseconds until)
{
    const long long end = toCentiseconds(until);
    const long long elapsed = end - m_writtenCentiseconds;
    const long long delay = std::clamp(elapsed, MIN_DELAY_CENTISECONDS, MAX_DELAY_CENTISECONDS);
    m_writtenCentiseconds += delay;
    m_hasPending = false;

    return encodeFrame(m_pending, static_cast<unsigned short>(delay));
}

bool GifWriter::encodeFrame(const Image& frame, unsigned short delayCentiseconds)
{
    const IndexedFrame indexed = indexedFrame(frame);
    ComPtr<IWICBitmapFrameEncode> encoder;
    ComPtr<IPropertyBag2> properties;
    ComPtr<IWICMetadataQueryWriter> metadata;
    WICPixelFormatGUID format = GUID_WICPixelFormat8bppIndexed;
    const auto width = static_cast<UINT>(frame.width());
    const auto height = static_cast<UINT>(frame.height());
    const bool isReady = indexed.pixels && SUCCEEDED(m_encoder->CreateNewFrame(&encoder, &properties)) &&
                         SUCCEEDED(encoder->Initialize(properties.Get())) &&
                         SUCCEEDED(encoder->SetSize(width, height)) &&
                         SUCCEEDED(encoder->SetPixelFormat(&format)) &&
                         SUCCEEDED(encoder->SetPalette(indexed.palette.Get())) &&
                         SUCCEEDED(encoder->GetMetadataQueryWriter(&metadata));

    if (!isReady) {
        return false;
    }

    PROPVARIANT delay{};
    delay.vt = VT_UI2;
    delay.uiVal = delayCentiseconds;

    if (FAILED(metadata->SetMetadataByName(L"/grctlext/Delay", &delay))) {
        return false;
    }

    if (FAILED(encoder->WriteSource(indexed.pixels.Get(), nullptr)) || FAILED(encoder->Commit())) {
        return false;
    }

    ++m_writtenFrames;

    return true;
}

// Each frame gets its own palette, built from its own colors: the best a GIF can show of that frame.
GifWriter::IndexedFrame GifWriter::indexedFrame(const Image& frame)
{
    const QualityRecipe& recipe = recipeFor(m_options.quality);
    ComPtr<IWICBitmap> bitmap;
    ComPtr<IWICPalette> palette;
    ComPtr<IWICFormatConverter> converter;
    const bool isConverted =
        SUCCEEDED(m_factory->CreateBitmapFromHBITMAP(frame.bitmap(), nullptr, WICBitmapIgnoreAlpha, &bitmap)) &&
        SUCCEEDED(m_factory->CreatePalette(&palette)) &&
        SUCCEEDED(palette->InitializeFromBitmap(bitmap.Get(), recipe.colors, FALSE)) &&
        SUCCEEDED(m_factory->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(bitmap.Get(), GUID_WICPixelFormat8bppIndexed, recipe.dither, palette.Get(),
                                        0.0, WICBitmapPaletteTypeCustom));

    if (!isConverted) {
        return IndexedFrame{};
    }

    return IndexedFrame{converter, palette};
}
