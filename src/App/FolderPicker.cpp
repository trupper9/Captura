#include "FolderPicker.h"

#include <windows.h>
#include <shobjidl.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

std::optional<std::wstring> pickFolder(HWND owner, const std::wstring& start)
{
    ComPtr<IFileOpenDialog> picker;

    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&picker)))) {
        return std::nullopt;
    }

    picker->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    ComPtr<IShellItem> current;

    if (SUCCEEDED(SHCreateItemFromParsingName(start.c_str(), nullptr, IID_PPV_ARGS(&current)))) {
        picker->SetFolder(current.Get());
    }

    ComPtr<IShellItem> chosen;

    if (FAILED(picker->Show(owner)) || FAILED(picker->GetResult(&chosen))) {
        return std::nullopt;
    }

    PWSTR path = nullptr;

    if (FAILED(chosen->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
        return std::nullopt;
    }

    std::wstring result(path);
    CoTaskMemFree(path);

    return result;
}
