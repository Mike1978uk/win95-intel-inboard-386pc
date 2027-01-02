# Build WD33ASPI.SYS (wasm + wlink, raw binary from offset 0) and WD33TEST.EXE with Open Watcom.
# -Lose n: a test build that loses a byte in one piece of data of n, to see the driver read again. Never publish it.
param( [int] $Lose = 0 )
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:INCLUDE = "$env:WATCOM\h"
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$here = $PSScriptRoot
$out = Join-Path $here $(if ($Lose) { 'build_lose' } else { 'build' })
New-Item -ItemType Directory -Force $out | Out-Null
Remove-Item "$out\*" -Force       # a failed build must not leave an old driver to be tested
Push-Location $out
try {
    $d = @(); if ($Lose) { $d += "-dLOSE=$Lose" }
    wasm -q -0 @d "-fo=WD33ASPI.OBJ" "$here\WD33ASPI.ASM"
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format raw bin op offset=0 file WD33ASPI.OBJ name WD33ASPI.SYS
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
    wcl -q -bt=dos -mc -0 -ox -wx -we "-fe=WD33TEST.EXE" "$here\WD33TEST.C"
    if ($LASTEXITCODE) { throw "wcl failed: $LASTEXITCODE" }
} finally { Pop-Location }
foreach ($n in 'WD33ASPI.SYS', 'WD33TEST.EXE') { '{0}  {1} bytes' -f $n, (Get-Item "$out\$n").Length }
