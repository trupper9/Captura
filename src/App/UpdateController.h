#ifndef CAPTURA_UPDATE_CONTROLLER_H
#define CAPTURA_UPDATE_CONTROLLER_H

#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "Updater.h"
#include "WinRt.h"

// What the settings window shows about updates.
struct UpdateStatus {
    std::wstring currentVersion;
    std::wstring message;
    std::wstring availableVersion;  // empty when there is nothing to install
    bool isBusy{};
    int percent{-1};                // download progress; -1 when there is none
};

struct UpdateCallbacks {
    std::function<void(const UpdateStatus& status)> changed;
    // A version was found by an automatic check, once per version (the tray shows a notice).
    std::function<void(const std::wstring& version)> found;
    // The new version is downloaded and scheduled: the app has to exit now, Velopack restarts it.
    std::function<void()> readyToRestart;
};

// Looks for new versions 15 s after start and every 6 h (when automatic checks are on), downloads them
// and restarts into them. The network work runs on the thread pool; results come back on the UI thread.
class UpdateController : NonCopyable {
public:
    explicit UpdateController(UpdateCallbacks callbacks);
    ~UpdateController();

    void start(bool automatic);
    void setAutomatic(bool automatic);
    winrt::fire_and_forget checkNow(bool manual);
    winrt::fire_and_forget install();
    const UpdateStatus& status() const { return m_status; }

private:
    struct CheckResult {
        bool isInstalled{};
        std::wstring version;
        std::wstring error;
        std::optional<UpdateOffer> offer;
    };

    void onChecked(const CheckResult& result, bool manual);
    void onProgress(int percent);
    void onInstalled(bool isReady, const std::wstring& error);
    void publish(std::wstring message);

    UpdateCallbacks m_callbacks;
    std::shared_ptr<Updater> m_updater;
    winrt::Microsoft::UI::Dispatching::DispatcherQueue m_queue{nullptr};
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{nullptr};
    UpdateStatus m_status;
    std::wstring m_announcedVersion;
    // Background work checks it before touching the controller, which may be gone by then.
    std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);
    bool m_automatic{true};
};

#endif
