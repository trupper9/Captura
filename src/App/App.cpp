#include "App.h"

#include <format>
#include <utility>

#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <windowsx.h>

#include "AppIcon.h"
#include "Clipboard.h"
#include "GifWriter.h"
#include "GpuContext.h"
#include "Hotkey.h"
#include "MessageOwnership.h"
#include "Paths.h"
#include "SettingsWindow.h"
#include "ShortcutConflicts.h"
#include "Startup.h"
#include "Window.h"
#include "resource.h"

namespace {

constexpr const wchar_t* APP_NAME = L"Captura";

constexpr UINT WM_APP_TRAY = WM_APP + 1;
constexpr UINT WM_APP_PRINT_SCREEN = WM_APP + 2;
constexpr UINT WM_APP_SELECTION_FINISHED = WM_APP + 3;
constexpr UINT WM_APP_POPUP_CLOSED = WM_APP + 4;
constexpr UINT WM_APP_FILE_SAVED = WM_APP + 5;
constexpr UINT WM_APP_RECORDING_FINISHED = WM_APP + 7;

constexpr int CAPTURE_HOTKEY_ID = 1;
constexpr int GIF_HOTKEY_ID = 2;
constexpr UINT_PTR DELAYED_CAPTURE_TIMER_ID = 1;
// Time for the tray menu to fade out, so it does not appear in the capture.
constexpr UINT DELAYED_CAPTURE_MS = 200;
constexpr int PREVIEW_SECONDS = 1;
// The preview uses a centered rectangle one third of the monitor width and height.
constexpr LONG PREVIEW_SIZE_DIVISOR = 3;

enum class MenuCommand : UINT {
    Capture = 1,
    Settings,
    OpenFolder,
    Exit,
};

UINT_PTR menuId(MenuCommand command)
{
    return static_cast<UINT_PTR>(command);
}

RECT offsetRect(const RECT& area, LONG dx, LONG dy)
{
    return RECT{area.left + dx, area.top + dy, area.right + dx, area.bottom + dy};
}

UINT menuFlagsFor(bool enabled)
{
    UINT flags = MF_STRING;

    if (!enabled) {
        flags |= MF_GRAYED;
    }

    return flags;
}

}

App::App(HINSTANCE instance, std::function<void()> exitApplication)
    : m_instance(instance), m_exitApplication(std::move(exitApplication))
{
}

bool App::initialize()
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = routeWindowMessage<App>;
    windowClass.hInstance = m_instance;
    windowClass.lpszClassName = APP_WINDOW_CLASS;

    if (!ensureWindowClass(windowClass)) {
        return false;
    }

    m_window = CreateWindowExW(0, APP_WINDOW_CLASS, APP_NAME, WS_OVERLAPPED, 0, 0, 0, 0, nullptr, nullptr,
                               m_instance, this);

    if (m_window == nullptr) {
        return false;
    }

    m_taskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");
    m_showSettingsMessage = RegisterWindowMessageW(SHOW_SETTINGS_MESSAGE);
    m_settings = loadSettings();
    clearTemporaryCaptures();
    m_saveQueue.start(m_window, WM_APP_FILE_SAVED);

    m_icon = createAppIcon(GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForSystem()));
    // Shared resource icon (the .ico has every size): Windows owns it, nothing to destroy.
    m_windowIcon = LoadIconW(m_instance, MAKEINTRESOURCEW(IDI_APP));
    m_tray.add(m_window, WM_APP_TRAY, m_icon.get(), trayTip());

    // Create the GPU devices now, so the first Print Screen opens without delay.
    if (!GpuContext::instance().ensure()) {
        m_tray.showNotice(APP_NAME, L"A placa de vídeo não está disponível; as capturas não vão abrir.");
    }

    applyInputBindings();
    warnAboutPrintScreenConflicts();
    startUpdateChecks();

    return true;
}

void App::startUpdateChecks()
{
    UpdateCallbacks callbacks;
    callbacks.changed = [this](const UpdateStatus& status) {
        if (m_settingsWindow) {
            m_settingsWindow->showUpdateStatus(status);
        }
    };

    callbacks.found = [this](const std::wstring& version) {
        m_isUpdateNoticeShown = true;
        m_tray.showNotice(std::format(L"Captura {} disponível", version), L"Clique aqui para atualizar.");
    };

    callbacks.readyToRestart = [this] { exitApp(); };
    m_updates = std::make_unique<UpdateController>(std::move(callbacks));
    m_updates->start(m_settings.checkUpdates);
}

