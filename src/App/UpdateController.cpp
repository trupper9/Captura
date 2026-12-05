#include "UpdateController.h"

#include <chrono>
#include <format>
#include <utility>

namespace {

constexpr std::chrono::seconds FIRST_CHECK_DELAY{15};
constexpr std::chrono::hours CHECK_INTERVAL{6};

using Queue = winrt::Microsoft::UI::Dispatching::DispatcherQueue;

}

UpdateController::UpdateController(UpdateCallbacks callbacks)
    : m_callbacks(std::move(callbacks)), m_updater(std::make_shared<Updater>()), m_queue(Queue::GetForCurrentThread())
{
    m_status.currentVersion = appVersion();
}

UpdateController::~UpdateController()
{
    *m_alive = false;

    if (m_timer) {
        m_timer.Stop();
    }
}

// The first check waits for the app to settle; after that the interval is hours.
void UpdateController::start(bool automatic)
{
    m_automatic = automatic;
    m_timer = m_queue.CreateTimer();
    m_timer.Interval(FIRST_CHECK_DELAY);
    m_timer.Tick([this](auto&&, auto&&) {
        m_timer.Interval(CHECK_INTERVAL);

        if (m_automatic) {
            checkNow(false);
        }
    });

    m_timer.Start();
}

void UpdateController::setAutomatic(bool automatic)
{
    m_automatic = automatic;
}

winrt::fire_and_forget UpdateController::checkNow(bool manual)
{
    if (m_status.isBusy) {
        co_return;
    }

    m_status.isBusy = true;
    publish(L"Procurando…");
    const std::weak_ptr<bool> alive = m_alive;
    const std::shared_ptr<Updater> updater = m_updater;
    const Queue queue = m_queue;

    co_await winrt::resume_background();
    CheckResult result;
    result.isInstalled = updater->isInstalled();
    result.version = appVersion();

    if (result.isInstalled) {
        result.version = updater->currentVersion();
        result.offer = updater->check(result.error);
    }

    queue.TryEnqueue([this, alive, result, manual] {
        if (alive.expired()) {
            return;
        }

        onChecked(result, manual);
    });
}

void UpdateController::onChecked(const CheckResult& result, bool manual)
{
    m_status.isBusy = false;
    m_status.currentVersion = result.version;
    m_status.availableVersion.clear();

    if (!result.isInstalled) {
        publish(L"As atualizações só funcionam na versão instalada pelo instalador.");
        return;
    }

    if (!result.error.empty()) {
        publish(std::format(L"Não foi possível procurar: {}", result.error));
        return;
    }

    if (!result.offer) {
        publish(L"Você está na versão mais recente.");
        return;
    }

    m_status.availableVersion = result.offer->version;
    publish(std::format(L"Versão {} disponível.", result.offer->version));

    // Automatic checks announce each version once; asking by hand never needs a notice.
    if (manual || m_announcedVersion == result.offer->version || !m_callbacks.found) {
        return;
    }

    m_announcedVersion = result.offer->version;
    m_callbacks.found(result.offer->version);
}

winrt::fire_and_forget UpdateController::install()
{
    if (m_status.isBusy || m_status.availableVersion.empty()) {
        co_return;
    }

    m_status.isBusy = true;
    m_status.percent = 0;
    publish(L"Baixando a atualização…");
    const std::weak_ptr<bool> alive = m_alive;
    const std::shared_ptr<Updater> updater = m_updater;
    const Queue queue = m_queue;

    co_await winrt::resume_background();
    std::wstring error;
    const auto progress = [this, alive, queue](int percent) {
        queue.TryEnqueue([this, alive, percent] {
            if (alive.expired()) {
                return;
            }

            onProgress(percent);
        });
    };

    const bool isReady = updater->download(progress, error) && updater->applyOnExit(error);

    queue.TryEnqueue([this, alive, isReady, error] {
        if (alive.expired()) {
            return;
        }

        onInstalled(isReady, error);
    });
}

void UpdateController::onProgress(int percent)
{
    m_status.percent = percent;
    publish(std::format(L"Baixando a atualização… {}%", percent));
}

void UpdateController::onInstalled(bool isReady, const std::wstring& error)
{
    m_status.isBusy = false;
    m_status.percent = -1;

    if (!isReady) {
        publish(std::format(L"A atualização falhou: {}", error));
        return;
    }

    publish(L"Reiniciando na versão nova…");

    if (m_callbacks.readyToRestart) {
        m_callbacks.readyToRestart();
    }
}

void UpdateController::publish(std::wstring message)
{
    m_status.message = std::move(message);

    if (m_callbacks.changed) {
        m_callbacks.changed(m_status);
    }
}
