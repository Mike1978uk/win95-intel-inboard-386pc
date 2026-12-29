# Every copy on the SCSI disk must equal the 600,001-byte source, repeated 1 or 3 times.
import sys; sys.path.insert(0,sys.argv[1]); from fat import Fat
P=sys.argv[2]
fl=Fat(P+'/vm_cei/boot.img'); r=[fl.read(c,l) for o,n,a,c,l in fl.ents() if n=='RND.BIN'][0]
for b in sys.argv[3:]:
    f=Fat(P+'/'+b+'/scsi.img',32*512); root={n:(a,c,l) for o,n,a,c,l in f.ents()}
    print(b,{n:(f.read(c,l) in (r,r*3)) for o,n,a,c,l in f.ents(root['T'][1]) if not a&16})
