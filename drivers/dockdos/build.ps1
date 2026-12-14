# Build DOCKDOS.COM and DOCKWAV.COM with Open Watcom (wasm + wlink).
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$here = $PSScriptRoot
$out = Join-Path $here 'build'
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $here
try {
    wasm -q -0 "-fo=$out\DOCKDOS.OBJ" DOCKDOS.ASM
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format dos com file "$out\DOCKDOS.OBJ" name "$out\DOCKDOS.COM"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
    wasm -q -0 "-fo=$out\DOCKWAV.OBJ" DOCKWAV.ASM
    if ($LASTEXITCODE) { throw "wasm failed: $LASTEXITCODE" }
    wlink op q format dos com file "$out\DOCKWAV.OBJ" name "$out\DOCKWAV.COM"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
} finally { Pop-Location }
foreach ($f in Get-Item "$out\DOCKDOS.COM", "$out\DOCKWAV.COM") {
    '{0}  {1} bytes  md5 {2}' -f $f.Name, $f.Length, (Get-FileHash $f.FullName -Algorithm MD5).Hash.ToLower()
}
