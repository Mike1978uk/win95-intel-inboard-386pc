import sys,struct,subprocess,os,tempfile
img,man,typ=sys.argv[1:4]
def fnv(b):
    c=2166136261
    for x in b: c=((c^x)*16777619)&0xffffffff
    return c
got={}
if typ.startswith('ex'):
    d=open(img,'rb').read(); L=struct.unpack_from; fo,fl,ho,cc,root=L('<IIIII',d,80); sh=d[109]; cs=512<<sh
    def clus(c): return d[(ho+((c-2)<<sh))*512:][:0] if 0 else d[(ho+((c-2)<<sh))*512:(ho+((c-2)<<sh))*512+cs]
    def nxt(c): return L('<I',d,fo*512+4*c)[0]
    def chain(c,size,contig):
        out=[]; n=(size+cs-1)//cs if size is not None else None
        while c and c>=2 and c<0xfffffff7 and (n is None or n>0):
            out.append(clus(c)); c=c+1 if contig else nxt(c)
            if n is not None: n-=1
        b=b''.join(out); return b if size is None else b[:size]
    def walk(b,path):
        i=0
        while i<len(b):
            t=b[i]
            if t==0: break
            if t==0x85:
                k=b[i+1]; s=i+32; a=L('<H',b,i+4)[0]; fl=b[s+1]; nl=b[s+3]; vl=L('<Q',b,s+8)[0]; fc=L('<I',b,s+20)[0]; dl=L('<Q',b,s+24)[0]
                nm=b''.join(b[i+64+32*j+2:i+64+32*j+32] for j in range(k-1))[:2*nl].decode('utf-16le'); p=path+'/'+nm; con=fl&2
                if a&16: got[p]=('d',0,'811c9dc5'); walk(chain(fc,dl,con),p)
                else:
                    c=chain(fc,dl,con)[:vl]; assert len(c)==vl,p; got[p]=('f',vl,'%08x'%fnv(c))
                i+=32*(k+1)
            else: i+=32
    walk(chain(root,None,False),'')
else:
    m=tempfile.mkdtemp(); subprocess.check_call(['mount','-o','loop,ro,utf8',img,m])
    try:
        for r,ds,fs in os.walk(m):
            for x in ds: got[os.path.join(r,x)[len(m):]]=('d',0,'811c9dc5')
            for x in fs:
                b=open(os.path.join(r,x),'rb').read(); got[os.path.join(r,x)[len(m):]]=('f',len(b),'%08x'%fnv(b))
    finally: subprocess.call(['umount',m]); os.rmdir(m)
want={}
for l in open(man):
    p,k,n,c=l.rstrip('\n').split('\t'); want[p]=(k,int(n),c)
bad=[(p,got.get(p),want.get(p)) for p in set(got)|set(want) if got.get(p)!=want.get(p)]
if bad: print(len(bad),'differ',bad[:3]); sys.exit(1)
print(len(want),'names match')
