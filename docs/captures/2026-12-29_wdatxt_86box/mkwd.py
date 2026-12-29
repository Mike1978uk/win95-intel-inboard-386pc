import sys,shutil,random,struct; sys.path.insert(0,sys.argv[1]); from fat import Fat
b=sys.argv[2]+'/'; shutil.copy('vm_tmcg_bios/boot.img',b+'boot.img'); f=Fat(b+'boot.img')
keep={'IO.SYS','MSDOS.SYS','COMMAND.COM','FORMAT.COM','FDISK.EXE','CHKDSK.EXE','DEBUG.EXE','DRVSPACE.BIN'}-{'DRVSPACE.BIN'}
for o,n,a,c,l in list(f.ents()):
    if n not in keep and not a&8: f.rm(n)
f.add('CONFIG.SYS',b'FILES=20\r\nBUFFERS=20\r\n')
f.add('YES.TXT',b'Y\r\nN\r\n')
f.add('RND.BIN',random.Random(1).randbytes(600001))
f.add('AUTOEXEC.BAT','\r\n'.join(['@ECHO OFF','PATH A:\\','FDISK /MBR','FORMAT C: /S /U /V:WDATXT < A:\\YES.TXT',
 'MD C:\\T','COPY /B A:\\RND.BIN C:\\T\\ONE.BIN /V','COPY /B C:\\T\\ONE.BIN C:\\T\\TWO.BIN','COPY /B C:\\T\\TWO.BIN+C:\\T\\ONE.BIN+C:\\T\\TWO.BIN C:\\T\\THREE.BIN',
 'ECHO CARD TEST STARTED DOS FROM C:> C:\\MARK.TXT','ECHO DONE> C:\\DONE.TXT','DIR C:\\T','CHKDSK C:','ECHO INSTALL FINISHED','']).encode())
f.save(); print([(n,l) for o,n,a,c,l in f.ents()])
d=bytearray(63*16*64*512); d[446:462]=struct.pack('<BBBBBBBBII',0x80,1,1,0,4,63,32,29,32,30*2048-32); d[510:512]=b'\x55\xaa'
open(b+'scsi.img','wb').write(d)
c=open(b+'86box.cfg').read()
if 'fdd_01_fn' not in c: c=c.replace('fdd_01_type = 35_2hd\n','fdd_01_type = 35_2hd\nfdd_01_fn = boot.img\n')
open(b+'86box.cfg','w').write(c)
