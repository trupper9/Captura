#include "App.h"
#include "Installer.h"
#include "Win32Handles.h"
#include "WinRt.h"
#include "XamlApp.h"

namespace {

constexpr const wchar_t* SINGLE_INSTANCE_MUTEX = L"Local\\Captura.SingleInstance";

class SingleInstanceLock : NonCopyable {
public:
    SingleInstanceLock()
        : m_mutex(CreateMutexW(nullptr, FALSE, SINGLE_INSTANCE_MUTEX)),
          m_isFirst(m_mutex && GetLastError() != ERROR_ALREADY_EXISTS)
    {
    }

    bool isFirst() const { return m_isFirst; }

private:
    UniqueKernelHandle m_mutex;
    bool m_isFirst{};
};

// Opening Captura again (from the Start menu, for example) shows the settings of the running copy.
void showRunningInstance()
{
    const HWND running = FindWindowW(APP_WINDOW_CLASS, nullptr);

    if (running == nullptr) {
        return;
    }

    // This process got the user's click, so it may hand the foreground to the running copy.
    DWORD processId{};
    GetWindowThreadProcessId(running, &processId);
    AllowSetForegroundWindow(processId);
    PostMessageW(running, RegisterWindowMessageW(SHOW_SETTINGS_MESSAGE), 0, 0);
}

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    // Takes the current folder out of the DLL search: a DLL planted there is never loaded.
    SetDllDirectoryW(L"");
    // Setup.exe and the uninstaller start the app with their own arguments: handled here, then it ends.
    runInstallerHooks();
    const SingleInstanceLock lock;

    if (!lock.isFirst()) {
        showRunningInstance();
        return 0;
    }

    // Drag and drop needs OLE; WinUI needs the same single-threaded apartment.
    const OleScope ole;

    if (!ole.ok()) {
        return 1;
    }

    winrt::init_apartment(winrt::apartment_type::single_threaded);
    winrt::Microsoft::UI::Xaml::Application::Start([](auto&&) { winrt::make<XamlApp>(); });

    return 0;
}
