#pragma once

#include <JuceHeader.h>
#include <vector>

//==============================================================================
// Pitch detection (YIN algorithm) for the built-in tuner.
// Runs on the UI thread on a decimated copy of the input signal.
struct PitchResult
{
    bool  valid = false;
    float frequency = 0.0f;
};

inline PitchResult detectPitchYin (const float* x, int numSamples, float sampleRate,
                                   float minHz, float maxHz)
{
    PitchResult result;

    const int minLag = std::max (2, (int) (sampleRate / maxHz));
    const int maxLag = std::min ((int) (sampleRate / minHz), numSamples / 2);
    const int w      = numSamples - maxLag;

    if (w < 64 || maxLag <= minLag + 2)
        return result;

    // too quiet = no note
    double energy = 0.0;
    for (int i = 0; i < w; ++i)
        energy += (double) x[i] * x[i];
    if (std::sqrt (energy / w) < 0.004)
        return result;

    // cumulative mean normalised difference function
    std::vector<float> cmnd ((size_t) maxLag + 1, 1.0f);
    double running = 0.0;

    for (int tau = 1; tau <= maxLag; ++tau)
    {
        double d = 0.0;
        for (int j = 0; j < w; ++j)
        {
            const double diff = (double) x[j] - (double) x[j + tau];
            d += diff * diff;
        }

        running += d;
        cmnd[(size_t) tau] = running > 0.0 ? (float) (d * tau / running) : 1.0f;
    }

    // first dip below the threshold, then walk down to its minimum
    int best = -1;
    for (int tau = minLag; tau < maxLag; ++tau)
    {
        if (cmnd[(size_t) tau] < 0.15f)
        {
            while (tau + 1 < maxLag && cmnd[(size_t) tau + 1] < cmnd[(size_t) tau])
                ++tau;
            best = tau;
            break;
        }
    }

    if (best < 0)
        return result;

    // parabolic interpolation for sub-sample accuracy
    float tauF = (float) best;
    if (best > 1 && best < maxLag)
    {
        const float a = cmnd[(size_t) best - 1], b = cmnd[(size_t) best], c = cmnd[(size_t) best + 1];
        const float denom = a - 2.0f * b + c;
        if (std::abs (denom) > 1.0e-9f)
            tauF += 0.5f * (a - c) / denom;
    }

    result.valid = true;
    result.frequency = sampleRate / tauF;
    return result;
}
