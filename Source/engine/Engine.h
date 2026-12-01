// The Vac Lead engine: voice allocation (poly / mono / legato with a held-note stack), shared
// modulation, drive, the built-in stereo chorus and the output stage. No JUCE dependency.
#pragma once

#include "Voice.h"

#include <array>
#include <atomic>
#include <vector>

namespace vl
{
constexpr int kMaxVoices = 8;
constexpr int kScopeSize = 2048;

struct MidiEvent
{
    int offset = 0;          // sample offset inside the block
    uint8_t status = 0, d1 = 0, d2 = 0;
};

// Stereo chorus: three modulated taps per channel, the right channel's LFOs a sixth of a cycle later.
class Chorus
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* L, float* R, int n, float mix, float rateHz, float depth);

private:
    float tap (const std::vector<float>& buf, float delaySamples) const;
    double fs = 48000;
    std::vector<float> bl, br;
    int w = 0, mask = 0;
    double lfo = 0;
};

class Engine
{
public:
    Engine();

    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParams (const std::array<float, NumParams>& values);
    const Settings& settings() const { return set; }

    // events must be sorted by offset
    void process (float* L, float* R, int n, const MidiEvent* events, int numEvents);

    void noteOn (int note, int velocity);
    void noteOff (int note);
    void allNotesOff();

    // ---- read by the editor (any thread)
    int activeVoices() const { return numActive.load(); }
    float lastDive() const { return diveNow.load(); }        // semitones, newest voice
    float peak() const { return peakNow.load(); }
    void copyScope (float* dest, int count) const;            // newest `count` mono samples

private:
    void handle (const MidiEvent&);
    int findVoice (int note);
    int monoTop() const;

    double fs = 48000;
    Settings set;
    std::array<float, NumParams> values {};
    bool haveValues = false;
    std::array<Voice, kMaxVoices> voices;
    uint64_t ageCounter = 0;

    // held notes, oldest first (mono / legato priority is the newest)
    std::array<int, 128> held {};
    int numHeld = 0;
    bool sustainPedal = false;
    std::array<bool, 128> sustained {};
    float lastNotePitch = -1;

    // modulation
    std::vector<ModState> mod;
    double pwmPhase = 0, vibPhase = 0;
    float bend = 0, modWheel = 0;

    Chorus chorus;
    DcBlock dcL, dcR;
    Smooth outGain, driveS;

    std::array<float, kScopeSize> scope {};
    std::atomic<int> scopeW { 0 };
    std::atomic<int> numActive { 0 };
    std::atomic<float> diveNow { 0 }, peakNow { 0 };
};
} // namespace vl
