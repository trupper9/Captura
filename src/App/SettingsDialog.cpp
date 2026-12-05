#include "SettingsDialog.h"

#include <algorithm>
#include <array>
#include <string>

#include <windows.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <wrl/client.h>

#include "AppMessages.h"
#include "Hotkey.h"
#include "resource.h"
#include "ShortcutConflicts.h"
#include "Win32Casts.h"

using Microsoft::WRL::ComPtr;

namespace {

constexpr int TEST_HOTKEY_ID = 0xBFFF;
constexpr int TEXT_BUFFER_LENGTH = 32768;
constexpr WORD DEFAULT_HOTKEY_FLAGS = HOTKEYF_CONTROL | HOTKEYF_ALT;
constexpr const wchar_t* DIALOG_TITLE = L"Captura";

struct DialogState {
    SettingsDialogResult values;
};

DialogState* stateOf(HWND dialog)
{
    return paramToPointer<DialogState>(GetWindowLongPtrW(dialog, DWLP_USER));
}

UINT toCheckState(bool checked)
{
    return static_cast<UINT>(checked);
}

bool isChecked(HWND dialog, int control)
{
    return IsDlgButtonChecked(dialog, control) == BST_CHECKED;
}

std::wstring controlText(HWND dialog, int control)
{
    std::wstring text(TEXT_BUFFER_LENGTH, L'\0');
    const UINT length = GetDlgItemTextW(dialog, control, text.data(), TEXT_BUFFER_LENGTH);
    text.resize(length);

    return text;
}

void showWarning(HWND dialog, int control, const wchar_t* message)
{
    MessageBoxW(dialog, message, DIALOG_TITLE, MB_OK | MB_ICONWARNING);
    SetFocus(GetDlgItem(dialog, control));
}

void updateFolderControls(HWND dialog)
{
    const BOOL enabled = static_cast<BOOL>(isChecked(dialog, IDC_AUTOSAVE));
    EnableWindow(GetDlgItem(dialog, IDC_FOLDER), enabled);
    EnableWindow(GetDlgItem(dialog, IDC_BROWSE), enabled);
}

void refreshConflicts(HWND dialog)
{
    const ShortcutConflicts conflicts = findPrintScreenConflicts();
    SetDlgItemTextW(dialog, IDC_CONFLICTS, describeConflicts(conflicts).c_str());
    EnableWindow(GetDlgItem(dialog, IDC_OPEN_WINDOWS_SETTINGS), static_cast<BOOL>(conflicts.snippingToolOnPrintScreen));
}

// The first option is "Random"; the others follow the order of the animation list.
using MotionStyleList = std::array<MotionStyle, MOTION_STYLE_COUNT>;

void fillStyleList(HWND dialog, int control, const MotionStyleList& styles, int selected)
{
    SendDlgItemMessageW(dialog, control, CB_ADDSTRING, 0, pointerToParam(L"Aleatória"));

    for (const MotionStyle& style : styles) {
        SendDlgItemMessageW(dialog, control, CB_ADDSTRING, 0, pointerToParam(style.name));
    }

    SendDlgItemMessageW(dialog, control, CB_SETCURSEL, static_cast<WPARAM>(selected + 1), 0);
}

int selectedStyle(HWND dialog, int control)
{
    const auto index = static_cast<int>(SendDlgItemMessageW(dialog, control, CB_GETCURSEL, 0, 0));
    return std::clamp(index - 1, RANDOM_MOTION_STYLE, MOTION_STYLE_COUNT - 1);
}

// Asks the app for a preview thumbnail with the animations selected now, even before saving.
void previewAnimations(HWND dialog)
{
    const HWND app = GetWindow(dialog, GW_OWNER);
    const auto entry = static_cast<WPARAM>(selectedStyle(dialog, IDC_ENTRY_ANIMATION) + 1);
    const auto exit = static_cast<LPARAM>(selectedStyle(dialog, IDC_EXIT_ANIMATION) + 1);
    PostMessageW(app, WM_APP_PREVIEW_ANIMATION, entry, exit);
}

void loadControls(HWND dialog, const SettingsDialogResult& values)
{
    fillStyleList(dialog, IDC_ENTRY_ANIMATION, entryStyles(), values.settings.entryAnimation);
    fillStyleList(dialog, IDC_EXIT_ANIMATION, exitStyles(), values.settings.exitAnimation);
    refreshConflicts(dialog);
    const Settings& settings = values.settings;
    SendDlgItemMessageW(dialog, IDC_SECONDS_SPIN, UDM_SETRANGE32, MIN_DISPLAY_SECONDS, MAX_DISPLAY_SECONDS);
    SendDlgItemMessageW(dialog, IDC_SECONDS_SPIN, UDM_SETPOS32, 0, settings.displaySeconds);

    SendDlgItemMessageW(dialog, IDC_HOTKEY, HKM_SETRULES, HKCOMB_NONE | HKCOMB_S, MAKELPARAM(DEFAULT_HOTKEY_FLAGS, 0));
    const WORD hotkey = MAKEWORD(settings.hotkeyKey, toHotkeyControlFlags(settings.hotkeyModifiers));
    SendDlgItemMessageW(dialog, IDC_HOTKEY, HKM_SETHOTKEY, hotkey, 0);

    CheckDlgButton(dialog, IDC_PRINTSCREEN, toCheckState(settings.usePrintScreen));
    CheckDlgButton(dialog, IDC_AUTOSAVE, toCheckState(settings.autoSave));
    CheckDlgButton(dialog, IDC_STARTUP, toCheckState(values.startWithWindows));
    SetDlgItemTextW(dialog, IDC_FOLDER, settings.saveFolder.c_str());
    updateFolderControls(dialog);
}

// Tries the shortcut before accepting it, to warn right away when another program uses it.
bool isHotkeyAvailable(HWND dialog, UINT modifiers, UINT key)
{
    if (key == 0) {
        return true;
    }

    if (!RegisterHotKey(dialog, TEST_HOTKEY_ID, modifiers | MOD_NOREPEAT, key)) {
        return false;
    }

    UnregisterHotKey(dialog, TEST_HOTKEY_ID);

    return true;
}

bool readControls(HWND dialog, SettingsDialogResult& values)
{
    Settings& settings = values.settings;
    const auto seconds = static_cast<int>(SendDlgItemMessageW(dialog, IDC_SECONDS_SPIN, UDM_GETPOS32, 0, 0));
    settings.displaySeconds = std::clamp(seconds, MIN_DISPLAY_SECONDS, MAX_DISPLAY_SECONDS);

    const auto hotkey = static_cast<WORD>(SendDlgItemMessageW(dialog, IDC_HOTKEY, HKM_GETHOTKEY, 0, 0));
    const UINT key = LOBYTE(hotkey);
    const UINT modifiers = fromHotkeyControlFlags(HIBYTE(hotkey));

    if (!isHotkeyAvailable(dialog, modifiers, key)) {
        showWarning(dialog, IDC_HOTKEY, L"Esse atalho já está sendo usado por outro programa. Escolha outro.");
        return false;
    }

    settings.hotkeyKey = key;
    settings.hotkeyModifiers = modifiers;

    settings.usePrintScreen = isChecked(dialog, IDC_PRINTSCREEN);
    settings.entryAnimation = selectedStyle(dialog, IDC_ENTRY_ANIMATION);
    settings.exitAnimation = selectedStyle(dialog, IDC_EXIT_ANIMATION);
    settings.autoSave = isChecked(dialog, IDC_AUTOSAVE);
    settings.saveFolder = controlText(dialog, IDC_FOLDER);

    if (settings.autoSave && settings.saveFolder.empty()) {
        showWarning(dialog, IDC_FOLDER, L"Escolha a pasta onde as capturas serão salvas.");
        return false;
    }

    values.startWithWindows = isChecked(dialog, IDC_STARTUP);

    return true;
}

void browseForFolder(HWND dialog)
{
    ComPtr<IFileOpenDialog> picker;

    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&picker)))) {
        return;
    }

    picker->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);

    ComPtr<IShellItem> current;
    const std::wstring folder = controlText(dialog, IDC_FOLDER);

    if (SUCCEEDED(SHCreateItemFromParsingName(folder.c_str(), nullptr, IID_PPV_ARGS(&current)))) {
        picker->SetFolder(current.Get());
    }

    ComPtr<IShellItem> chosen;

    if (FAILED(picker->Show(dialog)) || FAILED(picker->GetResult(&chosen))) {
        return;
    }

    PWSTR path = nullptr;

    if (SUCCEEDED(chosen->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
        SetDlgItemTextW(dialog, IDC_FOLDER, path);
    }

    CoTaskMemFree(path);
}

