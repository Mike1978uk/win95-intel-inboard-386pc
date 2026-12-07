# Builds TIMESYNC.EXE with MSYS2 mingw32 gcc, no C runtime (Windows 95 has no MSVCRT.DLL).
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
& gcc.exe -Os -s -Wall -Werror -march=i386 -mno-sse -ffreestanding -fno-builtin `
    -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-asynchronous-unwind-tables `
    -nostdlib -o TIMESYNC.EXE timesync.c `
    '-Wl,--entry=_entry,--subsystem,windows:4.0,--major-os-version,4,--minor-os-version,0,--file-alignment,512,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section' `
    -lkernel32 -luser32 -lwsock32 -lgcc
if ($LASTEXITCODE -ne 0) { throw "gcc failed ($LASTEXITCODE)" }
Write-Host ("TIMESYNC.EXE {0} B md5 {1}" -f (Get-Item TIMESYNC.EXE).Length, (Get-FileHash TIMESYNC.EXE -Algorithm MD5).Hash)
