#include "ScreenRecorder.h"

#include <algorithm>
#include <utility>

#include "MessageOwnership.h"
#include "Win32Handles.h"

namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

// About 4 s of frames at 30 per second: more than that means encoding cannot keep up.
constexpr std::size_t MAX_QUEUED_FRAMES = 120;
constexpr int FULL_SCALE_PERCENT = 100;
constexpr LONGLONG HUNDRED_NANOSECONDS_PER_MILLISECOND = 10'000;

LONG widthOf(const RECT& area)
{
    return area.right - area.left;
}

LONG heightOf(const RECT& area)
{
    return area.bottom - area.top;
}

int scaled(LONG size, int percent)
{
    return std::max(1, MulDiv(static_cast<int>(size), percent, FULL_SCALE_PERCENT));
}

// Sleeps until a moment with ~1 ms precision; a plain Sleep rounds to the 15.6 ms system tick, which would
// make 30 frames per second uneven.
class FramePacer : NonCopyable {
public:
    FramePacer()
        : m_timer(CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS))
    {
    }

    void waitUntil(Clock::time_point moment) const
    {
        const auto remaining = std::chrono::duration_cast<milliseconds>(moment - Clock::now());

        if (remaining.count() <= 0) {
            return;
        }

        if (!m_timer) {
            Sleep(static_cast<DWORD>(remaining.count()));
            return;
        }

        // Negative means relative, in units of 100 ns.
        LARGE_INTEGER due{};
        due.QuadPart = -remaining.count() * HUNDRED_NANOSECONDS_PER_MILLISECOND;
        SetWaitableTimer(m_timer.get(), &due, 0, nullptr, nullptr, FALSE);
        WaitForSingleObject(m_timer.get(), INFINITE);
    }

private:
    UniqueKernelHandle m_timer;
};

// Copies the area of the screen into a new image, with the mouse pointer drawn on it when asked.
class FrameGrabber : NonCopyable {
public:
    FrameGrabber(const RECT& area, int scalePercent, bool showsCursor)
        : m_area(area), m_scalePercent(scalePercent), m_showsCursor(showsCursor)
    {
    }

    Image grab() const
    {
        Image full = Image::create(widthOf(m_area), heightOf(m_area));

        if (full.empty()) {
            return full;
        }

        {
            const MemoryCanvas canvas(full.bitmap());
            BitBlt(canvas.get(), 0, 0, full.width(), full.height(), m_screen.get(), m_area.left, m_area.top,
                   SRCCOPY | CAPTUREBLT);

            if (m_showsCursor) {
                drawCursor(canvas.get());
            }
        }

        GdiFlush();

        if (m_scalePercent >= FULL_SCALE_PERCENT) {
            return full;
        }

        return shrink(full);
    }

private:
    void drawCursor(HDC canvas) const
    {
        CURSORINFO cursor{};
        cursor.cbSize = sizeof(cursor);

        if (!GetCursorInfo(&cursor) || (cursor.flags & CURSOR_SHOWING) == 0) {
            return;
        }

        ICONINFO icon{};

        if (!GetIconInfo(cursor.hCursor, &icon)) {
            return;
        }

        // GetIconInfo hands over copies of the cursor bitmaps: they are freed here.
        const UniqueBitmap mask(icon.hbmMask);
        const UniqueBitmap color(icon.hbmColor);
        const int x = cursor.ptScreenPos.x - static_cast<int>(icon.xHotspot) - m_area.left;
        const int y = cursor.ptScreenPos.y - static_cast<int>(icon.yHotspot) - m_area.top;
        DrawIconEx(canvas, x, y, cursor.hCursor, 0, 0, 0, nullptr, DI_NORMAL);
    }

    Image shrink(const Image& full) const
    {
        Image reduced = Image::create(scaled(full.width(), m_scalePercent), scaled(full.height(), m_scalePercent));

        if (reduced.empty()) {
            return reduced;
        }

        {
            const MemoryCanvas from(full.bitmap());
            const MemoryCanvas to(reduced.bitmap());
            SetStretchBltMode(to.get(), HALFTONE);
            SetBrushOrgEx(to.get(), 0, 0, nullptr);
            StretchBlt(to.get(), 0, 0, reduced.width(), reduced.height(), from.get(), 0, 0, full.width(), full.height(),
                       SRCCOPY);
        }

        GdiFlush();

        return reduced;
    }

