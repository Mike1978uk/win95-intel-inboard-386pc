# Build SELCHK.EXE (16-bit Windows) with Open Watcom.
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
$env:INCLUDE = "$env:WATCOM\h;$env:WATCOM\h\win"
Push-Location $PSScriptRoot
try {
    wcl -q -bt=windows -l=windows -ml -zW -3 -os -s -w4 '-fe=SELCHK.EXE' SELCHK.C toolhelp.lib
    if ($LASTEXITCODE) { throw 'build failed' }
    Remove-Item *.obj, *.err -EA 0
} finally { Pop-Location }
Get-Item "$PSScriptRoot\SELCHK.EXE"
