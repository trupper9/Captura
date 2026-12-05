#include <windows.h>
#include <commctrl.h>

#include "App.h"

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

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    const SingleInstanceLock lock;

    if (!lock.isFirst()) {
        return 0;
    }

    const OleScope ole;

    if (!ole.ok()) {
        return 1;
    }

    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_HOTKEY_CLASS | ICC_UPDOWN_CLASS | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);

    App app(instance);

    if (!app.initialize()) {
        return 1;
    }

    return app.run();
}
