# Build TICKTEST.EXE with Open Watcom.
$ErrorActionPreference = 'Stop'
$env:WATCOM = 'C:\Users\lycet\tools\openwatcom'
$env:INCLUDE = "$env:WATCOM\h"
$env:PATH = "$env:WATCOM\binnt64;$env:WATCOM\binnt;$env:PATH"
Push-Location $PSScriptRoot
try {
    wcl -q -bt=dos -ms -0 -ox -s -wx "-fe=TICKTEST.EXE" TICKTEST.C
    if ($LASTEXITCODE) { throw "wcl failed: $LASTEXITCODE" }
    Remove-Item TICKTEST.obj
} finally { Pop-Location }
'{0} bytes' -f (Get-Item "$PSScriptRoot\TICKTEST.EXE").Length
