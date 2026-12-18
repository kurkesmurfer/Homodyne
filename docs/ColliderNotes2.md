# Collide VCV — Actions Needed to Get Usable Output

Follow-up to `ColliderNotes.md`. Source review of `vcv/` + `dsp/` (2026-07-06) confirmed the
"no usable output" report. Registration, slugs, panels, and widgets are all correct — the
problems are entirely in the DSP and in `process()`. POLAR is the only module that works as-is.

## Priority 0 — the two systemic killers

### A1. Fix QUADOSC LUT phase-to-index conversion (`dsp/quadosc.hpp:50`)

```cpp
float idx = phase * QUADOSC_TABLE_INV;   // WRONG: radians / 512 → always ~0
```

`phase` is in radians [0, 2π); the index must be `phase / (2π) * QUADOSC_TABLE_SIZE`.
As shipped the table index is pinned to bin 0: I output ≈ 0 V, Q output ≈ constant +10 V DC.
This one bug silences **QUADOSC and DEMOD** (DEMOD's internal reference oscillator is the same core).

Fix:
```cpp
float idx = phase * (QUADOSC_TABLE_SIZE / (2.0f * PI_F));
```

### A2. Read the knobs in every `process()` (all modules except POLAR)

No module ever calls `params[...].getValue()` — cutoff/frequency/resonance come exclusively
from the CV *inputs* (`bandf.cpp:10-14`, `quadosc.cpp:12-16`, `demod.cpp:10`, `hilbert.cpp:10-14`).
Unpatched, every module sits at its minimum (BANDF 20 Hz / Q 0.1, QUADOSC 0.1 Hz, DEMOD 20 Hz
carrier, HILBERT 20 Hz corner), so even working DSP looks dead.

Fix per module: knob value as base, CV summed in as offset, then clamp. Note the knobs are
configured in Hz (`configParam(CUTOFF_PARAM, 20.f, 20000.f, ...)`) while the CV math is V/decade —
either convert knobs to the same exponential scale or map knob-Hz directly and add CV as an
exponential offset.

## Priority 1 — per-module correctness

### B1. BANDF: replace the fake SVF (`dsp/svf.hpp`)

The "Simper-style" SVF has a single integrator state — a real SVF needs two (`ic1eq`/`ic2eq`).
`bp()` returns the smoother state and `hp()` is `input − LP`; neither is a true band/highpass.
Rebuild as an actual Simper trapezoidal SVF (g = tan(π·fc/fs), k = 1/Q, standard update).
Also: the MIX knob is configured but unused — wire it up or remove it.

### B2. DEMOD: separate filters for I and Q (`demod.cpp:22-23`)

One shared `collide::SVF lowpass` processes `iRaw` then `qRaw` through the same state,
interleaving two different signals through one filter. Add a second SVF instance
(`lowpassI`, `lowpassQ`). Consider higher post-filter cutoff than `carrier × 0.1`
(2 Hz at the 20 Hz default).

### B3. HILBERT: rebuild as two parallel allpass paths (`dsp/hilbert.hpp`, `hilbert.cpp`)

Three problems:
- A single allpass cascade with one output is not a Hilbert transformer. The 90° relationship
  exists *between two parallel allpass paths*, not between one path and the dry input. Needs the
  classic dome-filter structure: two cascades with staggered coefficients, outputs I (0°) and
  Q (90°), plus preferably a dry-delay-matched output.
- The section difference equation (`hilbert.hpp:37-40`) is not a true allpass — its transfer
  function is not unit-magnitude. Use the standard first-order form
  `y = c·(x − y₁) + x₁` (or transposed DF2).
- `setCoeff()` + `setSpread()` both run every sample — 18 `tan()` calls/sample, with `setCoeff`'s
  results immediately overwritten. Compute coefficients only when cutoff/spread change (or per
  block), and delete the unused `delayLine[]` member.

### B4. QUADOSC module fixes (`quadosc.cpp`)

- **Frequency range** (`quadosc.cpp:13`): `0.1f * pow(200.f, fcv/10.f)` tops out at 20 Hz.
  Should be base `200000.f` for the intended 0.1 Hz – 20 kHz range (see ColliderNotes.md §2).
- **Phase offset is integrated**: `phaseOffset` is added into the phase accumulator every sample
  (`dsp/quadosc.hpp:45`), so constant phase CV acts as frequency detune. Apply the offset at
  readout time instead: accumulate frequency only, add `phaseOffset` when computing the LUT index.
- **Pseudo-oversampling**: the 2× loop averages two consecutive samples — that's a mild lowpass,
  not oversampling. Either drop it (a LUT sine doesn't alias meaningfully) or do it properly.

## Priority 2 — architecture / cleanup

- **C1. DEMOD external I/Q reference inputs.** DEMOD has no way to accept QUADOSC's I/Q as
  reference (design notes and Collide 4 hardware both expect this). Decide: add `EXT_I`/`EXT_Q`
  inputs (normalled to the internal oscillator) or keep it self-contained. (ColliderNotes.md §3.)
- **C2. POLAR micro-cleanup**: `collide::Polar` is stateless and constructed per sample —
  make it a member or use free functions. Functionally fine as-is.
- **C3. CLAUDE.md correction**: project CLAUDE.md rule 7 says use `"vendor"` not `"brand"` in
  `plugin.json` — that's backwards. `"brand"` is the official VCV Rack 2 manifest key; there is
  no `"vendor"` key. Leave `plugin.json` as-is, fix the rule.

## Phase 2 — hardware parity (from the official manual, `collide-4-user-manual.pdf`)

Read 2026-07-09. The manual settles C1 and reveals two structural gaps.

### P1. Rebuild BANDF as the variable-bandwidth filter ← **done 2026-07-09**

The hardware input filter is CENTRE + WIDTH + RES, all with CV (centre and width at
1V/oct). Min width = HP/LP poles overlap = 2-pole bandpass, −6 dB at centre; max width
= 22 Hz–22 kHz span, unity at centre. Resonance is feedback around the cascade, up to
self-oscillation (usable as a tracking sine VCO; resonance effect weakens at narrow
width — natural consequence of pole overlap, don't compensate). Replaces the LP/BP/HP
SVF topology entirely: single audio output, like the hardware.

### P2. New AMP module (input-section gain stages) ← **done 2026-07-10**

Built as `vcv/amp.hpp/.cpp`, slug `Amp`. Differential IN+/IN− pair, AC/DC panel
toggle (CKSS — translates to MetaModule), stepped preamp knob (snap, 7 positions),
GAIN 0–60 dB + GAIN MOD polariser at 12 dB/V (total clamped −20…+100 dB), tanh
saturation toward ±10 V, green level / red overload light.

- Stepped preamp: OFF / −20 / −10 / 0 / +10 / +20 / +30 dB rotary-style switch.
- FILTER GAIN VCA: 0 to +60 dB knob, GAIN MOD CV at 12 dB/V (−20…+100 dB via CV).
- Soft saturation (overdrive into squares is an advertised feature) + LEVEL/OVER light.
- Differential AC-coupled input pair (IN+/IN−, 16 Hz corner).

### P3. DEMOD detector parity

- TIME CONST knob + 1V/oct CV replacing the hard-coded carrier×0.25 post-filter
  (hardware ranges: 22 Hz–22 kHz audio, 150 mHz–150 Hz low).
- External X IN / Y IN / I IN / Q IN jacks, normalled to the input and the internal
  oscillator (this answers C1 — the hardware has all four).

### P4. QUADOSC LOW/AUDIO range switch

VCLFO 2.8 mHz–180 Hz vs VCO 22 Hz–22 kHz. (Symmetry/TZFM is a later, bigger job.)

### P5. Output section extras

Sum/difference outputs (X′+Y′, X′−Y′ — the frequency-shifter outputs) on DEMOD or a
small output module; PHASE scaling on POLAR is 18°/V over ±10 V on the hardware
(ours is 36°/V over ±5 V — decide whether to match).

Deliberately skipped as "patchable in VCV": FREE/TRACK switch (patch QUADOSC pitch CV
into BANDF centre CV), X=Y/Δ90° Hilbert bypass switch (just don't patch HILBERT).

## Phase 3 — remaining parity gaps (agent review, 2026-07-10)

Supersedes P3–P5 above with a concrete work plan. Order chosen so the flagship
lock-in/frequency-shifter patches become possible as early as possible.

### P3a. DEMOD external inputs + time constant ← **done 2026-07-11** (with P3b)

New DEMOD port layout (hardware §23: all four modulator ports are patchable,
with normalled connections):

- `X IN` — existing audio input, feeds the X modulator.
- `Y IN` — new; feeds the Y modulator, **normalled to X IN** (unpatched = the
  hardware's X=Y switch position).
- `I IN`, `Q IN` — new reference inputs, **normalled to the internal
  oscillator** (÷5 V scaling per the manual: X′ = X·I/5V, Y′ = Y·Q/5V).
- TIME CONST knob (log2 Hz, 22 Hz–22 kHz) + 1V/oct CV, replacing the
  hard-coded carrier×0.25. Post-filters become 2-pole (−12 dB/oct, two
  cascaded OnePoles or the Simper SVF LP) to match hardware.
- Carrier knob/CV keeps driving the internal oscillator only.

Normalling: `inputs[Y_IN].isConnected() ? y : x`, same pattern for I/Q.
With this, HILBERT 0°/90° → X/Y IN + QUADOSC → I/Q IN reproduces the full
hardware detector (Δ90° mode = patch HILBERT; X=Y mode = don't).

### P3b. Sum/difference outputs on DEMOD

`X′−Y′` and `X′+Y′` output jacks (hardware §28 — the frequency-shifter
down/up outputs). They are pure sums of the two rails, so DEMOD is their
natural home; no separate output module needed.

### P4. QUADOSC through-zero + range ← **done 2026-07-11**

- **TZFM input + depth polariser knob** (−1…+1). Linear FM in Hz around the
  exponential base frequency; the DSP core already accepts negative
  freqNorm, only the module blocks it today.
- **SYMMETRY knob** (−1…+1, default +1): scales the base frequency; centre =
  oscillator stopped, negative = reversed, exactly the hardware's TZFM
  operating-point control (§19). Effective freq:
  `f = fExp · (symmetry + depth · tzfmCV/5V)`.
- **LOW/AUDIO range switch** (CKSS): audio 22 Hz–22 kHz, low 2.8 mHz–180 Hz.
- **PITCH output** (new jack): the oscillator's total pitch as 1V/oct CV
  (log2-referenced). This is the modular answer to the hardware's TRACK
  switch — patch PITCH → BANDF CENTRE CV and the filter tracks the
  oscillator with the centre knob as offset, matching 'track' mode
  semantics (§2/§4). Without it the knob component of QUADOSC's frequency
  is unreachable from other modules.

### P5. BANDF PING input ← **done 2026-07-11**

Hardware §13: rising edge > +3 V strikes the filter. `dsp::SchmittTrigger`
on a new PING jack; on trigger, inject a short decaying excitation burst
(~1 ms) into the VBF input so the resonant filter rings at centre — the
'filter ping' voice, now meaningful since BANDF self-oscillates.

### P6. POLAR phase scaling ← **done 2026-07-11: hardware scaling (18°/V, ±10 V)**

Hardware: 18°/V, ±10 V = full 360°. Ours: 36°/V over ±5 V. Match hardware
(±10 V) or keep the Eurorack-friendlier ±5 V — decide before any preset
patches get built. Magnitude output already matches.

Suggested order: P3a → P3b (small, same file) → P4 → P5 → P6.

## Suggested order of work

1. A1 (LUT fix) — one line, revives QUADOSC + DEMOD signal path
2. B4 frequency range — one constant, makes QUADOSC audio-rate
3. A2 (knobs) — makes all panels functional without CV patching
4. B2 (second DEMOD filter) — two lines, fixes I/Q corruption
5. B1 (real Simper SVF) — rewrite of `dsp/svf.hpp`, affects BANDF + DEMOD post-filters
6. B3 (Hilbert rebuild) — largest job: new two-path structure + corrected allpass form
7. B4 phase offset, then C-items

After each step: `cd vcv && make && make install`, verify in Rack with a scope on the outputs.
