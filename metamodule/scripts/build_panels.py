#!/usr/bin/env python3
"""
Build MetaModule panel artwork for the Homodyne plugin set.

The MetaModule panel is the VCV panel: run this whenever res/*-light.svg or a
widget's homodyne::add*(...) label calls change. It regenerates
metamodule/artwork/*.svg and metamodule/assets/*.png (+ component sprites).

Why this exists
---------------
VCV panels in this plugin are plates: the title, subtitle and every label are
drawn at runtime with NanoVG (homodyne::addKnobLabel etc. in
src/paneltheme.hpp), guarded #ifndef METAMODULE. The MetaModule firmware only
composites a static background PNG plus sprites for the interactive parts, so
for MetaModule the labels are baked into the PNG.

Nothing is copied by hand: for each module this script
  1. takes the light VCV plate res/<Panel>-light.svg (MetaModule panels are
     light), without the NORMAL CHAIN frame (the bus row is VCV only),
  2. reads the widget constructor in src/<module>.hpp, evaluates its
     `const float` layout values and the homodyne::grid constants, and bakes
     every label call except the NORMAL CHAIN ones, in the same font, size,
     spacing and (light-theme) colour as paneltheme.hpp,
  3. rasterizes at the MetaModule's 47.44 DPI with 8x supersampling.

Requires: pip install fontTools cairosvg Pillow
"""

import codecs
import io
import math
import os
import re

import cairosvg
from PIL import Image
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.ttLib import TTFont

SUPERSAMPLE = 8
DPI = 47.44
MM_PER_NVG_UNIT = 25.4 / 75.0  # Rack's SVG_DPI = 75 px/inch

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SRC = f"{ROOT}/src"
RES = f"{ROOT}/res"
FONT_DIR = f"{RES}/fonts"
COMPONENTS_SRC = f"{RES}/components"
OUT_ARTWORK = f"{ROOT}/metamodule/artwork"
OUT_ASSETS = f"{ROOT}/metamodule/assets"
OUT_ASSETS_COMPONENTS = f"{OUT_ASSETS}/components"

MODULES = ["amp", "bandf", "quadosc", "demod", "hilbert", "polar"]

FONTS = {
    "title": f"{FONT_DIR}/Fraunces-SemiBold.ttf",
    "medium": f"{FONT_DIR}/BarlowCondensed-Medium.ttf",
    "semibold": f"{FONT_DIR}/BarlowCondensed-SemiBold.ttf",
    "bold": f"{FONT_DIR}/BarlowCondensed-Bold.ttf",
}

# Light-theme colours: the *Light() variants in paneltheme.hpp.
COLOR = {
    "title": "#2b2520", "subtitle": "#5f564d", "primary": "#332d27",
    "section": "#675d53", "cv": "#5d554d", "io": "#201c18",
}

# label call -> (font, NanoVG size, NanoVG letter spacing, colour); paneltheme.hpp
STYLES = {
    "addTitle":          ("title", 16.0, 0.4, "title"),
    "addSubtitle":       ("medium", 7.0, 0.6, "subtitle"),
    "addKnobLabel":      ("semibold", 7.5, 0.5, "primary"),
    "addSectionHeading": ("semibold", 7.0, 0.7, "section"),
    "addCvLabel":        ("semibold", 7.0, 0.5, "cv"),
    "addIoLabel":        ("bold", 7.5, 0.5, "io"),
}
VCV_ONLY = {"addNormalHeading", "addNormalLabel"}   # bus row: no expander bus on MetaModule

# ---------------------------------------------------------------- fonts / text
_font_cache = {}


def get_font(key):
    if key not in _font_cache:
        tt = TTFont(FONTS[key])
        hhea = tt["hhea"]
        _font_cache[key] = dict(tt=tt, cmap=tt.getBestCmap(), glyf=tt.getGlyphSet(),
                                ascent=hhea.ascent, descent=hhea.descent,
                                upm=tt["head"].unitsPerEm)
    return _font_cache[key]


FALLBACK = {"−": "-", "′": "'"}


def glyph_for(font, ch):
    cmap = font["cmap"]
    if ord(ch) in cmap:
        return cmap[ord(ch)]
    if ch in FALLBACK and ord(FALLBACK[ch]) in cmap:
        return cmap[ord(FALLBACK[ch])]
    return None


def _layout(text, font_key, size_mm, letter_spacing_mm):
    font = get_font(font_key)
    # NanoVG (fontstash) sizes a font by its line height, ascender - descender
    # (stbtt_ScaleForPixelHeight), not by its em: scale accordingly.
    scale = size_mm / (font["ascent"] - font["descent"])
    ls_fu = letter_spacing_mm / scale if scale else 0.0
    hmtx = font["tt"]["hmtx"]
    advances, paths = [], []
    for ch in text:
        g = glyph_for(font, ch)
        if g is None:
            advances.append(hmtx["space"][0] if "space" in hmtx.metrics else font["upm"] / 3)
            paths.append("")
            continue
        pen = SVGPathPen(font["glyf"])
        font["glyf"][g].draw(pen)
        paths.append(pen.getCommands())
        advances.append(hmtx[g][0])
    total_fu = sum(advances) + ls_fu * max(0, len(text) - 1)
    return font, scale, ls_fu, advances, paths, total_fu


