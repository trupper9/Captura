#ifndef CAPTURA_SCREEN_CAPTURE_H
#define CAPTURA_SCREEN_CAPTURE_H

#include "Image.h"

// Capture of every monitor; bounds is in virtual desktop coordinates.
struct CapturedScreen {
    Image image;
    RECT bounds{};
};

[[nodiscard]] CapturedScreen captureVirtualScreen();

// Crops the area (in image coordinates) with opaque alpha. An area outside the image returns an empty image.
[[nodiscard]] Image cropImage(const Image& source, const RECT& area);

#endif
