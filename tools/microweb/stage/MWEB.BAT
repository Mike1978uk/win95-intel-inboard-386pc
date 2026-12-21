@ECHO OFF
REM MicroWeb+ (our fork of jhhoward/MicroWeb, GPL-2.0) through the BlueSCSI proxy. MWEB HELP lists the options.
IF "%1"=="HELP" GOTO HELP
IF "%1"=="help" GOTO HELP
SET MTCPCFG=C:\MWEB\MTCP.CFG
C:\MWEB\DHCP.EXE
IF ERRORLEVEL 1 GOTO END
SET HTTP_PROXY=172.31.86.1:8080
IF "%1"=="PICK" GOTO PICK
IF "%1"=="pick" GOTO PICK
IF "%1"=="STOCK" GOTO STOCK
IF "%1"=="stock" GOTO STOCK
IF "%1"=="SAFE" GOTO SAFE
IF "%1"=="safe" GOTO SAFE
REM First run: 800x600 16 colours (mode t). F9 in the browser changes it.
IF NOT EXIST C:\MWEB\MWEB.CFG ECHO t>C:\MWEB\MWEB.CFG
C:\MWEB\MWEBP.EXE %1 %2 %3
GOTO CHECK
:SAFE
REM Saved, so the next MWEB stays in a mode that shows
ECHO i>C:\MWEB\MWEB.CFG
C:\MWEB\MWEBP.EXE %2 %3
GOTO CHECK
:PICK
C:\MWEB\MWEBP.EXE -pick %2 %3
:CHECK
REM 99: a mode was picked on the display page (F9); start again in it, on the same page
IF NOT ERRORLEVEL 99 GOTO END
C:\MWEB\MWEBP.EXE -resume
GOTO CHECK
:STOCK
C:\MWEB\MICROWEB.EXE -video=i %2 %3
GOTO END
:HELP
TYPE C:\MWEB\README.TXT
:END