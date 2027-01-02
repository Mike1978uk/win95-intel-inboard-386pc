@ECHO OFF
PROMPT $p$g

PATH C:\PAGEMGR\IMGFOLIO;C:\PAGEMGR;C:\WINDOWS;C:\WINDOWS\COMMAND;C:\DOS
SET TEMP=C:\TEMP

REM BLCPU.SYS in CONFIG.SYS sets the CPU for every menu entry.

keyb uk,,C:\WINDOWS\COMMAND\keyboard.sys
SET BLASTER=A220 I5 D1 T4

echo Setting time and Date
c:\clock\smwclock s
echo.

REM Boot-menu choice from CONFIG.SYS. A driver renamed to .OFF does not load.
C:
CD \WINDOWS\SYSTEM\IOSUBSYS
REM Test, not GOTO %CONFIG%: an unset CONFIG would end the batch before IVT68FIX.
IF "%CONFIG%"=="LEAN" GOTO LEAN
IF "%CONFIG%"=="SAFE" GOTO LEAN
IF "%CONFIG%"=="OFFLINE" GOTO OFFLINE
REM MWEB never starts Windows: leave its drivers as they are.
IF "%CONFIG%"=="MWEB" GOTO MENUDONE
:FULL
IF EXIST SD120PPD.OFF IF NOT EXIST SD120PPD.MPD REN SD120PPD.OFF SD120PPD.MPD
GOTO NETON
:LEAN
IF EXIST SD120PPD.MPD REN SD120PPD.MPD SD120PPD.OFF
GOTO NETON
:OFFLINE
IF EXIST SD120PPD.MPD REN SD120PPD.MPD SD120PPD.OFF
REM Without the card driver Windows loads none of TCP/IP or NetBIOS over TCP: ~200 KB locked.
IF EXIST C:\WINDOWS\SYSTEM\ELNK3.VXD REN C:\WINDOWS\SYSTEM\ELNK3.VXD ELNK3.OFF
GOTO MENUDONE
:NETON
IF EXIST C:\WINDOWS\SYSTEM\ELNK3.OFF IF NOT EXIST C:\WINDOWS\SYSTEM\ELNK3.VXD REN C:\WINDOWS\SYSTEM\ELNK3.OFF ELNK3.VXD
:MENUDONE
CD \

REM DRAM refresh divisor 64 (IBM: 18) frees 3-6% of the bus. C:\REFR18.COM undoes it.
C:\REFR64.COM

REM INT 15h AH=86h wait, so the floppy motor wait never counts DMA refresh (#7).
C:\WAIT86.COM

IF "%CONFIG%"=="DOSNET" GOTO DOSNET
IF "%CONFIG%"=="MWEB" GOTO MWEB
REM SCSI driver trial: a start that never reached the desktop puts the last driver back.
IF EXIST C:\WINDOWS\TEMP\T130TRY.2 COPY C:\WINDOWS\TEMP\T130X.OLD C:\WINDOWS\SYSTEM\IOSUBSYS\T130X.MPD > NUL
IF EXIST C:\WINDOWS\TEMP\T130TRY.2 DEL C:\WINDOWS\TEMP\T130TRY.2
IF EXIST C:\WINDOWS\TEMP\T130TRY.1 REN C:\WINDOWS\TEMP\T130TRY.1 T130TRY.2
REM IRET patch from Win 95 build. Must be the last command before Windows - technique 38.
C:\IVT68FIX.COM
REM Safe Mode after a normal CONFIG.SYS; WIN must follow IVT68FIX directly.
IF "%CONFIG%"=="SAFE" WIN /D:M

REM echo Starting Comrade
REM c:\Comrade.exe
GOTO END
:DOSNET
REM A one-off job, then back to Windows. Delete C:\DPTEST\VISIT.BAT for the network agent.
IF NOT EXIST C:\DPTEST\VISIT.BAT GOTO NOVISIT
CALL C:\DPTEST\VISIT.BAT
GOTO TOWIN
:NOVISIT
REM DOS-only boot: packet driver, then the V9x DOS agent loop (C:\V9XREMOT\OFF stops it).
C:\V9XREMOT\3C5X9PD.COM 0x60
REM DaynaPORT over the T130B (Trantor ASPI), LUN 1 on ID 5, on its own packet interrupt.
C:\DPTEST\DPL.COM 0x61 5 -l 1
REM The agent runs on the DaynaPORT (0x61) first; if it cannot start there, on the 3Com (0x60).
PATH C:\V9XREMOT;%PATH%
SET WATTCP.CFG=C:\V9XREMOT\DP
CALL C:\V9XREMOT\V9XLOOP.BAT
REM Errorlevel 4 is Esc at the keyboard: a prompt, not Windows.
IF ERRORLEVEL 4 COMMAND /K ECHO Agent stopped. V9XLOOP starts it again, EXIT restarts into Windows.
IF EXIST C:\V9XREMOT\OFF COMMAND /K ECHO Agent off. Type EXIT to restart into Windows.
SET WATTCP.CFG=C:\V9XREMOT
CALL C:\V9XREMOT\V9XLOOP.BAT
IF ERRORLEVEL 4 COMMAND /K ECHO Agent stopped. V9XLOOP starts it again, EXIT restarts into Windows.
REM A failed agent start also lands here, so the card comes back on the Windows agent.
:TOWIN
REM Never start Windows from DOSNET: the DOS SCSI drivers it loaded would put Windows disks
REM in compatibility mode. Restore the Windows boot (written by bootmode.ps1) and restart.
IF NOT EXIST C:\CONFIG.WIN GOTO NOWIN
COPY C:\CONFIG.WIN C:\CONFIG.SYS > NUL
C:\V9XREMOT\REBOOT.COM
:NOWIN
REM The end of this file starts Windows, so this prompt must not fall through.
COMMAND /K ECHO No C:\CONFIG.WIN: set menudefault in CONFIG.SYS, then restart.
GOTO NOWIN
:MWEB
REM DOS only, no agent, so the keyboard is the user's. CONFIG.SYS is not changed: the next
REM start is the menu default (Windows). EXIT restarts and never falls through to Windows.
C:\DPTEST\DPL.COM 0x61 5 -l 1
REM CuteMouse 2.1b4 (FreeDOS, GPL): serial mouse on COM1, IRQ 4; no PS/2 probe on the XT.
C:\MWEB\CTMOUSE.EXE /S1
REM One address for the session: mTCP keeps the lease in MTCP.CFG.
SET MTCPCFG=C:\MWEB\MTCP.CFG
C:\MWEB\DHCP.EXE
CD \MWEB
COMMAND /K ECHO MicroWeb+: MWEB url (MWEB -help) - EXIT restarts into Windows.
CD \
C:\V9XREMOT\REBOOT.COM
:MWEBX
COMMAND /K ECHO The restart did not happen: press Ctrl+Alt+Del.
GOTO MWEBX
:END
