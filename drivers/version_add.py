"""version_add.py DRIVER VERSION.obj - put a version block in a finished driver.

The DDK's LINK 2.60 cannot take a resource object ("Internal error during ZeroPad") and the DDK has no
CVTRES, so the block becomes one more section after linking. It is discardable: no memory once loaded.
"""
import os, struct, sys

def up(n, a): return (n + a - 1) // a * a

def section(obj):
    """The .rsrc bytes of a COFF object, and the offsets that need the section's address added."""
    n, _, _, _, opt = struct.unpack_from('<HIIIH', obj, 2)
    for i in range(n):
        name, _, _, size, raw, rel, _, nrel, _, _ = struct.unpack_from('<8sIIIIIIHHI', obj, 20 + opt + 40 * i)
        if name.rstrip(b'\0') == b'.rsrc':
            return bytearray(obj[raw:raw + size]), [struct.unpack_from('<I', obj, rel + 10 * k)[0] for k in range(nrel)]
    raise SystemExit('no .rsrc in the object')

def checksum(b, at):
    b = bytearray(b); struct.pack_into('<I', b, at, 0)
    s = 0
    for (w,) in struct.iter_unpack('<H', bytes(b) + b'\0' * (len(b) & 1)):
        s += w; s = (s & 0xffff) + (s >> 16)
    return s + len(b)

def main(path, objpath):
    pe = bytearray(open(path, 'rb').read())
    h = struct.unpack_from('<I', pe, 0x3c)[0]
    assert pe[h:h + 4] == b'PE\0\0', 'not a PE file'
    n, optsize = struct.unpack_from('<H', pe, h + 6)[0], struct.unpack_from('<H', pe, h + 20)[0]
    opt, table = h + 24, h + 24 + optsize
    salign, falign = struct.unpack_from('<II', pe, opt + 32)
    headers = struct.unpack_from('<I', pe, opt + 60)[0]
    new = table + 40 * n
    assert new + 40 <= headers and not any(pe[new:new + 40]), 'no room for a section header'
    assert struct.unpack_from('<II', pe, opt + 96 + 16) == (0, 0), 'the driver already has resources'
    rva = max(up(sum(struct.unpack_from('<II', pe, table + 40 * i + 8)), salign) for i in range(n))
    data, fix = section(open(objpath, 'rb').read())
    for f in fix:
        struct.pack_into('<I', data, f, struct.unpack_from('<I', data, f)[0] + rva)
    # Sections align to less than a page, so Windows reads the file flat: the block must sit at the same
    # offset in the file as in memory. Debug data follows the sections and moves up to make room.
    raw = up(max(sum(struct.unpack_from('<II', pe, table + 40 * i + 16)) for i in range(n)), falign)
    assert raw == rva, 'file and memory offsets differ'
    size = up(len(data), falign)
    pe += b'\0' * (raw - len(pe))
    pe[raw:raw] = data + b'\0' * (size - len(data))
    dbg, dbgsize = struct.unpack_from('<II', pe, opt + 96 + 48)
    for e in range(dbg, dbg + dbgsize, 28):
        at = struct.unpack_from('<I', pe, e + 24)[0]
        if at >= raw: struct.pack_into('<I', pe, e + 24, at + size)
    struct.pack_into('<8sIIIIIIHHI', pe, new, b'.rsrc', len(data), rva, size, raw, 0, 0, 0, 0, 0x42000040)
    struct.pack_into('<H', pe, h + 6, n + 1)
    struct.pack_into('<II', pe, opt + 96 + 16, rva, len(data))
    struct.pack_into('<I', pe, opt + 8, struct.unpack_from('<I', pe, opt + 8)[0] + size)
    struct.pack_into('<I', pe, opt + 56, up(rva + len(data), salign))
    struct.pack_into('<I', pe, opt + 64, checksum(pe, opt + 64))
    tmp = path + '.tmp'
    open(tmp, 'wb').write(pe); os.replace(tmp, path)

main(*sys.argv[1:3])
