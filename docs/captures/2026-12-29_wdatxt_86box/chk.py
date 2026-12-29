import sys; sys.path.insert(0,sys.argv[1]); from fat import Fat
for b in sys.argv[2:]:
    r={n:Fat(b+'/boot.img').read(c,l) for o,n,a,c,l in Fat(b+'/boot.img').ents()}['RND.BIN']
    try:
        f=Fat(b+'/scsi.img',32*512); root={n:(a,c,l) for o,n,a,c,l in f.ents()}
        t={n:f.read(c,l) for o,n,a,c,l in f.ents(root['T'][1]) if not a&16}
        fl=Fat(b+'/boot.img'); sysok=all(f.read(*[(c,l) for o,n,a,c,l in f.ents() if n==k][0])==fl.read(*[(c,l) for o,n,a,c,l in fl.ents() if n==k][0]) for k in ('IO.SYS','MSDOS.SYS','COMMAND.COM'))
        print(b,'ONE',t['ONE.BIN']==r,'TWO',t['TWO.BIN']==r,'THREE',t['THREE.BIN']==r*3,'system files',sysok,sorted(root))
    except Exception as e: print(b,'FAILED',repr(e))