// Our hook wins the key over the Windows Snipping Tool, but another capture app may win over us.
void App::warnAboutPrintScreenConflicts()
{
    if (!m_settings.usePrintScreen) {
        return;
    }

    const ShortcutConflicts conflicts = findPrintScreenConflicts();

    if (conflicts.captureAppsRunning.empty()) {
        return;
    }

    m_tray.showNotice(L"Conflito com a tecla Print Screen", describeConflicts(conflicts));
}

LRESULT App::handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == m_showSettingsMessage && message != 0) {
        openSettings();
        return 0;
    }

    if (message == m_taskbarCreatedMessage && message != 0) {
        m_tray.restore();
        return 0;
    }

    switch (message) {
    case WM_HOTKEY:
        onHotkey(static_cast<int>(wParam));

        return 0;
    case WM_APP_PRINT_SCREEN:
        startCapture();

        return 0;
    case WM_APP_RECORDING_FINISHED:
        onRecordingFinished(lParam);

        return 0;
    case WM_APP_TRAY:
        onTrayEvent(wParam, lParam);

        return 0;
    case WM_APP_SELECTION_FINISHED:
        onSelectionFinished();

        return 0;
    case WM_APP_POPUP_CLOSED:
        onPopupClosed(wParam);

        return 0;
    case WM_APP_FILE_SAVED:
        onFileSaved(lParam);

        return 0;
    case WM_TIMER:
        KillTimer(window, wParam);
        startCapture();

        return 0;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void App::onHotkey(int id)
{
    if (id == GIF_HOTKEY_ID) {
        toggleRecording();
        return;
    }

    startCapture();
}

void App::startCapture()
{
    startSelection(SelectionPurpose::Screenshot);
}

// The same shortcut starts and stops a recording.
void App::toggleRecording()
{
    if (m_recorder) {
        stopRecording();
        return;
    }

    startSelection(SelectionPurpose::Gif);
}

// While a GIF is being recorded, no other capture starts: its frozen screen would end up in the GIF.
void App::startSelection(SelectionPurpose purpose)
{
    if (m_settingsOpen || m_overlay || m_recorder) {
        return;
    }

    m_selectionPurpose = purpose;

    hidePopup();

    CapturedScreen screen = captureVirtualScreen();

    if (screen.image.empty()) {
        return;
    }

    auto overlay = std::make_unique<SelectionOverlay>(m_instance, std::move(screen),
                                                      OverlayNotify{m_window, WM_APP_SELECTION_FINISHED});

    if (!overlay->show()) {
        return;
    }

    m_overlay = std::move(overlay);
}

void App::scheduleCapture()
{
    SetTimer(m_window, DELAYED_CAPTURE_TIMER_ID, DELAYED_CAPTURE_MS, nullptr);
}

void App::onSelectionFinished()
{
    // The frozen screen disappears only at the end of this function, after the popup is already above it.
    const std::unique_ptr<SelectionOverlay> overlay = std::move(m_overlay);

    if (!overlay || !overlay->accepted()) {
        return;
    }

    const CapturedScreen& screen = overlay->screen();

    if (m_selectionPurpose == SelectionPurpose::Gif) {
        startRecording(offsetRect(overlay->selection(), screen.bounds.left, screen.bounds.top));
        return;
    }

    auto image = std::make_shared<const Image>(cropImage(screen.image, overlay->selection()));

    if (image->empty()) {
        return;
    }

    if (!copyImageToClipboard(m_window, *image)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível copiar a captura para a área de transferência.");
    }

    PopupSettings popupSettings;
    popupSettings.screen = overlay->gpuImage();
    popupSettings.sourceArea = overlay->selection();
    popupSettings.origin = offsetRect(overlay->selection(), screen.bounds.left, screen.bounds.top);
    popupSettings.displaySeconds = m_settings.displaySeconds;
    popupSettings.entryStyle = resolveStyle(m_settings.entryAnimation);
    popupSettings.exitStyle = resolveStyle(m_settings.exitAnimation);
    showPopup(popupSettings);
    m_saveQueue.push(SaveJob{std::move(image), captureFolder(), m_captureId});
}

void App::showPopup(PopupSettings settings)
{
    ++m_captureId;
    settings.notifyWindow = m_window;
    settings.closedMessage = WM_APP_POPUP_CLOSED;
    settings.id = m_captureId;
    auto popup = std::make_unique<PreviewPopup>(m_instance, settings);

    if (popup->show()) {
        m_popup = std::move(popup);
    }
}

// Preview button: a thumbnail of the monitor center with the chosen animations, not copied or saved.
void App::startPreview(int entryStyle, int exitStyle)
{
    if (m_overlay) {
        return;
    }

    hidePopup();

    const CapturedScreen screen = captureVirtualScreen();
    GpuContext& gpu = GpuContext::instance();

    if (screen.image.empty() || !gpu.ensure()) {
        return;
    }

    POINT cursor{};
    GetCursorPos(&cursor);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST), &info);
    const RECT& monitor = info.rcMonitor;
    const LONG width = (monitor.right - monitor.left) / PREVIEW_SIZE_DIVISOR;
    const LONG height = (monitor.bottom - monitor.top) / PREVIEW_SIZE_DIVISOR;
    const LONG left = monitor.left + ((monitor.right - monitor.left) - width) / 2;
    const LONG top = monitor.top + ((monitor.bottom - monitor.top) - height) / 2;

    PopupSettings popupSettings;
    popupSettings.screen = uploadImage(gpu, screen.image);
    popupSettings.origin = RECT{left, top, left + width, top + height};
    popupSettings.sourceArea = offsetRect(popupSettings.origin, -screen.bounds.left, -screen.bounds.top);
    popupSettings.displaySeconds = PREVIEW_SECONDS;
    popupSettings.entryStyle = resolveStyle(entryStyle);
    popupSettings.exitStyle = resolveStyle(exitStyle);
    showPopup(popupSettings);
}

