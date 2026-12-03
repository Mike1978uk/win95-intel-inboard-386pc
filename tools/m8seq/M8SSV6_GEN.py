# Generates tools/m8seq/M8SSV6.ASM's case table: each case a polyline drawn by LINEDRAW (left cell) and by
# EXT_SHORT_STROKE as m8hw.c m8_strokes_of/m8_hw_line_fast send it (right cell).
import sys
dirs = {(-1,-1):3,(0,-1):2,(1,-1):1,(-1,0):4,(1,0):0,(-1,1):5,(0,1):6,(1,1):7}
def strokes(pts):
    v=[]
    for (x0,y0),(x1,y1) in zip(pts,pts[1:]):
        dx,dy=x1-x0,y1-y0; L=max(abs(dx),abs(dy))
        if L==0: continue
        d=dirs[((dx>0)-(dx<0),(dy>0)-(dy<0))]
        while L>0:
            l=min(L,15); v.append(d<<5|0x10|l); L-=l
    assert len(v)<=10
    w=[]
    for i in range(0,len(v),2):
        w.append(v[i]<<8 | (v[i+1] if i+1<len(v) else 0))
    return w
cases=[]
for (sx,sy) in [(1,0),(1,-1),(0,-1),(-1,-1),(-1,0),(-1,1),(0,1),(1,1)]:
    for L in (1,3,15,16,20):
        cases.append([(0,0),(sx*L,sy*L)])
cases += [[(0,0),(5,0),(5,5)], [(0,0),(10,0),(20,-10)], [(0,0),(0,15),(-15,15)], [(-4,0),(0,0),(0,4),(-4,4)]]
out=[]
for c in cases:
    w=strokes(c); pts=[(32+x,32+y) for x,y in c]
    coords=[]
    for x,y in pts: coords += [x,y]
    coords += [0]*(8-len(coords)); w2=w+[0]*(5-len(w))
    out.append("        dw      %d, %s, %d, %s" % (len(pts), ", ".join(map(str,coords)), len(w), ", ".join("0x%04X"%x for x in w2)))
print("NCASE   equ     %d" % len(cases))
print("cases:")
print("\n".join(out))
