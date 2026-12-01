// Engine tests: parameter table, tuning, band-limiting, the PWM saw, the pitch dive and release
// fall, mono / legato glide and the held-note stack, the noise sweep, poly voice allocation,
// pitch bend and sustain, stereo spread and chorus, block-size independence, every preset at
// three sample rates, and CPU headroom.
#include "Engine.h"
#include "Presets.h"

#include <chrono>
#include <memory>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

using namespace vl;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

using Values = std::array<float, NumParams>;

// One plain saw, no stack, no sub, no noise, no chorus, filter open, flat envelopes.
static Values clean()
{
    auto v = defaultValues();
    v[Voices] = 1; v[Detune] = 0; v[Spread] = 0; v[PwmMix] = 0; v[PwmDepth] = 0; v[Sub] = 0; v[Octave] = 2;
    v[Dive] = 0; v[Fall] = 0; v[Mode] = 0; v[Glide] = 0; v[Vibrato] = 0; v[Noise] = 0;
    v[Cutoff] = 20000; v[Reso] = 0; v[FEnvAmt] = 0; v[KeyTrack] = 0;
    v[Attack] = 0.5f; v[Decay] = 100; v[Sustain] = 1; v[Release] = 50; v[VelAmt] = 0;
    v[Drive] = 0; v[ChorusMix] = 0; v[Output] = 0;
    return v;
}

struct Note { double at, len; int note, vel; };   // seconds

static std::vector<MidiEvent> eventsFor (const std::vector<Note>& notes, double fs)
{
    std::vector<std::pair<int64_t, MidiEvent>> ev;
    for (const auto& n : notes)
    {
        MidiEvent on; on.status = 0x90; on.d1 = (uint8_t) n.note; on.d2 = (uint8_t) n.vel;
        MidiEvent off; off.status = 0x80; off.d1 = (uint8_t) n.note; off.d2 = 0;
        ev.push_back ({ (int64_t) std::llround (n.at * fs), on });
        if (n.len > 0) ev.push_back ({ (int64_t) std::llround ((n.at + n.len) * fs), off });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.first < b.first; });
    std::vector<MidiEvent> out;
    for (auto& [t, e] : ev) { e.offset = (int) t; out.push_back (e); }   // absolute sample positions
    return out;
}

// Render with events at absolute sample positions, cut into blocks.
static void render (Engine& e, double seconds, const std::vector<MidiEvent>& events, std::vector<float>& L, std::vector<float>& R,
                    int block = 256, double fs = 48000.0)
{
    const int total = (int) (seconds * fs);
    L.assign ((size_t) total, 0.0f); R.assign ((size_t) total, 0.0f);
    size_t next = 0;
    std::vector<MidiEvent> local;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        local.clear();
        while (next < events.size() && events[next].offset < pos + n)
        {
            auto ev = events[next++];
            ev.offset = std::max (0, ev.offset - pos);
            local.push_back (ev);
        }
        e.process (L.data() + pos, R.data() + pos, n, local.data(), (int) local.size());
    }
}

static std::unique_ptr<Engine> makeEngine (const Values& v, double fs = 48000.0, int block = 512)
{
    auto e = std::make_unique<Engine>();
    e->prepare (fs, block);
    e->setParams (v);
    return e;
}

static bool allFinite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static double rms (const std::vector<float>& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b && i < x.size(); ++i) s += (double) x[i] * x[i]; return std::sqrt (s / (double) std::max<size_t> (1, b - a)); }
static float peakOf (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }

// Frequency from rising zero crossings (linearly interpolated) between two times.
static double freqAt (const std::vector<float>& x, double fs, double t0, double t1)
{
    const size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    double first = -1, last = -1; int count = 0;
    for (size_t i = a + 1; i < b; ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (double) (i - 1) + x[i - 1] / (double) (x[i - 1] - x[i]);
            if (first < 0) first = t;
            last = t; ++count;
        }
    return count > 1 ? fs * (count - 1) / (last - first) : 0.0;
}

static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -kTwoPi / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl;
            }
        }
    }
}

// Hann-windowed power spectrum of n samples starting at `start`.
static std::vector<double> spectrum (const std::vector<float>& x, size_t start, size_t n)
{
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i) a[i] = x[start + i] * (0.5 - 0.5 * std::cos (kTwoPi * (double) i / (double) n));
    fft (a);
    std::vector<double> p (n / 2);
    for (size_t i = 0; i < n / 2; ++i) p[i] = std::norm (a[i]);
    return p;
}

