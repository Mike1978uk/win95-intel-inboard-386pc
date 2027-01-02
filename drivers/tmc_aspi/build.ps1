# Build TMCASPI.SYS (wasm + wlink, raw binary from offset 0) and TMCTEST.EXE with Open Watcom.
# -Lose n: a test build that loses a byte in one piece of data of n, to see the driver read again. Never publish it.
param( [int] $Lose = 0 )
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:INCLUDE = "$env:WATCOM\h"
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$here = $PSScriptRoot
$out = Join-Path $here $(if ($Lose) { 'build_lose' } else { 'build' })
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $out
try {
    $d = @(); if ($Lose) { $d += "-dLOSE=$Lose" }
    wasm -q -0 @d "-fo=TMCASPI.OBJ" "$here\TMCASPI.ASM"
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format raw bin op offset=0 file TMCASPI.OBJ name TMCASPI.SYS
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
    wcl -q -bt=dos -mc -0 -ox -wx -we "-fe=TMCTEST.EXE" "$here\TMCTEST.C"
    if ($LASTEXITCODE) { throw "wcl failed: $LASTEXITCODE" }
} finally { Pop-Location }
foreach ($n in 'TMCASPI.SYS', 'TMCTEST.EXE') { '{0}  {1} bytes' -f $n, (Get-Item "$out\$n").Length }
