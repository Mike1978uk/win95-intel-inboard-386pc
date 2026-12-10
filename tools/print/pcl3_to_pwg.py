#!/usr/bin/env python3
"""Convert Win95 HP DeskJet 500C (PCL3) print-to-file output to PWG raster.

Mode 9 layout: Ghostscript pcl3 encoder, pclcomp.c (no decoder is published)
https://github.com/ArtifexSoftware/ghostpdl/blob/master/contrib/pcl3/src/pclcomp.c
PWG header layout: PWG 5102.4 and Chromium pwg_encoder.cc
https://chromium.googlesource.com/chromium/src/+/2ea4cd09beb47ca62bb96133aeb66494de766db2/components/pwg_encoder/pwg_encoder.cc

Usage: pcl3_to_pwg.py IN.PRN OUT_PREFIX [--dpi 300|360] [--seed-reset-on-y 0|1]
Writes OUT_PREFIX.png (preview) and OUT_PREFIX.pwg.  Needs Pillow.
"""
import argparse
import itertools
import struct
import sys

from PIL import Image

MAXW = 512  # bytes per plane row; A4 at 300 dpi is 310


def ext(d, p):
    """Extension bytes: 255s then a final byte below 255."""
    n = 0
    while True:
        b = d[p]
        p += 1
        n += b
        if b != 255:
            return n, p


def dec0(d, seed):
    return bytearray(d)


def dec1(d, seed):
    out = bytearray()
    for i in range(0, len(d) - 1, 2):
        out += bytes([d[i + 1]]) * (d[i] + 1)
    return out


def dec2(d, seed):
    out = bytearray()
    p = 0
    while p < len(d):
        c = d[p]
        p += 1
        if c < 128:
            out += d[p:p + c + 1]
            p += c + 1
        elif c > 128:
            out += bytes([d[p]]) * (257 - c)
            p += 1
    return out


def dec3(d, seed):
    row = bytearray(seed)
    pos = 0
    p = 0
    while p < len(d):
        c = d[p]
        p += 1
        cnt = (c >> 5) + 1
        off = c & 31
        if off == 31:
            e, p = ext(d, p)
            off += e
        pos += off
        row[pos:pos + cnt] = d[p:p + cnt]
        p += cnt
        pos += cnt
    return row


def dec9(d, seed):
    row = bytearray(seed)
    pos = 0
    p = 0
    while p < len(d):
        c = d[p]
        p += 1
        if c & 0x80:
            off = (c >> 5) & 3
            if off == 3:
                e, p = ext(d, p)
                off += e
            cnt = c & 31
            if cnt == 31:
                e, p = ext(d, p)
                cnt += e
            cnt += 2
            pos += off
            row[pos:pos + cnt] = bytes([d[p]]) * cnt
            p += 1
        else:
            off = (c >> 3) & 15
            if off == 15:
                e, p = ext(d, p)
                off += e
            cnt = c & 7
            if cnt == 7:
                e, p = ext(d, p)
                cnt += e
            cnt += 1
            pos += off
            row[pos:pos + cnt] = d[p:p + cnt]
            p += cnt
        pos += cnt
    return row


DECODERS = {0: dec0, 1: dec1, 2: dec2, 3: dec3, 9: dec9}
DELTA = (3, 9)


