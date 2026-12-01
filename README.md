# Vac Lead (working name)

The big swooping 90s rave lead: a stack of up to seven detuned pulse-width saws, with a pitch dive on every note, a fall after every release, mono glide, and a swept noise layer for the "hoover" bite. A stereo chorus is built in.

- **Oscillator stack:** 1 to 7 saws per note, detuned and spread across the stereo field. **PWM Saw** blends each saw into a pulse-width saw, and each oscillator's width sweeps at its own phase, which gives the hollow, moving hoover tone. A square sub sits an octave below.
- **Pitch dive and fall:** every note starts up to 36 semitones above or below the played note and swoops onto it, with an adjustable time and curve. After note-off the pitch can fall away like a tape stop.
- **Voicing:** Poly (8 voices), Mono (every note retriggers the envelopes and the dive) or Legato (overlapping notes glide without retriggering). Glide, pitch-bend range, vibrato, and the mod wheel adds vibrato too.
- **Noise sweep:** white noise through a resonant band-pass that sweeps from one frequency to another on every note.
- **Filter and amp:** resonant 12 dB low-pass with its own envelope and key tracking, an amp ADSR and velocity.
- **Output:** drive, the stereo chorus, and output level.

There are 16 factory presets (hoovers, stabs, leads, basses and FX), user presets, four UI themes, a pitch-envelope display and a scope. The on-screen keyboard plays the synth in the standalone app. See `docs/DESIGN.md` for how it works.

![Themes](docs/screenshots/themes.png)

## Build

CI (`.github/workflows/build.yml`) builds universal macOS (11+) VST3 + AU + standalone and Windows x64 VST3 + standalone. It runs the engine tests and makes a `.pkg` and a `Setup.exe`, and publishes both to a GitHub Release.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release            # fetches JUCE 8.0.4
# or: cmake -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build                                # engine tests
```

macOS builds target macOS 11+ universal (Intel + Apple Silicon). No AVX2 or other `-march` flags are used: the DSP is scalar C++. Windows builds use the static runtime.

Layout: `Source/engine` is plain C++ with no JUCE (parameters, voices, engine, chorus, presets), with tests in `tests/`. `Source/plugin` is the JUCE wrapper, the editor and the themes. `tools/Snapshot.cpp` (`-DVACLEAD_BUILD_SNAPSHOT=ON`) renders the screenshots and smoke-tests the processor and the built VST3.

User presets are `.vlpreset` files in `~/Library/Application Support/Vac Lead/Presets` (macOS) or `%APPDATA%\Vac Lead\Presets` (Windows).
