#!/usr/bin/env python3
"""Generate Homodyne Bone panel backgrounds from the shared zone grid."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
RES = ROOT / "vcv" / "res"
LOGO = RES / "kurkesmurfer-panel-logo.svg"

MODULES = {
    # Widths are NanoVG-equivalent optical measurements in millimeters.
    # Keeping them explicit makes both title lockups and subtitle clearances
    # deterministic without relying on SVG <text> support.
    # zone_margin is the midpoint between the panel edge and the closest
    # physical edge of an outermost knob/jack. Every box in that module uses
    # the same margin, keeping all vertical box edges aligned.
    "Amp": (40.64, "INPUT AMPLIFIER", "complex", 10.5, 15.1, 2.33),
    "Bandf": (40.64, "VARIABLE BANDWIDTH FILTER", "complex", 13.2, 25.0, 2.33),
    "Quadosc": (30.48, "QUADRATURE OSCILLATOR", "complex", 19.1, 21.0, 1.00),
    "Demod": (40.64, "QUADRATURE DEMODULATOR", "two_io", 15.6, 22.7, 1.43),
    "Hilbert": (40.64, "90° PHASE SPLITTER", "two_io", 16.2, 17.6, 3.61),
    "Polar": (20.32, "POLAR COMPUTER", "polar", 12.1, 14.5, 1.48),
}

PALETTES = {
    "dark": {
        "background": "#1d1713", "screw": "#6e6150",
        "screw_ring": "#362c24", "zone": "#50463c",
        "zone_opacity": "0.5",
    },
    "light": {
        "background": "#e7e4de", "screw": "#aaa39a",
        "screw_ring": "#70685f", "zone": "#9a9288",
        "zone_opacity": "0.7",
    },
}


def zones(profile: str):
    normal = [(102.7, 16.8)]
    if profile == "complex":
        return [(14.2, 43.3), (60.7, 17.8), (81.7, 17.8)] + normal
    if profile == "two_io":
        return [(14.2, 23.8), (39.7, 17.8), (60.7, 38.8)] + normal
    return [(60.7, 38.8)] + normal


def subtitle_rules(width: float, subtitle_width: float):
    # A visible 0.7 mm buffer is preserved between each live subtitle and rule.
    gap = subtitle_width * 0.5 + 0.7
    center = width * 0.5
    left_start, left_end = 3.0, center - gap
    right_start, right_end = center + gap, width - 3.0
    return left_start, left_end, right_start, right_end


def logo_inner():
    svg = LOGO.read_text()
    return svg[svg.find(">") + 1:svg.rfind("</svg>")].strip()


def header_logo(width: float, title_width: float):
    logo_height = 5.2
    logo_width = logo_height * (5.41 / 10.94)
    gap = 1.2
    center_y = 5.8
    lockup_left = width * 0.5 - (logo_width + gap + title_width) * 0.5
    logo_scale = logo_height / 277.0
    logo_x = lockup_left + (logo_width - 129.0 * logo_scale) * 0.5
    logo_top = center_y - logo_height * 0.5
    return [
        f'  <defs><clipPath id="logo-clip" clipPathUnits="userSpaceOnUse">'
        f'<rect x="{lockup_left:.4f}" y="{logo_top:.4f}" '
        f'width="{logo_width:.4f}" height="{logo_height:.4f}"/>'
        f'</clipPath></defs>',
        '  <g>',
        '    <g clip-path="url(#logo-clip)">',
        f'    <g transform="translate({logo_x:.4f},'
        f'{logo_top + 5.0 * logo_scale:.4f}) scale({logo_scale:.7f})">',
        logo_inner(),
        '      </g>',
        '    </g>',
        '  </g>',
    ]


def polar_logo(width: float):
    logo_height = 5.2
    logo_width = logo_height * (5.41 / 10.94)
    logo_left = (width - logo_width) * 0.5
    logo_top = 3.2
    logo_scale = logo_height / 277.0
    logo_x = logo_left + (logo_width - 129.0 * logo_scale) * 0.5
    return [
        f'  <defs><clipPath id="logo-clip" clipPathUnits="userSpaceOnUse">'
        f'<rect x="{logo_left:.4f}" y="{logo_top:.4f}" '
        f'width="{logo_width:.4f}" height="{logo_height:.4f}"/>'
        f'</clipPath></defs>',
        '  <g clip-path="url(#logo-clip)">',
        f'    <g transform="translate({logo_x:.4f},'
        f'{logo_top + 5.0 * logo_scale:.4f}) scale({logo_scale:.7f})">',
        logo_inner(),
        '    </g>',
        '  </g>',
        f'  <path d="M {width * 0.5 - 3.0:.3f} 10.200 '
        f'H {width * 0.5 + 3.0:.3f}" fill="none" stroke="#c13c36" '
        f'stroke-width="0.27" opacity="0.7"/>',
    ]


def render(name: str, width: float, subtitle: str, profile: str,
           title_width: float, subtitle_width: float, zone_margin: float,
           theme: str):
    p = PALETTES[theme]
    lines = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width:.2f}mm" height="128.5mm" viewBox="0 0 {width:.2f} 128.5">',
        f'  <rect width="{width:.2f}" height="128.5" fill="{p["background"]}"/>',
    ]
    for x in (3.0, width - 3.0):
        for y in (3.5, 125.0):
            lines.append(
                f'  <circle cx="{x:.3f}" cy="{y:.3f}" r="1.5" '
                f'fill="{p["screw"]}" stroke="{p["screw_ring"]}" stroke-width="0.4"/>'
            )
    if profile == "polar":
        lines.extend(polar_logo(width))
    else:
        lines.extend(header_logo(width, title_width))
        x1, x2, x3, x4 = subtitle_rules(width, subtitle_width)
        lines.extend([
            f'  <path d="M {x1:.3f} 10.185 H {x2:.3f}" fill="none" stroke="#c13c36" stroke-width="0.27" opacity="0.7"/>',
            f'  <path d="M {x3:.3f} 10.185 H {x4:.3f}" fill="none" stroke="#c13c36" stroke-width="0.27" opacity="0.7"/>',
        ])
    zone_width = width - 2 * zone_margin
    for y, height in zones(profile):
        lines.append(
            f'  <rect x="{zone_margin:.3f}" y="{y:.3f}" width="{zone_width:.3f}" '
            f'height="{height:.3f}" rx="1.8" fill="none" stroke="{p["zone"]}" '
            f'stroke-width="0.3" opacity="{p["zone_opacity"]}"/>'
        )
    lines.append("</svg>")
    suffix = "-light" if theme == "light" else ""
    (RES / f"{name}{suffix}.svg").write_text("\n".join(lines) + "\n")


def main():
    for name, (width, subtitle, profile, title_width,
               subtitle_width, zone_margin) in MODULES.items():
        for theme in PALETTES:
            render(name, width, subtitle, profile, title_width,
                   subtitle_width, zone_margin, theme)


if __name__ == "__main__":
    main()
