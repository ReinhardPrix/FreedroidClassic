#!/usr/bin/env python3
"""Generate original overlay atlases: base, cap, fire, menu.

Requires Python 3 and Pillow only when regenerating shipped PNGs.
No CommanderGenius artwork is copied.
"""
from pathlib import Path
from PIL import Image, ImageDraw

CELL = 256
ATLAS = (CELL * 4, CELL)
MARGIN = 4
R = 124

PALETTES = {
    "classic": {
        "dark": (24, 24, 32, 255), "mid": (54, 55, 65, 255), "well": (14, 15, 21, 255),
        "inner": (30, 31, 38, 255), "hi": (124, 126, 135, 255), "shadow": (8, 8, 12, 255),
        "cap": (126, 130, 132, 255), "caphi": (188, 190, 188, 255), "capin": (90, 94, 98, 255),
        "red": (143, 54, 37, 255), "redhi": (202, 94, 61, 255), "reddk": (82, 31, 29, 255),
    },
    "lanzz": {
        "dark": (38, 48, 53, 255), "well": (20, 27, 31, 255), "inner": (30, 36, 38, 255),
        "hi": (149, 162, 165, 255), "cap": (78, 90, 96, 255), "caphi": (159, 174, 178, 255), "capin": (59, 70, 76, 255),
        "red": (169, 44, 38, 255), "redhi": (228, 86, 59, 255),
    },
    "para90": {
        "dark": (92, 91, 78, 255), "well": (47, 55, 58, 255), "inner": (68, 70, 62, 255),
        "hi": (214, 202, 166, 255), "cap": (151, 149, 132, 255), "caphi": (232, 220, 183, 255), "capin": (122, 120, 105, 255),
        "red": (184, 92, 41, 255), "redhi": (230, 136, 67, 255),
    },
}


def pie(d, box, a, b, fill):
    d.pieslice(box, a, b, fill=fill)


def draw_base(d, p, s=1):
    c = 128 * s; r = R * s
    box = [c - r, c - r, c + r, c + r]
    d.ellipse([c-r, c-r+10*s, c+r, c+r+10*s], fill=p.get("shadow", (0, 0, 0, 70)))
    d.ellipse(box, fill=p["dark"])
    pie(d, box, 205, 330, p["hi"])
    d.ellipse([c-106*s, c-106*s, c+106*s, c+106*s], fill=p["well"])
    d.ellipse([c-86*s, c-86*s, c+86*s, c+86*s], fill=p["inner"])


def draw_knob(d, p, s=1):
    c = 128 * s; r = R * s
    box = [c - r, c - r, c + r, c + r]
    d.ellipse([c-r, c-r+9*s, c+r, c+r+9*s], fill=p.get("shadow", (0, 0, 0, 70)))
    d.ellipse(box, fill=p["cap"])
    pie(d, box, 205, 335, p["caphi"])
    d.ellipse([c-89*s, c-89*s, c+89*s, c+89*s], fill=p["capin"])


def draw_fire(d, p, s=1):
    c = 128 * s; r = R * s
    box = [c - r, c - r, c + r, c + r]
    d.ellipse([c-r, c-r+10*s, c+r, c+r+10*s], fill=p.get("shadow", (0, 0, 0, 70)))
    d.ellipse(box, fill=p["dark"])
    pie(d, box, 205, 330, p["hi"])
    d.ellipse([c-86*s, c-86*s, c+86*s, c+86*s], fill=p.get("reddk", p["red"]))
    d.ellipse([c-76*s, c-80*s, c+76*s, c+70*s], fill=p["red"])
    pie(d, [c-76*s, c-80*s, c+76*s, c+70*s], 205, 335, p["redhi"])
    if "reddk" not in p:
        d.ellipse([c-60*s, c-56*s, c+60*s, c+65*s], fill=p["red"])


def draw_menu(d, p, s=1):
    c = 128 * s; r = R * s
    box = [c - r, c - r, c + r, c + r]
    d.ellipse(box, fill=p["dark"])
    pie(d, box, 205, 330, p["hi"])
    d.ellipse([c-86*s, c-86*s, c+86*s, c+86*s], fill=p.get("mid", p["well"]))
    for y in (-32, 0, 32):
        d.rounded_rectangle([c-50*s, c+(y-8)*s, c+50*s, c+(y+8)*s], 8*s, fill=p.get("caphi", p["hi"]))


def enforce_margin(im):
    px = im.load()
    for cell in range(4):
        x0 = cell * CELL
        for x in range(x0, x0 + CELL):
            for y in range(MARGIN):
                px[x, y] = px[x, CELL - 1 - y] = (0, 0, 0, 0)
        for y in range(CELL):
            for x in range(MARGIN):
                px[x0 + x, y] = px[x0 + CELL - 1 - x, y] = (0, 0, 0, 0)
    return im


def render_classic(p):
    im = Image.new("RGBA", (ATLAS[0] // 4, ATLAS[1] // 4), (0, 0, 0, 0))
    for i, fn in enumerate((draw_base, draw_knob, draw_fire, draw_menu)):
        cell = Image.new("RGBA", (64, 64), (0, 0, 0, 0)); fn(ImageDraw.Draw(cell), p, 0.25)
        im.paste(cell, (i * 64, 0))
    return enforce_margin(im.resize(ATLAS, Image.Resampling.NEAREST))


def render_smooth(p):
    ss = 4
    im = Image.new("RGBA", (ATLAS[0] * ss, ATLAS[1] * ss), (0, 0, 0, 0))
    for i, fn in enumerate((draw_base, draw_knob, draw_fire, draw_menu)):
        cell = Image.new("RGBA", (CELL * ss, CELL * ss), (0, 0, 0, 0))
        fn(ImageDraw.Draw(cell), p, ss)
        im.paste(cell, (i * CELL * ss, 0))
    return enforce_margin(im.resize(ATLAS, Image.Resampling.LANCZOS))


def verify(path):
    im = Image.open(path).convert("RGBA")
    assert im.size == ATLAS and im.mode == "RGBA"
    assert im.getpixel((0, 0))[3] == 0
    for i in range(4):
        cell = im.crop((i * CELL, 0, (i + 1) * CELL, CELL))
        assert cell.getbbox()
        assert cell.crop((0, 0, CELL, MARGIN)).getbbox() is None
        assert cell.crop((0, CELL - MARGIN, CELL, CELL)).getbbox() is None
        assert cell.crop((0, 0, MARGIN, CELL)).getbbox() is None
        assert cell.crop((CELL - MARGIN, 0, CELL, CELL)).getbbox() is None


def main():
    root = Path(__file__).resolve().parent
    path = root / "touch_controls.png"
    render_classic(PALETTES["classic"]).save(path)
    verify(path)
    print(path)


if __name__ == "__main__":
    main()
