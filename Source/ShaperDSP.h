#pragma once

#include <cmath>
#include <vector>
#include <algorithm>

// Transient shaper core. Level-independent (works in dB on envelope differences),
// so it reacts the same to quiet and loud material — no threshold to set.
namespace uts
{
inline constexpr int numBands = 3;

inline float coefMs (double ms, double sr)
{
    return (float) std::exp (-1.0 / (std::max (0.01, ms) * 0.001 * sr));
}

inline float toDb (float lin) { return 20.0f * std::log10 (lin + 1.0e-9f); }
inline float fromDb (float db) { return std::pow (10.0f, db * 0.05f); }

// Peak follower with separate attack / release
struct Follower
{
    float env = 0.0f;
    float a = 0.0f, r = 0.0f;
    void set (double attackMs, double releaseMs, double sr) { a = coefMs (attackMs, sr); r = coefMs (releaseMs, sr); }
    float process (float x)
    {
        const float c = x > env ? a : r;
        env = x + c * (env - x);
        return env;
    }
    void reset() { env = 0.0f; }
};

struct Settings
{
    float attack = 0.0f;   // -1..1
    float sustain = 0.0f;  // -1..1
    float atkTimeMs = 15.0f;  // how long the "punch" window is
    float susTimeMs = 250.0f; // how long the tail detector holds
};

// One detector (stereo-linked) producing a gain in dB per sample
class Shaper
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        reset();
        lastAtk = lastSus = -1.0f;
        smooth = coefMs (0.6, sr);
    }

    void reset()
    {
        for (auto* f : { &atkFast, &atkSlow, &susLong, &susShort })
            f->reset();
        gainDb = 0.0f;
    }

    void update (const Settings& s)
    {
        set = s;
        if (s.atkTimeMs != lastAtk)
        {
            lastAtk = s.atkTimeMs;
            // fast follower catches the hit, slow one lags behind for atkTime
            atkFast.set (0.08 + 0.02 * s.atkTimeMs, 60.0 + s.atkTimeMs, sr);
            atkSlow.set (s.atkTimeMs, 60.0 + s.atkTimeMs, sr);
        }
        if (s.susTimeMs != lastSus)
        {
            lastSus = s.susTimeMs;
            susLong.set (1.0, s.susTimeMs, sr);
            susShort.set (1.0, 35.0, sr);
        }
    }

    // x = stereo-linked detector input (|L| max |R|). Returns linear gain.
    float process (float x)
    {
        const float f = atkFast.process (x);
        const float s = atkSlow.process (x);
        const float l = susLong.process (x);
        const float sh = susShort.process (x);

        const float transient = std::clamp (toDb (f) - toDb (s), 0.0f, 36.0f);
        const float tail = std::clamp (toDb (l) - toDb (sh), 0.0f, 36.0f);

        // fade the effect out in near-silence so noise floors don't pump
        const float gate = std::clamp ((toDb (l) + 72.0f) / 12.0f, 0.0f, 1.0f);

        float target = set.attack * 0.8f * transient + set.sustain * (set.sustain > 0.0f ? 1.2f : 1.6f) * tail;
        target = std::clamp (target * gate, -36.0f, 18.0f);

        gainDb = target + smooth * (gainDb - target);
        return fromDb (gainDb);
    }

    float currentGainDb() const { return gainDb; }

private:
    double sr = 44100.0;
    Settings set;
    float lastAtk = -1.0f, lastSus = -1.0f;
    Follower atkFast, atkSlow, susLong, susShort;
    float gainDb = 0.0f, smooth = 0.0f;
};

// Integer delay line used for lookahead
struct Delay
{
    std::vector<float> buf;
    int w = 0;
    void prepare (int maxSamples) { buf.assign ((size_t) std::max (1, maxSamples + 1), 0.0f); w = 0; }
    float process (float x, int d)
    {
        buf[(size_t) w] = x;
        int r = w - d;
        if (r < 0) r += (int) buf.size();
        const float y = buf[(size_t) r];
        if (++w >= (int) buf.size()) w = 0;
        return y;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
};

// Soft clipper: clean below the knee, smooth rounding up to 0 dBFS
inline float softClip (float x)
{
    constexpr float knee = 0.72f, ceiling = 0.989f; // ceiling ≈ -0.1 dBFS
    const float a = std::abs (x);
    if (a <= knee)
        return x;
    const float range = ceiling - knee;
    const float y = knee + range * std::tanh ((a - knee) / range);
    return x < 0.0f ? -y : y;
}
} // namespace uts