def text_width_mm(text, font_key, size_mm, letter_spacing_mm):
    _, scale, _, _, _, total_fu = _layout(text, font_key, size_mm, letter_spacing_mm)
    return total_fu * scale


def text_group(text, font_key, size_mm, letter_spacing_mm, color, cx_mm, cy_mm):
    """`text` as path outlines, centred on both axes at (cx, cy): NanoVG's
    NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, which PanelText uses."""
    font, scale, ls_fu, advances, paths, total_fu = _layout(text, font_key, size_mm, letter_spacing_mm)
    baseline_y = cy_mm + (font["ascent"] + font["descent"]) / 2.0 * scale
    parts = [f'<g transform="translate({cx_mm:.4f},{baseline_y:.4f}) '
             f'scale({scale:.6f},{-scale:.6f})" fill="{color}">']
    x = -total_fu / 2.0
    for d, adv in zip(paths, advances):
        if d:
            parts.append(f'<path transform="translate({x:.2f},0)" d="{d}"/>')
        x += adv + ls_fu
    parts.append("</g>")
    return "".join(parts)


def styled(call, text, x, y):
    font, size, spacing, col = STYLES[call]
    return text_group(text, font, size * MM_PER_NVG_UNIT, spacing * MM_PER_NVG_UNIT,
                      COLOR[col], x, y)

# ---------------------------------------------------------------- source parsing
NUM = re.compile(r"(?<![\w.])(\d+\.\d*|\.\d+|\d+)f\b")


def c_expr(expr, env):
    e = NUM.sub(r"\1", expr.replace("homodyne::grid::", "").replace("M_PI", repr(math.pi)))
    return float(eval(e, {"__builtins__": {}}, env))


def c_string(lit):
    body = lit[1:-1]
    if "\\" in body:
        return codecs.escape_decode(body.encode("utf-8"))[0].decode("utf-8")
    return body


def split_args(s):
    out, depth, cur, q = [], 0, "", False
    for ch in s:
        if ch == '"' and not cur.endswith("\\"):
            q = not q
        if not q and ch in "([":
            depth += 1
        if not q and ch in ")]":
            depth -= 1
        if not q and depth == 0 and ch == ",":
            out.append(cur.strip()); cur = ""
            continue
        cur += ch
    out.append(cur.strip())
    return out


def drop_metamodule_branches(text):
    """Keep what a VCV build compiles: drop `#ifdef METAMODULE` branches."""
    out, stack = [], []
    for line in text.split("\n"):
        s = line.strip()
        if s.startswith("#if"):
            stack.append(s.startswith("#ifdef METAMODULE"))
            continue
        if s.startswith("#else"):
            stack[-1] = not stack[-1] if stack[-1] in (True, False) else stack[-1]
            continue
        if s.startswith("#endif"):
            stack.pop()
            continue
        if not any(stack):
            out.append(line)
    return "\n".join(out)


def grid_constants():
    text = open(f"{SRC}/paneltheme.hpp", encoding="utf-8").read()
    block = re.search(r"namespace grid \{(.*?)\n\}", text, re.S).group(1)
    env = {}
    for name, expr in re.findall(r"constexpr float (\w+) = ([^;]+);", block):
        env[name] = c_expr(expr, env)
    return env


def widget_ctor(module):
    text = open(f"{SRC}/{module}.hpp", encoding="utf-8").read()
    m = re.search(r"struct \w+Widget : ModuleWidget \{(.*?)\n\};", text, re.S)
    if not m:
        raise SystemExit(f"{module}.hpp: no ModuleWidget")
    return drop_metamodule_branches(m.group(1))


def panel_items(module, env):
    """Label calls of one widget, as (call, args) with evaluated numbers."""
    body = widget_ctor(module)
    env = dict(env)
    for decl in re.findall(r"const float ([^;]+);", body):
        for part in split_args(decl):
            name, expr = [p.strip() for p in part.split("=", 1)]
            env[name] = c_expr(expr, env)
    plate = re.search(r'"res/(\w+)-light\.svg"', body).group(1)
    items = []
    for call, args in re.findall(r"homodyne::(add\w+)\(this,\s*(.*?)\);", body, re.S):
        a = split_args(args)
        items.append((call, [c_string(x) if x.startswith('"') else c_expr(x, env) for x in a]))
    return plate, env, items

# ---------------------------------------------------------------- panel assembly


