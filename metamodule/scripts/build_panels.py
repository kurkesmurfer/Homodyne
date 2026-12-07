#!/usr/bin/env python3
"""
Build MetaModule panel artwork for the Homodyne plugin set.

Run this any time vcv/res/*.svg (background plate) or a widget's
addTitle/addKnobLabel/addSectionHeading/addCvLabel/addIoLabel calls change --
it regenerates metamodule/artwork/*.svg and metamodule/assets/*.png.

Why this exists
----------------
VCV panels in this plugin are near-blank plates: all title/subtitle/knob-label/
section-heading/CV-label/IO-label text and the corner-mark logo are drawn at
runtime via NanoVG (homodyne::addTitle etc. in vcv/paneltheme.hpp), guarded
#ifndef METAMODULE, because MetaModule's plugin runtime has no live
vector-drawing primitive at all: the firmware only composites a static
background PNG plus a fixed catalog of interactive element sprites (knob/jack
graphics that get rotated/swapped as bitmaps). Confirmed against
metamodule/firmware/vcv_plugin/export/src/asset.cc, whose asset::plugin()
rewrites a requested "res/X.svg" path to "<slug>/X.png" -- there is no
runtime SVG or text rendering path on the plugin side at all.

So for MetaModule we bake every label into vector path outlines (via
fontTools, no runtime font dependency at PNG-generation time) and assemble a
self-contained artwork SVG per module: background plate + baked text +
corner-mark logo. Those get rasterized to PNG at 47.44 DPI (MetaModule's
fixed panel DPI, matching SvgToPng.py in metamodule-plugin-sdk/scripts) with
cairosvg. Component graphics (knob/jack SVGs, which are pure vector already,
no text) are rasterized the same way, unchanged.

Requires: pip install fontTools cairosvg Pillow (--break-system-packages if needed)
"""

import os
import re
import io
import cairosvg
from PIL import Image
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen

# MetaModule's true panel resolution is tiny (~95x240px for a 10HP module),
# which makes small baked label text look rough/grainy if rasterized directly
# at 1x -- a single antialiasing pass over ~4px-tall glyphs has very few
# samples to work with. Rendering at SUPERSAMPLE x resolution and downsampling
# with a high-quality filter gives each final pixel many samples instead of
# one, which is standard practice for shipping small raster text cleanly.
SUPERSAMPLE = 8

HERE = os.path.dirname(os.path.abspath(__file__))
HOMODYNE = os.path.normpath(os.path.join(HERE, "..", ".."))
FONT_DIR = f"{HOMODYNE}/vcv/res/fonts"
COMPONENTS_SRC = f"{HOMODYNE}/vcv/res/components"
OUT_ARTWORK = f"{HOMODYNE}/metamodule/artwork"
OUT_ASSETS = f"{HOMODYNE}/metamodule/assets"
OUT_ASSETS_COMPONENTS = f"{HOMODYNE}/metamodule/assets/components"

DPI = 47.44
MM_PER_NVG_UNIT = 25.4 / 75.0  # Rack's SVG_DPI = 75 px/inch

# ---- Bone palette (vcv/paneltheme.hpp) ----
COLOR_TITLE = "#2b2520"
COLOR_SUBTITLE = "#5f564d"
COLOR_LABEL_PRIMARY = "#332d27"
COLOR_LABEL_SECTION = "#675d53"
COLOR_LABEL_CV = "#5d554d"
COLOR_LABEL_IO = "#201c18"

FONTS = {
    "title": f"{FONT_DIR}/Fraunces-SemiBold.ttf",
    "medium": f"{FONT_DIR}/BarlowCondensed-Medium.ttf",
    "semibold": f"{FONT_DIR}/BarlowCondensed-SemiBold.ttf",
    "bold": f"{FONT_DIR}/BarlowCondensed-Bold.ttf",
}

_font_cache = {}


def get_font(key):
    if key not in _font_cache:
        tt = TTFont(FONTS[key])
        cmap = tt.getBestCmap()
        glyf = tt.getGlyphSet()
        hhea = tt["hhea"]
        upm = tt["head"].unitsPerEm
        _font_cache[key] = dict(tt=tt, cmap=cmap, glyf=glyf,
                                 ascent=hhea.ascent, descent=hhea.descent, upm=upm)
    return _font_cache[key]


