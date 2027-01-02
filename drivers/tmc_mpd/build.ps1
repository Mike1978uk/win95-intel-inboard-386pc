<#
    build.ps1 - compile and link TMCX.MPD. Same tools as drivers/t130b_mpd/build.ps1: MSYS2 gcc with
    -mrtd (stdcall by default, as miniports expect) and the Win95 DDK's LINK and SCSIPORT.LIB.
#>
param( [string] $DdkRoot = 'C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk' )
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$out  = Join-Path $here 'build'
$link = Join-Path $DdkRoot 'MSVC20\LINK.EXE'
$gcc  = 'C:\msys64\mingw32\bin\gcc.exe'
foreach ($p in @($link, $gcc)) { if (-not (Test-Path $p)) { throw "missing: $p" } }
New-Item -ItemType Directory -Force $out | Out-Null
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
$obj = Join-Path $out 'tmcx.obj'
& $gcc -c -Os -Wall -Werror -mrtd -march=i386 -mno-sse -ffreestanding -fno-builtin `
    -fno-stack-protector -fno-asynchronous-unwind-tables "-I$(Join-Path $DdkRoot 'BLOCK\INC')" -o $obj (Join-Path $here 'src\tmcx.c')
if ($LASTEXITCODE -ne 0) { throw "gcc failed (exit $LASTEXITCODE)" }
$mpd = Join-Path $out 'TMCX.MPD'
& $link -machine:i386 -align:0x200 -subsystem:native -base:0x10000 '-entry:DriverEntry@8' `
    "-out:$mpd" "-map:$(Join-Path $out 'TMCX.MAP')" $obj (Join-Path $DdkRoot 'BLOCK\LIB\scsiport.lib')
if ($LASTEXITCODE -ne 0) { throw "LINK failed (exit $LASTEXITCODE)" }
& (Join-Path $here '..\version_res.ps1') -Driver $mpd -Version 6 -Text 'Future Domain TMC-8xx and Seagate ST01/ST02 SCSI'
# What Windows 95's SCSIPORT.PDR exports; the linker accepts names it does not.
$ok = 'CompleteRequest ConvertUlongToPhysicalAddress ConvertPhysicalAddressToUlong FreeDeviceBase GetDeviceBase ValidateRange GetLogicalUnit GetPhysicalAddress GetUncachedExtension GetVirtualAddress Initialize LogError MoveMemory Notification GetSrb ReadPortUchar ReadPortUshort ReadPortUlong StallExecution WritePortUchar WritePortUshort WritePortUlong ReadPortBufferUchar WritePortBufferUchar ReadPortBufferUshort WritePortBufferUshort ReadPortBufferUlong WritePortBufferUlong ReadRegisterBufferUchar WriteRegisterBufferUchar ReadRegisterUchar WriteRegisterUchar IoMapTransfer FlushDma GetBusData SetBusDataByOffset'.Split(' ')
$bad = [regex]::Matches([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($mpd)), 'ScsiPort(\w+)') | ForEach-Object { $_.Groups[1].Value } | Where-Object { $_ -notin $ok }
if ($bad) { Remove-Item $mpd; throw "Windows 95 does not export: ScsiPort$($bad -join ', ScsiPort')" }
Write-Host ("TMCX.MPD {0} bytes, md5 {1}" -f (Get-Item $mpd).Length, (Get-FileHash $mpd -Algorithm MD5).Hash.ToLower())