def header_lockup(panel_w, title, title_w):
    mark_h = 5.2
    mark_w = mark_h * (5.41 / 10.94)
    gap = 1.2
    left = (panel_w - (mark_w + gap + title_w)) * 0.5
    return styled("addTitle", title, left + mark_w + gap + title_w * 0.5, 5.8)


def vertical_header_lockup(panel_w, title, subtitle):
    cx = panel_w * 0.5
    parts = []
    for call, text, y in (("addTitle", title, 18.2), ("addSubtitle", subtitle, 33.5)):
        parts.append(f'<g transform="rotate(90 {cx:.4f} {y:.4f})">' + styled(call, text, cx, y) + "</g>")
    return "".join(parts)


def wordmark(panel_w):
    size, spacing = 15.2 * MM_PER_NVG_UNIT, 0.75 * MM_PER_NVG_UNIT
    width = text_width_mm("kurkesmurfer", "semibold", size, spacing)
    space = text_width_mm(" ", "semibold", size, spacing)
    if width + 2 * space > panel_w - 2 * 4.5:   # same rule as ManufacturerWordmark::draw
        return ""
    return text_group("kurkesmurfer", "semibold", size, spacing, COLOR["primary"], panel_w * 0.5, 125.0)


def plate_svg(name, normal_heading_y):
    src = open(f"{RES}/{name}-light.svg", encoding="utf-8").read()
    w, h = [float(v) for v in re.search(r'viewBox="0 0 ([\d.]+) ([\d.]+)"', src).groups()[:2]]
    inner = re.search(r"<svg[^>]*>(.*)</svg>", src, re.S).group(1)

    def drop_normal_frame(m):
        y = re.search(r'\by="([\d.]+)"', m.group(0))
        return "" if y and float(y.group(1)) > normal_heading_y else m.group(0)
    inner = re.sub(r'<rect[^>]*fill="none"[^>]*/>', drop_normal_frame, inner)
    return w, h, inner


def render_supersampled(svg_path, png_path, target_w, target_h):
    raw = cairosvg.svg2png(url=svg_path, output_width=target_w * SUPERSAMPLE,
                           output_height=target_h * SUPERSAMPLE)
    big = Image.open(io.BytesIO(raw)).convert("RGBA")
    small = big.resize((target_w, target_h), Image.LANCZOS)
    flat = Image.new("RGB", small.size, (231, 228, 222))
    flat.paste(small, mask=small.split()[-1])
    flat.save(png_path)


def build_module(module, grid):
    plate, env, items = panel_items(module, grid)
    w, h, inner = plate_svg(plate, grid["NORMAL_HEADING_Y"])
    body = [inner]
    for call, a in items:
        if call in VCV_ONLY:
            continue
        if call == "addHeaderLockup":
            body.append(header_lockup(a[0], a[1], a[2]))
        elif call == "addVerticalHeaderLockup":
            body.append(vertical_header_lockup(a[0], a[1], a[2]))
        elif call == "addManufacturerWordmark":
            body.append(wordmark(a[0]))
        elif call in STYLES:
            body.append(styled(call, a[2], a[0], a[1]))
        else:
            raise SystemExit(f"{module}.hpp: unknown label call homodyne::{call}")
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
           f'width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">' + "".join(body) + "</svg>")
    svg_path = f"{OUT_ARTWORK}/{plate}.svg"
    open(svg_path, "w", encoding="utf-8").write(svg)
    png_path = f"{OUT_ASSETS}/{plate}.png"
    out_w, out_h = round(w / 25.4 * DPI), round(h / 25.4 * DPI)
    render_supersampled(svg_path, png_path, out_w, out_h)
    n = sum(1 for c, _ in items if c not in VCV_ONLY)
    print(f"{plate}: {w}x{h}mm -> {out_w}x{out_h}px, {n} label calls baked")


def render_components():
    os.makedirs(OUT_ASSETS_COMPONENTS, exist_ok=True)
    for name in ["knob-large-bg", "knob-large-fg", "knob-small-bg",
                 "knob-small-fg", "jack-cv", "jack-io"]:
        src = f"{COMPONENTS_SRC}/{name}.svg"
        mm = float(re.search(r'width="([0-9.]+)mm"', open(src).read()).group(1))
        px = round(mm / 25.4 * DPI)
        raw = cairosvg.svg2png(url=src, output_width=px * SUPERSAMPLE, output_height=px * SUPERSAMPLE)
        big = Image.open(io.BytesIO(raw)).convert("RGBA")
        big.resize((px, px), Image.LANCZOS).save(f"{OUT_ASSETS_COMPONENTS}/{name}.png")
        print(f"{name}: {mm}mm -> {px}px")


def main():
    os.makedirs(OUT_ARTWORK, exist_ok=True)
    os.makedirs(OUT_ASSETS, exist_ok=True)
    grid = grid_constants()
    for module in MODULES:
        build_module(module, grid)
    render_components()
    print("Done.")


if __name__ == "__main__":
    main()
