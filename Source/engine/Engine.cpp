#include "Engine.h"

#include <cstring>

namespace vl
{
// ---------------------------------------------------------------- chorus
void Chorus::prepare (double sampleRate)
{
    fs = sampleRate;
    int size = 1;
    while (size < (int) (fs * 0.045)) size <<= 1;
    bl.assign ((size_t) size, 0.0f); br.assign ((size_t) size, 0.0f);
    mask = size - 1;
    reset();
}

void Chorus::reset()
{
    std::fill (bl.begin(), bl.end(), 0.0f); std::fill (br.begin(), br.end(), 0.0f);
    w = 0; lfo = 0;
}

float Chorus::tap (const std::vector<float>& buf, float d) const
{
    const float pos = (float) w - d;
    const int i = (int) std::floor (pos);
    const float f = pos - (float) i;
    auto at = [&] (int k) { return buf[(size_t) (k & mask)]; };
    const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
    const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
}

void Chorus::process (float* L, float* R, int n, float mix, float rateHz, float depth)
{
    if (bl.empty()) return;
    const double inc = kTwoPi * rateHz / fs;
    const float base = (float) (0.007 * fs), range = (float) (0.0055 * fs) * depth;
    const float third = (float) (kTwoPi / 3.0), sixth = (float) (kTwoPi / 6.0);
    for (int i = 0; i < n; ++i)
    {
        bl[(size_t) w] = L[i]; br[(size_t) w] = R[i];
        float wl = 0, wr = 0;
        for (int k = 0; k < 3; ++k)
        {
            const float ph = (float) lfo + third * (float) k;
            wl += tap (bl, base + range * (0.5f + 0.5f * std::sin (ph)));
            wr += tap (br, base + range * (0.5f + 0.5f * std::sin (ph + sixth)));
        }
        wl *= (1.0f / 3.0f); wr *= (1.0f / 3.0f);
        L[i] = L[i] * (1.0f - 0.4f * mix) + wl * 0.85f * mix;
        R[i] = R[i] * (1.0f - 0.4f * mix) + wr * 0.85f * mix;
        w = (w + 1) & mask;
        lfo += inc; if (lfo > kTwoPi) lfo -= kTwoPi;
    }
}

// ---------------------------------------------------------------- engine
Engine::Engine()
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) values[(size_t) i] = d[i].def;
    set = makeSettings (values.data());
}

void Engine::prepare (double sampleRate, int maxBlock)
{
    fs = sampleRate;
    mod.assign ((size_t) std::max (1, maxBlock), ModState {});
    for (int i = 0; i < kMaxVoices; ++i) voices[(size_t) i].prepare (fs, 0x5ac1ead0ull + (uint64_t) i * 7919u);
    chorus.prepare (fs);
    dcL.set (fs); dcR.set (fs);
    outGain.set (fs, 20); driveS.set (fs, 20);
    outGain.v = dbToGain (values[Output]); driveS.v = values[Drive];
    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v.kill();
    numHeld = 0; sustainPedal = false; sustained.fill (false);
    pwmPhase = vibPhase = 0; bend = 0; modWheel = 0; lastNotePitch = -1;
    chorus.reset();
    dcL = {}; dcR = {}; dcL.set (fs); dcR.set (fs);
    scope.fill (0.0f);
}

void Engine::setParams (const std::array<float, NumParams>& v)
{
    if (haveValues && v == values) return;
    const int oldMode = set.mode;
    values = v; haveValues = true;
    set = makeSettings (values.data());
    if ((oldMode == 0) != (set.mode == 0))
    {   // switching between poly and mono: release everything so no voice is orphaned
        for (auto& vc : voices) vc.release();
        numHeld = 0;
    }
}

