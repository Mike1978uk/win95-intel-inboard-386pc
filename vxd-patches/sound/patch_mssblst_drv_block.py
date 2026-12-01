#!/usr/bin/env python3
"""
Lengthen the Sound Blaster Pro wave driver's DMA block from 1/16 s to 1/4 s.

Stock MSSBLST.DRV (Windows 95, md5 832370426db9827742fb13e5aa838697) sets the DSP's
auto-init block - the sound played between two interrupts - to bytes-per-second / 16,
capped at half its DMA buffer:

    seg06:15FA  mov ax,[bx+3Ch] ... shr/rcr      ; half the buffer -> [bx+3Eh]
    seg06:160B  B1 04          mov cl,4          ; the divisor, as a shift
    seg06:1614  F7 66 0E       mul word [bp+0Eh] ; rate x block align = bytes/s
    seg06:161D  9A ...         call far seg01:14AE ; DX:AX >>= CL
    seg06:1622  24 FC          and al,0FCh
    seg06:1624  3B C6 / 76 02 / 8B C6  ; capped at the half buffer
    seg06:1631  89 47 40       mov [bx+40h],ax   ; sent after DSP command 48h

At 22,050 Hz 8-bit mono that is 1,376 bytes, 62 ms: any interrupt held off longer -
start-up loading and paging from the XT-CF - is a gap in the sound. CL = 2 makes the
block 5,512 bytes, 250 ms, still under the cap (half the 24 KB buffer), so the buffer
and the locked memory do not change. Desktop sounds start up to 250 ms later.
DirectSound (SBDS.VXD) does not use this path.

The instruction is found by its NE segment and offset, never by searching for bytes
(see patch_vdmad.py for what a byte search once did), and the whole sequence around it
must match before anything is written.

    patch_mssblst_drv_block.py <stock MSSBLST.DRV> <output>
"""
import hashlib
import struct
import sys

STOCK_MD5 = "832370426db9827742fb13e5aa838697"
SEGMENT = 6                 # 1-based, as the NE segment table numbers them
OFFSET = 0x160B             # B1 04
EXPECT = bytes.fromhex("b104" "8bd0" "8b460c" "8bf2" "f7660e" "8946f0" "8956f2")
NEW_CL = 2


def segment_file_offset(data, number):
    ne = struct.unpack_from("<H", data, 0x3C)[0]
    if data[ne:ne + 2] != b"NE":
        sys.exit("not an NE module")
    seg_table = ne + struct.unpack_from("<H", data, ne + 0x22)[0]
    count = struct.unpack_from("<H", data, ne + 0x1C)[0]
    shift = struct.unpack_from("<H", data, ne + 0x32)[0]
    if not 1 <= number <= count:
        sys.exit("no segment %d" % number)
    sector = struct.unpack_from("<H", data, seg_table + (number - 1) * 8)[0]
    return sector << shift


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    data = bytearray(open(sys.argv[1], "rb").read())
    md5 = hashlib.md5(data).hexdigest()
    if md5 != STOCK_MD5:
        sys.exit("input is not the stock MSSBLST.DRV (md5 %s)" % md5)
    at = segment_file_offset(data, SEGMENT) + OFFSET
    if bytes(data[at:at + len(EXPECT)]) != EXPECT:
        sys.exit("seg%02d:%04X does not hold the expected sequence: %s"
                 % (SEGMENT, OFFSET, data[at:at + len(EXPECT)].hex()))
    data[at + 1] = NEW_CL
    open(sys.argv[2], "wb").write(data)
    print("file offset 0x%X: mov cl,4 -> mov cl,%d" % (at, NEW_CL))
    print("Patched: 1")
    print("md5 %s" % hashlib.md5(data).hexdigest())


if __name__ == "__main__":
    main()
