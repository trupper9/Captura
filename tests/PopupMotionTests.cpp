#include "PopupMotion.h"
#include "Tests.h"

namespace {

constexpr double LONGEST_ANIMATION_SECONDS = 1.0;

// A 1920 × 1080 monitor with a 200 × 100 capture near the top-left and the thumbnail at the bottom-right.
MotionContext sampleContext()
{
    MotionContext context;
    context.startX = 100.0f;
    context.startY = 80.0f;
    context.startScaleX = 2.0f;
    context.startScaleY = 2.0f;
    context.restX = 1700.0f;
    context.restY = 900.0f;
    context.width = 100.0f;
    context.height = 50.0f;
    context.outer = 24.0f;
    context.areaRight = 1920.0f;
    context.areaBottom = 1080.0f;

    return context;
}

void checkRestingEnd(TestContext& context, const MotionPlan& plan, const MotionContext& motion)
{
    context.checkNear(plan.translateX.endValue(), motion.restX, "ends at the resting x");
    context.checkNear(plan.translateY.endValue(), motion.restY, "ends at the resting y");
    context.checkNear(plan.scaleX.endValue(), 1.0, "ends at full width");
    context.checkNear(plan.scaleY.endValue(), 1.0, "ends at full height");
    context.checkNear(plan.pivotX.endValue(), 1.0, "ends without horizontal pivot scale");
    context.checkNear(plan.pivotY.endValue(), 1.0, "ends without vertical pivot scale");
    context.checkNear(plan.rotation.endValue(), 0.0, "ends without rotation");
    context.checkNear(plan.opacity.endValue(), 1.0, "ends fully visible");
}

bool isOutsideArea(const MotionPlan& plan, const MotionContext& motion)
{
    const float left = plan.translateX.endValue() - motion.outer;
    const float top = plan.translateY.endValue() - motion.outer;
    const float right = plan.translateX.endValue() + motion.width + motion.outer;
    const float bottom = plan.translateY.endValue() + motion.height + motion.outer;

    return left >= motion.areaRight || top >= motion.areaBottom || right <= motion.areaLeft ||
           bottom <= motion.areaTop;
}

bool isOutOfSight(const MotionPlan& plan, const MotionContext& motion)
{
    const bool isTransparent = plan.opacity.endValue() <= 0.0f;
    const bool isFlat = plan.pivotX.endValue() <= 0.0f || plan.pivotY.endValue() <= 0.0f;

    return isTransparent || isFlat || isOutsideArea(plan, motion);
}

void everyEntryEndsResting(TestContext& context)
{
    const MotionContext motion = sampleContext();

    for (const MotionStyle& style : entryStyles()) {
        const MotionPlan plan = style.build(motion);
        checkRestingEnd(context, plan, motion);
        context.check(plan.duration() > 0.0, "entry has a duration");
        context.check(plan.duration() <= LONGEST_ANIMATION_SECONDS, "entry is short");
    }
}

void flightEntriesStartAtTheCapture(TestContext& context)
{
    const MotionContext motion = sampleContext();
    const MotionPlan plan = entryStyles()[0].build(motion);
    context.checkNear(plan.translateX.start(), motion.startX, "starts at the capture x");
    context.checkNear(plan.translateY.start(), motion.startY, "starts at the capture y");
    context.checkNear(plan.scaleX.start(), motion.startScaleX, "starts at the capture width");
}

void everyExitStartsRestingAndEndsOutOfSight(TestContext& context)
{
    const MotionContext motion = sampleContext();

    for (const MotionStyle& style : exitStyles()) {
        const MotionPlan plan = style.build(motion);
        context.checkNear(plan.translateX.start(), motion.restX, "starts at the resting x");
        context.checkNear(plan.translateY.start(), motion.restY, "starts at the resting y");
        context.check(isOutOfSight(plan, motion), "ends out of sight");
        context.check(plan.duration() > 0.0, "exit has a duration");
        context.check(plan.duration() <= LONGEST_ANIMATION_SECONDS, "exit is short");
    }
}

void everyStyleHasAName(TestContext& context)
{
    for (const MotionStyle& style : entryStyles()) {
        context.check(style.name != nullptr && style.build != nullptr, "entry has a name and a recipe");
    }

    for (const MotionStyle& style : exitStyles()) {
        context.check(style.name != nullptr && style.build != nullptr, "exit has a name and a recipe");
    }
}

}

TestList popupMotionTests()
{
    return {
        {"every entry ends resting in the corner", everyEntryEndsResting},
        {"flight entries start at the capture", flightEntriesStartAtTheCapture},
        {"every exit starts resting and ends out of sight", everyExitStartsRestingAndEndsOutOfSight},
        {"every style has a name and a recipe", everyStyleHasAName},
    };
}
