// One Vac Lead voice: a stack of up to 7 detuned PWM saws plus a sub, a resonant low-pass per
// channel, a swept band-pass noise layer, and the pitch dive / fall envelope.
#pragma once

#include "Dsp.h"
#include "Params.h"

#include <array>

namespace vl
{
constexpr int kMaxStack = 7;
constexpr int kControlRate = 16;   // samples between pitch / filter coefficient updates

// Parameter values converted to the units the voices use. Built once per block when the knobs move.
struct Settings
{
    int stack = 5;
    float detuneCents = 0, spread = 0, pwmMix = 0, width = 0.5f, pwmDepth = 0, sub = 0;
    int octave = 0;
    float dive = 0, diveTime = 0.1f, diveCurve = 0.5f, fall = 0, fallTime = 0.4f;
    int mode = 0;              // 0 poly, 1 mono, 2 legato
    float glideTime = 0;       // seconds
    float bendRange = 2;
    float noise = 0, sweepFrom = 7000, sweepTo = 500, sweepTime = 0.4f, noiseQ = 3;
    float cutoff = 5000, reso = 0.2f, fenvAmt = 0, keyTrack = 0.5f;
    float fa = 0.002f, fd = 0.4f, fs = 0.3f, fr = 0.3f;
    float aa = 0.003f, ad = 0.6f, as = 0.85f, ar = 0.35f;
    float velAmt = 0.5f;
};

Settings makeSettings (const float* values);   // values indexed by P

// Shape of the dive: offset in semitones at time t (seconds) after note on.
inline float diveOffset (const Settings& s, float t)
{
    if (s.dive == 0.0f || t >= s.diveTime) return 0.0f;
    const float x = 1.0f - t / s.diveTime;              // 1 -> 0
    return s.dive * std::pow (x, 1.0f + 4.0f * s.diveCurve);
}

// Shape of the release fall: offset in semitones at time t (seconds) after note off.
inline float fallOffset (const Settings& s, float t)
{
    if (s.fall == 0.0f) return 0.0f;
    const float x = std::min (1.0f, t / s.fallTime);
    return s.fall * x * x;                                // accelerating, like a tape stop
}

struct ModState   // engine-wide modulation, advanced per sample by the engine
{
    float pwmLfo = 0;      // radians
    float vibrato = 0;     // semitones, already scaled by depth
    float bend = 0;        // semitones
};

class Voice
{
public:
    int note = -1;
    float velocity = 1;
    bool gate = false;
    uint64_t age = 0;     // order of note-ons, for stealing

    void prepare (double sampleRate, uint64_t seed) { fs = sampleRate; rng = Rng (seed); }
    bool active() const { return amp.active(); }
    float level() const { return amp.level; }

    // Start (or move) the voice. glideFrom < 0 means no glide. retrigger restarts the envelopes and the dive.
    void start (int midiNote, float vel, float glideFrom, bool retrigger, const Settings& s)
    {
        const bool wasActive = active();
        note = midiNote;
        velocity = vel;
        gate = true;
        target = (float) midiNote;
        if (glideFrom >= 0 && s.glideTime > 0.0005f)
        {
            pitch = glideFrom;
            glideSamples = std::max (1.0, s.glideTime * fs);
            glideStep = (float) ((target - pitch) / glideSamples);
        }
        else { pitch = target; glideSamples = 0; glideStep = 0; }

        if (retrigger || ! wasActive)
        {
            tOn = 0; released = false; tOff = 0;
            amp.gate (true); fenv.gate (true);
            if (! wasActive)
            {
                for (auto& p : phase) p = rng.uni();
                subPhase = 0;
                for (auto& f : filt) f.reset();
                noiseFilt.reset();
                ctrl = 0;
            }
        }
        else if (released)
        {   // legato return to a held note after the gate closed: open the gate again without restarting the dive
            released = false; tOff = 0;
            amp.gate (true, false); fenv.gate (true, false);
        }
    }

    void release() { if (gate) { gate = false; released = true; tOff = 0; amp.gate (false); fenv.gate (false); } }
    void kill() { amp.kill(); fenv.kill(); gate = false; note = -1; }

