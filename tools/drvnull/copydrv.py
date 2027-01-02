"""Copy a 16-bit display driver under another module name: copydrv.py M8DISP.DRV DISPLNE.DRV

Windows loads a module name once, so a second DISPLAY would return the driver in use. The new name is the
output file's, seven characters like DISPLAY."""
import os, struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
name = os.path.splitext(os.path.basename(sys.argv[2]))[0].upper().encode()
ne = struct.unpack_from('<I', d, 0x3C)[0]
at = ne + struct.unpack_from('<H', d, ne + 0x26)[0]
if d[at:at + 8] != b'\x07DISPLAY' or len(name) != 7:
    sys.exit('not a module named DISPLAY, or the new name is not 7 characters')
d[at + 1:at + 8] = name
open(sys.argv[2], 'wb').write(d)
