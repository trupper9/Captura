#ifndef CAPTURA_STARTUP_H
#define CAPTURA_STARTUP_H

// Entry in HKCU\...\Run to start together with Windows.
[[nodiscard]] bool isStartupEnabled();
[[nodiscard]] bool setStartupEnabled(bool enabled);

#endif