    // Adds this voice's output into L and R.
    void render (float* L, float* R, int n, const Settings& s, const ModState* mod)
    {
        const int stack = std::clamp (s.stack, 1, kMaxStack);
        const float norm = 1.0f / std::sqrt ((float) stack);
        const float velGain = 1.0f - s.velAmt + s.velAmt * velocity;
        for (int i = 0; i < n; ++i)
        {
            if (! amp.active()) return;
            if (ctrl == 0) control (s, mod[i], stack);
            if (++ctrl >= kControlRate) ctrl = 0;

            float l = 0, r = 0;
            for (int k = 0; k < stack; ++k)
            {
                float& p = phase[(size_t) k];
                const float dt = inc[(size_t) k];
                const float s1 = blepSaw (p, dt);
                float q = p + width[(size_t) k]; if (q >= 1.0f) q -= 1.0f;
                const float s2 = blepSaw (q, dt);
                const float o = s1 + s.pwmMix * (0.75f * (s1 - s2) - s1);
                l += o * gl[(size_t) k]; r += o * gr[(size_t) k];
                p += dt; if (p >= 1.0f) p -= 1.0f;
            }
            l *= norm; r *= norm;

            if (s.sub > 0.0f)
            {   // band-limited square an octave under the stack
                const float dt = subInc;
                float sq = subPhase < 0.5f ? 1.0f : -1.0f;
                sq += polyBlep (subPhase, dt);
                float h = subPhase + 0.5f; if (h >= 1.0f) h -= 1.0f;
                sq -= polyBlep (h, dt);
                subPhase += dt; if (subPhase >= 1.0f) subPhase -= 1.0f;
                l += sq * s.sub * 0.6f; r += sq * s.sub * 0.6f;
            }

            float lp, bp;
            filt[0].process (l, lp, bp); l = lp;
            filt[1].process (r, lp, bp); r = lp;

            if (s.noise > 0.0f)
            {
                noiseFilt.process (rng.bi(), lp, bp);
                const float nz = bp * s.noise * noiseGain;
                l += nz; r += nz;
            }

            const float a = amp.next() * velGain;
            fenv.next();
            L[i] += l * a; R[i] += r * a;
            ++tOn; if (released) ++tOff;
        }
    }

    float currentPitch() const { return pitch; }
    float lastDive = 0, lastFall = 0;   // offsets at the last control tick (for the editor)

private:
    void control (const Settings& s, const ModState& m, int stack)
    {
        if (glideSamples > 0)
        {
            const double step = std::min<double> (kControlRate, glideSamples);
            pitch += glideStep * (float) step;
            glideSamples -= step;
            if (glideSamples <= 0) { pitch = target; glideSamples = 0; }
        }
        amp.set (fs, s.aa, s.ad, s.as, s.ar);
        fenv.set (fs, s.fa, s.fd, s.fs, s.fr);

        lastDive = diveOffset (s, (float) (tOn / fs));
        lastFall = released ? fallOffset (s, (float) (tOff / fs)) : 0.0f;
        const float base = pitch + 12.0f * (float) s.octave + lastDive + lastFall + m.bend + m.vibrato;
        const double nyq = fs * 0.5;
        for (int k = 0; k < stack; ++k)
        {
            const float pos = stack > 1 ? 2.0f * (float) k / (float) (stack - 1) - 1.0f : 0.0f;   // -1..1
            const float cents = s.detuneCents * pos * (0.6f + 0.4f * std::abs (pos));
            const double hz = std::min (nyq * 0.95, noteToHz (base + cents / 100.0f));
            inc[(size_t) k] = (float) (hz / fs);
            // pan alternates sides so neighbouring detunes land on opposite channels
            const float pan = stack > 1 ? s.spread * ((k & 1) ? 1.0f : -1.0f) * (0.4f + 0.6f * std::abs (pos)) : 0.0f;
            const float ang = (pan + 1.0f) * 0.25f * (float) kPi;
            gl[(size_t) k] = std::cos (ang) * 1.41421356f; gr[(size_t) k] = std::sin (ang) * 1.41421356f;
            const float w = s.width + s.pwmDepth * 0.45f * std::sin (m.pwmLfo + (float) kTwoPi * (float) k / (float) stack);
            width[(size_t) k] = std::clamp (w, 0.03f, 0.97f);
        }
        subInc = (float) (std::min (nyq * 0.95, noteToHz (base - 12.0)) / fs);

        const float env = fenv.level;
        const double oct = s.keyTrack * (pitch - 60.0f) / 12.0f + s.fenvAmt * env * 7.0f;
        const double cut = s.cutoff * std::pow (2.0, oct);
        const double q = 0.5 + s.reso * s.reso * 14.0;
        filt[0].set (fs, cut, q); filt[1].set (fs, cut, q);

        const float x = std::min (1.0f, (float) (tOn / fs) / s.sweepTime);
        const double nhz = s.sweepFrom * std::pow ((double) s.sweepTo / s.sweepFrom, (double) x);
        noiseFilt.set (fs, nhz, s.noiseQ);
        noiseGain = 1.6f * std::sqrt (s.noiseQ);   // keep the band roughly as loud as Q rises
    }

    double fs = 48000;
    Rng rng;
    float pitch = 60, target = 60, glideStep = 0;
    double glideSamples = 0;
    int64_t tOn = 0, tOff = 0;
    bool released = false;
    int ctrl = 0;
    std::array<float, kMaxStack> phase {}, inc {}, width {}, gl {}, gr {};
    float subPhase = 0, subInc = 0, noiseGain = 1;
    std::array<Svf, 2> filt;
    Svf noiseFilt;
    Adsr amp, fenv;
};
} // namespace vl
