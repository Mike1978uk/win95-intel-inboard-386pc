# Builds UDTEST.EXE and UWTEST.EXE (MSYS2 mingw32 gcc) and USBDRV.VXD: C through the same gcc, the device
# block through the Windows 95 DDK's MASM, both joined by the DDK's LINK. LINK places
# sections by name, so gcc's are renamed to the locked segments in USBDRV.DEF.
param([switch]$Fake, [switch]$Trace)     # -Trace: logs requests for UDTEST trace. -Fake: the driver answers from fake.c, for the emulator; never publish it
$DDK = "C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk"
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
$cc = '-Os', '-Wall', '-Wextra', '-Wno-missing-field-initializers', '-Werror', '-march=i386', '-mno-sse', '-ffreestanding', '-fno-builtin',
      '-fno-tree-loop-distribute-patterns', '-fno-stack-protector', '-fno-asynchronous-unwind-tables'

foreach ($p in 'udtest', 'uwtest') {
    & gcc.exe @cc -s -nostdlib -o "$($p.ToUpper()).EXE" "$p.c" `
        '-Wl,--entry=_entry,--subsystem,windows:4.0,--major-os-version,4,--minor-os-version,0,--file-alignment,512,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section' `
        -lkernel32 -luser32 -lshell32 -lgcc
    if ($LASTEXITCODE -ne 0) { throw "gcc failed ($LASTEXITCODE)" }
}

if ($Fake) { $cc += '-DFAKE', '-Wno-unused' }
if ($Fake -or $Trace) { $cc += '-DTRACE' }
& gcc.exe @cc -mpreferred-stack-boundary=2 -fno-common -fno-zero-initialized-in-bss -fno-toplevel-reorder -c -o usbdrv.o usbdrv.c
if ($LASTEXITCODE -ne 0) { throw "gcc failed ($LASTEXITCODE)" }
& objcopy.exe --strip-debug --remove-section .comment --remove-section '.rdata$zzz' `
    --rename-section .text=_LTEXT --rename-section .data=_LDATA2 --rename-section .rdata=_LDATA3 usbdrv.o usbdrv.obj
if ($LASTEXITCODE -ne 0) { throw "objcopy failed ($LASTEXITCODE)" }
# USBDRV.DEF has no segment for .bss, so every static must have an initialiser.
if (& objdump.exe -h usbdrv.obj | Select-String '\.bss +(?!00000000)[0-9a-f]{8}') { throw 'uninitialised data in usbdrv.c' }
$env:INCLUDE = "$DDK\INC32;$DDK\BLOCK\INC"
& "$DDK\MASM611C\ML.EXE" -coff -DBLD_COFF -DIS_32 -nologo -W2 -c -Cx -DMASM6 -DDEBLEVEL=0 -FoUSBDRVA.obj USBDRV.ASM
if ($LASTEXITCODE -ne 0) { throw "ML failed ($LASTEXITCODE)" }
& "$DDK\MSVC20\LINK.EXE" /VXD /NOD /MAP:USBDRV.MAP /OUT:USBDRV.VXD /DEF:USBDRV.DEF USBDRVA.obj usbdrv.obj
if ($LASTEXITCODE -ne 0) { throw "LINK failed ($LASTEXITCODE)" }
Remove-Item USBDRVA.obj, usbdrv.obj, usbdrv.o, USBDRV.exp, USBDRV.lib -ErrorAction SilentlyContinue

$head  = git rev-parse --short HEAD
$dirty = if (git status --porcelain -- .) { 'DIRTY' } else { 'clean' }
foreach ($f in 'USBDRV.VXD', 'UDTEST.EXE', 'UWTEST.EXE') {
    Write-Host ("{0} {1} B md5 {2}  tree {3} {4}" -f $f, (Get-Item $f).Length, (Get-FileHash $f -Algorithm MD5).Hash, $head, $dirty)
}