# Substitutions for glyphs not present in a given font (none needed currently --
# Fraunces-SemiBold and BarlowCondensed all contain U+00B0, U+2212, U+2032 --
# kept as a safety net for future label text).
FALLBACK = {
    "−": "-",   # MINUS SIGN -> hyphen-minus
    "′": "'",   # PRIME -> apostrophe
}


def glyph_for(font, ch):
    cmap = font["cmap"]
    cp = ord(ch)
    if cp in cmap:
        return cmap[cp]
    if ch in FALLBACK and ord(FALLBACK[ch]) in cmap:
        return cmap[ord(FALLBACK[ch])]
    return None


def text_group(text, font_key, size_mm, letter_spacing_mm, color, cx_mm, cy_mm):
    """Return an SVG <g> string with `text` baked to path outlines, centered
    (both axes) at (cx_mm, cy_mm) -- matches NanoVG's NVG_ALIGN_CENTER|MIDDLE,
    which is what PanelText (vcv/plugin.hpp) uses for every label."""
    font = get_font(font_key)
    scale = size_mm / font["upm"]
    ls_fu = letter_spacing_mm / scale if scale else 0.0

    glyf = font["glyf"]
    hmtx = font["tt"]["hmtx"]

    advances, paths = [], []
    for ch in text:
        gname = glyph_for(font, ch)
        if gname is None:
            adv = hmtx["space"][0] if "space" in hmtx.metrics else font["upm"] / 3
            advances.append(adv)
            paths.append("")
            continue
        adv, _ = hmtx[gname]
        pen = SVGPathPen(glyf)
        glyf[gname].draw(pen)
        paths.append(pen.getCommands())
        advances.append(adv)

    n = len(text)
    total_fu = sum(advances) + ls_fu * max(0, n - 1)
    start_x = -total_fu / 2.0

    offset_mm = (font["ascent"] + font["descent"]) / 2.0 * scale
    baseline_y = cy_mm + offset_mm

    parts = [f'<g transform="translate({cx_mm:.4f},{baseline_y:.4f}) '
             f'scale({scale:.6f},{-scale:.6f})" fill="{color}">']
    x = start_x
    for d, adv in zip(paths, advances):
        if d:
            parts.append(f'<path transform="translate({x:.2f},0)" d="{d}"/>')
        x += adv + ls_fu
    parts.append("</g>")
    return "".join(parts)


def title_group(text, cx, cy):
    return text_group(text, "title", 16 * MM_PER_NVG_UNIT, 0.4 * MM_PER_NVG_UNIT,
                       COLOR_TITLE, cx, cy)


def subtitle_group(text, cx, cy):
    return text_group(text, "medium", 7 * MM_PER_NVG_UNIT, 0.6 * MM_PER_NVG_UNIT,
                       COLOR_SUBTITLE, cx, cy)


def knob_label_group(text, cx, cy):
    return text_group(text, "semibold", 7.5 * MM_PER_NVG_UNIT, 0.5 * MM_PER_NVG_UNIT,
                       COLOR_LABEL_PRIMARY, cx, cy)


def section_heading_group(text, cx, cy):
    return text_group(text, "semibold", 7 * MM_PER_NVG_UNIT, 0.7 * MM_PER_NVG_UNIT,
                       COLOR_LABEL_SECTION, cx, cy)


def cv_label_group(text, cx, cy):
    return text_group(text, "semibold", 7 * MM_PER_NVG_UNIT, 0.5 * MM_PER_NVG_UNIT,
                       COLOR_LABEL_CV, cx, cy)


def io_label_group(text, cx, cy):
    return text_group(text, "bold", 7.5 * MM_PER_NVG_UNIT, 0.5 * MM_PER_NVG_UNIT,
                       COLOR_LABEL_IO, cx, cy)


