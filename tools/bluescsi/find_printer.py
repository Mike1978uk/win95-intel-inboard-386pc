# one-shot queries from an ordinary port, as the BlueSCSI's own network code would send them
import socket,struct,sys,time
def name(d,o):
    p=[];j=None
    while True:
        l=d[o]
        if l==0: o+=1;break
        if l&0xC0: j=j or o+2; o=((l&0x3f)<<8)|d[o+1]; continue
        p.append(d[o+1:o+1+l].decode('latin1')); o+=1+l
    return '.'.join(p),(j or o)
def ask(q,t):
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM); s.settimeout(1.5)
    pkt=struct.pack('>6H',0x5160,0,1,0,0,0)+b''.join(bytes([len(x)])+x.encode() for x in q.split('.'))+b'\0'+struct.pack('>2H',t,1)
    out=[]; end=time.time()+3; s.sendto(pkt,('224.0.0.251',5353)); t0=time.time()
    while time.time()<end:
        try: d,a=s.recvfrom(4000)
        except socket.timeout: break
        if len(sys.argv)>2 and sys.argv[1]=='-save' and t==12: open(sys.argv[2],'wb').write(d)
        h=struct.unpack('>6H',d[:12]); o=12
        for _ in range(h[2]): _,o=name(d,o); o+=4
        for _ in range(h[3]+h[4]+h[5]):
            n,o=name(d,o); ty,cl,ttl,ln=struct.unpack('>2HIH',d[o:o+10]); o+=10
            v=d[o:o+ln]
            if ty==12: v=name(d,o)[0]
            elif ty==33: v=name(d,o+6)[0]
            elif ty==1: v=socket.inet_ntoa(v)
            else: v=None
            if v: out.append((a[0],round((time.time()-t0)*1000),n,ty,v,ttl))
            o+=ln
    return out
r=ask('_ipps._tcp.local',12)
for x in r: print(x)
hosts={x[4] for x in r if x[3]==33}|{x[2] for x in r if x[3]==1}
for h in hosts or {''}:
    if h:
        for i in range(3): print('A',h,ask(h,1))
