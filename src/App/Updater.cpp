#include "Updater.h"

#include <algorithm>
#include <exception>
#include <string_view>
#include <vector>

#include <windows.h>

#pragma warning(push, 0)
#include "Velopack.hpp"
#pragma warning(pop)

namespace {

constexpr const char* REPOSITORY_URL = "https://github.com/trupper9/Captura";
// To test updates without GitHub: points to a folder (or URL) with the vpk releases.
constexpr const wchar_t* SOURCE_OVERRIDE_VARIABLE = L"CAPTURA_UPDATE_SOURCE";
constexpr std::size_t MAX_PATH_LENGTH = 32768;
constexpr std::size_t MAX_PERCENT = 100;

std::string toUtf8(std::wstring_view text)
{
    const auto size = static_cast<int>(text.size());
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), size, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), size, result.data(), length, nullptr, nullptr);

    return result;
}

std::wstring fromUtf8(std::string_view text)
{
    const auto size = static_cast<int>(text.size());
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), size, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), size, result.data(), length);

    return result;
}

std::wstring sourceOverride()
{
    std::vector<wchar_t> buffer(MAX_PATH_LENGTH);
    const DWORD length = GetEnvironmentVariableW(SOURCE_OVERRIDE_VARIABLE, buffer.data(),
                                                 static_cast<DWORD>(buffer.size()));

    if (length == 0 || length >= buffer.size()) {
        return std::wstring();
    }

    return std::wstring(buffer.data(), length);
}

// Throws (a Velopack exception) when the app was not installed by Setup.exe.
std::unique_ptr<Velopack::UpdateManager> createManager()
{
    const std::wstring local = sourceOverride();

    if (!local.empty()) {
        return std::make_unique<Velopack::UpdateManager>(toUtf8(local));
    }

    auto source = std::make_unique<Velopack::GithubSource>(REPOSITORY_URL, "", false);

    return std::make_unique<Velopack::UpdateManager>(std::move(source));
}

std::wstring describe(const std::exception& error)
{
    return fromUtf8(error.what());
}

void reportProgress(void* userData, std::size_t percent)
{
    const auto* progress = static_cast<const std::function<void(int)>*>(userData);
    (*progress)(static_cast<int>(std::min(percent, MAX_PERCENT)));
}

}

struct Updater::State {
    std::optional<Velopack::UpdateInfo> pending;
};

Updater::Updater() : m_state(std::make_unique<State>())
{
}

Updater::~Updater() = default;

bool Updater::isInstalled() const
{
    try {
        createManager();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::wstring Updater::currentVersion() const
{
    try {
        return fromUtf8(createManager()->GetCurrentVersion());
    } catch (const std::exception&) {
        return appVersion();
    }
}

std::optional<UpdateOffer> Updater::check(std::wstring& error)
{
    const std::scoped_lock lock{m_mutex};

    try {
        m_state->pending = createManager()->CheckForUpdates();

        if (!m_state->pending) {
            return std::nullopt;
        }

        const Velopack::VelopackAsset& release = m_state->pending->TargetFullRelease;

        return UpdateOffer{fromUtf8(release.Version), fromUtf8(release.NotesMarkdown)};
    } catch (const std::exception& exception) {
        error = describe(exception);
        return std::nullopt;
    }
}

bool Updater::download(const std::function<void(int)>& progress, std::wstring& error)
{
    const std::scoped_lock lock{m_mutex};

    if (!m_state->pending) {
        error = L"nenhuma atualização pendente";
        return false;
    }

    try {
        std::function<void(int)> callback = progress;
        createManager()->DownloadUpdates(*m_state->pending, reportProgress, &callback);

        return true;
    } catch (const std::exception& exception) {
        error = describe(exception);
        return false;
    }
}

bool Updater::applyOnExit(std::wstring& error)
{
    const std::scoped_lock lock{m_mutex};

    if (!m_state->pending) {
        error = L"nenhuma atualização baixada";
        return false;
    }

    try {
        createManager()->WaitExitThenApplyUpdates(*m_state->pending, true, true, {});
        return true;
    } catch (const std::exception& exception) {
        error = describe(exception);
        return false;
    }
}

std::wstring appVersion()
{
    return fromUtf8(CAPTURA_VERSION);
}
