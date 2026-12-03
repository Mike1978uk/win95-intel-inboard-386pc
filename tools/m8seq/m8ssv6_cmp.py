"""Compare M8SSV6.BIN cells: per case, pixels set by LINEDRAW (left 64x64) vs strokes (right 64x64).
   python m8ssv6_cmp.py M8SSV6.BIN [other.BIN]   - with two files, also card vs bed per cell."""
import sys
sys.path.insert(0, __import__('os').path.dirname(__file__))
CASES = []
exec(open(__import__('os').path.join(__import__('os').path.dirname(__file__), 'M8SSV6_GEN.py')).read().split("out=[]")[0])
def cells(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'M8V6', path
    res = []
    for k in range(len(d[4:]) // 8192):
        a = d[4 + k * 8192: 4 + (k + 1) * 8192]
        L = {(x, y) for y in range(64) for x in range(64) if a[y * 128 + x]}
        R = {(x, y) for y in range(64) for x in range(64) if a[y * 128 + 64 + x]}
        res.append((L, R))
    return res
A = cells(sys.argv[1])
B = cells(sys.argv[2]) if len(sys.argv) > 2 else None
for k, (L, R) in enumerate(A):
    pts = [(32 + x, 32 + y) for x, y in cases[k]]
    line = "%2d %-28s LD %3d  SSV %3d" % (k, pts, len(L), len(R))
    if L != R:
        line += "  only-LD %s only-SSV %s" % (sorted(L - R)[:6], sorted(R - L)[:6])
    if B is not None:
        bl, br = B[k]
        line += "  | other LD%s SSV%s" % ("=" if bl == L else "!", "=" if br == R else "!")
    print(line)
