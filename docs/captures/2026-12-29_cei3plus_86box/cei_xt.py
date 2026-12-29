import sys,re,shutil,subprocess; P,S,b=sys.argv[1:4]; sys.path.insert(0,S+'/g'); from h import put
b=P+'/'+b; fl=b+'/boot.img'; shutil.copy(P+'/vm_tmcg_bios/boot360.img',fl)
for n in ('DEBUG.EXE','FDISK.EXE','FORMAT.COM','SYS.COM','FMT.TXT','DIR.TXT'): subprocess.run([sys.executable,P+'/tools/fatcp.py',fl,'--rm',n,'--yes','--while-running'],capture_output=True)
put(fl,'AUTOEXEC.BAT','@ECHO OFF\nCOPY /B C:\\T\\ONE.BIN C:\\T\\EIGHT.BIN\nDIR C:\\T\nECHO BOOT TEST FINISHED\n')
shutil.copy(P+'/vm_cei_a/scsi.img',b+'/scsi.img')
c=re.sub(r'fdd_01.*\n|uuid.*\n','',open(b+'/86box.cfg',encoding='utf-8-sig').read()).replace('[Floppy and CD-ROM drives]\n','[Floppy and CD-ROM drives]\nfdd_01_type = 525_2dd\nfdd_01_fn = boot.img\n')
open(b+'/86box.cfg','w').write(c)
