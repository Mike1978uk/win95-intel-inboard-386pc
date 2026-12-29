import struct
class Fat:
    """FAT12/16 image editor: list, read (root and subdirectories), delete and add in the root."""
    def __init__(s,path,off=0):
        s.p=path; s.o=off; s.d=bytearray(open(path,'rb').read())
        b=s.d[off:]; s.bps,s.spc,s.res,s.nf,s.ne,ts,_,s.spf=struct.unpack('<HBHBHHBH',b[11:24])
        s.ts=ts or struct.unpack('<I',b[32:36])[0]
        s.root=off+(s.res+s.nf*s.spf)*s.bps; s.data=s.root+s.ne*32
        s.n=(s.ts*s.bps-(s.data-off))//(s.spc*s.bps); s.f16=s.n>=4085
    def get(s,c):
        f=s.o+s.res*s.bps
        if s.f16: return struct.unpack_from('<H',s.d,f+c*2)[0]
        v=struct.unpack_from('<H',s.d,f+c*3//2)[0]; return v>>4 if c&1 else v&0xfff
    def put(s,c,v):
        for k in range(s.nf):
            f=s.o+(s.res+k*s.spf)*s.bps
            if s.f16: struct.pack_into('<H',s.d,f+c*2,v)
            else:
                o=struct.unpack_from('<H',s.d,f+c*3//2)[0]
                struct.pack_into('<H',s.d,f+c*3//2,(o&0xf)|(v<<4) if c&1 else (o&0xf000)|v)
    def chain(s,c):
        r=[]
        while 2<=c<(0xfff0 if s.f16 else 0xff0): r.append(c); c=s.get(c)
        return r
    def cl(s,c): return s.data+(c-2)*s.spc*s.bps
    def ents(s,dirc=0):
        cs=s.spc*s.bps
        spots=[s.root+32*i for i in range(s.ne)] if not dirc else [s.cl(c)+i for c in s.chain(dirc) for i in range(0,cs,32)]
        for o in spots:
            e=s.d[o:o+32]
            if e[0]==0: return
            if e[0]!=0xe5 and e[11]!=15: yield o,e[:8].decode('latin1').strip()+('.'+e[8:11].decode('latin1').strip() if e[8:11].strip() else ''),e[11],*struct.unpack('<HI',e[26:32])
    def read(s,c,l): return bytes(b''.join(s.d[s.cl(x):s.cl(x)+s.spc*s.bps] for x in s.chain(c))[:l])
    def rm(s,name):
        for o,n,a,c,l in list(s.ents()):
            if n==name:
                for x in s.chain(c): s.put(x,0)
                s.d[o]=0xe5
    def add(s,name,data):
        s.rm(name); cs=s.spc*s.bps; free=[c for c in range(2,s.n+2) if s.get(c)==0]; k=(len(data)+cs-1)//cs
        assert k<=len(free),(name,k,len(free)); u=free[:k]
        for i,c in enumerate(u):
            s.put(c,u[i+1] if i+1<k else (0xffff if s.f16 else 0xfff)); s.d[s.cl(c):s.cl(c)+cs]=data[i*cs:i*cs+cs].ljust(cs,b'\0')
        for i in range(s.ne):
            o=s.root+32*i
            if s.d[o] in (0,0xe5):
                a,_,b=name.partition('.'); s.d[o:o+32]=a.ljust(8).encode()+b.ljust(3).encode()+b'\x20'+bytes(10)+struct.pack('<HHHI',0,0x5b9d,u[0] if u else 0,len(data)); return
    def save(s): open(s.p,'wb').write(s.d)
