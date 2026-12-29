import sys,re,os,shutil; P,S=sys.argv[1:3]; sys.path.insert(0,S); from fat import Fat
src=P+'/vm_cei'; base=open(src+'/86box.cfg',encoding='utf-8-sig').read()
V={'a':('0330','1','cc000','asus386','i386dx','33333333'),'b':('0340','2','d0000','asus386','i386dx','33333333'),
   'c':('0350','3','d8000','asus386','i386dx','33333333'),'at':('0320','0','c8000','ibmat','286','8000000')}
for k,(io,irq,seg,mach,fam,spd) in V.items():
    b=P+'/vm_cei_'+k; os.makedirs(b+'/nvr',exist_ok=True)
    c=re.sub(r'uuid.*\n|fdd_01_fn.*\n','',base)
    c=re.sub(r'(3Plus SCSI #1\]\n)(.+\n)*',r'\1base = %s\nirq = %s\nbios_addr = %s\nboot = 1\n'%(io,irq,seg),c)
    c=re.sub('machine = .*','machine = '+mach,c); c=re.sub('cpu_family = .*','cpu_family = '+fam,c); c=re.sub('cpu_speed = .*','cpu_speed = '+spd,c)
    c=re.sub('gdbstub_port = .*\n','',c)
    if mach=='ibmat': c=re.sub('mem_size = .*','mem_size = 512',c).replace('35_2hd','525_2hd')
    open(b+'/86box.cfg','w').write(c)
    if mach=='asus386': shutil.copy(src+'/nvr/asus386.nvr',b+'/nvr/')
    shutil.copytree(src+'/roms',b+'/roms',dirs_exist_ok=True); shutil.copy(src+'/scsi.img',b+'/scsi.img')
    f=Fat(b+'/scsi.img',32*512)
    f.add('AUTOEXEC.BAT',b'@ECHO OFF\r\nCOPY /B C:\\T\\ONE.BIN C:\\T\\SIX.BIN\r\nCOPY /B C:\\T\\SIX.BIN C:\\T\\SEVEN.BIN\r\nECHO BOOT TEST FINISHED\r\n'); f.save()
