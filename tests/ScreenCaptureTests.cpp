#include <cstdint>

#include "ScreenCapture.h"
#include "Tests.h"

namespace {

constexpr int SOURCE_WIDTH = 8;
constexpr int SOURCE_HEIGHT = 6;
constexpr std::uint32_t OPAQUE_ALPHA = 0xFF000000u;

// Each pixel holds its own position, so a crop shows exactly where it came from.
Image numberedImage()
{
    Image image = Image::create(SOURCE_WIDTH, SOURCE_HEIGHT);

    for (int y = 0; y < SOURCE_HEIGHT; ++y) {
        for (int x = 0; x < SOURCE_WIDTH; ++x) {
            image.row(y)[x] = static_cast<std::uint32_t>(y * SOURCE_WIDTH + x);
        }
    }

    return image;
}

void cropCopiesTheAreaWithOpaqueAlpha(TestContext& context)
{
    const Image source = numberedImage();
    const Image crop = cropImage(source, RECT{2, 1, 5, 4});
    context.check(crop.width() == 3 && crop.height() == 3, "crop size");
    context.check(crop.row(0)[0] == (source.row(1)[2] | OPAQUE_ALPHA), "first pixel");
    context.check(crop.row(2)[2] == (source.row(3)[4] | OPAQUE_ALPHA), "last pixel");
}

void cropOutsideTheImageIsEmpty(TestContext& context)
{
    const Image source = numberedImage();
    context.check(cropImage(source, RECT{-1, 0, 3, 3}).empty(), "starts left of the image");
    context.check(cropImage(source, RECT{0, 0, SOURCE_WIDTH + 1, 3}).empty(), "ends right of the image");
    context.check(cropImage(source, RECT{4, 4, 4, 5}).empty(), "has no width");
}

void imageRejectsInvalidSizes(TestContext& context)
{
    constexpr int TOO_LARGE = 40000;
    context.check(Image::create(0, 10).empty(), "zero width");
    context.check(Image::create(10, -1).empty(), "negative height");
    context.check(Image::create(TOO_LARGE, 1).empty(), "larger than the size limit");
}

}

TestList screenCaptureTests()
{
    return {
        {"crop copies the area with opaque alpha", cropCopiesTheAreaWithOpaqueAlpha},
        {"crop outside the image is empty", cropOutsideTheImageIsEmpty},
        {"image rejects invalid sizes", imageRejectsInvalidSizes},
    };
}
