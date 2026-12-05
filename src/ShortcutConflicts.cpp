#include "ShortcutConflicts.h"

#include <array>

#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include "Win32Handles.h"

namespace {

constexpr const wchar_t* KEYBOARD_KEY = L"Control Panel\\Keyboard";
constexpr const wchar_t* SNIPPING_VALUE = L"PrintScreenKeyForSnippingEnabled";
constexpr const wchar_t* KEYBOARD_SETTINGS_URI = L"ms-settings:easeofaccess-keyboard";

struct KnownCaptureApp {
    const wchar_t* executable;
    const wchar_t* name;
};

constexpr std::array<KnownCaptureApp, 8> KNOWN_CAPTURE_APPS{{
    {L"Lightshot.exe", L"Lightshot"},
    {L"ShareX.exe", L"ShareX"},
    {L"Greenshot.exe", L"Greenshot"},
    {L"Snagit32.exe", L"Snagit"},
    {L"SnagitCapture.exe", L"Snagit"},
    {L"PicPick.exe", L"PicPick"},
    {L"flameshot.exe", L"Flameshot"},
    {L"Gyazo.exe", L"Gyazo"},
}};

// On recent Windows 11 versions the option is on when the value does not exist.
bool isSnippingToolOnPrintScreen()
{
    DWORD value = 1;
    DWORD size = sizeof(value);
    RegGetValueW(HKEY_CURRENT_USER, KEYBOARD_KEY, SNIPPING_VALUE, RRF_RT_REG_DWORD, nullptr, &value, &size);

    return value != 0;
}

const KnownCaptureApp* findKnownApp(const wchar_t* executable)
{
    for (const KnownCaptureApp& app : KNOWN_CAPTURE_APPS) {
        if (_wcsicmp(app.executable, executable) == 0) {
            return &app;
        }
    }

    return nullptr;
}

void addUnique(std::vector<std::wstring>& names, const std::wstring& name)
{
    for (const std::wstring& existing : names) {
        if (existing == name) {
            return;
        }
    }

    names.push_back(name);
}

std::vector<std::wstring> findRunningCaptureApps()
{
    std::vector<std::wstring> names;
    const UniqueKernelHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));

    if (snapshot.get() == INVALID_HANDLE_VALUE) {
        return names;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    for (BOOL found = Process32FirstW(snapshot.get(), &entry); found; found = Process32NextW(snapshot.get(), &entry)) {
        const KnownCaptureApp* app = findKnownApp(entry.szExeFile);

        if (app != nullptr) {
            addUnique(names, app->name);
        }
    }

    return names;
}

}

ShortcutConflicts findPrintScreenConflicts()
{
    ShortcutConflicts conflicts;
    conflicts.snippingToolOnPrintScreen = isSnippingToolOnPrintScreen();
    conflicts.captureAppsRunning = findRunningCaptureApps();

    return conflicts;
}

std::wstring describeConflicts(const ShortcutConflicts& conflicts)
{
    if (!conflicts.any()) {
        return L"Nenhum conflito encontrado com a tecla Print Screen.";
    }

    std::wstring text;

    if (conflicts.snippingToolOnPrintScreen) {
        text += L"• O Windows está configurado para abrir o Recorte com Print Screen. "
                L"Desligue em Configurações > Acessibilidade > Teclado.\r\n";
    }

    for (const std::wstring& app : conflicts.captureAppsRunning) {
        text += L"• " + app +
                L" está aberto e pode tomar a tecla Print Screen. Feche-o ou troque o atalho dele.\r\n";
    }

    return text;
}

void openWindowsKeyboardSettings()
{
    ShellExecuteW(nullptr, L"open", KEYBOARD_SETTINGS_URI, nullptr, nullptr, SW_SHOWNORMAL);
}
