# Builds ASPIHOLD.EXE (Windows 95) with Open Watcom.
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"; $env:INCLUDE = "$env:WATCOM\h;$env:WATCOM\h\nt"
Push-Location $PSScriptRoot
try { wcl386 -q -bt=nt -l=nt -os -s -w4 "-fe=ASPIHOLD.EXE" ASPIHOLD.C; if ($LASTEXITCODE) { throw "build: $LASTEXITCODE" } }
finally { Remove-Item *.obj -ErrorAction SilentlyContinue; Pop-Location }