def parse(data):
    """Return (rows, x0_decipoints, y0, dpi, nplanes); rows = (y, [planes])."""
    data = data.lstrip(b"\0")
    p, n = 0, len(data)
    mode, nplanes, dpi = 0, 1, 300
    x0 = 0.0
    y = 0
    started = False
    # The printer keeps one seed row, not one per plane: each plane's delta
    # applies to the plane decoded just before it.
    seeds = [bytearray(MAXW)]
    cur = []
    rows = []
    y0 = None
    ignored = 0
    while p < n:
        b = data[p]
        if b != 0x1B:
            p += 1
            continue
        p += 1
        if p >= n:
            break
        pc = data[p]
        if pc not in b"*&()":
            # ESC ? <byte> (the 500C driver sends ESC ? DC1): p is at '?', so skip it and its
            # byte, never the next ESC, or the following row is lost
            p += 2 if pc == 0x3F else 1
            ignored += 1
            continue
        p += 1
        grp = chr(data[p])
        p += 1
        while True:
            q = p
            while q < n and (data[q] in b"+-.0123456789"):
                q += 1
            # A combined command may end at the next ESC instead of an uppercase
            # letter (the 500C driver chains text rows as *b#w...#w): leave the ESC
            if q >= n or data[q] == 0x1B:
                p = q
                break
            val = float(data[p:q] or b"0")
            ch = chr(data[q])
            p = q + 1
            key = pc_g = chr(pc) + grp
            U = ch.upper()
            if U in "WV" and key in ("*b", "*o", "(s", ")s", "*v", "&p"):
                cnt = int(val)
                blob = data[p:p + cnt]
                p += cnt
                if key == "*b":
                    plane = DECODERS[mode](blob, seeds[0] if mode in DELTA else b"")
                    if mode in DELTA and len(plane) < MAXW:
                        plane += bytes(MAXW - len(plane))
                    seeds_set(seeds, 0, plane)
                    cur.append(plane)
                    if U == "W":
                        if not started:
                            y0 = y
                            started = True
                        rows.append((y, cur))
                        y += 1
                        cur = []
            elif key == "*b" and U == "M":
                mode = int(val)
            elif key == "*b" and U == "Y":
                y += int(val)
                if SEED_RESET_ON_Y:
                    seeds[:] = [bytearray(MAXW) for _ in seeds]
            elif key == "*r" and U == "U":
                nplanes = abs(int(val))
                seeds[:] = [bytearray(MAXW) for _ in range(nplanes)]
            elif key == "*r" and U == "A":
                seeds[:] = [bytearray(MAXW) for _ in range(nplanes)]
            elif key == "*t" and U == "R":
                dpi = int(val)
            elif key == "&a" and U == "H":
                x0 = val
            # unknown parameters are ignored
            if ch.islower():
                continue
            break
    return rows, x0, dpi, nplanes, ignored


def seeds_set(seeds, i, plane):
    while len(seeds) <= i:
        seeds.append(bytearray(MAXW))
    seeds[i] = bytearray(plane[:MAXW]) + bytearray(max(0, MAXW - len(plane)))


def render(rows, x0dp, dpi, nplanes):
    """Page canvas at the file's dpi (A4), white background."""
    pw = round(210 / 25.4 * dpi)
    ph = round(297 / 25.4 * dpi)
    img = Image.new("RGB", (pw, ph), (255, 255, 255))
    px = img.load()
    xo = round(x0dp / 720 * dpi)
    for y, planes in rows:
        if y >= ph:
            break
        pl = [bytes(q) for q in planes]
        for x in range(min(MAXW * 8, pw - xo)):
            i, m = x >> 3, 0x80 >> (x & 7)
            if nplanes == 1:
                if pl[0][i] & m:
                    px[x + xo, y] = (0, 0, 0)
            else:
                c = 255 * (not pl[0][i] & m) if len(pl) > 0 else 255
                mm = 255 * (not pl[1][i] & m) if len(pl) > 1 else 255
                yy = 255 * (not pl[2][i] & m) if len(pl) > 2 else 255
                if (c, mm, yy) != (255, 255, 255):
                    px[x + xo, y] = (c, mm, yy)
    return img


