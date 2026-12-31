import sys
def cells(p):
    d=open(p,'rb').read(); assert d[:4]==b'M8V4'
    return [d[4+k*512:4+(k+1)*512] for k in range(36)]
ps=['docs/captures/2026-12-02_d3_ssv4/5160_M8SSV4.BIN']+sys.argv[1:]
C=[cells(p) for p in ps]
pts=lambda a:[(i%32-16,i//32-8) for i,v in enumerate(a) if v]
for k in range(18):
    print(k,*[ pts(c[k]) for c in C],sep='\n   ')
for c,p in zip(C[1:],ps[1:]): print(p,'arm0 same',sum(c[k]==C[0][k] for k in range(18)),'arm1 same',sum(c[k]==C[0][k] for k in range(18,36)))
