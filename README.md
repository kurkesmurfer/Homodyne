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

See `VCV_RELEASE.md` for four-architecture build instructions and
`metamodule/README.md` for the embedded target.

Licensed under GPL-3.0-or-later. This clean-history repository contains only
redistributable project source and assets; research manuals, planning artifacts,
and obsolete implementation trees are excluded.
