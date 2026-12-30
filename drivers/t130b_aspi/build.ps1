# Build T130ASPI.SYS, and from the same source N53CASPI.SYS, with Open Watcom (wasm + wlink, raw binary from offset 0).
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$here = $PSScriptRoot
$out = Join-Path $here 'build'
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $here
try {
    wasm -q -0 "-fo=$out\T130ASPI.OBJ" T130ASPI.ASM
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format raw bin op offset=0 file "$out\T130ASPI.OBJ" name "$out\T130ASPI.SYS"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
    wasm -q -0 -dMEMIO=1 "-fo=$out\N53CASPI.OBJ" T130ASPI.ASM
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format raw bin op offset=0 file "$out\N53CASPI.OBJ" name "$out\N53CASPI.SYS"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
    $env:INCLUDE = "$env:WATCOM\h"
    Push-Location $out
    wcl -q -bt=dos -mc -0 -ox -wx -we -dN53C "-fe=N53CTEST.EXE" ..\..\wd33_aspi\WD33TEST.C
    $bad = $LASTEXITCODE; Pop-Location
    if ($bad) { throw "wcl failed: $bad" }
    wasm -q -0 "-fo=$out\ASPITST.OBJ" ASPITST.ASM
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format dos com file "$out\ASPITST.OBJ" name "$out\ASPITST.COM"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
} finally { Pop-Location }
foreach ($n in 'T130ASPI.SYS', 'N53CASPI.SYS', 'N53CTEST.EXE', 'ASPITST.COM') {
    $f = Get-Item "$out\$n"
    '{0}  {1} bytes  md5 {2}' -f $f.Name, $f.Length, (Get-FileHash $f.FullName -Algorithm MD5).Hash.ToLower()
}
