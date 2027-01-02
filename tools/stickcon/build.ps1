# Build STICKCON.EXE (Win32 console) and WOAEND.EXE (Win32 window) with Open Watcom.
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$env:INCLUDE = "$env:WATCOM\h;$env:WATCOM\h\nt"
Push-Location $PSScriptRoot
try {
    wcl386 -q -bt=nt -l=nt -3s -os -s -w4 '-fe=STICKCON.EXE' STICKCON.C
    if ($LASTEXITCODE) { throw 'build failed' }
    wcl386 -q -bt=nt -l=nt_win -3s -os -s -w4 "-fe=WOAEND.EXE" WOAEND.C
    if ($LASTEXITCODE) { throw "build failed" }
    Remove-Item *.obj, *.err -EA 0
} finally { Pop-Location }
Get-Item "$PSScriptRoot\*.EXE"
