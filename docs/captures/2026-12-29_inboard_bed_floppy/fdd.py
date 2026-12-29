import sys,shutil,time,os,random,re
P,S,tag,exe=sys.argv[1:5]; sys.path.insert(0,S+'/g')
import h; from h import put,get,launch,shot,kill
bed=P+'/vm_diag_f_'+tag; os.makedirs(bed+'/nvr',exist_ok=True); src=P+'/vm_g_dos'
c=open(src+'/86box.cfg',encoding='utf-8-sig').read()
c=re.sub(r'(?m)^(uuid|scsicard_1|hdc_1|hdd_).*\n','',c)
c=re.sub(r'fdd_01_type.*\n','',c).replace('fdd_01_fn = boot.img','fdd_01_fn = boot.img\nfdd_01_type = 525_2dd')
open(bed+'/86box.cfg','w').write(c)
if not os.path.exists(bed+'/roms'): shutil.copytree(src+'/roms',bed+'/roms')
fl=bed+'/boot.img'; shutil.copy(P+'/vm_tmcg_bios/boot360.img',fl)
import subprocess
for n in ('DEBUG.EXE','FDISK.EXE','FORMAT.COM','SYS.COM','FMT.TXT','DIR.TXT'): subprocess.run([sys.executable,P+'/tools/fatcp.py',fl,'--rm',n,'--yes','--while-running'],capture_output=True)
random.seed(1); f=random.randbytes(40960); put(fl,'F40.BIN',f)
put(fl,'AUTOEXEC.BAT','@ECHO ON\nCOPY /B A:\\F40.BIN A:\\B1.BIN\nCOPY /B A:\\B1.BIN A:\\B2.BIN\nECHO done > A:\\DONE.TXT\n')
pid=launch(exe,bed,bed+'/86box.log'); t=time.time()
while time.time()-t<80 and get(fl,'DONE.TXT') is None: time.sleep(2)
time.sleep(2); shot(pid,bed+'/end.png'); kill(pid)
print(tag,'%.0fs'%(time.time()-t),'finished',get(fl,'DONE.TXT') is not None,'copy1',get(fl,'B1.BIN')==f,'copy2',get(fl,'B2.BIN')==f,flush=True)
