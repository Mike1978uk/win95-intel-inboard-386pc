"""Decode ForcedConfig (Win95 configuration manager log config) for each SCSI adapter in a regedit export.
Usage: python decode_forced.py <export.reg>..."""
import sys

BS = chr(92)
TYPES = {1: 'mem', 2: 'io', 3: 'dma', 4: 'irq'}

for f in sys.argv[1:]:
    b = open(f, 'rb').read()
    t = b.decode('utf-16') if b[:2] == b'\xff\xfe' else b.decode('latin-1')
    t = t.replace(BS + '\r\n  ', '').replace('\r\n', '\n')
    sect = ''
    for line in t.split('\n'):
        if line.startswith('['):
            sect = line.rstrip(']').split(BS)[-1]
        if line.startswith('"ForcedConfig"'):
            hx = bytes(int(x, 16) for x in line.split(':', 1)[1].split(','))
            print(f, sect, len(hx), 'bytes')
            p = 8
            while p + 8 <= len(hx):
                ln = int.from_bytes(hx[p:p + 4], 'little')
                rt = int.from_bytes(hx[p + 4:p + 8], 'little')
                if ln < 8:
                    break
                data = hx[p + 8:p + ln]
                print('   %-4s %s' % (TYPES.get(rt, rt), data.hex(' ')))
                p += ln
