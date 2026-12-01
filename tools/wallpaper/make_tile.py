"""DirectXT tiled wallpaper: a periodic rhomb tile in the wallpaper's colours.

A Penrose tiling never repeats, so it cannot be a tile; tumbling blocks (three rhombs to a hexagon)
can. The period is a rectangle whose sides are multiples of 4, so the driver's 4x4 dither lines up
across tile edges. Windows holds a wallpaper at its own size, so a tile costs tens of KB where the
800x600 picture cost ~2.3 MB on the 5160.

    python make_tile.py [outdir]

Writes TILE<n>.BMP (8-bit, what Windows loads) and tile<n>_preview.png (the tile repeated over
800x600) for each variant.
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw

SHADES = {
    "night": ((40, 52, 120), (24, 30, 80), (20, 120, 130)),
    "teal": ((20, 120, 130), (10, 90, 104), (40, 52, 120)),
}
EDGE = (150, 190, 230)


def lerp(a, b, t):
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def tile(w, h, cols, rows, shades, vary):
    """Hexagons on a (w / cols) x (2h / rows) lattice, each split into three rhombs."""
    img = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(img)
    hx = w / cols                   # hexagon width
    hy = h / rows                   # row pitch: 3/4 of a hexagon's height
    r = hy * 2 / 3                  # half the hexagon's height
    for j in range(-1, rows + 2):
        for i in range(-1, cols + 2):
            cx = i * hx + (hx / 2 if j % 2 else 0)
            cy = j * hy
            top, left, right = shades
            if vary:
                # A different but repeating tone per cell: the tile holds cols x rows cells.
                k = ((i % cols) * 7 + (j % rows) * 3) % 5 / 4
                top, left, right = (lerp(c, (20, 120, 130), k * 0.5) for c in (top, left, right))
            n = (cx, cy - r)
            s = (cx, cy + r)
            ne = (cx + hx / 2, cy - r / 2)
            se = (cx + hx / 2, cy + r / 2)
            nw = (cx - hx / 2, cy - r / 2)
            sw = (cx - hx / 2, cy + r / 2)
            c = (cx, cy)
            for poly, col in (((n, ne, c, nw), top), ((nw, c, s, sw), left), ((ne, se, s, c), right)):
                for ox in (-w, 0, w):
                    for oy in (-h, 0, h):
                        d.polygon([(x + ox, y + oy) for x, y in poly], fill=col)
            for a, b in ((n, ne), (ne, se), (se, s), (s, sw), (sw, nw), (nw, n), (c, nw), (c, ne), (c, s)):
                for ox in (-w, 0, w):
                    for oy in (-h, 0, h):
                        d.line([(a[0] + ox, a[1] + oy), (b[0] + ox, b[1] + oy)], fill=EDGE, width=1)
    return img


def main(outdir):
    out = Path(outdir)
    out.mkdir(parents=True, exist_ok=True)
    variants = [
        ("1", tile(64, 112, 2, 4, SHADES["night"], False)),
        ("2", tile(128, 224, 4, 8, SHADES["night"], True)),
        ("3", tile(96, 168, 2, 4, SHADES["teal"], False)),
    ]
    for name, img in variants:
        q = img.quantize(colors=16)
        q.save(out / f"TILE{name}.BMP")
        prev = Image.new("RGB", (800, 600))
        for y in range(0, 600, img.height):
            for x in range(0, 800, img.width):
                prev.paste(img, (x, y))
        prev.save(out / f"tile{name}_preview.png")
        bmp = (out / f"TILE{name}.BMP").stat().st_size
        print(f"TILE{name}: {img.width}x{img.height}, file {bmp} B, "
              f"at 16 bpp ~{img.width * img.height * 2 + bmp} B held")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
