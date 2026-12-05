#ifndef CAPTURA_SAVE_QUEUE_H
#define CAPTURA_SAVE_QUEUE_H

#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>

#include "Image.h"

struct SaveJob {
    std::shared_ptr<const Image> image;
    std::wstring folder;
    WPARAM captureId{};
};

// Sent to the notify window; take it with takeOwned<SavedFile>.
struct SavedFile {
    WPARAM captureId{};
    std::wstring path;
    bool isSaved{};
};

// Writes PNG files on a worker thread, in order. On destruction it finishes the files still queued,
// so closing the app never leaves a half-written capture.
class SaveQueue : NonCopyable {
public:
    SaveQueue() = default;
    ~SaveQueue() = default;

    void start(HWND notifyWindow, UINT savedMessage);
    void push(SaveJob job);

private:
    void run(const std::stop_token& stopToken);
    std::optional<SaveJob> waitForJob(const std::stop_token& stopToken);
    void save(const SaveJob& job) const;

    std::mutex m_mutex;
    std::condition_variable_any m_jobAdded;
    std::deque<SaveJob> m_jobs;
    HWND m_notifyWindow{};
    UINT m_savedMessage{};
    // Declared last: it stops and joins before the members it uses are destroyed.
    std::jthread m_worker;
};

#endif
