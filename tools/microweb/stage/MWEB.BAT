@ECHO OFF
REM MicroWeb+ (our fork of jhhoward/MicroWeb, GPL-2.0) on the DaynaPORT, pages through the BlueSCSI proxy.
REM MWEB [url]        MicroWeb+ at 800x600 16 colours (ATI mode 6Ah)
REM MWEB PICK [url]   MicroWeb+ with its video mode menu (t = 800x600 ATI, u = 800x600 VESA)
REM MWEB STOCK [url]  MicroWeb 2.1 as released, 640x480 16 colours
SET MTCPCFG=C:\MWEB\MTCP.CFG
C:\MWEB\DHCP.EXE
IF ERRORLEVEL 1 GOTO END
SET HTTP_PROXY=172.31.86.1:8080
IF "%1"=="PICK" GOTO PICK
IF "%1"=="pick" GOTO PICK
IF "%1"=="STOCK" GOTO STOCK
IF "%1"=="stock" GOTO STOCK
C:\MWEB\MWEBP.EXE -video=t %1 %2 %3
GOTO END
:PICK
C:\MWEB\MWEBP.EXE %2 %3
GOTO END
:STOCK
C:\MWEB\MICROWEB.EXE -video=i %2 %3
:END