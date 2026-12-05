#ifndef CAPTURA_HOTKEY_H
#define CAPTURA_HOTKEY_H

#include <string>

#include <windows.h>

// Readable text, for example "Ctrl + Alt + S" or "Win + Shift + Q". Empty when there is no key.
[[nodiscard]] std::wstring describeHotkey(UINT modifiers, UINT key);

// Ctrl, Alt, Shift and Win (either side) only complete a shortcut; they are never its main key.
[[nodiscard]] bool isModifierKey(UINT key);

// A global shortcut without a modifier would steal a key from every program, so it needs at least one.
// Function keys (F1 to F24) are the exception: nobody types them.
[[nodiscard]] bool isAcceptableShortcut(UINT modifiers, UINT key);

#endif
