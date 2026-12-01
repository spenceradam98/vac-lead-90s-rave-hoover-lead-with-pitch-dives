// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor.
#pragma once

#include <string>

namespace vl
{
enum class Kind { Float, Choice, Bool, Int };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float centre;          // value at 12 o'clock for skewed ranges (0 = linear)
    const char* unit;      // "", "%", "dB", "ms", "Hz", "st", "ct", "bip" (bipolar percent), "x"
    const char* choices;   // '|' separated, for Choice
};

// X(enumName, id, display name, kind, min, max, default, centre, unit, choices)
#define VL_PARAMS(X) \
    /* ---- oscillator stack */ \
    X (Voices,     "voices",      "Stack",          Int,    1, 7, 5, 0, "", "") \
    X (Detune,     "detune",      "Detune",         Float,  0, 1, 0.35f, 0, "%", "") \
    X (Spread,     "spread",      "Spread",         Float,  0, 1, 0.8f, 0, "%", "") \
    X (PwmMix,     "pwm_mix",     "PWM Saw",        Float,  0, 1, 0.65f, 0, "%", "") \
    X (Width,      "width",       "Pulse Width",    Float,  0.05f, 0.95f, 0.5f, 0, "%", "") \
    X (PwmDepth,   "pwm_depth",   "PWM Depth",      Float,  0, 1, 0.45f, 0, "%", "") \
    X (PwmRate,    "pwm_rate",    "PWM Rate",       Float,  0.05f, 12, 0.8f, 1.0f, "Hz", "") \
    X (Sub,        "sub",         "Sub",            Float,  0, 1, 0.3f, 0, "%", "") \
    X (Octave,     "octave",      "Octave",         Choice, 0, 3, 2, 0, "", "-2|-1|0|+1") \
    /* ---- pitch envelope */ \
    X (Dive,       "dive",        "Dive",           Float, -36, 36, -12, 0, "st", "") \
    X (DiveTime,   "dive_time",   "Dive Time",      Float,  1, 3000, 160, 250, "ms", "") \
    X (DiveCurve,  "dive_curve",  "Dive Curve",     Float,  0, 1, 0.6f, 0, "%", "") \
    X (Fall,       "fall",        "Fall",           Float, -36, 12, 0, 0, "st", "") \
    X (FallTime,   "fall_time",   "Fall Time",      Float,  10, 3000, 400, 400, "ms", "") \
    /* ---- voicing and glide */ \
    X (Mode,       "mode",        "Mode",           Choice, 0, 2, 0, 0, "", "Poly|Mono|Legato") \
    X (Glide,      "glide",       "Glide",          Float,  0, 2000, 0, 200, "ms", "") \
    X (BendRange,  "bend_range",  "Bend Range",     Int,    0, 24, 2, 0, "st", "") \
    X (Vibrato,    "vibrato",     "Vibrato",        Float,  0, 1, 0, 0, "%", "") \
    X (VibRate,    "vib_rate",    "Vibrato Rate",   Float,  0.5f, 10, 5.5f, 0, "Hz", "") \
    /* ---- noise sweep layer */ \
    X (Noise,      "noise",       "Noise",          Float,  0, 1, 0.25f, 0, "%", "") \
    X (SweepFrom,  "sweep_from",  "Sweep From",     Float,  80, 16000, 7000, 1200, "Hz", "") \
    X (SweepTo,    "sweep_to",    "Sweep To",       Float,  80, 16000, 500, 1200, "Hz", "") \
    X (SweepTime,  "sweep_time",  "Sweep Time",     Float,  5, 4000, 450, 400, "ms", "") \
    X (NoiseQ,     "noise_q",     "Noise Reso",     Float,  0.5f, 12, 3, 3, "x", "") \
    /* ---- filter */ \
    X (Cutoff,     "cutoff",      "Cutoff",         Float,  40, 20000, 5000, 1500, "Hz", "") \
    X (Reso,       "reso",        "Resonance",      Float,  0, 1, 0.2f, 0, "%", "") \
    X (FEnvAmt,    "fenv_amt",    "Env Amount",     Float, -1, 1, 0.35f, 0, "bip", "") \
    X (KeyTrack,   "key_track",   "Key Track",      Float,  0, 1, 0.5f, 0, "%", "") \
    X (FAttack,    "f_attack",    "F Attack",       Float,  0.5f, 4000, 2, 100, "ms", "") \
    X (FDecay,     "f_decay",     "F Decay",        Float,  5, 6000, 450, 400, "ms", "") \
    X (FSustain,   "f_sustain",   "F Sustain",      Float,  0, 1, 0.3f, 0, "%", "") \
    X (FRelease,   "f_release",   "F Release",      Float,  5, 6000, 300, 400, "ms", "") \
    /* ---- amp */ \
    X (Attack,     "attack",      "Attack",         Float,  0.5f, 4000, 3, 100, "ms", "") \
    X (Decay,      "decay",       "Decay",          Float,  5, 6000, 600, 400, "ms", "") \
    X (Sustain,    "sustain",     "Sustain",        Float,  0, 1, 0.85f, 0, "%", "") \
    X (Release,    "release",     "Release",        Float,  5, 6000, 350, 400, "ms", "") \
    X (VelAmt,     "vel_amt",     "Velocity",       Float,  0, 1, 0.5f, 0, "%", "") \
    /* ---- output */ \
    X (Drive,      "drive",       "Drive",          Float,  0, 1, 0.2f, 0, "%", "") \
    X (ChorusMix,  "chorus_mix",  "Chorus",         Float,  0, 1, 0.5f, 0, "%", "") \
    X (ChorusRate, "chorus_rate", "Chorus Rate",    Float,  0.05f, 5, 0.6f, 0.8f, "Hz", "") \
    X (ChorusDepth,"chorus_depth","Chorus Depth",   Float,  0, 1, 0.6f, 0, "%", "") \
    X (Output,     "output",      "Output",         Float, -24, 12, -6, 0, "dB", "")

enum P : int
{
#define VL_ENUM(e, ...) e,
    VL_PARAMS (VL_ENUM)
#undef VL_ENUM
    NumParams
};

inline const ParamDef* paramDefs()
{
#define VL_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { VL_PARAMS (VL_DEF) };
#undef VL_DEF
    return defs;
}

int paramIndex (const char* id);               // index for an id string, or -1
std::string formatValue (int index, float v);  // display text for a parameter value
} // namespace vl
