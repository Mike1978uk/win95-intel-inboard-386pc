@ECHO OFF
REM Runs the V9x DOS agent in a loop. Start it as the last line of AUTOEXEC.BAT.
REM   C:\V9XREMOT\OFF present  -> the agent is not started (manual use).
REM   errorlevel 3             -> the host sent a detached job: run RUNJOB.BAT
REM                               with the agent unloaded, then start it again.
REM   Esc at the console       -> the agent exits with errorlevel 4; the loop ends.
REM Any other exit ends the loop too; errorlevel stays the agent's, so the
REM caller can tell Esc (4) from a failed start (1).
REM V9XLOOP=1 tells the agent it will be restarted, so it offers detached exec.
REM The agent runs from C:\V9XREMOT so its DOS/4GW stub finds DOS4GW.EXE.
REM No CHOICE prompt: not every DOS has CHOICE (FreeDOS lite does not), and
REM Esc at the agent's screen already hands the machine back.
SET V9XLOOP=1
:LOOP
IF EXIST C:\V9XREMOT\OFF GOTO END
IF EXIST C:\V9XREMOT\RUNJOB.BAT DEL C:\V9XREMOT\RUNJOB.BAT
C:
CD \V9XREMOT
V9XAGNT.EXE
IF ERRORLEVEL 4 GOTO END
IF NOT ERRORLEVEL 3 GOTO END
IF NOT EXIST C:\V9XREMOT\RUNJOB.BAT GOTO LOOP
CALL C:\V9XREMOT\RUNJOB.BAT
GOTO LOOP
:END
SET V9XLOOP=
