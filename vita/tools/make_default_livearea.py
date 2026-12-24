#!/usr/bin/env python3
"""Draws the LiveArea images of the public build: a sailing boat of our own, nothing from the game.

usage: make_default_livearea.py OUT_DIR   (needs cairocffi and Pillow)
"""
import math
import sys
from pathlib import Path
import cairocffi as cairo
from PIL import Image


def rgb(h):
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))


def scene(w, h, boat_x, boat_y, size, sea, sun):
    """boat_x, boat_y: the waterline under the mast; size: height of the mast; sea: the horizon."""
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    c = cairo.Context(s)

    def fill(*colour):
        c.set_source_rgba(*colour)
        c.fill()

    # Flat bands: 8-bit palettes show steps in a gradient anyway.
    bands = ["2a5f9e", "3a78b4", "5493c6", "77afd3", "a2cbdc", "d6e2d5"]
    for i, b in enumerate(bands):
        c.rectangle(0, sea * i / len(bands), w, sea / len(bands) + (h if b == bands[-1] else 1))
        fill(*rgb(b))
    c.arc(sun[0], sun[1], sun[2], 0, 2 * math.pi)
    fill(*rgb("fbe7a8"))

    def cloud(x, y, r):
        for dx, k in ((-1.5, .55), (-.6, .8), (.5, 1), (1.5, .6)):
            c.new_sub_path()
            c.arc(x + dx * r, y, k * r, math.pi, 2 * math.pi)
            c.close_path()
        fill(1, 1, 1, .9)

    k = size / 100
    for x, y, r in ((.13, .42, 13), (.88, .62, 10), (.40, .24, 8)):
        cloud(w * x, sea * y, r * k)

    def wave(y, amp, length, phase, colour):
        c.move_to(0, h)
        for x in range(0, w + 3, 2):
            c.line_to(x, y + amp * math.sin(2 * math.pi * x / length + phase))
        c.line_to(w, h)
        c.close_path()
        fill(*rgb(colour))

    wave(sea, 1.2 * k, 60 * k, 0, "2f86a6")
    wave(sea + 9 * k, 2 * k, 75 * k, 1, "24759a")

    # The boat.
    c.save()
    c.translate(boat_x, boat_y)
    c.rotate(-.06)
    c.scale(k, k)
    c.rectangle(-1.4, -100, 2.8, 92)
    fill(*rgb("6b4226"))
    c.move_to(2.5, -96)
    c.curve_to(48, -78, 52, -40, 46, -20)
    c.line_to(2.5, -20)
    c.close_path()
    fill(*rgb("fdf6e3"))
    c.move_to(2.5, -66)
    c.line_to(42.5, -62)
    c.line_to(49, -45)
    c.line_to(2.5, -46)
    c.close_path()
    fill(*rgb("e2643f"))
    c.move_to(-3, -88)
    c.curve_to(-14, -60, -26, -38, -38, -20)
    c.line_to(-3, -20)
    c.close_path()
    fill(*rgb("f2e3bf"))
    c.move_to(0, -100)
    c.line_to(-17, -105)
    c.line_to(0, -110)
    c.close_path()
    fill(*rgb("e2643f"))
    c.move_to(-50, -14)
    c.line_to(56, -14)
    c.curve_to(48, 6, 34, 14, 20, 14)
    c.line_to(-26, 14)
    c.curve_to(-40, 12, -47, 0, -50, -14)
    fill(*rgb("8a4b2a"))
    c.move_to(-50, -14)
    c.line_to(56, -14)
    c.line_to(53.5, -8.5)
    c.line_to(-48.5, -8.5)
    c.close_path()
    fill(*rgb("f0c24b"))
    c.restore()

    wave(boat_y + 5 * k, 2.6 * k, 58 * k, 2.2, "1c6488")
    wave(boat_y + 17 * k, 3 * k, 80 * k, .4, "155273")
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_width(1.6 * k)
    c.set_source_rgba(1, 1, 1, .7)
    for dx, dy, n in ((-74, 13, 20), (30, 12, 26), (-20, 25, 22), (70, 27, 18)):
        c.move_to(boat_x + dx * k, boat_y + dy * k)
        c.line_to(boat_x + (dx + n) * k, boat_y + dy * k)
        c.stroke()
    image = Image.frombuffer("RGBA", (w, h), bytes(s.get_data()), "raw", "BGRA", s.get_stride(), 1)
    return image.convert("RGB")


def save(image, path):
    # The Vita wants 8-bit palettes.
    image.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(path)


out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
save(scene(128, 128, 60, 100, 78, 82, (98, 26, 11)), out / "icon0.png")
save(scene(840, 500, 590, 385, 260, 310, (250, 120, 42)), out / "bg.png")
save(scene(280, 158, 140, 126, 100, 100, (226, 34, 14)), out / "startup.png")
(out / "template.xml").write_text(
    '<?xml version="1.0" encoding="utf-8"?>\n<livearea style="a1" format-ver="01.00" content-rev="1">\n'
    '  <livearea-background>\n    <image>bg.png</image>\n  </livearea-background>\n'
    '  <gate>\n    <startup-image>startup.png</startup-image>\n  </gate>\n</livearea>\n')
