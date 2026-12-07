#include "ShortcutConflicts.h"

#include <array>
#include <cwchar>
#include <string>

#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include "Win32Handles.h"

namespace {

constexpr const wchar_t* KEYBOARD_KEY = L"Control Panel\\Keyboard";
constexpr const wchar_t* SNIPPING_VALUE = L"PrintScreenKeyForSnippingEnabled";
// Recent Windows 11 moved the Print Screen option from Accessibility to Bluetooth & devices > Keyboard.
constexpr const wchar_t* KEYBOARD_SETTINGS_URI = L"ms-settings:devices-keyboard";
constexpr const wchar_t* OLD_KEYBOARD_SETTINGS_URI = L"ms-settings:easeofaccess-keyboard";
constexpr unsigned long FIRST_BUILD_WITH_DEVICES_KEYBOARD = 26100;
constexpr const wchar_t* WINDOWS_VERSION_KEY = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
constexpr DWORD BUILD_TEXT_LENGTH = 16;

// The build number of Windows, or 0 when it cannot be read.
unsigned long windowsBuild()
{
    wchar_t text[BUILD_TEXT_LENGTH]{};
    DWORD size = sizeof(text);

    if (RegGetValueW(HKEY_LOCAL_MACHINE, WINDOWS_VERSION_KEY, L"CurrentBuildNumber", RRF_RT_REG_SZ, nullptr, text,
                     &size) != ERROR_SUCCESS) {
        return 0;
    }

    return std::wcstoul(text, nullptr, 10);
}

const wchar_t* keyboardSettingsUri()
{
    if (windowsBuild() < FIRST_BUILD_WITH_DEVICES_KEYBOARD) {
        return OLD_KEYBOARD_SETTINGS_URI;
    }

    return KEYBOARD_SETTINGS_URI;
}

// Where the option is, as Windows shows it in Portuguese.
const wchar_t* keyboardSettingsPath()
{
    if (windowsBuild() < FIRST_BUILD_WITH_DEVICES_KEYBOARD) {
        return L"Configurações > Acessibilidade > Teclado";
    }

    return L"Configurações > Bluetooth e dispositivos > Teclado";
}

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
        text += L"• O Windows está configurado para abrir o Recorte com Print Screen. Desligue em " +
                std::wstring(keyboardSettingsPath()) + L".\r\n";
    }

    for (const std::wstring& app : conflicts.captureAppsRunning) {
        text += L"• " + app +
                L" está aberto e pode tomar a tecla Print Screen. Feche-o ou troque o atalho dele.\r\n";
    }

    return text;
}

void openWindowsKeyboardSettings()
{
    ShellExecuteW(nullptr, L"open", keyboardSettingsUri(), nullptr, nullptr, SW_SHOWNORMAL);
}
