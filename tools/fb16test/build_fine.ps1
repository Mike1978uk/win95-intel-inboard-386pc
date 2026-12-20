# Builds M8FINE.EXE with Open Watcom and M8FINE.VXD with the Windows 95 DDK's MASM 6.11c and LINK.
param(
  [string]$Watcom = 'C:\Users\lycet\tools\openwatcom',
  [string]$DDK = 'C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk'
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$env:WATCOM = $Watcom
$env:PATH = "$Watcom\binnt64;$Watcom\binnt;$env:PATH"
$env:INCLUDE = "$Watcom\h;$Watcom\h\nt"
& wcl386 -q -bt=nt '-l=nt_win' -ox '-fe=M8FINE.EXE' M8FINE.C
if ($LASTEXITCODE -ne 0) { throw "wcl386 failed ($LASTEXITCODE)" }
Remove-Item M8FINE.obj -ErrorAction SilentlyContinue

$env:INCLUDE = "$DDK\INC32;$DDK\INC16"
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -FoM8FINEV.obj M8FINEV.ASM
if ($LASTEXITCODE -ne 0) { throw "ML failed ($LASTEXITCODE)" }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /OUT:M8FINE.VXD /DEF:M8FINEV.DEF M8FINEV.obj
if ($LASTEXITCODE -ne 0) { throw "LINK failed ($LASTEXITCODE)" }
Remove-Item M8FINEV.obj, M8FINE.exp, M8FINE.lib -ErrorAction SilentlyContinue

Get-FileHash M8FINE.EXE, M8FINE.VXD -Algorithm MD5 | ForEach-Object { "$($_.Hash)  $(Split-Path $_.Path -Leaf)" }
