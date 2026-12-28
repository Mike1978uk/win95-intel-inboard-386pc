# Builds ST01MAKE.EXE with Open Watcom.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:WATCOM = 'C:\WATCOM'; $env:INCLUDE = 'C:\WATCOM\h'; $env:PATH = "C:\WATCOM\binnt;$env:PATH"
& wcl.exe '-q' '-bt=dos' '-ms' '-0' '-os' '-wx' '-fe=ST01MAKE.EXE' 'ST01MAKE.C'
if ($LASTEXITCODE -ne 0) { throw 'build failed' }
Remove-Item ST01MAKE.OBJ -ErrorAction SilentlyContinue
"ST01MAKE.EXE  $((Get-Item ST01MAKE.EXE).Length) bytes"