int Engine::findVoice (int note)
{
    for (int i = 0; i < kMaxVoices; ++i) if (voices[(size_t) i].gate && voices[(size_t) i].note == note) return i;
    for (int i = 0; i < kMaxVoices; ++i) if (! voices[(size_t) i].active()) return i;
    // steal: the quietest released voice, else the oldest
    int best = -1; float lowest = 2.0f;
    for (int i = 0; i < kMaxVoices; ++i)
        if (! voices[(size_t) i].gate && voices[(size_t) i].level() < lowest) { lowest = voices[(size_t) i].level(); best = i; }
    if (best >= 0) return best;
    best = 0;
    for (int i = 1; i < kMaxVoices; ++i) if (voices[(size_t) i].age < voices[(size_t) best].age) best = i;
    return best;
}

int Engine::monoTop() const { return numHeld > 0 ? held[(size_t) (numHeld - 1)] : -1; }

void Engine::noteOn (int note, int velocity)
{
    note = std::clamp (note, 0, 127);
    const float vel = std::clamp (velocity / 127.0f, 0.0f, 1.0f);
    sustained[(size_t) note] = false;
    if (set.mode == 0)
    {
        auto& v = voices[(size_t) findVoice (note)];
        const float from = (set.glideTime > 0 && lastNotePitch >= 0) ? lastNotePitch : -1.0f;
        v.start (note, vel, from, true, set);
        v.age = ++ageCounter;
    }
    else
    {
        // keep the held-note stack: remove a repeat, then push on top
        int j = 0;
        for (int i = 0; i < numHeld; ++i) if (held[(size_t) i] != note) held[(size_t) j++] = held[(size_t) i];
        numHeld = j;
        const bool legatoNote = numHeld > 0 && voices[0].gate;
        if (numHeld < 128) held[(size_t) numHeld++] = note;

        auto& v = voices[0];
        for (int i = 1; i < kMaxVoices; ++i) voices[(size_t) i].release();
        const bool retrigger = set.mode == 1 || ! legatoNote;
        float from = -1.0f;
        if (set.mode == 1) from = v.active() ? v.currentPitch() : lastNotePitch;   // Mono: always glide
        else if (legatoNote) from = v.currentPitch();                             // Legato: glide only while held
        v.start (note, vel, from, retrigger, set);
        v.age = ++ageCounter;
    }
    lastNotePitch = (float) note;
}

void Engine::noteOff (int note)
{
    note = std::clamp (note, 0, 127);
    if (sustainPedal) { sustained[(size_t) note] = true; return; }
    if (set.mode == 0)
    {
        for (auto& v : voices) if (v.gate && v.note == note) v.release();
        return;
    }
    int j = 0;
    for (int i = 0; i < numHeld; ++i) if (held[(size_t) i] != note) held[(size_t) j++] = held[(size_t) i];
    numHeld = j;
    auto& v = voices[0];
    if (v.note != note) return;
    const int top = monoTop();
    if (top >= 0)
    {   // fall back to the newest still-held note, gliding, without restarting the envelopes
        v.start (top, v.velocity, v.currentPitch(), false, set);
        lastNotePitch = (float) top;
    }
    else v.release();
}

void Engine::allNotesOff()
{
    for (auto& v : voices) v.release();
    numHeld = 0; sustainPedal = false; sustained.fill (false);
}

void Engine::handle (const MidiEvent& e)
{
    const int type = e.status & 0xF0;
    if (type == 0x90 && e.d2 > 0) noteOn (e.d1, e.d2);
    else if (type == 0x80 || (type == 0x90 && e.d2 == 0)) noteOff (e.d1);
    else if (type == 0xE0)
    {
        const int v = (int) e.d1 | ((int) e.d2 << 7);
        bend = (float) (v - 8192) / 8192.0f;
    }
    else if (type == 0xB0)
    {
        if (e.d1 == 1) modWheel = e.d2 / 127.0f;
        else if (e.d1 == 64)
        {
            const bool down = e.d2 >= 64;
            if (sustainPedal && ! down)
            {
                sustainPedal = false;
                for (int nn = 0; nn < 128; ++nn) if (sustained[(size_t) nn]) { sustained[(size_t) nn] = false; noteOff (nn); }
            }
            sustainPedal = down;
        }
        else if (e.d1 == 123 || e.d1 == 120) allNotesOff();
    }
}

