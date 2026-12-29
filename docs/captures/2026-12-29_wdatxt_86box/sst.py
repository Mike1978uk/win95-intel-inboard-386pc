import sys; sys.path.insert(0,sys.argv[1]); from fat import Fat
D=sys.argv[3]; f=Fat(sys.argv[2]+'/scsi.img',32*512)
for n in ('SSTHMGR.SYS','SSTINT13.SYS','WDCATXT.HAC','SSTASPI.SYS'): f.add(n,open(D+'/'+n,'rb').read())
f.add('ASPITST.COM',open('C:/Users/lycet/RiderProjects/86Box-Inboard/dist/t130b_aspi/ASPITST.COM','rb').read())
f.add('CONFIG.SYS',b'FILES=20\r\nBUFFERS=20\r\nDEVICE=C:\\SSTHMGR.SYS\r\nDEVICE=C:\\SSTINT13.SYS\r\nDEVICE=C:\\WDCATXT.HAC /IRQ=5 /PORT=340\r\nDEVICE=C:\\SSTASPI.SYS\r\n')
f.add('AUTOEXEC.BAT',b'@ECHO OFF\r\nCOPY /B C:\\T\\THREE.BIN C:\\T\\FIVE.BIN\r\nC:\\ASPITST\r\nECHO DRIVER TEST FINISHED\r\n'); f.save()
