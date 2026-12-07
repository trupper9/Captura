#ifndef CAPTURA_GIF_PLAYER_H
#define CAPTURA_GIF_PLAYER_H

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include <windows.h>

#include "Image.h"
#include "Win32Handles.h"

struct GifFrame {
    Image image;                       // already scaled to the size asked for
    std::chrono::milliseconds delay{};  // how long it stays on screen
};

// Plays an animated GIF frame after frame, forever. The file is read into memory first, so it can be
// moved or deleted meanwhile. A background thread decodes, composes and scales a few frames ahead, so
// the thread that shows them only copies small images.
class GifPlayer : NonCopyable {
public:
    // Nothing when the file is not a GIF or has no frames.
    [[nodiscard]] static std::unique_ptr<GifPlayer> open(const std::wstring& path, int width, int height);
    ~GifPlayer();

    int frameCount() const { return m_frameCount; }

    // The next frame, or nothing when the decoder has not caught up yet.
    [[nodiscard]] std::optional<GifFrame> takeFrame();

private:
    struct ConstructionKey {};

public:
    GifPlayer(ConstructionKey key, std::vector<std::uint8_t> bytes, int frameCount, int width, int height);

private:
    void run(const std::stop_token& stopToken);
    bool waitForRoom(const std::stop_token& stopToken);

    std::vector<std::uint8_t> m_bytes;
    int m_frameCount{};
    int m_width{};
    int m_height{};

    std::mutex m_mutex;
    std::condition_variable_any m_frameTaken;
    std::deque<GifFrame> m_ready;

    // Declared last: it stops and joins before the members it uses are destroyed.
    std::jthread m_decoder;
};

#endif
