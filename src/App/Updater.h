#ifndef CAPTURA_UPDATER_H
#define CAPTURA_UPDATER_H

#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "Win32Handles.h"

struct UpdateOffer {
    std::wstring version;
    std::wstring notes;  // release notes in markdown
};

// Updates through Velopack, from the GitHub releases. Only works in the copy installed by Setup.exe;
// in a development build isInstalled() is false and nothing is tried.
// check, download and applyOnExit block (network and disk): call them off the UI thread.
class Updater : NonCopyable {
public:
    Updater();
    ~Updater();

    [[nodiscard]] bool isInstalled() const;
    [[nodiscard]] std::wstring currentVersion() const;

    [[nodiscard]] std::optional<UpdateOffer> check(std::wstring& error);
    [[nodiscard]] bool download(const std::function<void(int percent)>& progress, std::wstring& error);
    // Schedules the swap to the new version for when the app exits, then starts it again. After this
    // the caller has to exit the app (Velopack waits up to 60 s).
    [[nodiscard]] bool applyOnExit(std::wstring& error);

private:
    struct State;
    std::unique_ptr<State> m_state;
    mutable std::mutex m_mutex;
};

// Version of this build ("0.0.0" outside a release).
[[nodiscard]] std::wstring appVersion();

#endif
