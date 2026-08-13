# Homodyne

Homodyne is a Kurkesmurfer quadrature signal-processing toolkit for VCV Rack 2
and 4ms MetaModule. It decomposes a musical lock-in amplifier into six modules
that can be patched as a complete detector or used independently:

- **AMP** — differential input, stepped preamplifier, AC coupling, and gain VCA
- **BANDF** — resonant variable-bandwidth filter
- **QUADOSC** — through-zero quadrature oscillator
- **DEMOD** — I/Q synchronous demodulator with time-constant filtering
- **HILBERT** — wideband phase-splitting network
- **POLAR** — Cartesian-to-polar magnitude and phase computer

The VCV plugin includes Kurkesmurfer light and dark panel themes. The module
slugs are intentionally short and stable; `Homodyne` is the plugin slug.

## Homodyne chain normalisations (VCV Rack)

Place the modules directly beside one another, from left to right, to connect
them through the Homodyne expander bus without patch cables:

`AMP → BANDF → [QUADOSC / HILBERT] → DEMOD → POLAR`

QUADOSC and HILBERT may be in either order, but both must be before DEMOD.
The resulting normals reproduce Collide 4's core signal flow:

- AMP preamp stage → BANDF audio input; AMP's FILTER GAIN setting is carried
  separately and applied after BANDF, matching Collide's preamp → filter → VCA
  order (AMP's panel output remains a complete standalone amplifier)
- BANDF monitor signal → HILBERT input
- HILBERT 0°/90° → DEMOD X/Y; without HILBERT, the monitor signal is
  duplicated to X and Y (the hardware's X=Y mode)
- QUADOSC I/Q → DEMOD I/Q; without QUADOSC, DEMOD uses its internal oscillator
- DEMOD X′/Y′ → POLAR I/Q

Every normalled destination remains available as a panel jack. Inserting a
cable overrides that socket only, just like a switched hardware jack. Outputs
remain active while participating in the bus, so signals can be monitored or
branched without breaking the internal chain. Non-Homodyne modules or an empty
space break the bus.

QUADOSC PITCH and BANDF CENTRE CV remain panel-patchable for the hardware's
optional TRACK behaviour; they are not forced into the default normalled path.
No additional jack expander is required for the complete detector,
frequency-shifter, or magnitude/phase paths.

The VCV panels reinforce this order with a labelled **NORMAL CHAIN** strip.
Dim red/blue LEDs show that a normal is connected even at 0 V; signal activity
brightens red for positive voltage and blue for negative voltage. Patching a
destination turns off its incoming-normal indicator. The compact VCV widths
are AMP 8 HP, BANDF 8 HP, QUADOSC 6 HP, HILBERT 8 HP, DEMOD 8 HP, and POLAR
4 HP (42 HP total). MetaModule layouts are unchanged.

See `VCV_RELEASE.md` for four-architecture build instructions and
`metamodule/README.md` for the embedded target.

Licensed under GPL-3.0-or-later. This clean-history repository contains only
redistributable project source and assets; research manuals, planning artifacts,
and obsolete implementation trees are excluded.
