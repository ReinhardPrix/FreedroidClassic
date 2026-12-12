#!/usr/bin/env python3
"""Regenerate the pixel-art touch overlay with Pillow (not needed to build)."""
from pathlib import Path
from PIL import Image, ImageDraw


def disc(draw, radius, color, y=0):
    draw.ellipse((32-radius, 32-radius+y, 31+radius, 31+radius+y), fill=color)


def socket(draw):
    # Offset the layers to light the outer lip and shade the inside of the well.
    disc(draw, 31, '#33343f')
    disc(draw, 30, '#93939b', -1)
    disc(draw, 29, '#555763', -1)
    disc(draw, 28, '#41434e')
    disc(draw, 25, '#6d707b')
    disc(draw, 25, '#101019', -1)
    disc(draw, 23, '#1e202b', 1)


def stick(draw):
    socket(draw)
    for pos in (5, 58):
        draw.rectangle((30, pos-1, 33, pos), fill='#c6c6bf')
        draw.rectangle((pos-1, 30, pos, 33), fill='#c6c6bf')


def cap(draw):
    disc(draw, 29, '#0b0c13', 2)
    disc(draw, 29, '#393c49')
    disc(draw, 28, '#838791', -2)
    disc(draw, 27, '#e1e1d8', -3)
    disc(draw, 26, '#a8abb0', -2)
    disc(draw, 22, '#777c88', -2)
    disc(draw, 21, '#91969f', -1)
    # Nine recessed grip dimples, with a bright edge underneath each one.
    for x in (21, 30, 39):
        for y in (19, 28, 37):
            draw.ellipse((x, y+1, x+3, y+4), fill='#bec0c2')
            draw.ellipse((x, y, x+3, y+3), fill='#565a66')


def fire(draw, pressed=False):
    socket(draw)
    y = 1 if pressed else -3
    disc(draw, 22, '#651c29', 2)
    disc(draw, 22, '#a3292b', y+1)
    disc(draw, 21, '#d74330' if pressed else '#ff8858', y)
    disc(draw, 20, '#a82b28' if pressed else '#ed4935', y+1)
    if not pressed:
        draw.arc((16, 13, 47, 44), 205, 250, fill='#ffbc84', width=2)


def menu(draw):
    socket(draw)
    for y in (20, 30, 40):
        draw.rounded_rectangle((18, y, 45, y+3), 1, fill='#c6c6bf')


def main():
    # Cell order matches render_control in src/touch_controls.c.
    sprites = (stick, cap, fire, menu, lambda d: fire(d, pressed=True))
    atlas = Image.new('RGBA', (64 * len(sprites), 64))
    for i, paint in enumerate(sprites):
        cell = Image.new('RGBA', (64, 64))
        paint(ImageDraw.Draw(cell))
        left, top, right, bottom = cell.getbbox()
        assert min(left, top) >= 1 and max(right, bottom) <= 63
        atlas.paste(cell, (64*i, 0))
    path = Path(__file__).with_name('touch_controls.png')
    atlas.resize((256 * len(sprites), 256), Image.Resampling.NEAREST).save(path)


if __name__ == '__main__':
    main()