def pwg_encode(img, dpi):
    w, h = img.size
    hdr = bytearray(1796)
    hdr[0:9] = b"PwgRaster"
    hdr[1732:1732 + 16] = b"iso_a4_210x297mm"
    put = lambda o, *v: hdr.__setitem__(slice(o, o + 4 * len(v)), struct.pack(">%dI" % len(v), *v))
    put(276, dpi, dpi)
    put(340, 1)                    # NumCopies
    put(352, 595, 842)             # PageSize in points
    put(372, w, h)
    put(384, 8, 24, w * 3, 0, 19)  # bits/colour, bits/pixel, bytes/line, chunky, sRGB
    put(420, 3)
    put(452, 1)                    # TotalPageCount
    put(456, 1, 1)                 # CrossFeed/Feed transform
    put(464, 0, 0, w, h)           # ImageBox
    out = bytearray(b"RaS2") + hdr
    raw = img.tobytes()
    stride = w * 3
    prev, rep = None, 0

    def flush():
        out.append(rep - 1)
        out.extend(enc_line(prev))

    for y in range(h):
        row = raw[y * stride:(y + 1) * stride]
        if row == prev and rep < 256:
            rep += 1
            continue
        if prev is not None:
            flush()
        prev, rep = row, 1
    flush()
    return bytes(out)


def enc_line(row):
    out = bytearray()
    pix = [row[i:i + 3] for i in range(0, len(row), 3)]
    lit = []

    def flush_lit():
        for k in range(0, len(lit), 128):
            part = lit[k:k + 128]
            out.append((257 - len(part)) & 0xFF)
            out.extend(b"".join(part))
        lit.clear()

    for px, g in itertools.groupby(pix):
        n = len(list(g))
        if n == 1:
            lit.append(px)
            continue
        flush_lit()
        while n:
            k = min(n, 128)
            out.append(k - 1)
            out.extend(px)
            n -= k
    flush_lit()
    return out


def pwg_decode(buf):
    """Minimal reader for round-trip checks; returns (w, h, dpi, RGB bytes)."""
    assert buf[:4] == b"RaS2"
    h = buf[4:]
    dpi = struct.unpack(">I", h[276:280])[0]
    w, ht = struct.unpack(">II", h[372:380])
    p = 4 + 1796
    out = bytearray()
    while len(out) < w * ht * 3:
        rep = buf[p] + 1
        p += 1
        line = bytearray()
        while len(line) < w * 3:
            c = buf[p]
            p += 1
            if c < 128:
                line += buf[p:p + 3] * (c + 1)
                p += 3
            else:
                k = 257 - c
                line += buf[p:p + 3 * k]
                p += 3 * k
        out += bytes(line) * rep
    return w, ht, dpi, bytes(out)


SEED_RESET_ON_Y = True


def main():
    global SEED_RESET_ON_Y
    ap = argparse.ArgumentParser()
    ap.add_argument("prn")
    ap.add_argument("prefix")
    ap.add_argument("--dpi", type=int, default=360, choices=(300, 360))
    ap.add_argument("--seed-reset-on-y", type=int, default=1)
    a = ap.parse_args()
    SEED_RESET_ON_Y = bool(a.seed_reset_on_y)
    rows, x0, dpi, npl, ign = parse(open(a.prn, "rb").read())
    print("rows %d, planes %d, file dpi %d, x0 %.1f decipt, stray ESC seqs %d" % (len(rows), npl, dpi, x0, ign))
    img = render(rows, x0, dpi, npl)
    if a.dpi != dpi:
        s = a.dpi / dpi
        img = img.resize((round(210 / 25.4 * a.dpi), round(297 / 25.4 * a.dpi)), Image.NEAREST)
    img.save(a.prefix + ".png", dpi=(a.dpi, a.dpi))
    pwg = pwg_encode(img, a.dpi)
    open(a.prefix + ".pwg", "wb").write(pwg)
    w, h, d, rgb = pwg_decode(pwg)
    ok = (w, h) == img.size and d == a.dpi and rgb == img.tobytes()
    print("%s: %dx%d @%d, pwg %d bytes, roundtrip %s" % (a.prefix, w, h, d, len(pwg), "OK" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