int App::resolveStyle(int style)
{
    if (style != RANDOM_MOTION_STYLE) {
        return style;
    }

    std::uniform_int_distribution<int> pick(0, MOTION_STYLE_COUNT - 1);

    return pick(m_random);
}

// The old popup must not appear in the new capture: hide it and wait for the compositor to update.
void App::hidePopup()
{
    if (!m_popup) {
        return;
    }

    m_popup.reset();
    DwmFlush();
}

void App::onPopupClosed(WPARAM id)
{
    if (m_popup && m_popup->id() == id) {
        m_popup.reset();
    }
}

void App::onFileSaved(LPARAM result)
{
    const std::unique_ptr<SavedFile> file = takeOwned<SavedFile>(result);

    if (!file->isSaved) {
        m_tray.showNotice(APP_NAME, L"Não foi possível salvar a captura em " + file->path);
        return;
    }

    if (m_popup && m_popup->id() == file->captureId) {
        m_popup->setFilePath(file->path);
    }
}

std::wstring App::captureFolder() const
{
    if (m_settings.autoSave) {
        return m_settings.saveFolder;
    }

    return temporaryCaptureFolder();
}

std::wstring App::trayTip() const
{
    std::wstring tip = APP_NAME;

    if (m_settings.usePrintScreen) {
        tip += L"\nPrint Screen";
    }

    const std::wstring hotkey = describeHotkey(m_settings.hotkeyModifiers, m_settings.hotkeyKey);

    if (!hotkey.empty()) {
        tip += L"\n" + hotkey;
    }

    return tip;
}

void App::onTrayEvent(WPARAM wParam, LPARAM lParam)
{
    switch (LOWORD(lParam)) {
    case NIN_SELECT:
    case NIN_KEYSELECT:
        onTrayClicked();

        return;
    case WM_CONTEXTMENU:
        showTrayMenu(POINT{GET_X_LPARAM(wParam), GET_Y_LPARAM(wParam)});

        return;
    case NIN_BALLOONUSERCLICK:
        onNoticeClicked();

        return;
    case NIN_BALLOONTIMEOUT:
        m_isUpdateNoticeShown = false;

        return;
    default:
        return;
    }
}

// Only the "new version" notice leads somewhere: the updates page of the settings window.
void App::onNoticeClicked()
{
    if (!m_isUpdateNoticeShown) {
        return;
    }

    m_isUpdateNoticeShown = false;
    openSettings();

    if (m_settingsWindow) {
        m_settingsWindow->openPage(L"Updates");
    }
}

