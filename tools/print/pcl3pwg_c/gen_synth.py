#!/usr/bin/env python3
"""Write synthetic PCL3 jobs covering compression modes 0-3 and 9, 1 and 3
planes, file dpi 300 and 360, so the C port is checked beyond the captures."""
import random
import sys

ESC = b"\x1b"


def ext(e):
    out = bytearray()
    while e >= 255:
        out.append(255)
        e -= 255
    out.append(e)
    return bytes(out)


def spans(row, seed):
    i = 0
    while i < len(row):
        if row[i] == seed[i]:
            i += 1
            continue
        j = i
        while j < len(row) and row[j] != seed[j]:
            j += 1
        yield i, j
        i = j


def enc3(row, seed):
    out = bytearray()
    pos = 0
    for i, j in spans(row, seed):
        while i < j:
            n = min(8, j - i)
            off = i - pos
            out.append(((n - 1) << 5) | min(off, 31))
            if off >= 31:
                out += ext(off - 31)
            out += row[i:i + n]
            pos = i + n
            i += n
    return bytes(out)


def enc9(row, seed):
    out = bytearray()
    pos = 0
    for i, j in spans(row, seed):
        while i < j:
            k = i
            while k < j and row[k] == row[i]:
                k += 1
            if k - i >= 2:
                n = min(k - i, 400)
                off, s = i - pos, n - 2
                out.append(0x80 | (min(off, 3) << 5) | min(s, 31))
                if off >= 3:
                    out += ext(off - 3)
                if s >= 31:
                    out += ext(s - 31)
                out.append(row[i])
            else:
                n = min(j - i, 40)
                m = i + 1
                while m < i + n and not (m + 1 < j and row[m] == row[m + 1]):
                    m += 1
                n = m - i
                off, s = i - pos, n - 1
                out.append((min(off, 15) << 3) | min(s, 7))
                if off >= 15:
                    out += ext(off - 15)
                if s >= 7:
                    out += ext(s - 7)
                out += row[i:i + n]
            pos = i + n
            i += n
    return bytes(out)


def enc1(row):
    out = bytearray()
    i = 0
    while i < len(row):
        n = 1
        while i + n < len(row) and row[i + n] == row[i] and n < 256:
            n += 1
        out += bytes([n - 1, row[i]])
        i += n
    return bytes(out)


def enc2(row):
    out = bytearray()
    i = 0
    while i < len(row):
        n = 1
        while i + n < len(row) and row[i + n] == row[i] and n < 128:
            n += 1
        if n >= 3:
            out += bytes([257 - n, row[i]])
            i += n
        else:
            m = i + 1
            while m < len(row) and m - i < 128 and not (m + 2 < len(row) and row[m] == row[m + 1] == row[m + 2]):
                m += 1
            out += bytes([m - i - 1]) + row[i:m]
            i = m
    return bytes(out)


def make_row(rnd, width, style):
    r = bytearray(width)
    if style == "blank":
        return r
    if style == "dense":
        return bytearray(rnd.randrange(256) for _ in range(width))
    for _ in range(rnd.randrange(1, 6)):
        a = rnd.randrange(width)
        n = rnd.randrange(1, 60)
        v = rnd.choice([0xFF, 0x0F, 0xAA, 0x01, 0x80, rnd.randrange(256)])
        r[a:a + n] = bytes([v]) * len(r[a:a + n])
    return r


def job(mode, planes, dpi, seed, x0="43.2", rows=300):
    rnd = random.Random(seed)
    width = 310 if dpi == 300 else 372
    out = bytearray(b"\0" * 20 + ESC + b"E" + ESC + b"&l26A")
    out += ESC + b"*r%dU" % (planes if planes == 1 else -planes)
    out += ESC + b"*t%dR" % dpi + ESC + b"&a" + x0.encode() + b"H"
    out += ESC + b"*r1A" + ESC + b"*b%dM" % mode
    prev = bytearray(512)
    for n in range(rows):
        if n % 50 == 49:
            out += ESC + b"*b%dY" % rnd.randrange(1, 30)
            prev = bytearray(512)
        style = rnd.choice(["blank", "sparse", "sparse", "dense", "same"])
        for p in range(planes):
            row = make_row(rnd, width, style)
            if style == "same" and mode in (3, 9):
                body = b""
                full = prev[:width]
            else:
                body = None
                full = row
            full = bytearray(full) + bytearray(512 - len(full)) if len(full) < 512 else full
            if body is None:
                if mode == 0:
                    body = bytes(full[:width])
                elif mode == 1:
                    body = enc1(bytes(full[:width]))
                elif mode == 2:
                    body = enc2(bytes(full[:width]))
                elif mode == 3:
                    body = enc3(bytes(full), bytes(prev))
                else:
                    body = enc9(bytes(full), bytes(prev))
            prev = bytearray(full)
            last = p == planes - 1
            out += ESC + b"*b%d%s" % (len(body), b"W" if last else b"V") + body
    out += ESC + b"E"
    return bytes(out)


def main():
    d = sys.argv[1]
    for mode in (0, 1, 2, 3, 9):
        for planes in (1, 3):
            for dpi in (300, 360):
                name = "S%d_%dp_%d.PRN" % (mode, planes, dpi)
                open(d + "/" + name, "wb").write(job(mode, planes, dpi, mode * 100 + planes * 10 + dpi))


main()
