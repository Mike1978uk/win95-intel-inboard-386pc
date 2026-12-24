# Builds TBGET.EXE (Windows 95) and TBGETD.EXE (DOS, 8088 and up) from TBGET.C with Open Watcom.
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
Push-Location $PSScriptRoot
try {
    $env:INCLUDE = "$env:WATCOM\h;$env:WATCOM\h\nt"
    wcl386 -q -bt=nt -l=nt -os -s -w4 "-fe=TBGET.EXE" TBGET.C
    if ($LASTEXITCODE) { throw "TBGET.EXE: $LASTEXITCODE" }
    $env:INCLUDE = "$env:WATCOM\h"
    # Large model: the ASPI manager takes far pointers. -s: no stack probe.
    wcl -q -bt=dos -l=dos -ml -0 -os -s -w4 -k4096 "-fe=TBGETD.EXE" TBGET.C
    if ($LASTEXITCODE) { throw "TBGETD.EXE: $LASTEXITCODE" }
} finally { Remove-Item *.obj, *.o -ErrorAction SilentlyContinue; Pop-Location }
Get-ChildItem $PSScriptRoot -Filter *.EXE | ForEach-Object { '{0} {1} B md5 {2}' -f $_.Name, $_.Length, (Get-FileHash $_.FullName -Algorithm MD5).Hash.ToLower() }
