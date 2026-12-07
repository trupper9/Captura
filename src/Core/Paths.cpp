#include "Paths.h"

#include <filesystem>
#include <format>
#include <system_error>

namespace {

constexpr const wchar_t* APP_FOLDER_NAME = L"Captura";
constexpr DWORD LONG_PATH_LENGTH = 32768;

}

std::wstring knownFolder(REFKNOWNFOLDERID folderId)
{
    PWSTR path = nullptr;

    if (FAILED(SHGetKnownFolderPath(folderId, KF_FLAG_DEFAULT, nullptr, &path))) {
        CoTaskMemFree(path);
        return std::wstring();
    }

    std::wstring result(path);
    CoTaskMemFree(path);

    return result;
}

std::wstring joinPath(const std::wstring& folder, const std::wstring& name)
{
    return (std::filesystem::path(folder) / name).wstring();
}

bool ensureFolder(const std::wstring& folder)
{
    std::error_code error;
    std::filesystem::create_directories(folder, error);

    return std::filesystem::is_directory(folder, error);
}

std::wstring executablePath()
{
    std::wstring path(LONG_PATH_LENGTH, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), LONG_PATH_LENGTH);
    path.resize(length);

    return path;
}

std::wstring appDataFolder()
{
    return joinPath(knownFolder(FOLDERID_RoamingAppData), APP_FOLDER_NAME);
}

std::wstring defaultCaptureFolder()
{
    return joinPath(knownFolder(FOLDERID_Pictures), APP_FOLDER_NAME);
}

std::wstring temporaryCaptureFolder()
{
    // The overload without error_code throws, which would end the app at startup.
    std::error_code error;
    const std::filesystem::path temporary = std::filesystem::temp_directory_path(error);

    if (error) {
        return joinPath(appDataFolder(), L"Temp");
    }

    return (temporary / APP_FOLDER_NAME).wstring();
}

void clearTemporaryCaptures()
{
    std::error_code error;
    std::filesystem::remove_all(temporaryCaptureFolder(), error);
}

std::wstring buildCaptureFileName(std::wstring_view extension)
{
    SYSTEMTIME now{};
    GetLocalTime(&now);

    return std::format(L"Captura_{:04}-{:02}-{:02}_{:02}-{:02}-{:02}-{:03}{}", now.wYear, now.wMonth, now.wDay,
                       now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, extension);
}
