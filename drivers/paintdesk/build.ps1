# Builds PAINTDSK.EXE with MSYS2 mingw32 gcc. -Test also builds test\HOST.EXE and runs it.
param([switch]$Test)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
# -march=i386: the 486BL3 has no CMOV. No C runtime: retail Windows 95 has no MSVCRT.DLL.
$c = '-Os', '-s', '-Wall', '-Wextra', '-Werror', '-march=i386', '-mno-sse', '-ffreestanding', '-fno-builtin',
     '-fno-tree-loop-distribute-patterns', '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-nostdlib'
$l = '-Wl,--major-os-version,4,--minor-os-version,0,--file-alignment,512,--section-alignment,4096,--disable-dynamicbase,--disable-nxcompat'
$exe = '-Wl,--entry=_entry,--subsystem,windows:4.0,--disable-reloc-section'
& windres.exe -o paintdsk.o paintdsk.rc
if ($LASTEXITCODE -ne 0) { throw 'resources failed' }
& gcc.exe @c $l $exe -o PAINTDSK.EXE paintdsk.c paint.c paintdsk.o -lkernel32 -luser32 -lgdi32 -ladvapi32 -lcomdlg32 -lgcc
if ($LASTEXITCODE -ne 0) { throw 'EXE failed' }
Remove-Item paintdsk.o
foreach ($t in 'pdtime', 'pdpal') {
    & gcc.exe @c $l $exe -o "test\$($t.ToUpper()).EXE" "test\$t.c" -lkernel32 -luser32 -lgdi32 -ladvapi32 -lgcc
    if ($LASTEXITCODE -ne 0) { throw "$t failed" }
}
if ($Test) {
    & gcc.exe -O2 -Wall -Wextra -o test\HOST.EXE test\host.c paint.c -lgdi32 -luser32
    if ($LASTEXITCODE -ne 0) { throw 'HOST failed' }
    & test\HOST.EXE $env:TEMP | Select-Object -Last 1
}
Get-ChildItem PAINTDSK.EXE | ForEach-Object { "$((Get-FileHash $_ -Algorithm MD5).Hash.ToLower())  $($_.Name)  $($_.Length)" }
