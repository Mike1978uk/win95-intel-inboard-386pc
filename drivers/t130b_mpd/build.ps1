<#
    build.ps1 - compile and link T130X.MPD, our T130B miniport (#61).
    C compiled by MSYS2 mingw32 gcc, linked by the Win95 DDK's own LINK against SCSIPORT.LIB,
    with the link line XTIDEMP.MPD uses. -mrtd makes stdcall the default, as Microsoft's /Gz
    did for miniports; src/port.h gives each import its decorated name.
    Prints the commit and whether the tree was clean: a binary that cannot be traced to a
    commit is not evidence (technique 89).
#>
param(
    [string] $DdkRoot = 'C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk',
    # Per-site polling counters, read by DNTEST t130w.
    [switch] $Waits,
    # Watch the phase-mismatch latch after the CDB on this SCSI ID (-1 off). Needs -Waits.
    [int] $Probe = -1,
    # Hold the bus for this SCSI ID and resume on IRQ 3 (-1 off). Needs -Waits, not with -Probe.
    [int] $Hold = -1,
    # Scatter/gather through SCSIPORT's buffer calls: disk requests up to 64 KB, not 4 KB.
    [switch] $SpcSg,
    # Longest disk request in KB, a multiple of 4 (64 at most). Shorter ones let the network in sooner.
    [int] $MaxKB = 64,
    # Send long disk requests in pieces of this many KB while the network is in use (0 off).
    [int] $Cut = 0,
    # Cut without waiting for network traffic. The published T130X.MPD is built with this.
    [switch] $CutAlways,
    # Test only: cut on every target, for a bed that cannot put a disk and the network adapter on one ID.
    [switch] $CutAny,
    # N53CX.MPD: the cards with the same chip in a memory window, polled.
    [switch] $Mem,
    # A test build goes in its own folder so it is never mistaken for the one that ships.
    [string] $OutDir = 'build'
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$src  = Join-Path $here 'src'
$out  = Join-Path $here $OutDir
$defs = @()
$name = if ($Mem) { 'N53CX' } else { 'T130X' }
if ($Waits) { $defs += '-DT130_WAITS' }
if ($Hold -ge 0) { if (-not $Waits -or $Probe -ge 0) { throw '-Hold needs -Waits and no -Probe' }; $defs += "-DT130_HOLD=$Hold" }
if ($Probe -ge 0) { if (-not $Waits) { throw '-Probe needs -Waits' }; $defs += "-DT130_PROBE=$Probe" }
if ($SpcSg) { $defs += '-DT130_SPC_SG' }
if ($MaxKB -lt 4 -or $MaxKB -gt 64 -or $MaxKB % 4) { throw '-MaxKB is 4 to 64, a multiple of 4' }
$defs += "-DT130_MAX_KB=$MaxKB"
if ($Cut) { $defs += "-DT130_CUT=$Cut" }
if ($CutAlways) { if (-not $Cut) { throw '-CutAlways needs -Cut' }; $defs += '-DT130_CUT_ALWAYS' }
if ($Mem) { if ($Waits) { throw '-Mem has no -Waits' }; $defs += '-DT130_MEM' }
if ($CutAny) { if (-not $Cut) { throw '-CutAny needs -Cut' }; $defs += '-DT130_CUT_ANY' }
$inc  = Join-Path $DdkRoot 'BLOCK\INC'
$lib  = Join-Path $DdkRoot 'BLOCK\LIB'
$link = Join-Path $DdkRoot 'MSVC20\LINK.EXE'
$gcc  = 'C:\msys64\mingw32\bin\gcc.exe'
foreach ($p in @($inc, $lib, $link, $gcc)) { if (-not (Test-Path $p)) { throw "missing: $p" } }
New-Item -ItemType Directory -Force $out | Out-Null
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"

$obj = Join-Path $out 't130x.obj'
& $gcc -c -Os -Wall -Werror -mrtd -march=i386 -mno-sse -ffreestanding -fno-builtin `
    -fno-stack-protector -fno-asynchronous-unwind-tables @defs "-I$inc" -o $obj (Join-Path $src 't130x.c')
if ($LASTEXITCODE -ne 0) { throw "gcc failed (exit $LASTEXITCODE)" }

$mpd = Join-Path $out "$name.MPD"
$number, $text = if ($Mem) { 4, '53C400 SCSI: Rancho RT1000B, Longshine LCS-6821N, Corel LS2000' } else { 11, 'Trantor T130B SCSI' }
& $link -machine:i386 -align:0x200 -subsystem:native -base:0x10000 '-entry:DriverEntry@8' `
    "-out:$mpd" "-map:$(Join-Path $out "$name.MAP")" $obj (Join-Path $lib 'scsiport.lib')
if ($LASTEXITCODE -ne 0) { throw "LINK failed (exit $LASTEXITCODE)" }
& (Join-Path $here '..\version_res.ps1') -Driver $mpd -Version $number -Text $text

# What Windows 95's SCSIPORT.PDR exports; the linker accepts names it does not.
$ok = 'CompleteRequest ConvertUlongToPhysicalAddress ConvertPhysicalAddressToUlong FreeDeviceBase GetDeviceBase ValidateRange GetLogicalUnit GetPhysicalAddress GetUncachedExtension GetVirtualAddress Initialize LogError MoveMemory Notification GetSrb ReadPortUchar ReadPortUshort ReadPortUlong StallExecution WritePortUchar WritePortUshort WritePortUlong ReadPortBufferUchar WritePortBufferUchar ReadPortBufferUshort WritePortBufferUshort ReadPortBufferUlong WritePortBufferUlong ReadRegisterBufferUchar WriteRegisterBufferUchar ReadRegisterUchar WriteRegisterUchar IoMapTransfer FlushDma GetBusData SetBusDataByOffset'.Split(' ')
$bad = [regex]::Matches([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($mpd)), 'ScsiPort(\w+)') | ForEach-Object { $_.Groups[1].Value } | Where-Object { $_ -notin $ok }
if ($bad) { Remove-Item $mpd; throw "Windows 95 does not export: ScsiPort$($bad -join ', ScsiPort')" }

$head  = git -C $here rev-parse --short HEAD
$dirty = if (git -C $here status --porcelain -- .) { 'DIRTY' } else { 'clean' }
$md5   = (Get-FileHash $mpd -Algorithm MD5).Hash
Write-Host ("$name.MPD {0} B md5 {1}  tree {2} {3}  {4}" -f (Get-Item $mpd).Length, $md5, $head, $dirty, ($defs -join ' '))
Add-Content (Join-Path $here 'build_ledger.tsv') ("{0}`t{1}`t{2}`t{3}`t{4}" -f (Get-Date -Format s), $head, $dirty, $md5, ($defs -join ' '))
