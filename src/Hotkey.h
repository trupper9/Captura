#ifndef CAPTURA_HOTKEY_H
#define CAPTURA_HOTKEY_H

#include <string>

#include <windows.h>

// The Windows hotkey control uses HOTKEYF_*, RegisterHotKey uses MOD_*.
BYTE toHotkeyControlFlags(UINT modifiers);
UINT fromHotkeyControlFlags(BYTE flags);

// Readable text, for example "Ctrl + Alt + S". Empty when there is no key.
std::wstring describeHotkey(UINT modifiers, UINT key);

#endif
