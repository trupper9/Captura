#ifndef CAPTURA_SETTINGS_DIALOG_H
#define CAPTURA_SETTINGS_DIALOG_H

#include <optional>

#include "Settings.h"

struct SettingsDialogResult {
    Settings settings;
    bool startWithWindows = false;
};

// Modal settings dialog. Returns nothing when the user cancels.
[[nodiscard]] std::optional<SettingsDialogResult> showSettingsDialog(HINSTANCE instance, HWND owner,
                                                       const SettingsDialogResult& current);

#endif
