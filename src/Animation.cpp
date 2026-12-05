#include "Animation.h"

#include <array>

using Microsoft::WRL::ComPtr;

namespace {

// Each curve is a polynomial f(u) = a·u + b·u² + c·u³ with u going from 0 to 1 and f(1) = 1,
// which is exactly the cubic segment DirectComposition accepts.
struct EasingPolynomial {
    float linear;
    float quadratic;
    float cubic;
};

// How far the Back curves overshoot. Smaller than the classic 1.70158, so it stays subtle.
constexpr float BACK = 1.2f;

constexpr std::array<EasingPolynomial, 6> EASINGS{{
    {1.0f, 0.0f, 0.0f},                          // Linear
    {3.0f, -3.0f, 1.0f},                         // EaseOutCubic: 1 - (1 - u)³
    {0.0f, 0.0f, 1.0f},                          // EaseInCubic: u³
    {0.0f, 3.0f, -2.0f},                         // EaseInOut: 3u² - 2u³
    {BACK + 3.0f, -2.0f * BACK - 3.0f, BACK + 1.0f},  // EaseOutBack
    {0.0f, -BACK, BACK + 1.0f},                  // EaseInBack
}};

void addSegment(IDCompositionAnimation* animation, double offset, float from, const Segment& segment)
{
    const EasingPolynomial& curve = EASINGS[static_cast<std::size_t>(segment.easing)];
    const auto duration = static_cast<float>(segment.seconds);
    const float distance = segment.to - from;
    animation->AddCubic(offset, from, distance * curve.linear / duration,
                        distance * curve.quadratic / (duration * duration),
                        distance * curve.cubic / (duration * duration * duration));
}

}

float evaluateEasing(Easing easing, float u)
{
    const EasingPolynomial& curve = EASINGS[static_cast<std::size_t>(easing)];
    return u * (curve.linear + u * (curve.quadratic + u * curve.cubic));
}

Track& Track::to(float value, double seconds, Easing easing)
{
    m_segments.push_back(Segment{seconds, value, easing});
    return *this;
}

Track& Track::hold(double seconds)
{
    return to(endValue(), seconds, Easing::Linear);
}

float Track::endValue() const
{
    if (m_segments.empty()) {
        return m_start;
    }

    return m_segments.back().to;
}

double Track::duration() const
{
    double total = 0.0;

    for (const Segment& segment : m_segments) {
        total += segment.seconds;
    }

    return total;
}

ComPtr<IDCompositionAnimation> createAnimation(IDCompositionDevice2* device, const Track& track)
{
    ComPtr<IDCompositionAnimation> animation;

    if (FAILED(device->CreateAnimation(&animation))) {
        return nullptr;
    }

    if (track.segments().empty()) {
        animation->AddCubic(0.0, track.start(), 0.0f, 0.0f, 0.0f);
        return animation;
    }

    double offset = 0.0;
    float from = track.start();

    for (const Segment& segment : track.segments()) {
        addSegment(animation.Get(), offset, from, segment);
        offset += segment.seconds;
        from = segment.to;
    }

    animation->End(offset, from);

    return animation;
}
