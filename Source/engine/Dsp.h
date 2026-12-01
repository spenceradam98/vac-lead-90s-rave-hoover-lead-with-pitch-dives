// Small scalar DSP helpers (no SIMD intrinsics, no -march flags).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vl
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline double noteToHz (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

inline uint64_t mix64 (uint64_t x)
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

// Small deterministic RNG: the same notes always render the same audio.
struct Rng
{
    uint64_t s;
    explicit Rng (uint64_t seed = 1) : s (seed) {}
    uint64_t next() { s = mix64 (s); return s; }
    float uni() { return (float) ((next() >> 40) * (1.0 / 16777216.0)); }
    float bi() { return uni() * 2.0f - 1.0f; }
};

// PolyBLEP residual for a unit step at phase 0 (t in [0,1), dt = phase increment).
inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

// Band-limited saw, -1..1, falling edge at phase 0.
inline float blepSaw (float p, float dt) { return 2.0f * p - 1.0f - polyBlep (p, dt); }

// TPT state-variable filter (Simper). All three outputs.
struct Svf
{
    float g = 0, k = 1.4f, ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0;
    void set (double fs, double hz, double q)
    {
        hz = std::clamp (hz, 10.0, fs * 0.45);
        g = (float) std::tan (kPi * hz / fs);
        k = (float) (1.0 / std::max (0.05, q));
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }
    void process (float x, float& lp, float& bp)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1;
    }
};

// Linear-attack, exponential decay/release ADSR. Times in seconds.
struct Adsr
{
    enum Stage { Idle, Att, Dec, Sus, Rel };
    Stage stage = Idle;
    float level = 0, attInc = 0, decCoef = 0, relCoef = 0, sustain = 1;

    void set (double fs, float a, float d, float s, float r)
    {
        attInc = (float) (1.0 / std::max (1.0, a * fs));
        decCoef = (float) std::exp (-4.6 / std::max (1.0, d * fs));   // -40 dB over the decay time
        relCoef = (float) std::exp (-4.6 / std::max (1.0, r * fs));
        sustain = s;
    }
    void gate (bool on, bool retrigger = true)
    {
        if (on) { if (retrigger || stage == Idle || stage == Rel) stage = Att; }
        else if (stage != Idle) stage = Rel;
    }
    void kill() { stage = Idle; level = 0; }
    bool active() const { return stage != Idle; }
    float next()
    {
        switch (stage)
        {
            case Att: level += attInc; if (level >= 1.0f) { level = 1.0f; stage = Dec; } break;
            case Dec: level = sustain + (level - sustain) * decCoef; if (level - sustain < 1e-4f) { level = sustain; stage = Sus; } break;
            case Sus: level = sustain; break;
            case Rel: level *= relCoef; if (level < 1e-5f) { level = 0; stage = Idle; } break;
            case Idle: default: level = 0; break;
        }
        return level;
    }
};

struct DcBlock
{
    float x1 = 0, y1 = 0, r = 0.995f;
    void set (double fs) { r = (float) std::exp (-kTwoPi * 12.0 / fs); }
    float process (float x) { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
};

// One-pole smoother used for knob changes.
struct Smooth
{
    float v = 0, a = 0;
    void set (double fs, double ms) { a = (float) std::exp (-1.0 / std::max (1.0, ms * 0.001 * fs)); }
    float next (float target) { v = target + a * (v - target); return v; }
};
} // namespace vl
