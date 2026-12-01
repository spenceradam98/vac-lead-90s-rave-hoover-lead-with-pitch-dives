#include "Params.h"
#include "Voice.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace vl
{
int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

std::string formatValue (int index, float v)
{
    const auto& d = paramDefs()[index];
    const std::string unit (d.unit);
    char buf[64];
    if (d.kind == Kind::Choice)
    {
        std::string all (d.choices);
        int k = (int) std::lround (v), i = 0;
        size_t start = 0;
        for (;;)
        {
            const size_t bar = all.find ('|', start);
            if (i == k || bar == std::string::npos) return all.substr (start, bar == std::string::npos ? std::string::npos : bar - start);
            start = bar + 1; ++i;
        }
    }
    if (d.kind == Kind::Bool) return v > 0.5f ? "On" : "Off";
    if (unit == "dB") std::snprintf (buf, sizeof buf, "%s%.1f dB", v > 0 ? "+" : "", v);
    else if (unit == "ms") { if (v >= 1000) std::snprintf (buf, sizeof buf, "%.2f s", v / 1000.0f); else std::snprintf (buf, sizeof buf, "%d ms", (int) std::lround (v)); }
    else if (unit == "Hz") { if (v >= 1000) std::snprintf (buf, sizeof buf, "%.1f kHz", v / 1000.0f); else if (v < 20) std::snprintf (buf, sizeof buf, "%.2f Hz", v); else std::snprintf (buf, sizeof buf, "%d Hz", (int) std::lround (v)); }
    else if (unit == "st") { if (d.kind == Kind::Int) std::snprintf (buf, sizeof buf, "%d st", (int) std::lround (v)); else std::snprintf (buf, sizeof buf, "%s%.1f st", v > 0 ? "+" : "", v); }
    else if (unit == "x") std::snprintf (buf, sizeof buf, "%.1f", v);
    else if (unit == "bip") std::snprintf (buf, sizeof buf, "%s%d%%", v > 0 ? "+" : "", (int) std::lround (v * 100.0f));
    else if (d.kind == Kind::Int) std::snprintf (buf, sizeof buf, "%d", (int) std::lround (v));
    else std::snprintf (buf, sizeof buf, "%d%%", (int) std::lround (v * 100.0f));
    return buf;
}

Settings makeSettings (const float* v)
{
    Settings s;
    s.stack = (int) std::lround (v[Voices]);
    s.detuneCents = 70.0f * std::pow (v[Detune], 1.5f);
    s.spread = v[Spread];
    s.pwmMix = v[PwmMix];
    s.width = v[Width];
    s.pwmDepth = v[PwmDepth];
    s.sub = v[Sub];
    s.octave = (int) std::lround (v[Octave]) - 2;
    s.dive = v[Dive];
    s.diveTime = v[DiveTime] * 0.001f;
    s.diveCurve = v[DiveCurve];
    s.fall = v[Fall];
    s.fallTime = v[FallTime] * 0.001f;
    s.mode = (int) std::lround (v[Mode]);
    s.glideTime = v[Glide] * 0.001f;
    s.bendRange = v[BendRange];
    s.noise = v[Noise];
    s.sweepFrom = v[SweepFrom];
    s.sweepTo = v[SweepTo];
    s.sweepTime = v[SweepTime] * 0.001f;
    s.noiseQ = v[NoiseQ];
    s.cutoff = v[Cutoff];
    s.reso = v[Reso];
    s.fenvAmt = v[FEnvAmt];
    s.keyTrack = v[KeyTrack];
    s.fa = v[FAttack] * 0.001f; s.fd = v[FDecay] * 0.001f; s.fs = v[FSustain]; s.fr = v[FRelease] * 0.001f;
    s.aa = v[Attack] * 0.001f;  s.ad = v[Decay] * 0.001f;  s.as = v[Sustain];  s.ar = v[Release] * 0.001f;
    s.velAmt = v[VelAmt];
    return s;
}
} // namespace vl
