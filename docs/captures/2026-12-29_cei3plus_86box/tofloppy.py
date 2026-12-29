# Boot sector that hands over to drive A:, for a blank disk on a PC that starts from C: first.
import sys
c=bytes.fromhex('fa31c08ed88ec08ed0bc007cfbfcbe007cbf0006b90001f3a5ea1e060000'
 'b80102bb007cb9010031d2cd1373 0831c031d2cd13ebe931d2ea007c0000'.replace(' ',''))
p=sys.argv[1]; d=bytearray(open(p,'rb').read()); d[:len(c)]=c; open(p,'wb').write(d)
