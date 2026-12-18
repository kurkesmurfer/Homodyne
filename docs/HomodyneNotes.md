# Collide VCV — Lock-In Detector patch example

Mapping the shipped `vcv/` build (v2.0.0, slug `Collide`, brand "Kurkesmurfer") onto the
Collide 4 hardware's own architecture, per the official manual's "How Lock-In Amplifiers Work"
chapter (input channel → synchronous detector → polar converter).

## Three findings from reading the actual source (not just the design notes)

These matter because they determine what's patchable right now, before touching the patch itself.

**1. Front-panel knobs are dead on BANDF, QUADOSC, DEMOD, HILBERT.**
Each module's `process()` only reads the CV inputs, never `getParam()`. Example, `bandf.cpp:10-14`:
```cpp
float cv = clamp(inputs[CUTOFF_CV_INPUT].getVoltage(), 0.f, 10.f);
float cutoffHz = 20.f * std::pow(1000.f, cv / 10.f);
float rcv = clamp(inputs[RESONANCE_CV_INPUT].getVoltage(), 0.f, 10.f);
float Q = 0.1f + 9.9f * (rcv / 10.f);
```
`CUTOFF_PARAM`, `RESONANCE_PARAM`, `MIX_PARAM` are configured and drawn (`bandf.hpp:75-77`) but never
summed in. Same pattern in `quadosc.cpp`, `demod.cpp`, `hilbert.cpp`. Net effect: with nothing patched
into the CV inputs, every module sits at its minimum value (BANDF: 20 Hz, Q 0.1; DEMOD: 20 Hz carrier;
HILBERT: 20 Hz corner) regardless of knob position. Fix is a one-line addition per module
(`getParam(...).getVoltage()` added to the CV, then reclamped) — worth doing before this is usable
from the panel, but the patch below routes around it with CV.

**2. QUADOSC's frequency range tops out at 20 Hz, not 20 kHz.**
`quadosc.cpp:13`: `freqHz = 0.1f * std::pow(200.f, fcv / 10.f)`. At `fcv = 10` (max CV) that's
`0.1 * 200 = 20 Hz`. The exponent base is almost certainly meant to be `200000.f`
(`0.1 * 200000 = 20000`, matching the 0.1 Hz–20 kHz range in your design notes). As shipped, QUADOSC
can only serve as a slow LFO, not the audio-rate reference oscillator the module name and panel
("Through-zero quadrature oscillator") promise.

**3. DEMOD does not take an external I/Q reference — it never did in this build.**
The design notes describe QUADOSC's I/Q normalled into DEMOD's balanced modulators, mirroring the
hardware. `demod.hpp` has no such input — `InputId` is only `{INPUT_INPUT, CUTOFF_CV_INPUT}`.
`demod.cpp` instantiates its own private `collide::QUADOSC osc` and drives it from `CUTOFF_CV_INPUT`
directly. There is no port to wire QUADOSC into. This is a real architectural gap versus both the
hardware (where the same oscillator drives the external I/Q jacks and the internal detector) and your
own design notes — worth a decision on whether to add EXT_I/EXT_Q inputs to DEMOD, or leave it
self-contained.

Consequence for "patch ideas" in the manual: **Frequency Shifter**, **Stereo Complex Oscillator**, and
**Dual Tone Sine Oscillator** all depend on capabilities that aren't wired up yet (audio-rate QUADOSC,
DEMOD accepting external reference, HILBERT's built-in ring modulators and UP/DOWN outputs — HILBERT as
shipped is the bare all-pass network only, `hilbert.hpp` has a single `OUTPUT_90`, no ring mods, no
internal LO). The one patch idea from the manual that maps cleanly onto what's actually implemented is
the core lock-in detector itself (the manual's own "Architecture" diagram) — that's the patch below.

## The patch: BANDF → DEMOD → POLAR, shared CV bus

This reproduces Collide 4's own detector chain: input channel (BANDF) → synchronous detector (DEMOD)
→ polar converter (POLAR), each frequency-dependent stage sharing one CV so the pre-filter and the
demodulation carrier track together — the "TRACK" behaviour from the manual, done here via a common CV
instead of an internal oscillator link (see finding 3).

Because of finding 1, the cutoff/resonance/carrier knobs do nothing — the patch supplies CV instead,
via a `Fundamental 8vert` used as a manual constant-voltage source (its channel 0 input, left
unpatched, is normalled to +10V per VCV's own manual; the attenuverter knob then sets 0–10V by ear).

```
                         ┌────────────┐
   audio in ────────────►│   BANDF    │──BP──┬──────────────►│  DEMOD   │──I──►│  POLAR   │──► MAG (recovered amplitude)
   (your source,         │            │      │               │          │──Q──►│          │──► PHASE
    see note below)      └────────────┘      │               └──────────┘      └──────────┘
                               ▲              └──────────────►│ HILBERT  │──90°─► (spare, for a future
                               │                               │          │        ring-mod/SSB stage)
                         cutoff CV                             └──────────┘
                               │
        ┌──────────────────────┴───────────────────────┐
        │              8vert  (ch.0 out) ───────────────┼──► BANDF cutoff CV
        │                                                ├──► DEMOD carrier CV
        │                                                └──► HILBERT corner CV
        │              8vert  (ch.1 out) ───────────────────► BANDF resonance CV
        └────────────────────────────────────────────────────
```

8vert channel 0 attenuverter set to ~0.6 → +6V → BANDF/DEMOD cutoff = `20·1000^0.6` ≈ **1.26 kHz**.
Channel 1 set to ~0.4 → +4V → BANDF Q ≈ **4.1** (selective but not self-oscillating).

**Adding a test signal:** the .vcv file only contains the Collide modules plus one `8vert` — I didn't
want to guess at Fundamental VCO/Noise port indices without the source in front of me and ship you a
silently-broken cable. Add a `Fundamental VCO` and a `Fundamental Noise`, and run both of their outputs
into BANDF's `audio` input — Rack sums multiple cables into one input automatically, no mixer needed.
Tune the VCO to roughly 1.26 kHz (or whatever the 8vert ch.0 voltage actually resolves to once you
nudge the knob) and you should see POLAR's `mag` output sit at a stable, non-zero voltage while the raw
BANDF output looks like noise on a scope — the actual lock-in effect, faithfully reproducing the
manual's synchronous-detection diagram.

QUADOSC is placed in the file but left unpatched — per finding 2 it's currently limited to sub-20 Hz,
so there's nothing useful to wire it into yet.

Load the .vcv, then drag modules apart if they land stacked — `pos` values are my best estimate of HP
spacing, not read from your actual panel SVG widths, so they're cosmetic only and don't affect any
cable.

