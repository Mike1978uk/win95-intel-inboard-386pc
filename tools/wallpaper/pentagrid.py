"""The desktop background the 16 bpp driver paints (X41), modelled in the same integer maths.

De Bruijn's pentagrid: for pixel (x, y), k_i = floor(x*cos(2 pi i/5) + y*sin(2 pi i/5) + g_i) for the
five directions. The rhomb a pixel lies in is set by those five integers; its type (thin or thick)
comes from which two grid lines bound it. Here, as in the driver, each pixel's shade comes from:
  - the rhomb's parity, sum(k_i) mod 5, which picks one of the wallpaper's tones;
  - a vertical gradient, night blue at the top to deep teal at the bottom;
  - an edge line where any projection's fraction is within EDGE of a whole number.
Fixed point, 16.16, five (cos, sin) pairs and nothing else: what the driver can afford per pixel.

    python pentagrid.py [out.png] [scale]
    python pentagrid.py export bglogo.h [text] [subtitle] [font.ttf]

scale is pixels per grid unit (default 46, the wallpaper's rhomb size at 800x600). "export" writes
the lettering the driver paints, drivers/mach8_display/src/bglogo.h; rebuild the driver after it.
The lettering is stored in the driver's code segment, so keep the text about as short as the default.
"""
import math
import sys

from PIL import Image

W, H = 800, 600
ONE = 1 << 16
TURN = math.radians(9)          # no family of lines runs exactly vertical
COS = [round(math.cos(2 * math.pi * i / 5 + TURN) * ONE) for i in range(5)]
SIN = [round(math.sin(2 * math.pi * i / 5 + TURN) * ONE) for i in range(5)]
# Offsets summing to 0 (a regular Penrose tiling), none a whole number.
GAMMA = [round(g * ONE) for g in (0.2, 0.3, 0.1, -0.35, -0.25)]
EDGE = ONE // 70                # line half-width, in grid units
TOP = (40, 52, 120)             # make_wallpaper.py's gradient ends and rhomb tones
BOTTOM = (20, 120, 130)
TONES = [0, 40, 80, 120, 160]   # brightness offsets for the five parities, out of 256
LINE = (150, 190, 230)
LOGO_TEXT = "DirectXT"
LOGO_SUB = "Windows 95 on an IBM 5160  -  Inboard 386/PC  -  ATI Mach8"
LOGO_FONT = r"C:\Windows\Fonts\ariblk.ttf"


def lerp(a, b, t256):
    return tuple(x + ((y - x) * t256 >> 8) for x, y in zip(a, b))


def steps(scale):
    """16.16 grid units a pixel right and a pixel down, per direction: what the driver adds."""
    return [round(c / scale) for c in COS], [round(s / scale) for s in SIN]


