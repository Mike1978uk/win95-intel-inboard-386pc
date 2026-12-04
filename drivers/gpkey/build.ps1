# Builds GPKEY.VXD with the Windows 95 DDK's MASM 6.11c and LINK (not in this repo).
$DDK = "C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk"
$env:INCLUDE = "$DDK\INC32;$DDK\INC16"
Set-Location $PSScriptRoot
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -FoGPKEY.obj GPKEY.ASM
if ($LASTEXITCODE -ne 0) { exit 1 }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /OUT:GPKEY.VXD /DEF:GPKEY.DEF GPKEY.obj
if (-not (Test-Path GPKEY.VXD)) { exit 1 }
Remove-Item GPKEY.obj, GPKEY.exp, GPKEY.lib -ErrorAction SilentlyContinue
