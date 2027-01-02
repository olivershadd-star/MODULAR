# Regression 1.16.6 / 1.17.7 — test only

Baseline: a493bd7ccf11079cdfd471def50e4e2abea48c29.
Candidate: 6bc9bc153c9b684087b47b31668664df3e8894d1.

This separate branch changes no application code and publishes no product release.
The regular product workflow is restricted to main on this branch to avoid a second
unnecessary build. The dedicated workflow compiles two independent processors using
the same JUCE 8.0.6 library and compiler.

Fixtures are short isolated sine-based test signals and deterministic MIDI events.
They cover stereo WAV, oscillators, resonator, granular, FM + granular, semi-modular
and saturation, LFO macro, simple sequencing, Kinetakt, three loops, Song, bounce,
and six summed loops. Each is tested at 48 kHz / 64, 128 and 256 samples and at
44.1 kHz / 128 samples, with polyphony eight and offset MIDI note/pedal/bend events.

Five render sets: baseline, candidate, baseline round-trip, candidate round-trip,
and baseline projects imported into the candidate. Existing parameter IDs, indices,
ranges, defaults and stored values are compared; newly appended parameters are allowed.
Reports include exact hashes, sample differences, ordinary C++ audio-thread allocations
and indicative callback timings. Audio differences must be investigated in context:
mastering and sampler transitions were intentionally extended after the baseline.

Raw float audio and presets remain on the runner; the artifact contains the complete
comparison report and parameter/result tables, without requiring the product to run.
This is not a hardware, driver or listening validation on the user's studio PC.