    RECT m_area{};
    int m_scalePercent{};
    bool m_showsCursor{};
    ScreenDc m_screen;
};

}

ScreenRecorder::ScreenRecorder(RecordingOptions options, HWND notifyWindow, UINT finishedMessage)
    : m_options(std::move(options)), m_notifyWindow(notifyWindow), m_finishedMessage(finishedMessage),
      m_start(Clock::now())
{
    m_encoder = std::jthread([this] { encode(); });
    m_capturer = std::jthread([this](const std::stop_token& stopToken) { capture(stopToken); });
}

ScreenRecorder::~ScreenRecorder() = default;

void ScreenRecorder::stop()
{
    m_capturer.request_stop();
}

milliseconds ScreenRecorder::elapsed() const
{
    return milliseconds(m_elapsedMilliseconds.load());
}

void ScreenRecorder::capture(const std::stop_token& stopToken)
{
    const FrameGrabber grabber(m_options.area, m_options.scalePercent, m_options.showsCursor);
    const FramePacer pacer;
    const auto interval = std::chrono::duration<double>(1.0 / m_options.framesPerSecond);
    const auto limit = std::chrono::duration_cast<milliseconds>(m_options.maxDuration);

    for (long long frame = 0; !stopToken.stop_requested(); ++frame) {
        const auto moment = m_start + std::chrono::duration_cast<Clock::duration>(interval * frame);

        if (moment - m_start >= limit) {
            break;
        }

        pacer.waitUntil(moment);

        if (stopToken.stop_requested()) {
            break;
        }

        const auto time = std::chrono::duration_cast<milliseconds>(Clock::now() - m_start);
        pushFrame(CapturedFrame{grabber.grab(), time});
        m_elapsedMilliseconds.store(time.count());
    }

    finishCapture(std::min(std::chrono::duration_cast<milliseconds>(Clock::now() - m_start), limit));
}

void ScreenRecorder::pushFrame(CapturedFrame frame)
{
    if (frame.image.empty()) {
        return;
    }

    {
        const std::scoped_lock lock{m_mutex};

        if (m_frames.size() >= MAX_QUEUED_FRAMES) {
            return;
        }

        m_frames.push_back(std::move(frame));
    }

    m_frameAdded.notify_one();
}

void ScreenRecorder::finishCapture(milliseconds endTime)
{
    {
        const std::scoped_lock lock{m_mutex};
        m_endTime = endTime;
        m_isCaptureDone = true;
    }

    m_frameAdded.notify_one();
}

// Returns false once the capture is done and every frame was taken.
bool ScreenRecorder::waitForFrame(CapturedFrame& frame)
{
    std::unique_lock lock{m_mutex};
    m_frameAdded.wait(lock, [this] { return !m_frames.empty() || m_isCaptureDone; });

    if (m_frames.empty()) {
        return false;
    }

    frame = std::move(m_frames.front());
    m_frames.pop_front();

    return true;
}

void ScreenRecorder::encode()
{
    const ComScope com(COINIT_MULTITHREADED);
    auto writer = GifWriter::create(m_options.path, m_options.gif);
    RecordingResult result;
    result.path = m_options.path;
    CapturedFrame frame;

    // Frames are always taken from the queue, even when the file failed, so the capture never blocks.
    while (waitForFrame(frame)) {
        const bool isWritten = writer && writer->addFrame(frame.image, frame.time);

        if (writer && !isWritten) {
            writer.reset();
        }

        if (result.poster.empty()) {
            result.poster = std::move(frame.image);
        }
    }

    result.duration = m_endTime;
    result.isSaved = writer && writer->finish(m_endTime);

    if (writer) {
        result.frames = writer->writtenFrames();
    }

    // The file is complete only once the writer lets go of it.
    writer.reset();

    if (!result.isSaved) {
        DeleteFileW(m_options.path.c_str());
    }

    report(std::move(result));
}

// The window may already be gone when the app is closing; postOwned then frees the result.
void ScreenRecorder::report(RecordingResult result)
{
    postOwned(m_notifyWindow, m_finishedMessage, std::make_unique<RecordingResult>(std::move(result)));
}