void onCommand(HWND dialog, WORD command)
{
    switch (command) {
    case IDC_BROWSE:
        browseForFolder(dialog);

        return;
    case IDC_AUTOSAVE:
        updateFolderControls(dialog);

        return;
    case IDC_OPEN_WINDOWS_SETTINGS:
        openWindowsKeyboardSettings();

        return;
    case IDC_RECHECK:
        refreshConflicts(dialog);

        return;
    case IDC_PREVIEW_ANIMATION:
        previewAnimations(dialog);

        return;
    case IDOK:
        if (readControls(dialog, stateOf(dialog)->values)) {
            EndDialog(dialog, IDOK);
        }

        return;
    case IDCANCEL:
        EndDialog(dialog, IDCANCEL);

        return;
    default:
        return;
    }
}

INT_PTR CALLBACK dialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        SetWindowLongPtrW(dialog, DWLP_USER, lParam);
        loadControls(dialog, paramToPointer<DialogState>(lParam)->values);
        SetForegroundWindow(dialog);

        return TRUE;
    case WM_COMMAND:
        onCommand(dialog, LOWORD(wParam));

        return TRUE;
    default:
        return FALSE;
    }
}

}

std::optional<SettingsDialogResult> showSettingsDialog(HINSTANCE instance, HWND owner,
                                                       const SettingsDialogResult& current)
{
    DialogState state{current};
    const INT_PTR result = DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_SETTINGS), owner, dialogProc,
                                           pointerToParam(&state));

    if (result != IDOK) {
        return std::nullopt;
    }

    return state.values;
}
