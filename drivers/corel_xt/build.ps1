# Builds CORELXT.EXE (Open Watcom, 8088 code).
if (-not $env:WATCOM) { $env:WATCOM = "$env:USERPROFILE\tools\openwatcom"; $env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH" }
$env:INCLUDE = "$env:WATCOM\h"
$out = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $out
wcl -q -bt=dos -ms -0 -os -wx -we "-fe=CORELXT.EXE" ..\CORELXT.C
$bad = $LASTEXITCODE; Pop-Location
if ($bad) { throw "wcl failed: $bad" }
$f = Get-Item "$out\CORELXT.EXE"
'{0}  {1} bytes  md5 {2}' -f $f.Name, $f.Length, (Get-FileHash $f.FullName -Algorithm MD5).Hash.ToLower()
