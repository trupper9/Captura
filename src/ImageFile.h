#ifndef CAPTURA_IMAGE_FILE_H
#define CAPTURA_IMAGE_FILE_H

#include <string>

#include "Image.h"

// Writes a 24-bit PNG with WIC. COM must be initialized on the calling thread.
[[nodiscard]] bool savePng(const Image& image, const std::wstring& path);

#endif
