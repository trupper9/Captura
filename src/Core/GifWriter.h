#ifndef CAPTURA_GIF_WRITER_H
#define CAPTURA_GIF_WRITER_H

#include <chrono>
#include <memory>
#include <string>

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include "Image.h"

enum class GifQuality {
    Maximum,   // 256 colors chosen for each frame, with error diffusion dithering
    Balanced,  // 256 colors for each frame, flat colors (smaller file, no grain)
    Small,     // 64 colors for each frame, flat colors
};

struct GifOptions {
    GifQuality quality = GifQuality::Maximum;
    bool loopsForever = true;
};

// Writes an animated GIF one frame at a time with WIC. Frames carry the time they were captured, so each
// one lasts exactly until the next; a frame equal to the previous one only makes the previous one longer.
// COM must be initialized on the calling thread.
class GifWriter : NonCopyable {
    // Only create() can build one: the key type is private.
    struct ConstructionKey {
        explicit ConstructionKey() = default;
    };

public:
    explicit GifWriter(ConstructionKey key);
    ~GifWriter();

    [[nodiscard]] static std::unique_ptr<GifWriter> create(const std::wstring& path, const GifOptions& options);

    // `time` is measured from the start of the recording. Frames must keep the same size.
    [[nodiscard]] bool addFrame(const Image& frame, std::chrono::milliseconds time);
    // `endTime` is when the recording stopped: the last frame lasts until then.
    [[nodiscard]] bool finish(std::chrono::milliseconds endTime);

    int writtenFrames() const { return m_writtenFrames; }

private:
    struct IndexedFrame {
        Microsoft::WRL::ComPtr<IWICBitmapSource> pixels;
        Microsoft::WRL::ComPtr<IWICPalette> palette;
    };

    bool open(const std::wstring& path);
    bool writeLoopExtension();
    bool writePending(std::chrono::milliseconds until);
    bool encodeFrame(const Image& frame, unsigned short delayCentiseconds);
    IndexedFrame indexedFrame(const Image& frame);
    bool keepAsPending(const Image& frame, std::chrono::milliseconds time);

    GifOptions m_options;
    Microsoft::WRL::ComPtr<IWICImagingFactory> m_factory;
    Microsoft::WRL::ComPtr<IWICStream> m_stream;
    Microsoft::WRL::ComPtr<IWICBitmapEncoder> m_encoder;
    Image m_pending;
    std::chrono::milliseconds m_pendingTime{};
    long long m_writtenCentiseconds{};
    int m_writtenFrames{};
    bool m_hasPending{};
    bool m_finished{};
};

#endif
