#ifndef CAPTURA_ANIMATION_H
#define CAPTURA_ANIMATION_H

#include <vector>

#include <windows.h>
#include <dcomp.h>
#include <wrl/client.h>

enum class Easing {
    Linear,
    EaseOutCubic,   // starts fast and ends slowly
    EaseInCubic,    // starts slowly and speeds up
    EaseInOut,      // slow at both ends
    EaseOutBack,    // goes a little past the target and comes back
    EaseInBack,     // pulls back a little before going
};

struct Segment {
    double seconds = 0.0;
    float to = 0.0f;
    Easing easing = Easing::Linear;
};

// Path of one animated value: starts at start and runs through the segments in order.
class Track {
public:
    explicit Track(float start = 0.0f) : m_start(start) {}

    Track& to(float value, double seconds, Easing easing);
    Track& hold(double seconds);

    float start() const { return m_start; }
    float endValue() const;
    double duration() const;
    const std::vector<Segment>& segments() const { return m_segments; }

private:
    float m_start{};
    std::vector<Segment> m_segments;
};

// Value of the curve at u, where u goes from 0 (start) to 1 (end).
[[nodiscard]] float evaluateEasing(Easing easing, float u);

// Animation run by the Windows compositor, in sync with the screen and independent of the app thread.
Microsoft::WRL::ComPtr<IDCompositionAnimation> createAnimation(IDCompositionDevice2* device, const Track& track);

#endif