def shade(x, y, scale):
    dx, dy = steps(scale)
    total = 0
    edge = False
    for i in range(5):
        p = x * dx[i] + y * dy[i] + GAMMA[i]
        total += p >> 16
        f = p & 0xFFFF
        if f < EDGE or f > ONE - EDGE:
            edge = True
    base = lerp(TOP, BOTTOM, y * 64 // (H // 4))
    t = TONES[total % 5]
    c = tuple(min(255, v * (128 + t) >> 8) for v in base)
    return lerp(c, LINE, 96) if edge else c


def main(out, scale):
    img = Image.new("RGB", (W, H))
    px = img.load()
    for y in range(H):
        for x in range(W):
            px[x, y] = shade(x, y, scale)
    img.save(out)
    print(out)


if __name__ == "__main__" and sys.argv[1:2] != ["export"]:
    main(sys.argv[1] if len(sys.argv) > 1 else "pentagrid.png", int(sys.argv[2]) if len(sys.argv) > 2 else 46)


# --- The lettering: classes per pixel, run-length coded per row, as the driver reads it. ---
# A run is one byte: class (3 bits) << 5 | length - 1 (5 bits). A row table gives each row's first run.
NONE, SHADOW, OUTLINE, FILL, SUB, SUBSHADOW = range(6)
FILL_TOP, FILL_BOTTOM, FILL_SIDE = (255, 214, 64), (255, 92, 40), (236, 64, 122)
OUTLINE_RGB, SUB_RGB = (8, 10, 30), (200, 225, 245)


def logo_classes():
    from PIL import ImageDraw, ImageFilter, ImageFont
    font = LOGO_FONT
    big = ImageFont.truetype(font, 120)
    small = ImageFont.truetype(font, 22)
    cls = Image.new("L", (W, H), NONE)
    probe = ImageDraw.Draw(cls)
    text = LOGO_TEXT
    l, t, r, b = probe.textbbox((0, 0), text, font=big)
    tw, th = r - l, b - t
    ox, oy = (W - tw) // 2 - l, int(H * 0.36) - th // 2 - t
    mask = Image.new("1", (W, H), 0)
    ImageDraw.Draw(mask).text((ox, oy), text, font=big, fill=1)
    shadow = Image.new("1", (W, H), 0)
    shadow.paste(mask, (8, 10))
    outline = mask.convert("L").filter(ImageFilter.MaxFilter(7)).point(lambda v: 255 if v else 0).convert("1")
    cls.paste(SHADOW, (0, 0), shadow)
    cls.paste(OUTLINE, (0, 0), outline)
    cls.paste(FILL, (0, 0), mask)
    sub = LOGO_SUB
    l2, t2, r2, b2 = probe.textbbox((0, 0), sub, font=small)
    sx, sy = (W - (r2 - l2)) // 2 - l2, oy + t + th + 34 - t2
    smask = Image.new("1", (W, H), 0)
    ImageDraw.Draw(smask).text((sx, sy), sub, font=small, fill=1)
    sshadow = Image.new("1", (W, H), 0)
    sshadow.paste(smask, (2, 2))
    cls.paste(SUBSHADOW, (0, 0), sshadow)
    cls.paste(SUB, (0, 0), smask)
    return cls, (ox + l, oy + t, tw, th)


def logo_rle(cls):
    """Rows with anything drawn, from the first to the last: (top, rows, row offsets, runs)."""
    px = cls.load()
    rows = [y for y in range(H) if any(px[x, y] for x in range(W))]
    top, bottom = rows[0], rows[-1] + 1
    offs, runs = [], bytearray()
    for y in range(top, bottom):
        offs.append(len(runs))
        x = 0
        while x < W:
            c = px[x, y]
            n = 1
            while x + n < W and px[x + n, y] == c and n < 32:
                n += 1
            runs.append(c << 5 | (n - 1))
            x += n
    return top, bottom - top, offs, bytes(runs)


def logo_rgb(c, under, x, y, box):
    bx, by, bw, bh = box
    if c == SHADOW:
        return tuple(v * 96 >> 8 for v in under)
    if c == SUBSHADOW:
        return tuple(v * 64 >> 8 for v in under)
    if c == OUTLINE:
        return OUTLINE_RGB
    if c == SUB:
        return SUB_RGB
    # 16-bit unsigned in the driver: clamp first, then scale by 65536 // size.
    ty = 0 if y < by else 256 if y - by >= bh else (y - by) * (65536 // bh) >> 8
    tx = 0 if x < bx else 256 if x - bx >= bw else (x - bx) * (65536 // bw) >> 8
    return lerp(lerp(FILL_TOP, FILL_BOTTOM, ty), FILL_SIDE, tx * 115 >> 8)


def render(out, scale):
    cls, box = logo_classes()
    top, n, offs, runs = logo_rle(cls)
    img = Image.new("RGB", (W, H))
    px = img.load()
    for y in range(H):
        row = []
        if top <= y < top + n:
            i = offs[y - top]
            while len(row) < W:
                b = runs[i]
                row += [b >> 5] * ((b & 31) + 1)
                i += 1
        for x in range(W):
            under = shade(x, y, scale)
            c = row[x] if row else NONE
            px[x, y] = under if c == NONE else logo_rgb(c, under, x, y, box)
    img.save(out)
    size = 2 * n + len(runs)
    print(f"{out}: logo rows {top}..{top + n - 1}, {len(runs)} run bytes + {2 * n} row table = {size} bytes")
    return top, n, offs, runs, box


def export_c(path, scale=80):
    """drivers/mach8_display/src/bglogo.h: the lettering for the 16 bpp driver's painted background.
    The tables live in the driver's code segment M8DD_TEXT (fixed), read through a based pointer."""
    cls, box = logo_classes()
    top, n, offs, runs = logo_rle(cls)
    bx, by, bw, bh = box
    out = ["/* Generated by tools/wallpaper/pentagrid.py (export_c): do not edit. The 800x600 lettering",
           " * as runs per row: class << 5 | length - 1. Classes: 0 none, 1 shadow, 2 outline, 3 fill,",
           " * 4 subtitle, 5 subtitle shadow. */",
           "#define M8_BG_LOGO_TOP   %d" % top, "#define M8_BG_LOGO_ROWS  %d" % n,
           "#define M8_BG_LOGO_BX    %d" % bx, "#define M8_BG_LOGO_BY    %d" % by,
           "#define M8_BG_LOGO_BW    %d" % bw, "#define M8_BG_LOGO_BH    %d" % bh,
           "#define M8_BG_SCALE      %d" % scale,
           "static const WORD __based( __segname( \"M8DD_TEXT\" ) ) m8_bg_rows[%d] = {" % n]
    for i in range(0, n, 12):
        out.append("    " + ", ".join(str(v) for v in offs[i:i + 12]) + ",")
    out.append("};")
    out.append("static const BYTE __based( __segname( \"M8DD_TEXT\" ) ) m8_bg_runs[%d] = {" % len(runs))
    for i in range(0, len(runs), 16):
        out.append("    " + ", ".join("0x%02X" % v for v in runs[i:i + 16]) + ",")
    out.append("};")
    # Per-direction steps in 16.16 grid units: a pixel right, a pixel down, and the offset.
    out.append("static const long __based( __segname( \"M8DD_TEXT\" ) ) m8_bg_dx[5] = { %s };"
               % ", ".join(str(v) for v in steps(scale)[0]))
    out.append("static const long __based( __segname( \"M8DD_TEXT\" ) ) m8_bg_dy[5] = { %s };"
               % ", ".join(str(v) for v in steps(scale)[1]))
    out.append("static const long __based( __segname( \"M8DD_TEXT\" ) ) m8_bg_g[5] = { %s };"
               % ", ".join(str(g) for g in GAMMA))
    open(path, "w", newline="\r\n").write("\n".join(out) + "\n")
    print(path, len(runs) + 2 * n, "bytes of lettering")


if __name__ == "__main__" and sys.argv[1:2] == ["export"] and len(sys.argv) > 2:
    LOGO_TEXT, LOGO_SUB, LOGO_FONT = (sys.argv[3:] + [LOGO_TEXT, LOGO_SUB, LOGO_FONT][len(sys.argv) - 3:])[:3]
    export_c(sys.argv[2])
