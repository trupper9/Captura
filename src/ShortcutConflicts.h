#ifndef CAPTURA_SHORTCUT_CONFLICTS_H
#define CAPTURA_SHORTCUT_CONFLICTS_H

#include <string>
#include <vector>

// Windows does not tell which program registered a shortcut, only whether it is free.
// So the check looks at the Snipping Tool option and at known capture apps that are running.
struct ShortcutConflicts {
    bool snippingToolOnPrintScreen = false;
    std::vector<std::wstring> captureAppsRunning;

    bool any() const { return snippingToolOnPrintScreen || !captureAppsRunning.empty(); }
};

[[nodiscard]] ShortcutConflicts findPrintScreenConflicts();
std::wstring describeConflicts(const ShortcutConflicts& conflicts);

// Opens Settings > Accessibility > Keyboard, where the Print Screen option lives.
void openWindowsKeyboardSettings();

#endif
