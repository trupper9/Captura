#ifndef CAPTURA_FOLDER_PICKER_H
#define CAPTURA_FOLDER_PICKER_H

#include <optional>
#include <string>

#include <windows.h>

// The Windows folder picker, starting at `start`. Returns nothing when the user cancels.
[[nodiscard]] std::optional<std::wstring> pickFolder(HWND owner, const std::wstring& start);

#endif
