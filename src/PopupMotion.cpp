#include "PopupMotion.h"

#include <algorithm>
#include <initializer_list>

namespace {

constexpr double FLIGHT_SECONDS = 0.5;
constexpr double LONG_FLIGHT_SECONDS = 0.6;
constexpr double SHRINK_SECONDS = 0.22;
constexpr double SLIDE_SECONDS = 0.38;
constexpr double EXIT_SECONDS = 0.42;
constexpr double TILT_SECONDS = 0.3;
constexpr double JUMP_UP_SECONDS = 0.26;
constexpr double JUMP_DOWN_SECONDS = 0.34;
constexpr double BOUNCE_FLIGHT_SECONDS = 0.4;
constexpr double FIRST_DROP_SECONDS = 0.18;
constexpr double SECOND_BOUNCE_SECONDS = 0.12;
constexpr double THIRD_BOUNCE_SECONDS = 0.07;
constexpr double POP_SECONDS = 0.38;
constexpr double FADE_IN_SECONDS = 0.25;
constexpr double FLIP_HALF_SECONDS = 0.3;
constexpr double FADE_OUT_SECONDS = 0.35;
constexpr double SHRINK_AWAY_SECONDS = 0.38;
constexpr double SHRINK_FADE_DELAY_SECONDS = 0.24;
constexpr double SHRINK_FADE_SECONDS = 0.14;
constexpr double FALL_SECONDS = 0.5;
constexpr double RISE_SECONDS = 0.45;
constexpr double RISE_FADE_DELAY_SECONDS = 0.25;
constexpr double RISE_FADE_SECONDS = 0.2;
constexpr double SPIN_OUT_SECONDS = 0.5;
constexpr double SWELL_SECONDS = 0.12;
constexpr double BURST_SECONDS = 0.2;
constexpr double BURST_FADE_DELAY_SECONDS = 0.2;
constexpr double BURST_FADE_SECONDS = 0.12;
constexpr double FLIP_AWAY_SECONDS = 0.28;
constexpr double THROW_SECONDS = 0.45;
constexpr float FULL_TURN = 360.0f;
constexpr float TOSS_ANGLE = 12.0f;
constexpr float FALL_ANGLE = 14.0f;
constexpr float THROW_ANGLE = 25.0f;
constexpr float POP_START_SCALE = 0.6f;
constexpr float BURST_SCALE = 1.12f;
constexpr float JUMP_EXTRA_LIFT = 60.0f;
constexpr float BOUNCE_HEIGHT_RATIO = 0.5f;
constexpr float SECOND_BOUNCE_RATIO = 0.35f;
constexpr float THIRD_BOUNCE_RATIO = 0.1f;
constexpr float HALF = 0.5f;

MotionPlan restingPlan(const MotionContext& context)
{
    MotionPlan plan;
    plan.translateX = Track(context.restX);
    plan.translateY = Track(context.restY);

    return plan;
}

// Flight from the original capture to the corner: position and scale share one curve, so the corner moves straight.
MotionPlan flight(const MotionContext& context, double seconds, Easing easing)
{
    MotionPlan plan;
    plan.translateX = Track(context.startX).to(context.restX, seconds, easing);
    plan.translateY = Track(context.startY).to(context.restY, seconds, easing);
    plan.scaleX = Track(context.startScaleX).to(1.0f, seconds, easing);
    plan.scaleY = Track(context.startScaleY).to(1.0f, seconds, easing);

    return plan;
}

void setPivot(MotionPlan& plan, const Track& track)
{
    plan.pivotX = track;
    plan.pivotY = track;
}

// ---------- Entries ----------

MotionPlan smoothFlight(const MotionContext& context)
{
    return flight(context, FLIGHT_SECONDS, Easing::EaseOutCubic);
}

MotionPlan spring(const MotionContext& context)
{
    MotionPlan plan = flight(context, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.scaleX = Track(context.startScaleX).to(1.0f, LONG_FLIGHT_SECONDS, Easing::EaseOutBack);
    plan.scaleY = Track(context.startScaleY).to(1.0f, LONG_FLIGHT_SECONDS, Easing::EaseOutBack);

    return plan;
}

// Different curves for horizontal and vertical movement draw an arc.
MotionPlan arc(const MotionContext& context)
{
    MotionPlan plan = flight(context, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.translateY = Track(context.startY).to(context.restY, LONG_FLIGHT_SECONDS, Easing::EaseInOut);

    return plan;
}

// First shrinks in place around its center, then slides to the corner.
MotionPlan shrinkThenSlide(const MotionContext& context)
{
    const float centerX = context.startX + context.startScaleX * context.width * HALF;
    const float centerY = context.startY + context.startScaleY * context.height * HALF;
    const float middleX = centerX - context.width * HALF;
    const float middleY = centerY - context.height * HALF;

    MotionPlan plan;
    plan.scaleX = Track(context.startScaleX).to(1.0f, SHRINK_SECONDS, Easing::EaseInOut);
    plan.scaleY = Track(context.startScaleY).to(1.0f, SHRINK_SECONDS, Easing::EaseInOut);
    plan.translateX = Track(context.startX)
                          .to(middleX, SHRINK_SECONDS, Easing::EaseInOut)
                          .to(context.restX, SLIDE_SECONDS, Easing::EaseOutCubic);
    plan.translateY = Track(context.startY)
                          .to(middleY, SHRINK_SECONDS, Easing::EaseInOut)
                          .to(context.restY, SLIDE_SECONDS, Easing::EaseOutCubic);

    return plan;
}

MotionPlan spinIn(const MotionContext& context)
{
    MotionPlan plan = flight(context, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.rotation = Track(-FULL_TURN).to(0.0f, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);

    return plan;
}

// Like a photo tossed on a table: tilts while flying and settles with a wobble.
MotionPlan tossedPhoto(const MotionContext& context)
{
    MotionPlan plan = flight(context, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.rotation = Track(0.0f)
                        .to(TOSS_ANGLE, TILT_SECONDS, Easing::EaseOutCubic)
                        .to(0.0f, TILT_SECONDS, Easing::EaseOutBack);

    return plan;
}

MotionPlan jump(const MotionContext& context)
{
    const float highest = std::min(context.startY, context.restY) - context.height - JUMP_EXTRA_LIFT;
    const float peak = std::max(context.areaTop + context.outer, highest);
    MotionPlan plan = flight(context, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.translateX = Track(context.startX).to(context.restX, LONG_FLIGHT_SECONDS, Easing::EaseInOut);
    plan.translateY = Track(context.startY)
                          .to(peak, JUMP_UP_SECONDS, Easing::EaseOutCubic)
                          .to(context.restY, JUMP_DOWN_SECONDS, Easing::EaseInCubic);

    return plan;
}

// Arrives a little above the corner and bounces three times before stopping.
MotionPlan bounce(const MotionContext& context)
{
    const float height = context.height * BOUNCE_HEIGHT_RATIO;
    const float rest = context.restY;
    MotionPlan plan = flight(context, BOUNCE_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.translateY = Track(context.startY)
                          .to(rest - height, BOUNCE_FLIGHT_SECONDS, Easing::EaseOutCubic)
                          .to(rest, FIRST_DROP_SECONDS, Easing::EaseInCubic)
                          .to(rest - height * SECOND_BOUNCE_RATIO, SECOND_BOUNCE_SECONDS, Easing::EaseOutCubic)
                          .to(rest, SECOND_BOUNCE_SECONDS, Easing::EaseInCubic)
                          .to(rest - height * THIRD_BOUNCE_RATIO, THIRD_BOUNCE_SECONDS, Easing::EaseOutCubic)
                          .to(rest, THIRD_BOUNCE_SECONDS, Easing::EaseInCubic);

    return plan;
}

// Appears directly in the corner, growing from its center.
MotionPlan popIn(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    setPivot(plan, Track(POP_START_SCALE).to(1.0f, POP_SECONDS, Easing::EaseOutBack));
    plan.opacity = Track(0.0f).to(1.0f, FADE_IN_SECONDS, Easing::EaseOutCubic);

    return plan;
}

// Flips like a card halfway through the flight.
MotionPlan cardFlipIn(const MotionContext& context)
{
    MotionPlan plan = flight(context, LONG_FLIGHT_SECONDS, Easing::EaseOutCubic);
    plan.pivotX = Track(1.0f)
                      .to(0.0f, FLIP_HALF_SECONDS, Easing::EaseInOut)
                      .to(1.0f, FLIP_HALF_SECONDS, Easing::EaseOutCubic);

    return plan;
}

// ---------- Exits ----------

MotionPlan slideRight(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    plan.translateX = Track(context.restX).to(context.areaRight + context.outer, EXIT_SECONDS, Easing::EaseInBack);

    return plan;
}

MotionPlan fadeOut(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    plan.opacity = Track(1.0f).to(0.0f, FADE_OUT_SECONDS, Easing::EaseInOut);

    return plan;
}

MotionPlan shrinkAway(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    setPivot(plan, Track(1.0f).to(0.0f, SHRINK_AWAY_SECONDS, Easing::EaseInBack));
    plan.opacity = Track(1.0f).hold(SHRINK_FADE_DELAY_SECONDS).to(0.0f, SHRINK_FADE_SECONDS, Easing::Linear);

    return plan;
}

MotionPlan fall(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    plan.translateY = Track(context.restY).to(context.areaBottom + context.outer, FALL_SECONDS, Easing::EaseInCubic);
    plan.rotation = Track(0.0f).to(FALL_ANGLE, FALL_SECONDS, Easing::EaseInCubic);

    return plan;
}

MotionPlan rise(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    const float above = context.areaTop - context.height - context.outer;
    plan.translateY = Track(context.restY).to(above, RISE_SECONDS, Easing::EaseInBack);
    plan.opacity = Track(1.0f).hold(RISE_FADE_DELAY_SECONDS).to(0.0f, RISE_FADE_SECONDS, Easing::Linear);

    return plan;
}

MotionPlan slideDown(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    plan.translateY = Track(context.restY).to(context.areaBottom + context.outer, EXIT_SECONDS, Easing::EaseInBack);

    return plan;
}

MotionPlan spinOut(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    plan.rotation = Track(0.0f).to(FULL_TURN, SPIN_OUT_SECONDS, Easing::EaseInCubic);
    setPivot(plan, Track(1.0f).to(0.0f, SPIN_OUT_SECONDS, Easing::EaseInCubic));

    return plan;
}

// Swells a little and pops.
MotionPlan burst(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    setPivot(plan, Track(1.0f)
                       .to(BURST_SCALE, SWELL_SECONDS, Easing::EaseOutCubic)
                       .to(0.0f, BURST_SECONDS, Easing::EaseInCubic));
    plan.opacity = Track(1.0f).hold(BURST_FADE_DELAY_SECONDS).to(0.0f, BURST_FADE_SECONDS, Easing::Linear);

    return plan;
}

MotionPlan cardFlipOut(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    plan.pivotX = Track(1.0f).to(0.0f, FLIP_AWAY_SECONDS, Easing::EaseInCubic);

    return plan;
}

// Thrown up and to the right while spinning.
MotionPlan throwAway(const MotionContext& context)
{
    MotionPlan plan = restingPlan(context);
    const float right = context.areaRight + context.outer + context.width;
    const float up = context.restY - (context.restY - context.areaTop) * HALF;
    plan.translateX = Track(context.restX).to(right, THROW_SECONDS, Easing::EaseInCubic);
    plan.translateY = Track(context.restY).to(up, THROW_SECONDS, Easing::EaseOutCubic);
    plan.rotation = Track(0.0f).to(THROW_ANGLE, THROW_SECONDS, Easing::EaseInCubic);

    return plan;
}

constexpr std::array<MotionStyle, MOTION_STYLE_COUNT> ENTRY_STYLES{{
    {L"Voo suave", smoothFlight},
    {L"Mola", spring},
    {L"Arco", arc},
    {L"Encolher e deslizar", shrinkThenSlide},
    {L"Rodopio", spinIn},
    {L"Foto jogada", tossedPhoto},
    {L"Salto", jump},
    {L"Quique", bounce},
    {L"Surgir no canto", popIn},
    {L"Virar carta", cardFlipIn},
}};

constexpr std::array<MotionStyle, MOTION_STYLE_COUNT> EXIT_STYLES{{
    {L"Deslizar para a direita", slideRight},
    {L"Desvanecer", fadeOut},
    {L"Encolher", shrinkAway},
    {L"Cair", fall},
    {L"Subir", rise},
    {L"Deslizar para baixo", slideDown},
    {L"Rodopio", spinOut},
    {L"Estourar", burst},
    {L"Virar carta", cardFlipOut},
    {L"Arremessar", throwAway},
}};

}

double MotionPlan::duration() const
{
    double longest = 0.0;

    for (const Track* track : {&translateX, &translateY, &scaleX, &scaleY, &pivotX, &pivotY, &rotation, &opacity}) {
        longest = std::max(longest, track->duration());
    }

    return longest;
}

const std::array<MotionStyle, MOTION_STYLE_COUNT>& entryStyles()
{
    return ENTRY_STYLES;
}

const std::array<MotionStyle, MOTION_STYLE_COUNT>& exitStyles()
{
    return EXIT_STYLES;
}
