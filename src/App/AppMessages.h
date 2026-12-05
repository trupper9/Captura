#ifndef CAPTURA_APP_MESSAGES_H
#define CAPTURA_APP_MESSAGES_H

#include <windows.h>

// Messages other windows send to the hidden app window.

// Preview button in the settings. wParam = entry + 1, lParam = exit + 1 (0 = random).
constexpr UINT WM_APP_PREVIEW_ANIMATION = WM_APP + 6;

#endif
