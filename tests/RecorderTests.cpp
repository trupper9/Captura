#include <chrono>
#include <filesystem>
#include <memory>
#include <string>

#include <windows.h>

#include "MessageOwnership.h"
#include "ScreenRecorder.h"
#include "Tests.h"

using namespace std::chrono_literals;

namespace {

constexpr UINT RECORDING_FINISHED = WM_APP + 1;
constexpr LONG AREA_SIZE = 32;
constexpr int FRAMES_PER_SECOND = 20;
constexpr int HALF_SCALE = 50;
constexpr int MAX_FULL_SCALE = 100;
constexpr auto RECORDING_TIME = 400ms;
constexpr auto WAIT_LIMIT = 10s;
constexpr DWORD POLL_INTERVAL_MS = 10;
// The clock of a busy CI machine may lag: the duration only has to be in the right range.
constexpr auto SHORTEST_DURATION = 300ms;
constexpr auto LONGEST_DURATION = 1500ms;

// A message-only window that only receives the result of the recording.
class ResultWindow {
public:
    ResultWindow()
        : m_window(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr))
    {
    }

    ~ResultWindow() { DestroyWindow(m_window); }

    ResultWindow(const ResultWindow&) = delete;
    ResultWindow& operator=(const ResultWindow&) = delete;

    HWND handle() const { return m_window; }

    std::unique_ptr<RecordingResult> waitForResult() const
    {
        const auto limit = std::chrono::steady_clock::now() + WAIT_LIMIT;
        MSG message{};

        while (std::chrono::steady_clock::now() < limit) {
            if (PeekMessageW(&message, m_window, RECORDING_FINISHED, RECORDING_FINISHED, PM_REMOVE)) {
                return takeOwned<RecordingResult>(message.lParam);
            }

            Sleep(POLL_INTERVAL_MS);
        }

        return nullptr;
    }

private:
    HWND m_window{};
};

std::wstring temporaryGif(const wchar_t* name)
{
    const std::wstring path = (std::filesystem::temp_directory_path() / name).wstring();
    std::error_code error;
    std::filesystem::remove(path, error);

    return path;
}

void recordingWritesAGifInRealTime(TestContext& context)
{
    const ResultWindow window;
    RecordingOptions options;
    options.area = RECT{0, 0, AREA_SIZE, AREA_SIZE};
    options.path = temporaryGif(L"captura-test-recording.gif");
    options.framesPerSecond = FRAMES_PER_SECOND;
    options.scalePercent = HALF_SCALE;
    options.showsCursor = true;
    options.maxDuration = 30s;

    {
        ScreenRecorder recorder(options, window.handle(), RECORDING_FINISHED);
        Sleep(static_cast<DWORD>(std::chrono::milliseconds(RECORDING_TIME).count()));
        recorder.stop();
    }

    const std::unique_ptr<RecordingResult> result = window.waitForResult();
    context.check(result != nullptr, "the result arrives");

    if (!result) {
        return;
    }

    context.check(result->isSaved, "the GIF is saved");
    context.check(result->frames >= 1, "at least one frame");
    const bool isInRange = result->duration >= SHORTEST_DURATION && result->duration <= LONGEST_DURATION;
    context.check(isInRange, "the duration follows the clock");
    context.check(result->poster.width() == AREA_SIZE / 2, "the scale shrinks the frames");
    context.check(std::filesystem::file_size(result->path) > 0, "the file has content");

    std::error_code error;
    std::filesystem::remove(result->path, error);
}

void recordingStopsAtTheMaximumLength(TestContext& context)
{
    const ResultWindow window;
    RecordingOptions options;
    options.area = RECT{0, 0, AREA_SIZE, AREA_SIZE};
    options.path = temporaryGif(L"captura-test-limit.gif");
    options.framesPerSecond = FRAMES_PER_SECOND;
    options.scalePercent = MAX_FULL_SCALE;
    options.maxDuration = 1s;

    // Nobody calls stop(): the limit ends it.
    const ScreenRecorder recorder(options, window.handle(), RECORDING_FINISHED);
    const std::unique_ptr<RecordingResult> result = window.waitForResult();
    context.check(result != nullptr, "the result arrives by itself");

    if (!result) {
        return;
    }

    context.check(result->duration <= 1s, "it never passes the limit");
    context.check(result->isSaved, "the GIF is saved");

    std::error_code error;
    std::filesystem::remove(result->path, error);
}

}

TestList recorderTests()
{
    return {
        {"recording writes a GIF in real time", recordingWritesAGifInRealTime},
        {"recording stops at the maximum length", recordingStopsAtTheMaximumLength},
    };
}
