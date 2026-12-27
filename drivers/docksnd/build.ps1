# Build DOCKSND.DRV, a 16-bit Windows wave driver, with Open Watcom; imports from the Windows 95
# DDK's MMSYSTEM.LIB (DriverCallback, mmTask*).
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$ddk = 'C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk'
$env:INCLUDE = "$ddk\MMEDIA\INC;$ddk\INC16;$env:WATCOM\h;$env:WATCOM\h\win"
$ddklib = "$ddk\LIB\MMSYSTEM.LIB"
$here = $PSScriptRoot
$out = Join-Path $here 'build'
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $here
try {
    # small model, DS != SS (a DLL runs on its caller's stack), Windows prologs
    foreach ($c in 'docksnd', 'mixer') {
        wcc -q -bt=windows -bd -zu -zW -ms -s -ox -w4 -wcd=303 -wcd=200 -wcd=1177 -we -dWINVER=0x0400 "-fo=$out\$c.obj" "$c.c"
        if ($LASTEXITCODE) { throw "wcc failed on ${c}: $LASTEXITCODE" }
    }
    $lnk = @"
system windows_dll
name $out\DOCKSND.DRV
file $out\docksnd.obj
file $out\mixer.obj
library $ddklib
option modname=DOCKSND
option description 'wave:BlueSCSI dock sound'
option quiet
segment type code fixed
segment type data fixed
export WEP.1 resident
export DriverProc.2 resident
export wodMessage.3 resident
export mxdMessage.4 resident
"@
    Set-Content -Path "$out\docksnd.lnk" -Value $lnk -Encoding ascii
    wlink "@$out\docksnd.lnk"
    if ($LASTEXITCODE) { throw "wlink failed: $LASTEXITCODE" }
} finally { Pop-Location }
$f = Get-Item "$out\DOCKSND.DRV"
'{0}  {1} bytes  md5 {2}' -f $f.Name, $f.Length, (Get-FileHash $f.FullName -Algorithm MD5).Hash.ToLower()
