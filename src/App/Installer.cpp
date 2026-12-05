#include "Installer.h"

#include <windows.h>

#include "Paths.h"
#include "Startup.h"

#pragma warning(push, 0)
#include "Velopack.hpp"
#pragma warning(pop)

namespace {

// Uninstall hooks have no window and only a few seconds, so they only clean what the app created
// outside its folder. Settings and saved captures belong to the user and stay.
void onBeforeUninstall(void*, const char*)
{
    if (!setStartupEnabled(false)) {
        OutputDebugStringW(L"Captura: could not remove the start with Windows entry\n");
    }

    clearTemporaryCaptures();
}

}

void runInstallerHooks()
{
    Velopack::VelopackApp::Build().OnBeforeUninstall(onBeforeUninstall).Run();
}
