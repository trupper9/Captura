#ifndef CAPTURA_APP_ICON_H
#define CAPTURA_APP_ICON_H

#include "Win32Handles.h"

// Icon drawn at runtime in the exact size requested (sharp at any DPI).
[[nodiscard]] UniqueIcon createAppIcon(int size);

#endif
