#ifndef CAPTURA_SCREEN_RECORDER_H
#define CAPTURA_SCREEN_RECORDER_H

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>

#include <windows.h>

#include "GifWriter.h"
#include "Image.h"

struct RecordingOptions {
    RECT area{};                    // screen coordinates
    std::wstring path;              // the GIF file to write
    int framesPerSecond{};
    int scalePercent{};             // 100 keeps the size of the area
    bool showsCursor{};
    std::chrono::seconds maxDuration{};
    GifOptions gif;
};

// Sent to the notify window when the recording ends; take it with takeOwned<RecordingResult>.
struct RecordingResult {
    std::wstring path;
    bool isSaved{};
    int frames{};
    std::chrono::milliseconds duration{};
    Image poster;  // the first frame, for the thumbnail in the corner
};

// Records an area of the screen into an animated GIF. One thread captures at the chosen rate, paced by a
// high resolution timer; another encodes at the same time, so memory stays small. When encoding falls
// behind, extra frames are skipped instead of piling up: the GIF stays in real time, only less smooth.
class ScreenRecorder : NonCopyable {
public:
    ScreenRecorder(RecordingOptions options, HWND notifyWindow, UINT finishedMessage);
    // Stops and waits for the file to be finished.
    ~ScreenRecorder();

    // Asks to stop; the result arrives later as finishedMessage.
    void stop();
    [[nodiscard]] std::chrono::milliseconds elapsed() const;

private:
    struct CapturedFrame {
        Image image;
        std::chrono::milliseconds time{};
    };

    void capture(const std::stop_token& stopToken);
    void encode();
    bool waitForFrame(CapturedFrame& frame);
    void pushFrame(CapturedFrame frame);
    void finishCapture(std::chrono::milliseconds endTime);
    void report(RecordingResult result);

    RecordingOptions m_options;
    HWND m_notifyWindow{};
    UINT m_finishedMessage{};
    std::chrono::steady_clock::time_point m_start;
    std::atomic<long long> m_elapsedMilliseconds{};

    std::mutex m_mutex;
    std::condition_variable m_frameAdded;
    std::deque<CapturedFrame> m_frames;
    std::chrono::milliseconds m_endTime{};
    bool m_isCaptureDone{};

    // Declared last: they stop and join before the members they use are destroyed.
    std::jthread m_encoder;
    std::jthread m_capturer;
};

#endif
