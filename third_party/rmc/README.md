# RMC7 TONE subset

Source: https://github.com/olivershadd-star/RMC7
Revision: 0d897157fe6123ecb15bae1a7b186b71beb07bb8
Author: Aniki Shad / ANKS Labs. AGPL-3.0-or-later; full text in ../../LICENSE.

Adapted 2026-12-08 for Modular 1.10: minimal ToneData/Track model; one native
voice per Modular voice; unison fixed to one; six original VA preset builders
from Core/Presets.cpp, without MFX; no drums, sequencer or full preset library.
Preset overrides: poly mode, no unison/portamento, bend range two semitones.
Native synthesis/filter/envelope code retained. Constant EQ coefficients cached
without changing calculations; EQ history and LFO increments reset on fresh
notes; deterministic per-source RNG seed exposed. Wavetable table warmup skipped
for this VA-only bank. Other oscillator code remains in the source but is not
exposed by this trial. Allocation happens in prepare(), outside rendering.
The WaveTableBank implementation is retained only to satisfy existing branches.

This is the author's independent synthesizer code, not Roland ZEN-Core.
