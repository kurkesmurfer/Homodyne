# Homodyne — MetaModule port

Builds the same six modules (AMP, BANDF, QUADOSC, DEMOD, HILBERT, POLAR) as
the VCV Rack plugin for MetaModule hardware/simulator, via MetaModule's
`create_plugin()` compatibility layer — the DSP and widget C++ source in
`../vcv/` and `../dsp/` compiles unmodified against `metamodule-rack-interface`.

## Why there's a separate `artwork/` and `assets/` here

MetaModule's plugin runtime has no live vector-drawing primitive: the
firmware composites one static background PNG per module plus a fixed
catalog of interactive element sprites (knobs/jacks, rotated or swapped as
bitmaps). It cannot execute arbitrary NanoVG drawing code, confirmed against
`metamodule/firmware/vcv_plugin/export/src/asset.cc` — `asset::plugin()`
rewrites every requested `"res/X.svg"` to `"<slug>/X.png"` before the plugin
ever runs.

Homodyne's VCV panels are aware of this already: every title, subtitle, knob
label, section heading, CV label, IO label, and the corner-mark logo is drawn
at runtime via NanoVG (`homodyne::addTitle` etc., `vcv/paneltheme.hpp`), and
every one of those calls is wrapped in `#ifndef METAMODULE` — the VCV panel
SVGs themselves (`vcv/res/*.svg`) are just a background plate with no text at
all (NanoSVG doesn't render `<text>` either).

So for MetaModule, all of that text has to be baked into the background PNG
as static artwork instead. `scripts/build_panels.py` does this: it uses
fontTools to convert every label to vector path outlines (no runtime font
dependency), in the same fonts/sizes/colors/positions as the live NanoVG
calls, assembles one self-contained SVG per module in `artwork/`, and
rasterizes those — plus the (already-vector, no text) knob/jack component
SVGs — to PNG at MetaModule's fixed 47.44 DPI panel resolution via cairosvg,
into `assets/`.

**If you change a module's panel layout or labels in `vcv/*.hpp` or
`vcv/paneltheme.hpp`, re-run:**

```bash
pip install fontTools cairosvg Pillow --break-system-packages   # once
python3 metamodule/scripts/build_panels.py
```

This regenerates `artwork/*.svg` and `assets/*.png` + `assets/components/*.png`.
The asset filenames/subpaths mirror the `res/` paths requested in the widget
code exactly (`res/Amp.svg` → `Amp.png`, `res/components/knob-large-bg.svg`
→ `components/knob-large-bg.png`), matching how `asset::plugin()` resolves
them on MetaModule.

## Directory layout

```
metamodule/
├── plugin.json          VCV-schema manifest (mirrors ../vcv/plugin.json; version auto-bumped by CMake each build)
├── plugin-mm.json        MetaModule-only manifest (maintainer info + included modules)
├── CMakeLists.txt        create_plugin() — sources ../vcv/*.cpp and ../dsp/, links metamodule-rack-interface
├── artwork/              Editable panel SVGs (background plate + baked label paths + corner mark) — source of truth, not shipped
├── assets/               Rasterized PNGs actually packaged into the .mmplugin (background panels + assets/components/ knob & jack faces)
├── presets/              Empty; required by create_plugin()'s preset-dir convention
└── scripts/build_panels.py   Regenerates artwork/ and assets/ from vcv/ source
```

## Build (run locally — this can't be cross-compiled in a sandboxed session)

Requires (per project memory / dsp-targets skill):
- MetaModule SDK at `~/Development/metamodule-plugin-sdk` (pinned `api-v2.1.0`+)
- ARM GNU Toolchain 12.3 at `/Applications/ArmGNUToolchain/12.3.rel1/arm-none-eabi/bin/`
- `cmake`, `ninja`, `jq` (jq is optional but validates `plugin-mm.json`)

```bash
cd ~/Development/Homodyne/metamodule
cmake --fresh -B build -G Ninja \
    -DTOOLCHAIN_BASE_DIR=/Applications/ArmGNUToolchain/12.3.rel1/arm-none-eabi/bin \
    -DMETAMODULE_SDK_DIR=~/Development/metamodule-plugin-sdk
cmake --build build
```

Output: `metamodule/metamodule-plugins/Homodyne-v<version>.mmplugin`

## Test in the simulator

```bash
cp metamodule/metamodule-plugins/Homodyne-v*.mmplugin ~/Development/mm-sdcard/metamodule-plugins/
cd ~/Development/metamodule/simulator
./build/simulator --zoom 250 --sdcarddir ~/Development/mm-sdcard --audioout 2
```

To build Homodyne directly into the simulator (so it shows up without manual
copying, like `muse` and `SchlappiEngineering` do), add an entry for it in
`~/Development/metamodule/simulator/ext-plugins.cmake` pointing at
`~/Development/Homodyne/metamodule`, matching the existing entries for those
two plugins.

## Known-good conventions carried over from Schlappi-vcv / SignalFunctionSet

These are already satisfied by the current `vcv/` source, verified while
building this port — noted here so they aren't accidentally broken later:

- No `dynamic_cast` anywhere in `vcv/*.hpp`/`.cpp` — RTTI is disabled on
  MetaModule.
- No output `isConnected()` guards — panel-mapped outputs never set
  `isConnected()==true` on MetaModule, so guarding on it silently kills the
  output. Homodyne's `process()` functions already write every output
  unconditionally.
- `HomodyneKnobLarge`/`HomodyneKnobSmall` (`app::SvgKnob`) and `CvJack`/`IoJack`
  (`app::SvgPort`) are standard Rack widget classes loading custom SVGs —
  these port automatically once the matching PNGs exist in
  `assets/components/`, unlike a fully custom hand-drawn widget (which would
  need a from-scratch MetaModule-side replacement, e.g. Fugue's WanderSlider
  in SignalFunctionSet).
- FTZ (denormal flush-to-zero) is not currently applied per `process()` call
  in any `dsp/*.hpp` core. Worth adding before a hardware CPU check, per
  `Schlappi_MetaModule_Lessons` — apply unconditionally every call, not
  guarded by a static bool (FPSCR resets between patch loads).
