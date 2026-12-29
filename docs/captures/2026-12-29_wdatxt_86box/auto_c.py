import sys; sys.path.insert(0,sys.argv[1]); from fat import Fat
b=sys.argv[2]; f=Fat(b+'/scsi.img',32*512)
f.add('AUTOEXEC.BAT',b'@ECHO OFF\r\nTYPE C:\\MARK.TXT\r\nCOPY /B C:\\T\\THREE.BIN C:\\T\\FOUR.BIN\r\nDIR C:\\T\r\nECHO BOOT TEST FINISHED\r\n'); f.save()
c=open(b+'/86box.cfg',encoding='utf-8-sig').read(); open(b+'/86box.cfg','w').write(''.join(l+'\n' for l in c.splitlines() if not l.startswith('fdd_01_fn')))
