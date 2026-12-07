# Builds DAYNAIOS.VXD with the Windows 95 DDK's MASM 6.11c and LINK, and DNTEST.EXE with
# MSYS2 mingw32 gcc. Prints the commit and whether the tree was clean (technique 89).
$DDK = "C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk"
$env:INCLUDE = "$DDK\INC32;$DDK\BLOCK\INC;$DDK\INC16"
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -FoDAYNAIOS.obj DAYNAIOS.ASM
if ($LASTEXITCODE -ne 0) { throw "ML failed ($LASTEXITCODE)" }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /OUT:DAYNAIOS.VXD /DEF:DAYNAIOS.DEF DAYNAIOS.obj
if ($LASTEXITCODE -ne 0) { throw "LINK failed ($LASTEXITCODE)" }
Remove-Item DAYNAIOS.obj, DAYNAIOS.exp, DAYNAIOS.lib -ErrorAction SilentlyContinue

$env:INCLUDE = "$DDK\INC32;$DDK\NET\INC;$DDK\BLOCK\INC;$DDK\INC16"
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -DNDIS_STDCALL -DCHICAGO -FoDAYNANET.obj DAYNANET.ASM
if ($LASTEXITCODE -ne 0) { throw "ML failed ($LASTEXITCODE)" }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /OUT:DAYNANET.VXD /DEF:DAYNANET.DEF DAYNANET.obj
if ($LASTEXITCODE -ne 0) { throw "LINK failed ($LASTEXITCODE)" }
Remove-Item DAYNANET.obj, DAYNANET.exp, DAYNANET.lib -ErrorAction SilentlyContinue

$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
& gcc.exe -Os -s -Wall -Werror -march=i386 -mno-sse -ffreestanding -fno-builtin `
    -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-asynchronous-unwind-tables `
    -nostdlib -o DNTEST.EXE dntest.c `
    '-Wl,--entry=_entry,--subsystem,console:4.0,--major-os-version,4,--minor-os-version,0,--file-alignment,512,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section' `
    -lkernel32 -luser32 -lgcc
if ($LASTEXITCODE -ne 0) { throw "gcc failed ($LASTEXITCODE)" }
& gcc.exe -Os -s -Wall -Werror -march=i386 -mno-sse -ffreestanding -fno-builtin `
    -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-asynchronous-unwind-tables `
    -nostdlib -o DNTRAY.EXE dntray.c `
    '-Wl,--entry=_entry,--subsystem,windows:4.0,--major-os-version,4,--minor-os-version,0,--file-alignment,512,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section' `
    -lkernel32 -luser32 -lshell32 -lgdi32 -ladvapi32 -lgcc
if ($LASTEXITCODE -ne 0) { throw "gcc failed ($LASTEXITCODE)" }

$head  = git rev-parse --short HEAD
$dirty = if (git status --porcelain -- .) { 'DIRTY' } else { 'clean' }
foreach ($f in 'DAYNAIOS.VXD', 'DAYNANET.VXD', 'DNTEST.EXE', 'DNTRAY.EXE') {
    Write-Host ("{0} {1} B md5 {2}  tree {3} {4}" -f $f, (Get-Item $f).Length, (Get-FileHash $f -Algorithm MD5).Hash, $head, $dirty)
}