void App::showTrayMenu(POINT anchor)
{
    const UniqueMenu menu(CreatePopupMenu());
    AppendMenuW(menu.get(), MF_STRING, menuId(MenuCommand::Capture), L"Capturar agora");
    AppendMenuW(menu.get(), MF_STRING, menuId(MenuCommand::Settings), L"Configurações...");
    AppendMenuW(menu.get(), menuFlagsFor(m_settings.autoSave), menuId(MenuCommand::OpenFolder),
                L"Abrir pasta das capturas");
    AppendMenuW(menu.get(), MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu.get(), MF_STRING, menuId(MenuCommand::Exit), L"Sair");
    SetMenuDefaultItem(menu.get(), static_cast<UINT>(MenuCommand::Capture), FALSE);

    // Without being in the foreground, the menu does not close when the user clicks outside it.
    SetForegroundWindow(m_window);
    const UINT command = TrackPopupMenuEx(menu.get(), TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                                          anchor.x, anchor.y, m_window, nullptr);
    PostMessageW(m_window, WM_NULL, 0, 0);
    executeMenuCommand(command);
}

void App::executeMenuCommand(UINT command)
{
    // Zero means the menu was closed without a choice; it matches no case.
    switch (static_cast<MenuCommand>(command)) {
    case MenuCommand::Capture:
        scheduleCapture();

        return;
    case MenuCommand::Settings:
        openSettings();

        return;
    case MenuCommand::OpenFolder:
        openCaptureFolder();

        return;
    case MenuCommand::Exit:
        exitApp();

        return;
    }
}

// While the window is open the shortcuts are released, so the shortcut field can receive them.
void App::openSettings()
{
    if (m_settingsWindow) {
        m_settingsWindow->present();
        return;
    }

    m_settingsOpen = true;
    releaseInputBindings();

    SettingsWindowCallbacks callbacks;
    callbacks.saved = [this](const SettingsChoice& choice) { applySettings(choice); };
    callbacks.closed = [this] { onSettingsClosed(); };
    callbacks.preview = [this](int entryStyle, int exitStyle) { startPreview(entryStyle, exitStyle); };
    callbacks.checkUpdates = [this] { m_updates->checkNow(true); };
    callbacks.installUpdate = [this] { m_updates->install(); };
    const SettingsChoice current{m_settings, isStartupEnabled()};

    try {
        m_settingsWindow = std::make_unique<SettingsWindow>(m_windowIcon, current, std::move(callbacks));
        m_settingsWindow->showUpdateStatus(m_updates->status());
        m_settingsWindow->present();
    } catch (const winrt::hresult_error& error) {
        m_tray.showNotice(APP_NAME, L"Não foi possível abrir as Configurações: " + std::wstring(error.message()));
    }
}

void App::applySettings(const SettingsChoice& choice)
{
    m_settings = choice.settings;
    m_updates->setAutomatic(m_settings.checkUpdates);
    m_tray.setTip(trayTip());

    if (!saveSettings(m_settings)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível gravar as configurações.");
    }

    if (!setStartupEnabled(choice.startWithWindows)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível mudar a opção de iniciar com o Windows.");
    }
}

// The window is destroyed on the next turn of the message loop: this runs inside one of its events.
void App::onSettingsClosed()
{
    applyInputBindings();
    m_settingsOpen = false;
    winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().TryEnqueue(
        [this] { m_settingsWindow.reset(); });
}