# ---- canonical panel logo (loaded from vcv/res) ----
def logo_inner():
    path = os.path.join(HOMODYNE, "vcv", "res", "kurkesmurfer-panel-logo.svg")
    source = open(path, encoding="utf-8").read()
    return re.search(r"<svg[^>]*>(.*)</svg>", source, re.DOTALL).group(1)


def corner_mark(panel_w, panel_h, uid, scale=0.70, right_margin=3.21, bottom_margin=4.0):
    """Matches homodyne::CornerMark (vcv/paneltheme.hpp): a static SvgWidget
    logo, excluded on METAMODULE and baked into the background art instead."""
    w = 7.7286 * scale
    h = 15.6286 * scale
    x = panel_w - right_margin - w
    y = panel_h - bottom_margin - h
    # source viewBox is "0 -5 129 272" over a 5.41 x 10.94mm box
    sx = w / 129.0
    sy = h / 272.0
    return (f'<g transform="translate({x:.4f},{y:.4f}) scale({sx:.6f},{sy:.6f}) translate(0,5)">'
            + logo_inner() + "</g>")


def screws_and_dividers(w, h, dividers):
    """Common background plate: fill + 4 corner screws + accent rects, as in
    vcv/res/*.svg."""
    parts = [f'<rect width="{w}" height="{h}" fill="#e7e4de"/>']
    for cx, cy in [(3.000, 3.500), (w - 3.000, 3.500), (3.000, h - 3.500), (w - 3.000, h - 3.500)]:
        parts.append(f'<circle cx="{cx:.3f}" cy="{cy:.3f}" r="1.5" fill="#aaa39a" '
                      f'stroke="#70685f" stroke-width="0.4"/>')
    for (x, y, dw, dh, fill, op) in dividers:
        if fill == "#c13c36":
            fill, op = "#a83232", 0.65
        elif fill == "#50463c":
            fill, op = "#9a9288", 0.7
        parts.append(f'<rect x="{x}" y="{y}" width="{dw}" height="{dh}" fill="{fill}" opacity="{op}"/>')
    return "".join(parts)


def panel_svg(w, h, body_svg):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" '
            f'viewBox="0 0 {w} {h}">{body_svg}</svg>')


def render_supersampled(svg_path, png_path, target_w, target_h):
    """Rasterize at SUPERSAMPLE x target size, downsample with a high-quality
    filter, and flatten to opaque RGB (no alpha fringe) before saving."""
    raw = cairosvg.svg2png(url=svg_path,
                            output_width=target_w * SUPERSAMPLE,
                            output_height=target_h * SUPERSAMPLE)
    big = Image.open(io.BytesIO(raw)).convert("RGBA")
    small = big.resize((target_w, target_h), Image.LANCZOS)
    flat = Image.new("RGB", small.size, (231, 228, 222))  # panel base color, safety net
    flat.paste(small, mask=small.split()[-1])
    flat.save(png_path)


def write_and_render(slug, w, h, body):
    svg = panel_svg(w, h, body)
    svg_path = f"{OUT_ARTWORK}/{slug}.svg"
    with open(svg_path, "w") as f:
        f.write(svg)
    png_path = f"{OUT_ASSETS}/{slug}.png"
    out_w = round(w / 25.4 * DPI)
    out_h = round(h / 25.4 * DPI)
    render_supersampled(svg_path, png_path, out_w, out_h)
    print(f"{slug}: {w}x{h}mm -> {out_w}x{out_h}px  ({svg_path} -> {png_path})")


def render_component_supersampled(svg_path, png_path, target_px):
    """Like render_supersampled, but keeps alpha -- these are small sprites
    (knob indicator, jack ring) composited over other art at runtime, not
    full-bleed backgrounds, so they must stay transparent outside the shape."""
    raw = cairosvg.svg2png(url=svg_path,
                            output_width=target_px * SUPERSAMPLE,
                            output_height=target_px * SUPERSAMPLE)
    big = Image.open(io.BytesIO(raw)).convert("RGBA")
    small = big.resize((target_px, target_px), Image.LANCZOS)
    small.save(png_path)


