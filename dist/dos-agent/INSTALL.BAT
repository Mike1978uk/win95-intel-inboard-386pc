@ECHO OFF
REM Install the v9x DOS remote agent to C:\V9XREMOT
IF NOT EXIST C:\V9XREMOT\NUL MD C:\V9XREMOT
IF NOT EXIST C:\V9XREMOT\TEMP\NUL MD C:\V9XREMOT\TEMP
COPY /Y V9XAGNT.EXE C:\V9XREMOT\
COPY /Y DOS4GW.EXE C:\V9XREMOT\
COPY /Y V9XLOOP.BAT C:\V9XREMOT\
IF NOT EXIST C:\V9XREMOT\AGENT.INI COPY AGENT.INI C:\V9XREMOT\
IF NOT EXIST C:\V9XREMOT\WATTCP.CFG COPY WATTCP.CFG C:\V9XREMOT\
ECHO.
ECHO Installed to C:\V9XREMOT
ECHO.
ECHO 1. Edit C:\V9XREMOT\WATTCP.CFG for this machine's IP settings.
ECHO 2. Make sure a packet driver for your NIC loads in AUTOEXEC.BAT.
ECHO 3. Add these lines to AUTOEXEC.BAT, after the packet driver:
ECHO.
ECHO      SET WATTCP.CFG=C:\V9XREMOT
ECHO      C:\V9XREMOT\V9XLOOP.BAT
ECHO.
ECHO V9XLOOP.BAT must be the last line of AUTOEXEC.BAT. It runs the agent,
ECHO and starts it again after a detached job. Esc at the agent's screen
ECHO gives a DOS prompt; a file C:\V9XREMOT\OFF keeps the agent off.
ECHO If AUTOEXEC.BAT starts V9XAGNT.EXE itself, replace that line: started
ECHO that way the agent works but refuses detached jobs.
ECHO.
