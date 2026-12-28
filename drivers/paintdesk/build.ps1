# Builds PAINTDSK.DLL and PAINTDSK.EXE with MSYS2 mingw32 gcc.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
Remove-Item PAINTDSK.DLL, PAINTDSK.EXE, test\*.EXE, test\count\PAINTDSK.DLL -ErrorAction SilentlyContinue
# -march=i386: the 486BL3 has no CMOV. No C runtime: retail Windows 95 has no MSVCRT.DLL.
$c = '-Os', '-s', '-Wall', '-Wextra', '-Werror', '-march=i386', '-mno-sse', '-ffreestanding', '-fno-builtin',
     '-fno-tree-loop-distribute-patterns', '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-nostdlib'
$l = '-Wl,--major-os-version,4,--minor-os-version,0,--file-alignment,512,--section-alignment,4096,--disable-dynamicbase,--disable-nxcompat'
$exe = '-Wl,--entry=_entry,--subsystem,windows:4.0,--disable-reloc-section'
# Its own base address: moving a DLL in memory would give Explorer a private copy of its code.
& gcc.exe @c $l -shared '-Wl,--entry=_entry@12,--subsystem,windows:4.0,--image-base,0x2D400000,--kill-at' -o PAINTDSK.DLL hook.c paint.c -lkernel32 -luser32 -lgdi32 -lgcc
if ($LASTEXITCODE -ne 0) { throw 'DLL failed' }
& gcc.exe @c $l $exe -o PAINTDSK.EXE paintdsk.c -lkernel32 -luser32 -lgcc
if ($LASTEXITCODE -ne 0) { throw 'EXE failed' }

# Test programs, not shipped. test\count\PAINTDSK.DLL is the same painter with counters.
New-Item -ItemType Directory -Force test\count | Out-Null
& gcc.exe @c $l -DPD_COUNT -shared '-Wl,--entry=_entry@12,--subsystem,windows:4.0,--image-base,0x2D400000,--kill-at' -o test\count\PAINTDSK.DLL hook.c paint.c -lkernel32 -luser32 -lgdi32 -lgcc
if ($LASTEXITCODE -ne 0) { throw 'counting DLL failed' }
foreach ($t in 'pdtime', 'pdprof', 'pdcount', 'pdpal', 'pdwall', 'pdpix', 'pdroute') {
  & gcc.exe @c $l $exe -o "test\$($t.ToUpper()).EXE" "test\$t.c" -lkernel32 -luser32 -lgdi32 -ladvapi32 -lgcc
  if ($LASTEXITCODE -ne 0) { throw "$t failed" }
}
Get-ChildItem PAINTDSK.DLL, PAINTDSK.EXE, test\*.EXE, test\count\PAINTDSK.DLL | ForEach-Object { "$((Get-FileHash $_ -Algorithm MD5).Hash.ToLower())  $(Resolve-Path -Relative $_)  $($_.Length)" }
