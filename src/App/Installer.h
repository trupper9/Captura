#ifndef CAPTURA_INSTALLER_H
#define CAPTURA_INSTALLER_H

// First thing in wWinMain: handles the Velopack installer hooks (install, update, uninstall). When
// Setup.exe or the uninstaller starts the app for one of them, the process does its job and ends inside
// this call. In a normal start it returns at once.
void runInstallerHooks();

#endif
