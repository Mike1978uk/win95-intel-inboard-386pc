"""Load an LE VxD into a flat image (object k at 0x100000*k), apply internal
fixups, report VxD service calls, and offer disassembly helpers."""
import sys, struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32


def load(path):
    d = open(path, 'rb').read()
    le = struct.unpack_from('<I', d, 0x3c)[0] if d[:2] == b'MZ' else 0
    g = lambda o: struct.unpack_from('<I', d, le + o)[0]
    numpages, pagesize, datapages = g(0x14), g(0x28), g(0x80)
    objtab, numobj, fpt, frt = g(0x40), g(0x44), g(0x68), g(0x6C)
    objs = {}
    owner = {}
    img = {}
    for i in range(numobj):
        vsize, base, fl, pmi, pmc, _ = struct.unpack_from('<6I', d, le + objtab + i * 24)
        objs[i + 1] = (vsize, pmi, pmc)
        buf = bytearray(max(vsize, pmc * pagesize))
        for k in range(pmc):
            off = datapages + (pmi + k - 1) * pagesize
            chunk = d[off:off + pagesize]
            buf[k * pagesize:k * pagesize + len(chunk)] = chunk
            owner[pmi + k] = (i + 1, k * pagesize)
        img[i + 1] = buf
    B = lambda o: 0x100000 * o
    for p in range(1, numpages + 1):
        start = struct.unpack_from('<I', d, le + fpt + (p - 1) * 4)[0]
        end = struct.unpack_from('<I', d, le + fpt + p * 4)[0]
        o, stop = le + frt + start, le + frt + end
        obj, pbase = owner.get(p, (0, 0))
        while o < stop:
            st, tf = d[o], d[o + 1]
            o += 2
            srcs = []
            if st & 0x20:
                n = d[o]; o += 1
            else:
                n = 1
                srcs.append(struct.unpack_from('<h', d, o)[0]); o += 2
            kind = tf & 3
            tobj = toff = None
            if kind == 0:
                if tf & 0x40:
                    tobj = struct.unpack_from('<H', d, o)[0]; o += 2
                else:
                    tobj = d[o]; o += 1
                toff = 0
                if (st & 0x0F) != 2:
                    if tf & 0x10:
                        toff = struct.unpack_from('<I', d, o)[0]; o += 4
                    else:
                        toff = struct.unpack_from('<H', d, o)[0]; o += 2
            else:
                raise SystemExit('import fixups not handled')
            if tf & 0x04:
                o += 4 if tf & 0x20 else 2
            if st & 0x20:
                for _ in range(n):
                    srcs.append(struct.unpack_from('<h', d, o)[0]); o += 2
            t = st & 0x0F
            for s in srcs:
                so = pbase + s
                if so < 0 or so + 4 > len(img[obj]):
                    continue
                if t == 7:
                    struct.pack_into('<I', img[obj], so, B(tobj) + toff)
                elif t == 8:
                    struct.pack_into('<i', img[obj], so, B(tobj) + toff - (B(obj) + so + 4))
    return img


def flat(img):
    return {0x100000 * k: bytes(v) for k, v in img.items()}


def dis(img, addr, n=60):
    k = addr // 0x100000
    buf = bytes(img[k])
    off = addr - 0x100000 * k
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    i = off
    while len(out) < n and i < len(buf):
        if buf[i] == 0xCD and buf[i + 1] == 0x20:   # VxDCall: int 20h, dd service
            sv = struct.unpack_from('<I', buf, i + 2)[0]
            out.append('%08X  VxDCall %04X:%04X' % (0x100000 * k + i, sv >> 16, sv & 0x7FFF))
            i += 6
            continue
        ins = next(md.disasm(buf[i:i + 16], 0x100000 * k + i), None)
        if ins is None:
            out.append('%08X  db %02X' % (0x100000 * k + i, buf[i])); i += 1; continue
        out.append('%08X  %s %s' % (ins.address, ins.mnemonic, ins.op_str))
        i += ins.size
    return '\n'.join(out)


def refs(img, target):
    """Every dword in the image equal to target (absolute refs after fixups)."""
    r = []
    for k, buf in img.items():
        b = bytes(buf)
        pat = struct.pack('<I', target)
        i = b.find(pat)
        while i >= 0:
            r.append(0x100000 * k + i)
            i = b.find(pat, i + 1)
    return r


if __name__ == '__main__':
    img = load(sys.argv[1])
    for a in sys.argv[2:]:
        t = int(a, 16)
        print('refs to %X:' % t, ['%X' % x for x in refs(img, t)])
