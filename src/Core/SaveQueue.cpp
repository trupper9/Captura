#include "SaveQueue.h"

#include <utility>

#include "ImageFile.h"
#include "MessageOwnership.h"
#include "Paths.h"

void SaveQueue::start(HWND notifyWindow, UINT savedMessage)
{
    m_notifyWindow = notifyWindow;
    m_savedMessage = savedMessage;
    m_worker = std::jthread([this](const std::stop_token& stopToken) { run(stopToken); });
}

void SaveQueue::push(SaveJob job)
{
    {
        const std::scoped_lock lock{m_mutex};
        m_jobs.push_back(std::move(job));
    }

    m_jobAdded.notify_one();
}

void SaveQueue::run(const std::stop_token& stopToken)
{
    const ComScope com(COINIT_MULTITHREADED);

    for (std::optional<SaveJob> job = waitForJob(stopToken); job; job = waitForJob(stopToken)) {
        save(*job);
    }
}

// Returns nothing only when a stop was requested and the queue is empty.
std::optional<SaveJob> SaveQueue::waitForJob(const std::stop_token& stopToken)
{
    std::unique_lock lock{m_mutex};
    m_jobAdded.wait(lock, stopToken, [this] { return !m_jobs.empty(); });

    if (m_jobs.empty()) {
        return std::nullopt;
    }

    SaveJob job = std::move(m_jobs.front());
    m_jobs.pop_front();

    return job;
}

void SaveQueue::save(const SaveJob& job) const
{
    auto file = std::make_unique<SavedFile>();
    file->captureId = job.captureId;
    file->path = joinPath(job.folder, buildCaptureFileName(L".png"));
    file->isSaved = ensureFolder(job.folder) && savePng(*job.image, file->path);
    postOwned(m_notifyWindow, m_savedMessage, std::move(file));
}
