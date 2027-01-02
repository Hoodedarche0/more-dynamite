#!/usr/bin/env python3
"""Draws logo.svg and logo.png. Needs rsvg-convert. Everything is drawn here from simple shapes. Nothing comes from the game."""
import math, pathlib, subprocess

HERE = pathlib.Path(__file__).resolve().parent


def stick(x, top, w, h):
    """One stick, standing up: paper, light side, dark side, end cap and a wrap line."""
    r = w / 2
    return f'''<rect x="{x}" y="{top}" width="{w}" height="{h}" rx="7" fill="#d8392b"/>
<rect x="{x + 5}" y="{top + 8}" width="{w * .2:.1f}" height="{h - 14}" rx="3" fill="#f0695a"/>
<path d="M{x + w * .72:.1f} {top + 4} H{x + w - 7} Q{x + w} {top + 4} {x + w} {top + 11} V{top + h - 7} Q{x + w} {top + h} {x + w - 7} {top + h} H{x + w * .72:.1f} Z" fill="#a82518"/>
<ellipse cx="{x + r}" cy="{top + 6}" rx="{r}" ry="8" fill="#f3d9a4"/><ellipse cx="{x + r}" cy="{top + 6}" rx="{r * .62:.1f}" ry="4.600" fill="#cfae72"/>'''


def star(cx, cy, points, out, inn, turn, fill):
    p = []
    for i in range(points * 2):
        a = math.radians(turn + i * 180 / points)
        k = out[i // 2 % len(out)] if i % 2 == 0 else inn
        p.append(f"{cx + math.cos(a) * k:.1f},{cy + math.sin(a) * k:.1f}")
    return f'<polygon points="{" ".join(p)}" fill="{fill}"/>'


back = "\n".join(stick(x, 92, 34, 120) for x in (55, 91, 131, 167))
front = "\n".join(stick(x, 112, 40, 112) for x in (42, 86, 130, 174))
svg = f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256">
<title>Powder Monkey</title>
<defs><clipPath id="c"><rect x="4" y="4" width="248" height="248" rx="52"/></clipPath></defs>
<g clip-path="url(#c)">
<rect width="256" height="256" fill="#1b6e3c"/>
<path d="M0 150 L60 112 L118 140 L186 104 L256 142 V256 H0 Z" fill="#165a31"/>
<path d="M128 100 C126 74 140 62 158 66 C176 70 186 62 188 50" fill="none" stroke="#3a3027" stroke-width="9" stroke-linecap="round"/>
<path d="M128 100 C126 74 140 62 158 66 C176 70 186 62 188 50" fill="none" stroke="#e9dcc0" stroke-width="5" stroke-linecap="round" stroke-dasharray="7 5"/>
{star(190, 44, 10, (34, 24), 13, 8, "#ff8a1f")}
{star(190, 44, 8, (22, 17), 9, 20, "#ffd23d")}
<circle cx="190" cy="44" r="7" fill="#fff8df"/>
{back}
{front}
<path d="M36 144 H220 V170 H36 Z" fill="#f7a917"/><path d="M36 144 H220 V151 H36 Z" fill="#ffcb5c"/><path d="M36 163 H220 V170 H36 Z" fill="#c47a08"/>
<path d="M0 222 L40 216 L92 223 L150 215 L204 223 L256 216 V256 H0 Z" fill="#8a4826"/>
<path d="M0 222 L40 216 L92 223 L150 215 L204 223 L256 216 V222 L204 229 L150 221 L92 229 L40 222 L0 228 Z" fill="#b56a42"/>
</g></svg>
'''
(HERE / "logo.svg").write_text(svg)
subprocess.run(["rsvg-convert", "-w", "512", str(HERE / "logo.svg"), "-o", str(HERE / "logo.png")], check=True)
