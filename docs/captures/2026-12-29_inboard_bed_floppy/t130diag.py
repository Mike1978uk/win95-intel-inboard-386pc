import sys,shutil,time,os
sys.argv_=sys.argv; S=r'C:/Users/lycet/AppData/Local/Temp/claude/s/633262918606/scratchpad'
sys.path.insert(0,S+'/g'); sys.path.insert(0,S)
from h import *
who=sys.argv[1]; bed=P+'/vm_diag_'+who; os.makedirs(bed,exist_ok=True)
src=P+'/vm_g_dos2'
c=open(src+'/86box.cfg',encoding='utf-8-sig').read()
c='\n'.join(l for l in c.splitlines() if not l.startswith('uuid'))+'\n'
if 'snow_enabled' not in c: c+='\n[IBM CGA]\nsnow_enabled = 0\n'
open(bed+'/86box.cfg','w',encoding='utf-8').write(c)
shutil.copy(P+'/vm_g_dos/scsi_pristine.img',bed+'/scsi.img'); shutil.copy(src+'/boot.img',bed+'/boot.img')
if not os.path.exists(bed+'/roms'): shutil.copytree(src+'/roms',bed+'/roms')
import random; random.seed(1); f64=random.randbytes(1048576)[:65536]
put(bed+'/boot.img','AUTOEXEC.BAT','@ECHO ON\nCOPY /B A:\\F64.BIN C:\\FROMA.BIN\nCOPY /B C:\\FROMA.BIN C:\\TWO.BIN\nECHO done > C:\\DONE.TXT\n')
pid=launch(EXE[who],bed,bed+'/86box.log'); t=time.time()
while time.time()-t<95 and get(bed+'/scsi.img','DONE.TXT') is None: time.sleep(3)
shot(pid,bed+'/end.png'); m=time.time()-os.path.getmtime(bed+'/scsi.img')
print(who,'secs %.0f'%(time.time()-t),'done',get(bed+'/scsi.img','DONE.TXT') is not None,'last disk write %.0fs ago'%m,'FROMA same',get(bed+'/scsi.img','FROMA.BIN')==f64,'pid',pid,flush=True)
if who!='A' or get(bed+'/scsi.img','DONE.TXT') is not None: kill(pid)
