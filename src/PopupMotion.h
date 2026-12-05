#ifndef CAPTURA_POPUP_MOTION_H
#define CAPTURA_POPUP_MOTION_H

#include <array>

#include "Animation.h"

// Measures used by the recipes, in pixels and popup window coordinates.
struct MotionContext {
    float startX = 0.0f;        // top-left corner of the original capture
    float startY = 0.0f;
    float startScaleX = 1.0f;   // size of the original capture relative to the thumbnail
    float startScaleY = 1.0f;
    float restX = 0.0f;         // top-left corner of the thumbnail at rest
    float restY = 0.0f;
    float width = 0.0f;         // thumbnail
    float height = 0.0f;
    float outer = 0.0f;         // frame + shadow around the thumbnail
    float areaLeft = 0.0f;      // monitor of the thumbnail
    float areaTop = 0.0f;
    float areaRight = 0.0f;
    float areaBottom = 0.0f;
};

// Tracks of one animation. The thumbnail goes through: rotation and scale around its own center (pivot),
// scale from the corner (used by the flight from the original capture) and position.
struct MotionPlan {
    Track translateX;
    Track translateY;
    Track scaleX{1.0f};
    Track scaleY{1.0f};
    Track pivotX{1.0f};
    Track pivotY{1.0f};
    Track rotation{0.0f};       // degrees
    Track opacity{1.0f};

    double duration() const;
};

using MotionBuilder = MotionPlan (*)(const MotionContext& context);

struct MotionStyle {
    const wchar_t* name;
    MotionBuilder build;
};

constexpr int MOTION_STYLE_COUNT = 10;
constexpr int RANDOM_MOTION_STYLE = -1;

// Entries start at the original capture and end with the thumbnail resting in the corner.
const std::array<MotionStyle, MOTION_STYLE_COUNT>& entryStyles();
// Exits start with the thumbnail at rest and end with it out of sight.
const std::array<MotionStyle, MOTION_STYLE_COUNT>& exitStyles();

#endif
