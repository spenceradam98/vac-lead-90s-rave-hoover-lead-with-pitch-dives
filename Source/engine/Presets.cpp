#include "Presets.h"

namespace vl
{
const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = {
        { "Vacuum Hoover", "Hoover", {
            { Voices, 7 }, { Detune, 0.42f }, { Spread, 0.9f }, { PwmMix, 0.8f }, { PwmDepth, 0.55f }, { PwmRate, 0.9f },
            { Sub, 0.35f }, { Dive, -12 }, { DiveTime, 220 }, { DiveCurve, 0.55f }, { Fall, -7 }, { FallTime, 500 },
            { Mode, 1 }, { Glide, 90 }, { Noise, 0.3f }, { SweepFrom, 9000 }, { SweepTo, 450 }, { SweepTime, 500 },
            { Cutoff, 4200 }, { Reso, 0.25f }, { FEnvAmt, 0.3f }, { ChorusMix, 0.65f }, { ChorusDepth, 0.7f }, { Drive, 0.3f },
            { Release, 450 } } },
        { "Warehouse Dive", "Hoover", {
            { Voices, 7 }, { Detune, 0.5f }, { PwmMix, 0.9f }, { PwmDepth, 0.6f }, { Dive, -24 }, { DiveTime, 420 }, { DiveCurve, 0.75f },
            { Fall, -12 }, { FallTime, 700 }, { Mode, 1 }, { Glide, 140 }, { Noise, 0.35f }, { SweepFrom, 12000 }, { SweepTo, 300 },
            { SweepTime, 800 }, { Cutoff, 3500 }, { Reso, 0.3f }, { ChorusMix, 0.7f }, { Drive, 0.4f }, { Release, 600 } } },
        { "Rise From Below", "Hoover", {
            { Voices, 6 }, { Detune, 0.38f }, { PwmMix, 0.7f }, { Dive, -36 }, { DiveTime, 900 }, { DiveCurve, 0.35f },
            { Mode, 2 }, { Glide, 120 }, { Noise, 0.2f }, { SweepFrom, 300 }, { SweepTo, 8000 }, { SweepTime, 900 },
            { Cutoff, 2500 }, { FEnvAmt, 0.5f }, { FAttack, 600 }, { FSustain, 0.6f }, { ChorusMix, 0.6f } } },
        { "Siren Swoop", "Hoover", {
            { Voices, 5 }, { Detune, 0.3f }, { PwmMix, 0.6f }, { Dive, 12 }, { DiveTime, 300 }, { DiveCurve, 0.5f },
            { Fall, -24 }, { FallTime, 900 }, { Mode, 1 }, { Glide, 250 }, { Vibrato, 0.25f }, { VibRate, 6.5f },
            { Noise, 0.15f }, { Cutoff, 6000 }, { ChorusMix, 0.5f }, { Release, 900 } } },
        { "Dark Mentor", "Hoover", {
            { Voices, 7 }, { Detune, 0.55f }, { PwmMix, 1.0f }, { Width, 0.3f }, { PwmDepth, 0.7f }, { PwmRate, 0.4f }, { Sub, 0.6f },
            { Octave, 1 }, { Dive, -7 }, { DiveTime, 140 }, { Mode, 1 }, { Glide, 60 }, { Noise, 0.25f }, { SweepFrom, 5000 },
            { SweepTo, 200 }, { Cutoff, 1800 }, { Reso, 0.35f }, { FEnvAmt, 0.45f }, { ChorusMix, 0.75f }, { Drive, 0.55f } } },
        { "Poly Hoover Stab", "Stab", {
            { Voices, 5 }, { Detune, 0.4f }, { PwmMix, 0.75f }, { Dive, -5 }, { DiveTime, 90 }, { Noise, 0.2f }, { SweepTime, 200 },
            { Cutoff, 3000 }, { FEnvAmt, 0.55f }, { FDecay, 260 }, { FSustain, 0.1f }, { Decay, 380 }, { Sustain, 0.3f },
            { Release, 250 }, { ChorusMix, 0.6f } } },
        { "Rave Organ Chord", "Stab", {
            { Voices, 3 }, { Detune, 0.2f }, { PwmMix, 0.3f }, { Width, 0.25f }, { PwmDepth, 0.2f }, { Sub, 0.2f }, { Dive, 0 },
            { Noise, 0.05f }, { Cutoff, 5000 }, { FEnvAmt, 0.25f }, { FDecay, 200 }, { Decay, 300 }, { Sustain, 0.6f },
            { Release, 200 }, { ChorusMix, 0.35f } } },
        { "Hardcore Hit", "Stab", {
            { Voices, 7 }, { Detune, 0.6f }, { PwmMix, 0.85f }, { Dive, -12 }, { DiveTime, 60 }, { DiveCurve, 0.8f },
            { Noise, 0.4f }, { SweepFrom, 14000 }, { SweepTo, 1000 }, { SweepTime, 150 }, { Cutoff, 7000 }, { FEnvAmt, 0.4f },
            { FDecay, 150 }, { Decay, 220 }, { Sustain, 0.0f }, { Release, 180 }, { Drive, 0.6f }, { ChorusMix, 0.55f } } },
        { "Glide Lead", "Lead", {
            { Voices, 4 }, { Detune, 0.25f }, { Spread, 0.6f }, { PwmMix, 0.4f }, { Dive, 0 }, { Mode, 2 }, { Glide, 180 },
            { Vibrato, 0.15f }, { Noise, 0.05f }, { Cutoff, 3800 }, { Reso, 0.3f }, { FEnvAmt, 0.3f }, { ChorusMix, 0.4f } } },
        { "Acid Vac", "Lead", {
            { Voices, 2 }, { Detune, 0.15f }, { Spread, 0.3f }, { PwmMix, 0.5f }, { Sub, 0.4f }, { Dive, -2 }, { DiveTime, 40 },
            { Mode, 2 }, { Glide, 70 }, { Noise, 0.0f }, { Cutoff, 600 }, { Reso, 0.7f }, { FEnvAmt, 0.7f }, { FDecay, 220 },
            { FSustain, 0.05f }, { KeyTrack, 0.3f }, { Drive, 0.5f }, { ChorusMix, 0.2f } } },
        { "Supersaw Anthem", "Lead", {
            { Voices, 7 }, { Detune, 0.45f }, { Spread, 1.0f }, { PwmMix, 0.0f }, { Dive, 0 }, { Noise, 0.08f }, { SweepFrom, 10000 },
            { SweepTo, 6000 }, { Cutoff, 9000 }, { FEnvAmt, 0.1f }, { Attack, 15 }, { Release, 700 }, { ChorusMix, 0.5f } } },
        { "Screamer", "Lead", {
            { Voices, 5 }, { Detune, 0.3f }, { PwmMix, 0.7f }, { Width, 0.15f }, { Octave, 3 }, { Dive, 5 }, { DiveTime, 120 },
            { Mode, 1 }, { Glide, 50 }, { Vibrato, 0.2f }, { Noise, 0.2f }, { SweepFrom, 4000 }, { SweepTo, 9000 },
            { Cutoff, 7000 }, { Reso, 0.4f }, { Drive, 0.7f }, { ChorusMix, 0.45f } } },
        { "Hoover Bass", "Bass", {
            { Voices, 5 }, { Detune, 0.35f }, { PwmMix, 0.8f }, { Sub, 0.7f }, { Octave, 1 }, { Dive, -12 }, { DiveTime, 110 },
            { Mode, 1 }, { Glide, 60 }, { Noise, 0.15f }, { SweepFrom, 3000 }, { SweepTo, 150 }, { SweepTime, 250 },
            { Cutoff, 1400 }, { FEnvAmt, 0.4f }, { FDecay, 300 }, { KeyTrack, 0.2f }, { ChorusMix, 0.35f }, { Drive, 0.45f } } },
        { "Reese Pressure", "Bass", {
            { Voices, 2 }, { Detune, 0.28f }, { Spread, 0.25f }, { PwmMix, 0.2f }, { Sub, 0.5f }, { Octave, 1 }, { Dive, 0 },
            { Mode, 2 }, { Glide, 40 }, { Noise, 0.0f }, { Cutoff, 900 }, { Reso, 0.15f }, { FEnvAmt, 0.15f },
            { ChorusMix, 0.15f }, { Drive, 0.35f } } },
        { "Noise Riser", "FX", {
            { Voices, 3 }, { PwmMix, 0.5f }, { Dive, -36 }, { DiveTime, 3000 }, { DiveCurve, 0.1f }, { Noise, 0.85f },
            { SweepFrom, 200 }, { SweepTo, 14000 }, { SweepTime, 3500 }, { NoiseQ, 6 }, { Cutoff, 1500 }, { FEnvAmt, 0.6f },
            { FAttack, 3000 }, { FSustain, 1.0f }, { Attack, 1500 }, { Release, 1200 }, { ChorusMix, 0.7f } } },
        { "Falling Vac", "FX", {
            { Voices, 7 }, { Detune, 0.5f }, { PwmMix, 0.9f }, { Dive, 7 }, { DiveTime, 200 }, { Fall, -36 }, { FallTime, 1800 },
            { Mode, 1 }, { Noise, 0.4f }, { SweepFrom, 8000 }, { SweepTo, 120 }, { SweepTime, 2000 }, { Cutoff, 5000 },
            { Release, 2000 }, { ChorusMix, 0.7f }, { Drive, 0.3f } } },
    };
    return list;
}

std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = d[i].def;
    return v;
}

std::array<float, NumParams> presetValues (int index)
{
    auto v = defaultValues();
    const auto& list = factoryPresets();
    if (index < 0 || index >= (int) list.size()) return v;
    for (const auto& [p, value] : list[(size_t) index].values) v[(size_t) p] = value;
    return v;
}
} // namespace vl
