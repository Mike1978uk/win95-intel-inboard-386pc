# Builds DOCKSND.VXD with the Windows 95 DDK's MASM 6.11c and LINK.
$DDK = "C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk"
$env:INCLUDE = "$DDK\INC32;$DDK\BLOCK\INC;$DDK\INC16"
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -Fobuild\DOCKSND.obj DOCKSND.ASM
if ($LASTEXITCODE -ne 0) { throw "ML failed ($LASTEXITCODE)" }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /OUT:build\DOCKSND.VXD /DEF:DOCKSND.DEF build\DOCKSND.obj
if ($LASTEXITCODE -ne 0) { throw "LINK failed ($LASTEXITCODE)" }
Remove-Item build\DOCKSND.obj, build\DOCKSND.exp, build\DOCKSND.lib -ErrorAction SilentlyContinue
$f = 'build\DOCKSND.VXD'
Write-Host ("{0} {1} B md5 {2}" -f $f, (Get-Item $f).Length, (Get-FileHash $f -Algorithm MD5).Hash)
