# Vac Lead (working name): design

90s rave lead synth. JUCE 8 + CMake. VST3 + AU + Standalone instrument.
macOS 11+ universal (scalar C++, no `-march`) and Windows x64 (static CRT).

## Signal flow

```
MIDI --> voice allocation (Poly 8 / Mono / Legato, held-note stack, sustain pedal)
             |
             v   per voice
   pitch = note (+ glide) + octave + dive(t) + fall(t after note-off) + bend + vibrato
             |
   1..7 PWM saws (detuned, panned) + square sub --> 12 dB low-pass L/R (filter env, key track)
                                                         |
   white noise --> resonant band-pass swept From -> To --+--> x amp env x velocity
             |
   sum of voices --> drive --> stereo chorus --> DC block --> output
```

## Oscillators (Source/engine/Voice.h)

- Each saw is PolyBLEP band-limited. At 5.3 kHz (MIDI 112, 48 kHz) the energy that isn't at a harmonic is about -30 dB, against about -9 dB for a naive saw.
- **PWM saw:** `s1 - s2`, where `s2` is the same saw offset in phase by the pulse width, is a band-limited pulse with no DC. **PWM Saw** crossfades from the plain saw to that pulse. At 50% width it's a square (the tests check that the even harmonics are 30 dB down), and narrower widths bring them back.
- **PWM:** one shared LFO, but each oscillator in the stack reads it at its own phase (`k / stack` of a cycle), so the widths move against each other and the stack shimmers.
- **Detune:** up to +-70 cents (with a `detune^1.5` taper), spread symmetrically, with the outer oscillators pushed slightly further. **Spread** pans neighbouring oscillators to opposite sides, so the detune and the stereo image don't line up.
- Oscillator phases are randomised when a voice starts, from a seeded generator, so the same MIDI always renders the same audio.

## Pitch dive and fall

- **Dive:** the note starts `Dive` semitones from the played pitch (-36 to +36) and lands over `Dive Time`: `offset = dive x (1 - t / T)^(1 + 4 x curve)`. A curve of 0 is a straight bend, and higher curves move fast at first and settle slowly.
- **Fall:** after note-off the pitch moves by `Fall` semitones over `Fall Time`, accelerating (`x^2`), like a tape stop. The amp release keeps sounding while it falls.
- Pitch, filter cutoff and the noise band are updated every 16 samples, counted from each voice's own note-on, so the result doesn't depend on the host's block size (the tests compare 37-sample and 512-sample blocks).

## Voicing and glide

- **Poly:** 8 voices. A repeated note reuses its voice, then a free voice. Otherwise it steals the quietest released voice, or the oldest. A stolen voice's envelope restarts from its current level, so there's no click.
- **Mono:** one voice with a held-note stack, newest note wins. Every note restarts the envelopes and the dive, and glides from wherever the pitch is.
- **Legato:** glides and keeps the envelopes running only when the new note overlaps a held one. A detached note jumps straight to its pitch with a fresh dive.
- Releasing the top note in Mono or Legato returns to the newest note still held, gliding, without a retrigger.
- Glide is constant-time: `Glide` ms from the old pitch to the new one, linear in semitones.
- The sustain pedal (CC64) holds notes, the mod wheel (CC1) adds up to 0.6 semitones of vibrato, and CC120/123 release everything.

## Noise sweep layer

White noise through a TPT band-pass (Q set by `Noise Reso`) whose centre moves exponentially from `Sweep From` to `Sweep To` over `Sweep Time` from note-on. It's added after the low-pass, so a closed filter doesn't hide it, and it follows the amp envelope.

## Filter and envelopes

- 12 dB TPT state-variable low-pass per channel. The cutoff is `Cutoff x 2^(keytrack x (note - 60) / 12 + env amount x env x 7)`, so the envelope can move it up to 7 octaves in either direction.
- ADSRs have a linear attack and exponential decay and release (-40 dB over the set time).

## Output

- **Drive:** `tanh` with a gain of 1 to 8 and level compensation, blended in over the first fifth of the knob. At 0 the path is clean.
- **Chorus:** three taps per channel with a 7 ms base delay and up to 5.5 ms of modulation (Hermite interpolation). The right channel's LFOs run a sixth of a cycle behind the left's. It decorrelates even a single saw (L/R correlation about 0.23 at full depth).

## Threads

Parameters are read from the APVTS atomics at the start of each block. Settings are rebuilt only when a value changes. MIDI is copied into a preallocated event list. Nothing on the audio thread allocates. The editor reads the scope ring buffer, the active voice count and the newest voice's pitch offset through atomics.

## Tests

`tests/EngineTests.cpp` checks (about 1,130 checks):
- the parameter table, value text and preset ranges
- tuning and the Octave switch
- PolyBLEP aliasing against a naive saw
- the PWM saw spectrum and PWM movement
- the dive (negative and positive) and the release fall
- mono glide timing, legato glide and dive rules, and the held-note stack
- the noise sweep's spectral centroid
- poly allocation and stealing, pitch bend, and the sustain pedal
- stereo spread and chorus decorrelation
- block-size independence and determinism
- all 16 presets at 44.1, 48 and 96 kHz (finite, bounded, audible, silent after release)
- CPU: 8 voices of 7-saw stacks run about 34x realtime on one core

`tools/Snapshot.cpp` renders the four theme screenshots. It also round-trips the state, saves and loads a user preset, plays every program through the processor, and loads the built VST3 like a host would.
