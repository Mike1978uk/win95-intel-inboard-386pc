# Builds DOSEND.VXD with the Windows 95 DDK (not in this repo) and DOSEND.EXE with MSYS2 mingw32 gcc.
$ErrorActionPreference = 'Stop'
$DDK = "C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk"
$env:INCLUDE = "$DDK\INC32;$DDK\INC16"
Set-Location $PSScriptRoot
Remove-Item DOSEND.VXD, DOSEND.EXE -ErrorAction SilentlyContinue
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -FoDOSEND.obj DOSEND.ASM
if ($LASTEXITCODE -ne 0) { throw 'assembly failed' }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /OUT:DOSEND.VXD /DEF:DOSEND.DEF DOSEND.obj
if (-not (Test-Path DOSEND.VXD)) { throw 'no DOSEND.VXD' }
Remove-Item DOSEND.obj, DOSEND.exp, DOSEND.lib -ErrorAction SilentlyContinue
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
# -march=i386: the 486BL3 has no CMOV
& gcc.exe -Os -s -Wall -Wextra -Werror -march=i386 -mno-sse -ffreestanding -fno-builtin `
    -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-asynchronous-unwind-tables `
    -nostdlib -o DOSEND.EXE dosend.c `
    '-Wl,--entry=_entry,--subsystem,windows:4.0,--major-os-version,4,--minor-os-version,0,--major-image-version,1,--file-alignment,512,--section-alignment,4096,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section' `
    -lkernel32 -luser32 -lgcc
if ($LASTEXITCODE -ne 0) { throw "gcc failed ($LASTEXITCODE)" }
if (-not (Test-Path DOSEND.EXE)) { throw 'no DOSEND.EXE' }
Get-FileHash DOSEND.VXD, DOSEND.EXE -Algorithm MD5 | ForEach-Object { "$($_.Hash.ToLower())  $(Split-Path $_.Path -Leaf)  $((Get-Item $_.Path).Length)" }