void Engine::process (float* L, float* R, int n, const MidiEvent* events, int numEvents)
{
    std::memset (L, 0, sizeof (float) * (size_t) n);
    std::memset (R, 0, sizeof (float) * (size_t) n);
    if ((int) mod.size() < n) mod.resize ((size_t) n);   // only if the host breaks its promise

    int ev = 0, pos = 0;
    while (pos < n)
    {
        while (ev < numEvents && events[ev].offset <= pos) handle (events[ev++]);
        const int end = ev < numEvents ? std::min (n, std::max (pos + 1, events[ev].offset)) : n;
        const int len = end - pos;

        // per-sample shared modulation for this segment
        const double pwmInc = kTwoPi * values[PwmRate] / fs, vibInc = kTwoPi * values[VibRate] / fs;
        const float vibDepth = std::max (values[Vibrato], modWheel) * 0.6f;
        const float bendSt = bend * set.bendRange;
        for (int i = 0; i < len; ++i)
        {
            auto& m = mod[(size_t) i];
            m.pwmLfo = (float) pwmPhase;
            m.vibrato = vibDepth * (float) std::sin (vibPhase);
            m.bend = bendSt;
            pwmPhase += pwmInc; if (pwmPhase > kTwoPi) pwmPhase -= kTwoPi;
            vibPhase += vibInc; if (vibPhase > kTwoPi) vibPhase -= kTwoPi;
        }
        for (auto& v : voices) if (v.active()) v.render (L + pos, R + pos, len, set, mod.data());
        pos = end;
    }
    while (ev < numEvents) handle (events[ev++]);

    // drive -> chorus -> DC block -> output
    const float targetDrive = values[Drive], targetGain = dbToGain (values[Output]);
    for (int i = 0; i < n; ++i)
    {
        const float d = driveS.next (targetDrive);
        if (d < 1e-4f) continue;   // Drive at 0 is clean
        // blend into the saturator over the first fifth of the knob so turning it up never jumps
        const float g = 1.0f + d * 7.0f, comp = 1.0f / std::sqrt (g), k = std::min (1.0f, d * 5.0f);
        L[i] += k * (std::tanh (L[i] * 0.5f * g) * 2.0f * comp - L[i]);
        R[i] += k * (std::tanh (R[i] * 0.5f * g) * 2.0f * comp - R[i]);
    }
    if (values[ChorusMix] > 0.0005f) chorus.process (L, R, n, values[ChorusMix], values[ChorusRate], values[ChorusDepth]);
    float pk = 0;
    int sw = scopeW.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const float og = outGain.next (targetGain);
        L[i] = dcL.process (L[i]) * og;
        R[i] = dcR.process (R[i]) * og;
        pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])));
        scope[(size_t) sw] = 0.5f * (L[i] + R[i]);
        sw = (sw + 1) % kScopeSize;
    }
    scopeW.store (sw, std::memory_order_release);

    int act = 0; uint64_t newest = 0; float dive = 0;
    for (auto& v : voices)
        if (v.active()) { ++act; if (v.age >= newest) { newest = v.age; dive = v.lastDive + v.lastFall; } }
    numActive.store (act);
    diveNow.store (dive);
    peakNow.store (std::max (pk, peakNow.load() * 0.9f));
}

void Engine::copyScope (float* dest, int count) const
{
    count = std::min (count, kScopeSize);
    const int w = scopeW.load (std::memory_order_acquire);
    for (int i = 0; i < count; ++i) dest[i] = scope[(size_t) ((w - count + i + kScopeSize) % kScopeSize)];
}
} // namespace vl
