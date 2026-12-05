#include <array>

#include "Animation.h"
#include "Tests.h"

namespace {

constexpr std::array<Easing, 6> ALL_EASINGS{
    Easing::Linear,    Easing::EaseOutCubic, Easing::EaseInCubic,
    Easing::EaseInOut, Easing::EaseOutBack,  Easing::EaseInBack,
};

constexpr float HALFWAY = 0.5f;

void everyEasingStartsAtZeroAndEndsAtOne(TestContext& context)
{
    for (const Easing easing : ALL_EASINGS) {
        context.checkNear(evaluateEasing(easing, 0.0f), 0.0, "curve value at the start");
        context.checkNear(evaluateEasing(easing, 1.0f), 1.0, "curve value at the end");
    }
}

void easeOutIsAheadAndEaseInIsBehindAtHalfway(TestContext& context)
{
    context.check(evaluateEasing(Easing::EaseOutCubic, HALFWAY) > HALFWAY, "ease out is past halfway");
    context.check(evaluateEasing(Easing::EaseInCubic, HALFWAY) < HALFWAY, "ease in is before halfway");
    context.checkNear(evaluateEasing(Easing::EaseInOut, HALFWAY), HALFWAY, "ease in-out is exactly halfway");
}

void backCurvesGoPastTheirLimits(TestContext& context)
{
    constexpr float NEAR_START = 0.2f;
    constexpr float NEAR_END = 0.8f;
    context.check(evaluateEasing(Easing::EaseInBack, NEAR_START) < 0.0f, "ease in back pulls back first");
    context.check(evaluateEasing(Easing::EaseOutBack, NEAR_END) > 1.0f, "ease out back overshoots");
}

void trackWithoutSegmentsKeepsItsStart(TestContext& context)
{
    constexpr float START = 7.0f;
    const Track track(START);
    context.checkNear(track.endValue(), START, "end value");
    context.checkNear(track.duration(), 0.0, "duration");
}

void trackAddsUpSegments(TestContext& context)
{
    const Track track = Track(0.0f).to(10.0f, 0.25, Easing::Linear).hold(0.5).to(-3.0f, 0.25, Easing::EaseInCubic);
    context.checkNear(track.duration(), 1.0, "duration");
    context.checkNear(track.endValue(), -3.0, "end value");
    context.check(track.segments().size() == 3, "segment count");
    context.checkNear(track.segments()[1].to, 10.0, "hold keeps the previous value");
}

}

TestList animationTests()
{
    return {
        {"every easing starts at 0 and ends at 1", everyEasingStartsAtZeroAndEndsAtOne},
        {"ease out leads and ease in lags at halfway", easeOutIsAheadAndEaseInIsBehindAtHalfway},
        {"back curves go past their limits", backCurvesGoPastTheirLimits},
        {"a track without segments keeps its start", trackWithoutSegmentsKeepsItsStart},
        {"a track adds up its segments", trackAddsUpSegments},
    };
}
