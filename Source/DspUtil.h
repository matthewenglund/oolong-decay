#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace dsp40
{
    // Cheap tanh-style soft clipper (exact at +/-3, where it reaches +/-1)
    inline float fastTanh (float x)
    {
        x = juce::jlimit (-3.0f, 3.0f, x);
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    // Polynomial band-limited step: smooths the jump in a saw or pulse so
    // high notes do not alias. t is phase (0..1), dt is phase increment.
    inline float polyBlep (float t, float dt)
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    inline float midiToHz (float note)
    {
        return 440.0f * std::exp2 ((note - 69.0f) / 12.0f);
    }
}
