#ifndef CAPTURA_CLIPBOARD_H
#define CAPTURA_CLIPBOARD_H

#include <string>

#include "Image.h"

// Puts the image on the clipboard as CF_DIB (Windows creates the other formats).
[[nodiscard]] bool copyImageToClipboard(HWND owner, const Image& image);

// Puts the file on the clipboard the way Explorer copies it (CF_HDROP): pasting in a chat, a browser or a
// folder brings the file itself. That is how an animated GIF keeps its frames.
[[nodiscard]] bool copyFileToClipboard(HWND owner, const std::wstring& path);

#endif
