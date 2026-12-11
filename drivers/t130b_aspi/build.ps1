# Build T130ASPI.SYS with Open Watcom (wasm + wlink, raw binary from offset 0).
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
    wasm -q -0 "-fo=$out\ASPITST.OBJ" ASPITST.ASM
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format dos com file "$out\ASPITST.OBJ" name "$out\ASPITST.COM"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
} finally { Pop-Location }
foreach ($n in 'T130ASPI.SYS', 'ASPITST.COM') {
    $f = Get-Item "$out\$n"
    '{0}  {1} bytes  md5 {2}' -f $f.Name, $f.Length, (Get-FileHash $f.FullName -Algorithm MD5).Hash.ToLower()
}
