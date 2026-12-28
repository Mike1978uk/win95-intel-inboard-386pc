#!/usr/bin/env python3
"""Make ST01.MPD, a Windows 95 driver for the Seagate ST01/ST02, from Windows' own FD8XX.MPD.

    python make_st01.py FD8XX.MPD ST01.MPD

The Seagate chip has the registers of the Future Domain TMC-950 the driver was written for, 200h
lower: control and status at 1A00h instead of 1C00h, data at 1C00h instead of 1E00h. Every place
the driver adds one of those offsets is changed, and the two where it reads status at 1C01h. Nothing else is, apart from the file's checksum.

FD8XX.MPD is Microsoft's: take it from your own Windows 95 (retail or OSR1, 8,352 bytes).
"""
import hashlib, re, struct, sys

SOURCE_MD5 = 'b396195f89903318d3d832654d00eee2'
CONTROL, DATA = 18, 21              # places expected, counted in a disassembly of that file

def checksum(b, at):
    b = bytes(b[:at]) + bytes(4) + bytes(b[at + 4:])
    s = sum(struct.unpack('<%dH' % (len(b) // 2), b))
    while s >> 16:
        s = (s & 0xffff) + (s >> 16)
    return s + len(b)

def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    b = bytearray(open(sys.argv[1], 'rb').read())
    got = hashlib.md5(b).hexdigest()
    if got != SOURCE_MD5:
        raise SystemExit('not the FD8XX.MPD this was written for (md5 %s)' % got)
    # add r32, imm32 (05, or 81 C0-C7) or lea r32, [r32 + disp32] (8D, mod 2, no SIB byte)
    use = re.compile(rb'(?:\x05|\x81[\xc0-\xc7]|\x8d[\x80-\x83\x85-\x8b\x8d-\x93\x95-\x9b\x9d-\xa3\xa5-\xab\xad-\xb3\xb5-\xbb\xbd-\xbf])'
                     rb'(\x00[\x1c\x1e]\x00\x00|\x01\x1c\x00\x00)')
    n = {0x1c: 0, 0x1e: 0}
    for m in use.finditer(bytes(b)):
        at = m.start(1) + 1
        n[b[at]] += 1
        b[at] -= 2
    if (n[0x1c], n[0x1e]) != (CONTROL, DATA):
        raise SystemExit('found %d and %d places, expected %d and %d' % (n[0x1c], n[0x1e], CONTROL, DATA))
    at = struct.unpack_from('<I', b, 0x3c)[0] + 24 + 64
    struct.pack_into('<I', b, at, checksum(b, at))
    open(sys.argv[2], 'wb').write(b)
    print('Patched: %d control/status, %d data. md5 %s' % (n[0x1c], n[0x1e], hashlib.md5(b).hexdigest()))

if __name__ == '__main__':
    main()