void App::openCaptureFolder()
{
    if (!ensureFolder(m_settings.saveFolder)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível criar a pasta " + m_settings.saveFolder);
        return;
    }

    ShellExecuteW(nullptr, L"open", m_settings.saveFolder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void App::exitApp()
{
    // Stopping first lets the GIF being recorded finish its file.
    m_recordingIndicator.reset();
    m_recorder.reset();
    m_settingsWindow.reset();
    m_updates.reset();
    m_overlay.reset();
    m_popup.reset();
    releaseInputBindings();
    m_tray.remove();
    DestroyWindow(m_window);
    m_window = nullptr;
    m_exitApplication();
}

void App::applyInputBindings()
{
    releaseInputBindings();

    if (m_settings.usePrintScreen && !m_printScreenHook.install(m_window, WM_APP_PRINT_SCREEN)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível usar a tecla Print Screen.");
    }

    registerShortcut(CAPTURE_HOTKEY_ID, m_settings.hotkeyModifiers, m_settings.hotkeyKey);
    registerShortcut(GIF_HOTKEY_ID, m_settings.gifHotkeyModifiers, m_settings.gifHotkeyKey);
}

void App::registerShortcut(int id, UINT modifiers, UINT key)
{
    if (key == 0) {
        return;
    }

    if (RegisterHotKey(m_window, id, modifiers | MOD_NOREPEAT, key)) {
        return;
    }

    m_tray.showNotice(APP_NAME, L"O atalho " + describeHotkey(modifiers, key) +
                                    L" já está em uso por outro programa. Troque nas configurações.");
}

// A click on the tray icon stops a recording; otherwise it takes a screenshot.
void App::onTrayClicked()
{
    if (m_recorder) {
        stopRecording();
        return;
    }

    scheduleCapture();
}

void App::startRecording(const RECT& area)
{
    hidePopup();
    const std::wstring folder = captureFolder();

    if (!ensureFolder(folder)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível criar a pasta " + folder);
        return;
    }

    RecordingOptions options;
    options.area = area;
    options.path = joinPath(folder, buildCaptureFileName(L".gif"));
    options.framesPerSecond = m_settings.gifFramesPerSecond;
    options.scalePercent = m_settings.gifScalePercent;
    options.showsCursor = m_settings.gifShowsCursor;
    options.maxDuration = std::chrono::seconds(m_settings.gifMaxSeconds);
    options.gif = GifOptions{m_settings.gifQuality, m_settings.gifLoops};
    m_recordingArea = area;
    m_recorder = std::make_unique<ScreenRecorder>(options, m_window, WM_APP_RECORDING_FINISHED);

    RecordingIndicatorCallbacks callbacks;
    callbacks.elapsed = [this] { return m_recorder->elapsed(); };
    callbacks.stop = [this] { stopRecording(); };

    try {
        m_recordingIndicator = std::make_unique<RecordingIndicator>(m_instance, area, m_settings, std::move(callbacks));
    } catch (const winrt::hresult_error&) {
        m_recordingIndicator.reset();
    }

    m_tray.setTip(L"Captura — gravando GIF\nClique para parar");
}

void App::stopRecording()
{
    if (!m_recorder) {
        return;
    }

    m_recorder->stop();

    if (m_recordingIndicator) {
        m_recordingIndicator->showSaving();
    }
}

void App::onRecordingFinished(LPARAM lParam)
{
    const std::unique_ptr<RecordingResult> result = takeOwned<RecordingResult>(lParam);
    // Posted at the very end of the recording: both threads are done, so this joins at once.
    m_recorder.reset();
    m_recordingIndicator.reset();
    m_tray.setTip(trayTip());

    if (!result->isSaved) {
        m_tray.showNotice(APP_NAME, L"Não foi possível salvar o GIF.");
        return;
    }

    if (!copyFileToClipboard(m_window, result->path)) {
        m_tray.showNotice(APP_NAME, L"Não foi possível copiar o GIF para a área de transferência.");
    }

    showRecordingPopup(*result);
}

// The thumbnail shows the first frame and carries the GIF file: dragging it drops the animated GIF.
void App::showRecordingPopup(const RecordingResult& result)
{
    GpuContext& gpu = GpuContext::instance();

    if (result.poster.empty() || !gpu.ensure()) {
        return;
    }

    PopupSettings popupSettings;
    popupSettings.screen = uploadImage(gpu, result.poster);
    popupSettings.sourceArea = RECT{0, 0, result.poster.width(), result.poster.height()};
    popupSettings.origin = m_recordingArea;
    popupSettings.displaySeconds = m_settings.displaySeconds;
    popupSettings.entryStyle = resolveStyle(m_settings.entryAnimation);
    popupSettings.exitStyle = resolveStyle(m_settings.exitAnimation);
    showPopup(popupSettings);

    if (!m_popup) {
        return;
    }

    m_popup->setFilePath(result.path);

    if (m_settings.gifAnimatesThumbnail) {
        m_popup->playGif(result.path);
    }
}

void App::releaseInputBindings()
{
    UnregisterHotKey(m_window, CAPTURE_HOTKEY_ID);
    UnregisterHotKey(m_window, GIF_HOTKEY_ID);
    m_printScreenHook.uninstall();
}