static double bandPower (const std::vector<double>& p, double fs, size_t n, double hz, int halfWidth = 3)
{
    const int c = (int) std::lround (hz * (double) n / fs);
    double s = 0;
    for (int k = c - halfWidth; k <= c + halfWidth; ++k) if (k > 0 && k < (int) p.size()) s += p[(size_t) k];
    return s;
}

static double centroid (const std::vector<float>& x, double fs, size_t start, size_t n)
{
    const auto p = spectrum (x, start, n);
    double num = 0, den = 0;
    for (size_t k = 1; k < p.size(); ++k) { num += p[k] * (double) k * fs / (double) n; den += p[k]; }
    return den > 0 ? num / den : 0;
}

int main()
{
    const double fs = 48000.0;
    std::vector<float> L, R;

    // ---- parameter table
    {
        std::set<std::string> ids;
        const auto* d = paramDefs();
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "default out of range for %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex(%s)", d[i].id);
            CHECK (d[i].centre == 0 || (d[i].centre > d[i].min && d[i].centre < d[i].max), "centre out of range for %s", d[i].id);
            CHECK (! formatValue (i, d[i].def).empty(), "formatValue empty for %s", d[i].id);
        }
        CHECK (paramIndex ("nope") == -1, "unknown id");
        CHECK (formatValue (Mode, 2) == "Legato", "choice text: %s", formatValue (Mode, 2).c_str());
        CHECK (formatValue (Octave, 0) == "-2", "octave text: %s", formatValue (Octave, 0).c_str());
        CHECK (formatValue (Dive, -12) == "-12.0 st", "dive text: %s", formatValue (Dive, -12).c_str());
        CHECK (formatValue (Cutoff, 2500) == "2.5 kHz", "cutoff text: %s", formatValue (Cutoff, 2500).c_str());
        CHECK (factoryPresets().size() == 16, "16 factory presets (%d)", (int) factoryPresets().size());
        std::set<std::string> names;
        for (size_t p = 0; p < factoryPresets().size(); ++p)
        {
            CHECK (names.insert (factoryPresets()[p].name).second, "duplicate preset name");
            const auto v = presetValues ((int) p);
            for (int i = 0; i < NumParams; ++i)
                CHECK (v[(size_t) i] >= d[i].min && v[(size_t) i] <= d[i].max, "preset %s: %s out of range", factoryPresets()[p].name.c_str(), d[i].id);
        }
    }

    // ---- tuning and octave
    {
        auto e = makeEngine (clean());
        render (*e, 0.5, eventsFor ({ { 0, 0.5, 69, 100 } }, fs), L, R);
        const double f = freqAt (L, fs, 0.1, 0.5);
        CHECK (std::abs (f - 440.0) < 0.2, "A4 plays 440 Hz (%.3f)", f);
        auto v = clean(); v[Octave] = 1;
        auto e2 = makeEngine (v);
        render (*e2, 0.5, eventsFor ({ { 0, 0.5, 69, 100 } }, fs), L, R);
        const double f2 = freqAt (L, fs, 0.1, 0.5);
        CHECK (std::abs (f2 - 220.0) < 0.2, "Octave -1 plays 220 Hz (%.3f)", f2);
    }

    // ---- band-limiting: a 5.3 kHz saw keeps aliases well below the harmonics
    {
        auto e = makeEngine (clean());
        render (*e, 0.6, eventsFor ({ { 0, 0.6, 112, 100 } }, fs), L, R);
        const size_t n = 16384;
        const auto p = spectrum (L, 6000, n);
        const double f0 = noteToHz (112);
        double total = 0, harm = 0;
        for (size_t k = 1; k < p.size(); ++k) total += p[k];
        for (int h = 1; h * f0 < fs * 0.5; ++h) harm += bandPower (p, fs, n, h * f0, 4);
        const double aliasDb = 10.0 * std::log10 (std::max (1e-20, (total - harm) / total));
        // the same saw without the PolyBLEP correction, for comparison
        std::vector<float> naive (L.size());
        double ph = 0;
        for (auto& x : naive) { x = (float) (2.0 * ph - 1.0); ph += f0 / fs; if (ph >= 1.0) ph -= 1.0; }
        const auto pn = spectrum (naive, 6000, n);
        double totalN = 0, harmN = 0;
        for (size_t k = 1; k < pn.size(); ++k) totalN += pn[k];
        for (int h = 1; h * f0 < fs * 0.5; ++h) harmN += bandPower (pn, fs, n, h * f0, 4);
        const double naiveDb = 10.0 * std::log10 ((totalN - harmN) / totalN);
        std::printf ("      alias energy at 5.3 kHz: %.1f dB (naive saw %.1f dB)\n", aliasDb, naiveDb);
        CHECK (aliasDb < -28.0, "PolyBLEP saw aliasing %.1f dB (want < -28)", aliasDb);
        CHECK (aliasDb < naiveDb - 12.0, "PolyBLEP is at least 12 dB cleaner than a naive saw (%.1f vs %.1f)", aliasDb, naiveDb);
    }

    // ---- PWM saw: full PWM at 50% width is a square (odd harmonics only), and the stack's widths move
    {
        auto v = clean(); v[PwmMix] = 1; v[Width] = 0.5f; v[PwmDepth] = 0;
        auto e = makeEngine (v);
        render (*e, 0.6, eventsFor ({ { 0, 0.6, 57, 100 } }, fs), L, R);
        const size_t n = 16384;
        const auto p = spectrum (L, 6000, n);
        const double f0 = 220.0;
        const double h2 = bandPower (p, fs, n, 2 * f0), h3 = bandPower (p, fs, n, 3 * f0), h1 = bandPower (p, fs, n, f0);
        const double r23 = 10 * std::log10 (h2 / h3);
        CHECK (r23 < -30, "50%% PWM saw has no even harmonics (H2/H3 %.1f dB)", r23);
        CHECK (h3 / h1 > 0.08 && h3 / h1 < 0.14, "square H3/H1 near 1/9 (%.3f)", h3 / h1);

        v[Width] = 0.25f;
        auto e2 = makeEngine (v);
        render (*e2, 0.6, eventsFor ({ { 0, 0.6, 57, 100 } }, fs), L, R);
        const auto p2 = spectrum (L, 6000, n);
        const double r2 = 10 * std::log10 (bandPower (p2, fs, n, 2 * f0) / bandPower (p2, fs, n, f0));
        CHECK (r2 > -10, "25%% width brings the even harmonics back (H2/H1 %.1f dB)", r2);

        // PWM movement: with depth the waveform keeps changing, without it the cycles repeat
        auto cycleDiff = [&] (float depth)
        {
            auto vv = clean(); vv[PwmMix] = 1; vv[PwmDepth] = depth; vv[PwmRate] = 2;
            auto ee = makeEngine (vv);
            render (*ee, 0.6, eventsFor ({ { 0, 0.6, 57, 100 } }, fs), L, R);
            const size_t period = (size_t) std::lround (fs / 220.0);
            double d = 0;
            for (size_t i = 0; i < period; ++i) d += std::abs (L[12000 + i] - L[12000 + 50 * period + i]);
            return d / (double) period;
        };
        const double still = cycleDiff (0), moving = cycleDiff (0.8f);
        CHECK (moving > 2 * still, "PWM depth moves the pulse (diff %.3f vs %.3f)", moving, still);
    }

    // ---- pitch dive: starts an octave down and lands on the note
    {
        auto v = clean(); v[Dive] = -12; v[DiveTime] = 200; v[DiveCurve] = 0.6f;
        auto e = makeEngine (v);
        render (*e, 0.6, eventsFor ({ { 0, 0.6, 69, 100 } }, fs), L, R);
        const double early = freqAt (L, fs, 0.0, 0.02), mid = freqAt (L, fs, 0.08, 0.11), late = freqAt (L, fs, 0.25, 0.6);
        std::printf ("      dive -12 st: %.0f Hz -> %.0f Hz -> %.1f Hz\n", early, mid, late);
        CHECK (early > 200 && early < 260, "dive starts about an octave down (%.1f)", early);
        CHECK (mid > early && mid < 440, "dive is still rising half way (%.1f)", mid);
        CHECK (std::abs (late - 440) < 0.3, "dive lands on 440 (%.2f)", late);

        v[Dive] = 12;
        auto e2 = makeEngine (v);
        render (*e2, 0.6, eventsFor ({ { 0, 0.6, 69, 100 } }, fs), L, R);
        const double up = freqAt (L, fs, 0.0, 0.02), upLate = freqAt (L, fs, 0.25, 0.6);
        CHECK (up > 780 && up < 900, "positive dive starts an octave up (%.1f)", up);
        CHECK (std::abs (upLate - 440) < 0.3, "positive dive lands on 440 (%.2f)", upLate);
    }

    // ---- release fall: pitch drops after note-off
    {
        auto v = clean(); v[Fall] = -12; v[FallTime] = 200; v[Release] = 3000;
        auto e = makeEngine (v);
        render (*e, 1.0, eventsFor ({ { 0, 0.3, 69, 100 } }, fs), L, R);
        const double before = freqAt (L, fs, 0.1, 0.3), after = freqAt (L, fs, 0.52, 0.65);
        std::printf ("      fall -12 st: %.1f Hz -> %.1f Hz\n", before, after);
        CHECK (std::abs (before - 440) < 0.3, "held note at pitch (%.2f)", before);
        CHECK (std::abs (after - 220) < 1.0, "falls an octave after the fall time (%.2f)", after);
    }

    // ---- mono glide
    {
        auto v = clean(); v[Mode] = 1; v[Glide] = 200;
        auto e = makeEngine (v);
        render (*e, 1.0, eventsFor ({ { 0, 0.3, 57, 100 }, { 0.4, 0.6, 69, 100 } }, fs), L, R);
        const double mid = freqAt (L, fs, 0.49, 0.51), end = freqAt (L, fs, 0.7, 1.0);
        CHECK (mid > 285 && mid < 340, "mono glide is half way (in semitones) after half the time (%.1f)", mid);
        CHECK (std::abs (end - 440) < 0.3, "glide lands (%.2f)", end);
    }

    // ---- legato: glides only between held notes, and doesn't restart the dive
    {
        auto v = clean(); v[Mode] = 2; v[Glide] = 200;
        auto e = makeEngine (v);
        render (*e, 1.0, eventsFor ({ { 0, 0.3, 57, 100 }, { 0.4, 0.6, 69, 100 } }, fs), L, R);
        const double detached = freqAt (L, fs, 0.41, 0.45);
        CHECK (std::abs (detached - 440) < 1.0, "legato: detached note doesn't glide (%.1f)", detached);

        auto e2 = makeEngine (v);
        render (*e2, 1.0, eventsFor ({ { 0, 0.6, 57, 100 }, { 0.4, 0.6, 69, 100 } }, fs), L, R);
        const double tied = freqAt (L, fs, 0.49, 0.51);
        CHECK (tied > 285 && tied < 340, "legato: overlapping note glides (%.1f)", tied);

        auto vd = clean(); vd[Dive] = -12; vd[DiveTime] = 150; vd[Glide] = 0;
        vd[Mode] = 2;
        auto e3 = makeEngine (vd);
        render (*e3, 1.0, eventsFor ({ { 0, 0.8, 57, 100 }, { 0.4, 0.6, 69, 100 } }, fs), L, R);
        const double legatoStart = freqAt (L, fs, 0.405, 0.425);
        vd[Mode] = 1;
        auto e4 = makeEngine (vd);
        render (*e4, 1.0, eventsFor ({ { 0, 0.8, 57, 100 }, { 0.4, 0.6, 69, 100 } }, fs), L, R);
        const double monoStart = freqAt (L, fs, 0.405, 0.425);
        std::printf ("      tied note start: legato %.0f Hz, mono %.0f Hz\n", legatoStart, monoStart);
        CHECK (std::abs (legatoStart - 440) < 2, "legato tied note skips the dive (%.1f)", legatoStart);
        CHECK (monoStart < 330, "mono retriggers the dive (%.1f)", monoStart);
    }

    // ---- held-note stack: releasing the top note returns to the one still held
    {
        auto v = clean(); v[Mode] = 1;
        auto e = makeEngine (v);
        render (*e, 1.0, eventsFor ({ { 0, 1.0, 57, 100 }, { 0.3, 0.2, 69, 100 } }, fs), L, R);
        const double a = freqAt (L, fs, 0.1, 0.3), b = freqAt (L, fs, 0.35, 0.5), c = freqAt (L, fs, 0.6, 0.95);
        CHECK (std::abs (a - 220) < 0.3 && std::abs (b - 440) < 0.3 && std::abs (c - 220) < 0.3, "note stack 220/440/220 (%.1f %.1f %.1f)", a, b, c);
        CHECK (e->activeVoices() == 1, "mono uses one voice (%d)", e->activeVoices());
    }

    // ---- noise sweep: the band moves from Sweep From to Sweep To
    {
        auto v = clean(); v[Noise] = 1; v[SweepFrom] = 8000; v[SweepTo] = 300; v[SweepTime] = 600; v[NoiseQ] = 4; v[Cutoff] = 40;
        auto e = makeEngine (v);
        render (*e, 1.0, eventsFor ({ { 0, 1.0, 45, 100 } }, fs), L, R);
        const double c0 = centroid (L, fs, 0, 2048), c1 = centroid (L, fs, (size_t) (0.7 * fs), 2048);
        std::printf ("      noise sweep centroid: %.0f Hz -> %.0f Hz\n", c0, c1);
        CHECK (c0 > 4000 && c1 < 900, "noise band sweeps down (%.0f -> %.0f)", c0, c1);
        const double noisy = rms (L, 4800, 14000);
        CHECK (noisy > 0.1, "noise layer is audible (rms %.3f)", noisy);
        v[Noise] = 0;
        auto e2 = makeEngine (v);
        render (*e2, 0.3, eventsFor ({ { 0, 0.3, 45, 100 } }, fs), L, R);
        const double quiet = rms (L, 4800, 14000);
        CHECK (quiet < 0.4 * noisy, "the layer is what makes the band (off %.3f vs on %.3f)", quiet, noisy);
    }

    // ---- poly voices and stealing
    {
        auto v = clean(); v[Release] = 200;
        auto e = makeEngine (v);
        std::vector<Note> chord;
        for (int i = 0; i < 9; ++i) chord.push_back ({ 0.01 * i, 0.5, 48 + 3 * i, 100 });
        render (*e, 0.3, eventsFor (chord, fs), L, R);
        CHECK (e->activeVoices() == kMaxVoices, "9 notes use all %d voices (%d)", kMaxVoices, e->activeVoices());
        std::vector<float> L2, R2;
        render (*e, 2.0, {}, L2, R2);   // notes are still held; send them off
        e->allNotesOff();
        render (*e, 2.0, {}, L2, R2);
        CHECK (e->activeVoices() == 0, "all voices free after release (%d)", e->activeVoices());
        CHECK (allFinite (L), "poly output finite");
    }

    // ---- pitch bend and sustain pedal
    {
        auto e = makeEngine (clean());
        std::vector<MidiEvent> ev = eventsFor ({ { 0, 0.5, 69, 100 } }, fs);
        MidiEvent pb; pb.status = 0xE0; pb.d1 = 127; pb.d2 = 127; pb.offset = 0;
        ev.insert (ev.begin(), pb);
        render (*e, 0.5, ev, L, R);
        const double f = freqAt (L, fs, 0.1, 0.5);
        CHECK (std::abs (f - 493.88) < 0.6, "full bend up = +2 st (%.2f)", f);

        auto v = clean(); v[Release] = 30;
        auto e2 = makeEngine (v);
        auto ev2 = eventsFor ({ { 0.05, 0.1, 69, 100 } }, fs);
        MidiEvent sp; sp.status = 0xB0; sp.d1 = 64; sp.d2 = 127; sp.offset = 0;
        MidiEvent su = sp; su.d2 = 0; su.offset = (int) (0.6 * fs);
        ev2.insert (ev2.begin(), sp); ev2.push_back (su);
        render (*e2, 1.0, ev2, L, R);
        CHECK (rms (L, (size_t) (0.4 * fs), (size_t) (0.55 * fs)) > 0.1, "sustain pedal holds the note");
        CHECK (rms (L, (size_t) (0.8 * fs), (size_t) (1.0 * fs)) < 0.001, "pedal up releases it");
    }

    // ---- stereo: spread and chorus decorrelate, mono settings stay mono
    {
        auto corr = [&] (const Values& v)
        {
            auto e = makeEngine (v);
            render (*e, 0.6, eventsFor ({ { 0, 0.6, 57, 100 } }, fs), L, R);
            double lr = 0, ll = 0, rr = 0;
            for (size_t i = 4800; i < L.size(); ++i) { lr += L[i] * R[i]; ll += L[i] * L[i]; rr += R[i] * R[i]; }
            return lr / std::sqrt (ll * rr + 1e-20);
        };
        auto v = clean(); v[Voices] = 7; v[Detune] = 0.4f;
        const double mono = corr (v);
        v[Spread] = 1;
        const double spread = corr (v);
        auto vc = clean(); vc[ChorusMix] = 1; vc[ChorusDepth] = 1;
        const double chorus = corr (vc);
        std::printf ("      L/R correlation: mono %.3f, spread %.3f, chorus %.3f\n", mono, spread, chorus);
        CHECK (mono > 0.9999, "no spread, no chorus: mono (%.4f)", mono);
        CHECK (spread < 0.8, "spread widens the stack (%.3f)", spread);
        CHECK (chorus < 0.95, "chorus widens a single saw (%.3f)", chorus);
    }

    // ---- block-size independence and determinism
    {
        const auto v = presetValues (0);
        const auto ev = eventsFor ({ { 0.0, 0.4, 57, 110 }, { 0.3, 0.5, 64, 90 }, { 0.71, 0.2, 69, 127 }, { 0.71, 0.3, 52, 60 } }, fs);
        auto e1 = makeEngine (v, fs, 512), e2 = makeEngine (v, fs, 512), e3 = makeEngine (v, fs, 512);
        std::vector<float> A, B, C, D, E, F;
        render (*e1, 1.5, ev, A, B, 512);
        render (*e2, 1.5, ev, C, D, 37);
        render (*e3, 1.5, ev, E, F, 512);
        double diff = 0, same = 0;
        for (size_t i = 0; i < A.size(); ++i) { diff = std::max (diff, (double) std::abs (A[i] - C[i]) + std::abs (B[i] - D[i])); same = std::max (same, (double) std::abs (A[i] - E[i])); }
        CHECK (diff < 1e-5, "block size 37 vs 512 renders the same (max diff %.2g)", diff);
        CHECK (same == 0, "same input renders bit-identically");
    }

    // ---- every preset at three sample rates: plays, finite, bounded
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        for (size_t p = 0; p < factoryPresets().size(); ++p)
        {
            auto e = makeEngine (presetValues ((int) p), rate, 256);
            const auto ev = eventsFor ({ { 0, 0.5, 48, 120 }, { 0.1, 0.5, 55, 100 }, { 0.2, 0.6, 60, 90 }, { 0.6, 0.6, 72, 127 }, { 1.0, 0.4, 36, 100 } }, rate);
            render (*e, 3.5, ev, L, R, 256, rate);
            const float pk = std::max (peakOf (L), peakOf (R));
            const double r = rms (L, 0, (size_t) (1.4 * rate));
            CHECK (allFinite (L) && allFinite (R), "%s @ %.0f finite", factoryPresets()[p].name.c_str(), rate);
            CHECK (pk < 2.5f, "%s @ %.0f peak %.2f", factoryPresets()[p].name.c_str(), rate, pk);
            CHECK (r > 0.01, "%s @ %.0f plays (rms %.4f)", factoryPresets()[p].name.c_str(), rate, r);
            CHECK (rms (L, L.size() - (size_t) (0.1 * rate), L.size()) < 0.01, "%s @ %.0f ends quiet", factoryPresets()[p].name.c_str(), rate);
            if (rate == 48000.0) std::printf ("      %-18s peak %.2f rms %.3f\n", factoryPresets()[p].name.c_str(), pk, r);
        }
    }

    // ---- CPU: 8 voices x 7-saw stacks with noise, filter and chorus
    {
        auto v = presetValues (0); v[Mode] = 0;
        auto e = makeEngine (v, fs, 512);
        std::vector<Note> chord;
        for (int i = 0; i < 8; ++i) chord.push_back ({ 0, 10.0, 48 + 4 * i, 100 });
        const auto ev = eventsFor (chord, fs);
        const auto t0 = std::chrono::steady_clock::now();
        render (*e, 10.0, ev, L, R, 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("      CPU: 10 s of 8 full voices in %.2f s (%.0fx realtime)\n", secs, 10.0 / secs);
        CHECK (10.0 / secs > 4.0, "at least 4x realtime with every voice busy (%.1fx)", 10.0 / secs);
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
