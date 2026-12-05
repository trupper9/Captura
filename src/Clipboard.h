#ifndef CAPTURA_CLIPBOARD_H
#define CAPTURA_CLIPBOARD_H

#include "Image.h"

// Puts the image on the clipboard as CF_DIB (Windows creates the other formats).
[[nodiscard]] bool copyImageToClipboard(HWND owner, const Image& image);

#endif