def render_components():
    """Component SVGs (knob/jack faces) have no text -- just supersample for
    clean antialiasing of the circular edges/gradients at these tiny sizes."""
    os.makedirs(OUT_ASSETS_COMPONENTS, exist_ok=True)
    for name in ["knob-large-bg", "knob-large-fg", "knob-small-bg",
                 "knob-small-fg", "jack-cv", "jack-io"]:
        src = f"{COMPONENTS_SRC}/{name}.svg"
        dst = f"{OUT_ASSETS_COMPONENTS}/{name}.png"
        mm = float(re.search(r'width="([0-9.]+)mm"', open(src).read()).group(1))
        px = round(mm / 25.4 * DPI)
        render_component_supersampled(src, dst, px)
        print(f"{name}: {mm}mm -> {px}px  ({src} -> {dst})")


def main():
    os.makedirs(OUT_ARTWORK, exist_ok=True)
    os.makedirs(OUT_ASSETS, exist_ok=True)

    # ---- AMP (50.8 x 128.5mm) ----
    w, h = 50.8, 128.5
    body = screws_and_dividers(w, h, [
        (3.740, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (37.060, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (3.740, 46.200, 43.320, 0.13, "#50463c", 0.5),
    ])
    body += title_group("Amp", 25.4, 5.6)
    body += subtitle_group("INPUT AMPLIFIER", 25.4, 10.2)
    body += knob_label_group("PREAMP", 15.24, 32.7)
    body += knob_label_group("GAIN", 35.56, 32.7)
    body += knob_label_group("GAIN MOD", 15.24, 44.9)
    body += knob_label_group("DC / AC", 35.56, 44.9)
    body += section_heading_group("CV", 25.4, 51.7)
    body += cv_label_group("GAIN", 25.40, 62.7)
    body += section_heading_group("I / O", 25.4, 66.2)
    body += io_label_group("IN−", 12.7, 78.7)
    body += io_label_group("IN+", 25.4, 78.7)
    body += io_label_group("OUT", 38.1, 78.7)
    body += corner_mark(w, h, "amp")
    write_and_render("Amp", w, h, body)

    # ---- BANDF (50.8 x 128.5mm) ----
    w, h = 50.8, 128.5
    body = screws_and_dividers(w, h, [
        (3.740, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (37.060, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (3.740, 46.200, 43.320, 0.13, "#50463c", 0.5),
    ])
    body += title_group("Bandf", 25.4, 5.6)
    body += subtitle_group("VARIABLE BANDWIDTH FILTER", 25.4, 10.2)
    body += knob_label_group("CENTRE", 15.24, 32.7)
    body += knob_label_group("WIDTH", 35.56, 32.7)
    body += knob_label_group("RES", 25.40, 42.9)
    body += section_heading_group("CV", 25.4, 51.7)
    body += cv_label_group("CNTR", 12.7, 62.7)
    body += cv_label_group("WIDTH", 25.4, 62.7)
    body += cv_label_group("RES", 38.1, 62.7)
    body += section_heading_group("I / O", 25.4, 66.2)
    body += io_label_group("IN", 12.7, 78.7)
    body += io_label_group("PING", 25.4, 78.7)
    body += io_label_group("OUT", 38.1, 78.7)
    body += corner_mark(w, h, "bandf")
    write_and_render("Bandf", w, h, body)

    # ---- QUADOSC (40.64 x 128.5mm) ----
    w, h = 40.64, 128.5
    body = screws_and_dividers(w, h, [
        (3.740, 10.050, 6.500, 0.27, "#c13c36", 0.7),
        (30.400, 10.050, 6.500, 0.27, "#c13c36", 0.7),
        (3.740, 40.500, 33.160, 0.13, "#50463c", 0.5),
    ])
    body += title_group("Quadosc", 20.32, 5.6)
    body += subtitle_group("QUADRATURE OSCILLATOR", 20.32, 10.2)
    body += knob_label_group("FREQ", 12.19, 32.7)
    body += knob_label_group("PHASE", 28.45, 32.7)
    body += knob_label_group("SYMM", 8.13, 44.9)
    body += knob_label_group("LOW/AUD", 20.32, 44.9)
    body += knob_label_group("TZFM", 32.51, 44.9)
    body += section_heading_group("CV", 20.32, 51.0)
    body += cv_label_group("V/OCT", 8.13, 61.7)
    body += cv_label_group("PHASE", 20.32, 61.7)
    body += cv_label_group("TZFM", 32.51, 61.7)
    body += section_heading_group("I / O", 20.32, 66.5)
    body += io_label_group("I", 8.13, 77.2)
    body += io_label_group("Q", 20.32, 77.2)
    body += io_label_group("PITCH", 32.51, 77.2)
    body += corner_mark(w, h, "quadosc")
    write_and_render("Quadosc", w, h, body)

    # ---- DEMOD (50.8 x 128.5mm) ----
    w, h = 50.8, 128.5
    body = screws_and_dividers(w, h, [
        (3.740, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (37.060, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (3.740, 40.500, 43.320, 0.13, "#50463c", 0.5),
    ])
    body += title_group("Demod", 25.4, 5.6)
    body += subtitle_group("QUADRATURE DEMODULATOR", 25.4, 10.2)
    body += knob_label_group("CARRIER", 15.24, 32.7)
    body += knob_label_group("TIME CONST", 35.56, 32.7)
    body += section_heading_group("CV", 25.4, 43.7)
    body += cv_label_group("CARRIER", 15.24, 54.7)
    body += cv_label_group("TC", 35.56, 54.7)
    body += section_heading_group("I / O", 25.4, 61.2)
    body += io_label_group("X", 8.89, 72.7)
    body += io_label_group("Y", 19.90, 72.7)
    body += io_label_group("I", 30.90, 72.7)
    body += io_label_group("Q", 41.91, 72.7)
    body += io_label_group("X′", 8.89, 87.2)
    body += io_label_group("Y′", 19.90, 87.2)
    body += io_label_group("−", 30.90, 87.2)
    body += io_label_group("+", 41.91, 87.2)
    body += corner_mark(w, h, "demod")
    write_and_render("Demod", w, h, body)

    # ---- HILBERT (50.8 x 128.5mm) ----
    w, h = 50.8, 128.5
    body = screws_and_dividers(w, h, [
        (3.740, 10.050, 10.000, 0.27, "#c13c36", 0.7),
        (37.060, 10.050, 10.000, 0.27, "#c13c36", 0.7),
    ])
    body += title_group("Hilbert", 25.4, 5.6)
    body += subtitle_group("90° PHASE SPLITTER", 25.4, 10.2)
    body += knob_label_group("CENTER", 15.24, 32.7)
    body += knob_label_group("SPREAD", 35.56, 32.7)
    body += section_heading_group("CV", 25.4, 51.7)
    body += cv_label_group("CENTER", 15.24, 62.7)
    body += cv_label_group("SPREAD", 35.56, 62.7)
    body += section_heading_group("I / O", 25.4, 66.2)
    body += io_label_group("AUDIO", 25.40, 76.7)
    body += io_label_group("0°", 15.24, 86.2)
    body += io_label_group("90°", 35.56, 86.2)
    body += corner_mark(w, h, "hilbert")
    write_and_render("Hilbert", w, h, body)

    # ---- POLAR (20.32 x 128.5mm) ----
    w, h = 20.32, 128.5
    body = screws_and_dividers(w, h, [
        (3.740, 10.050, 1.500, 0.27, "#c13c36", 0.7),
        (15.080, 10.050, 1.500, 0.27, "#c13c36", 0.7),
    ])
    body += title_group("Polar", 10.16, 5.6)
    body += subtitle_group("POLAR COMPUTER", 10.16, 10.2)
    body += section_heading_group("I / O", 10.16, 27.2)
    body += io_label_group("I", 5.5, 37.6)
    body += io_label_group("Q", 14.82, 37.6)
    body += io_label_group("MAG", 5.5, 53.6)
    body += io_label_group("PHASE", 14.82, 53.6)
    body += corner_mark(w, h, "polar")
    write_and_render("Polar", w, h, body)

    render_components()
    print("Done.")


if __name__ == "__main__":
    main()
