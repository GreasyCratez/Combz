#!/usr/bin/env python3
"""Combz skin: only the page's SPEC; the Lab set's shared kit (tools/lab_*.py) paints, bakes and writes everything.

    XY pad:                  |  Pitch        Spread       Input        Wander
    Pitch across,            |  Resonance    Stereo       Slide        Glide
    Resonance up and down    |  Damp         Tilt         Tune         Mix
                             |  Chord        Invert       Hold         Level

Usage:  make_skin.py <build/params.json> <out skins dir> [--preview <dir>]
"""
import math

from PIL import ImageDraw

import lab_skin


def pad_art(im, colours):
    """Five ringing combs, one colour each. Higher up rings longer, further right is higher."""
    d = ImageDraw.Draw(im, "RGBA")
    w, h = im.size
    rows = 5
    x0, x1 = 96, w - 36
    for r in range(rows):
        up = 1 - r / (rows - 1)                              # 1 at the top
        y = 130 + r * (h - 310) / (rows - 1)
        col = lab_skin.grad(colours, r / (rows - 1))
        decay = 0.22 + 1.3 * up * up                         # ring length, as a share of the row
        d.line([x0, y, x1, y], fill=col + (60,), width=3)
        n = 26
        for i in range(n):                                   # the teeth of the comb, dying away
            t = i / (n - 1)
            tall = 6 + 62 * math.exp(-t / decay * 2.0) * (1.0 if i % 2 == 0 else 0.62)
            x = x0 + t * (x1 - x0 - 10)
            d.rounded_rectangle([x, y - tall, x + 10, y + tall], 5, fill=col + (165,))


def icon(d, colours):
    """a comb: five teeth, each shorter than the one before"""
    a, b, c = colours
    for k, (col, low) in enumerate(zip((b, c, b, c, b), (365, 325, 285, 245, 205))):
        x = 82 + 70 * k
        d.rounded_rectangle([x, 90, x + 38, low], 19, fill=col)
    d.rounded_rectangle([62, 62, 420, 126], 26, fill=a)


SPEC = {
    "name": "Combz",
    "type": "Filter",
    "colours": [(236, 180, 70), (104, 152, 226), (232, 116, 66)],
    "tagline": "five tuned combs",
    "columns": [["Pitch", "Resonance", "Damp", "Chord"],
                ["Spread", "Stereo", "Tilt", "Invert"],
                ["Input", "Slide", "Tune", "Hold"]],
    "bipolar": {"Tilt", "Input", "Tune"},
    "tabs": ["Combs", "Field", "Play"],
    "pad_title": "Pitch / Resonance",
    "pad": {"x": "Pitch", "y": "Resonance", "x_label": "Pitch", "y_label": "Resonance"},
    "pad_art": pad_art,
    "icon": icon,
}

if __name__ == "__main__":
    lab_skin.run(SPEC)
