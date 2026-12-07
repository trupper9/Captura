#ifndef CAPTURA_PATHS_H
#define CAPTURA_PATHS_H

#include <string>
#include <string_view>

#include <windows.h>
#include <shlobj.h>

[[nodiscard]] std::wstring knownFolder(REFKNOWNFOLDERID folderId);
[[nodiscard]] std::wstring joinPath(const std::wstring& folder, const std::wstring& name);
[[nodiscard]] bool ensureFolder(const std::wstring& folder);

std::wstring executablePath();
std::wstring appDataFolder();
std::wstring defaultCaptureFolder();
std::wstring temporaryCaptureFolder();
void clearTemporaryCaptures();

// Unique name with date and time, for example Captura_2026-12-04_15-30-12-123.png for L".png".
std::wstring buildCaptureFileName(std::wstring_view extension);

#endif
