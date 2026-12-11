# Launch one 86Box bed run with the pre-flight checks enforced (inboard-hw-debug technique 131).
# Refuses to launch rather than let Windows raise a dialog on the owner's desktop.
# Stops only the process it started.
#
#   tools\bed_launch.ps1 -Exe <86Box.exe> -VmPath <bed dir> [-Seconds 15] [-Log <file>] [-AllowMouse] [-Scale 3] [-NoFpu]
#
# -Scale sets the window size: 1 = 100%, 2 = 150%, 3 = 200% (default, the owner's request), 4 = 300%.
# -Automation <port> opens 86Box's automation socket on 127.0.0.1 (token in <bed>utomation.token),
# for full-frame pictures at any guest depth: toolsed_shot.ps1.
# -Seconds 0 leaves the VM running and prints its PID. -DryRun checks everything and launches nothing.
# A run left open for the owner (-Seconds 0) needs a Qt build: without Qt there are no menus, so no
# floppy or CD can be changed. -NoMenus accepts a non-Qt build anyway.
# A bed whose Windows has anything in StartUp or a WINSTART.BAT is refused: a fixture left there
# runs on every later boot. -AllowStartup accepts it for the run that planted it.

param(
  [Parameter(Mandatory)] [string]$Exe,
  [Parameter(Mandatory)] [string]$VmPath,
  [int]$Seconds = 0,
  [string]$Log = "",
  [switch]$AllowMouse,
  [ValidateRange(0, 9)] [int]$Scale = 3,
  [switch]$DryRun,
  [switch]$NoMenus,
  [switch]$AllowStartup,
  [switch]$NoFpu,
  [int]$Automation = 0
)
$ErrorActionPreference = 'Stop'
$msys = 'C:\msys64\mingw64\bin'
function Fail($m) { Write-Host "REFUSED: $m"; exit 2 }

$Exe = (Resolve-Path $Exe).Path; $VmPath = (Resolve-Path $VmPath).Path
$exeDir = Split-Path $Exe
$cfg = Join-Path $VmPath '86box.cfg'
if (-not (Test-Path $cfg)) { Fail "no 86box.cfg in $VmPath" }
if (-not $Log) { $Log = Join-Path $VmPath '86box.log' }
# 86Box runs from the bed folder, so a relative -Log would land under it (or nowhere).
$Log = [IO.Path]::GetFullPath([IO.Path]::Combine((Get-Location).Path, $Log))  # one-argument form: a6_regress.sh runs this under Windows PowerShell 5.1
if (-not (Test-Path (Split-Path $Log))) { Fail "log folder missing: $(Split-Path $Log)" }
Write-Host "log   $Log"
# An exe built without AUTOMATION=ON does not know --automation and shows its usage box on
# the owner's desktop instead of starting the bed.
if ($Automation -gt 0 -and -not (Select-String -Path $Exe -SimpleMatch 'automation-token-file' -Quiet)) {
  Fail "-Automation given but $Exe was built without AUTOMATION=ON"
}

# 1. Which binary, built when, from which commit.
$tree = (Resolve-Path (Join-Path $exeDir '..\..')).Path
$head = git -C $tree log -1 --format='%h %ci' 2>$null
Write-Host ("exe   {0}`n      built {1:yyyy-MM-dd HH:mm:ss}, tree HEAD {2}" -f $Exe, (Get-Item $Exe).LastWriteTime, $head)
$headTime = git -C $tree log -1 --format='%ct' 2>$null
if ($headTime -and ([DateTimeOffset]::FromUnixTimeSeconds([int64]$headTime).LocalDateTime -gt (Get-Item $Exe).LastWriteTime)) {
  Write-Host "      WARNING: the exe predates HEAD - this run does not test the newest commit (gate G9)"
}
$cache = Join-Path (Split-Path $exeDir) 'CMakeCache.txt'
if (Test-Path $cache) {
  $flags = @(Select-String $cache -Pattern '^(QT|CMAKE_BUILD_TYPE|ENABLE_\w+_LOG)\b[^=]*=' | ForEach-Object { $_.Line })
  $flags += (Select-String $cache -Pattern '-D(ENABLE_\w+_LOG)=1' -AllMatches | ForEach-Object { $_.Matches } | ForEach-Object { $_.Groups[1].Value + '=1' } | Sort-Object -Unique)
  Write-Host ("      " + ($flags -join '  '))
  if ($Seconds -le 0 -and -not $NoMenus -and ($flags -contains 'QT:BOOL=OFF')) {
    Fail "non-Qt build: no menus for the owner. Use a Qt build (cmake -DQT=ON) or pass -NoMenus"
  }
}

# 2. Every imported DLL must resolve, or Windows shows a system-error dialog.
$objdump = Join-Path $msys 'objdump.exe'
$dlls = & $objdump -p $Exe | Select-String 'DLL Name: (.+)$' | ForEach-Object { $_.Matches[0].Groups[1].Value.Trim() }
$search = @($exeDir, $msys, "$env:WINDIR\System32")
$missing = $dlls | Where-Object { $d = $_; -not ($search | Where-Object { Test-Path (Join-Path $_ $d) }) -and $d -notmatch '^(api-ms-|ext-ms-)' }
if ($missing) { Fail "DLLs not found in $($search -join '; '): $($missing -join ', ')" }

# 2a. msvcrt and UCRT in one exe: stdio crosses runtimes and 86Box dies at start (0xC0000005).
if (($dlls -contains 'msvcrt.dll') -and ($dlls | Where-Object { $_ -match '^api-ms-win-crt-' })) {
  Fail "the exe links both msvcrt and UCRT; rebuild from a clean build dir with MSYSTEM=MINGW64"
}

# 2b. A console-subsystem build opens a cmd window on the owner's desktop, and closing it kills 86Box.
$pe = [IO.File]::ReadAllBytes($Exe)
$subsystem = [BitConverter]::ToUInt16($pe, [BitConverter]::ToInt32($pe, 0x3C) + 24 + 68)
if ($subsystem -ne 2) { Fail "the exe is a console program (PE subsystem $subsystem); relink with -DCMAKE_EXE_LINKER_FLAGS=-mwindows" }

# 3. Config: no mouse, ROMs reachable, every image inside the bed and present.
$ini = Get-Content $cfg
function Get-CfgValue($key) {
  $m = $ini | Select-String "^\s*$key\s*=\s*(\S+)" | Select-Object -First 1
  if ($m) { $m.Matches[0].Groups[1].Value } else { $null }
}
# The 5160's Inboard carries a 387-class FPU on an interposer. Without one, Windows'
# VMCPD reports coprocessor type 0 and DirectX 7 refuses its timer-driven mixer, so
# DirectSound goes silent in the bed while working on the card. -NoFpu is for a
# deliberate no-FPU experiment only.
if ((Get-CfgValue 'machine') -eq 'ibmxt_inboard386' -and (Get-CfgValue 'cpu_family') -eq 'ibm486bl3' -and
    -not $NoFpu -and (Get-CfgValue 'fpu_type') -ne '387') {
  Fail "fpu_type is '$(Get-CfgValue 'fpu_type')', the card has a 387: add 'fpu_type = 387' under [Machine] (or pass -NoFpu)"
}
# An IBM PC/XT BIOS with no diskette drive fails POST silently and restarts after the
# memory count, with no error on screen. An absent key means the 5.25" 360K default.
if ((Get-CfgValue 'machine') -match '^ibm(xt|pc)' -and (Get-CfgValue 'fdd_01_type') -eq 'none') {
  Fail "fdd_01_type = none on an IBM PC/XT: the BIOS restarts after the memory count. Set fdd_01_type = 525_2dd (or 35_2hd on the Inboard)"
}
# The T130B's irq option takes 60 (IRQ 3), 80, A0, E0 or F0 (none); any other value
# wires the card to a wrong line, 00 to the timer.
$t130 = $false
foreach ($line in $ini) {
  if ($line -match '^\s*\[') { $t130 = $line -match '^\s*\[Trantor T130B' }
  elseif ($t130 -and $line -match '^\s*irq\s*=\s*(\S+)' -and $Matches[1] -notin @('60','80','a0','A0','e0','E0','f0','F0')) {
    Fail "[Trantor T130B] irq = $($Matches[1]) is not an option; the card uses IRQ 3: irq = 60"
  }
}
$mouse = Get-CfgValue 'mouse_type'
if (-not $AllowMouse -and $mouse -ne 'none') { Fail "mouse_type = '$mouse'; set it to none (or pass -AllowMouse)" }
$roms = @(@((Join-Path $VmPath 'roms\machines'), (Join-Path $exeDir 'roms\machines')) | Where-Object { Test-Path $_ })
if (-not $roms) { Fail "no roms\machines under the bed or the exe" }
foreach ($m in ($ini | Select-String '^\s*\w+_(fn|image_path)\s*=\s*(.+)$')) {
  $f = $m.Matches[0].Groups[2].Value.Trim()
  if (-not $f) { continue }
  $p = if ([IO.Path]::IsPathRooted($f)) { $f } else { Join-Path $VmPath $f }
  if (-not (Test-Path $p)) { Fail "image not found: $f" }
  $full = (Resolve-Path $p).Path
  if (-not $full.StartsWith($VmPath, 'OrdinalIgnoreCase')) { Fail "image outside the bed: $full" }
}
# A copied bed keeps the original's uuid, and 86Box then stops on a
# "This machine might have been moved or copied" dialog.
$uuid = Get-CfgValue 'uuid'
if ($uuid) {
  $repo = Split-Path $PSScriptRoot
  $twins = Get-ChildItem $repo -Filter 86box.cfg -Recurse -Depth 4 -EA SilentlyContinue |
    Where-Object { $_.FullName -ne $cfg -and (Select-String -Path $_.FullName -Pattern "^\s*uuid\s*=\s*$uuid" -Quiet) }
  if ($twins) { Fail "uuid $uuid is shared with $($twins[0].FullName) - delete the uuid line from a copied bed" }
}
Write-Host "cfg   $cfg (mouse $mouse, roms $($roms[0]))"
# The Mach8 ROM refuses modes above 640x480 when its EEPROM holds no monitor setup, so ATI's
# Windows 95 driver fails; DOS probes and the Win 3.x driver set modes themselves and do not show it.
if ((Get-CfgValue 'gfxcard') -like 'mach8*') {
  $nvr = Join-Path $VmPath 'nvr\mach8.nvr'
  $blank = -not (Test-Path $nvr) -or -not ([IO.File]::ReadAllBytes($nvr) | Where-Object { $_ })
  if ($blank) { Write-Host "      WARNING: Mach8 EEPROM blank - copy roms\video\mach8\eeprom_flexview2x_56hz_800x600.nvr to nvr\mach8.nvr" }
}
$hdd = ($ini | Select-String '^\s*hdd_01_fn\s*=\s*(.+)$' | Select-Object -First 1 | ForEach-Object { $_.Matches[0].Groups[1].Value.Trim() })
if ($hdd -and -not $AllowStartup) {
  $img = if ([IO.Path]::IsPathRooted($hdd)) { $hdd } else { Join-Path $VmPath $hdd }
  $hooks = & python (Join-Path $PSScriptRoot 'bed_startup_hooks.py') $img 2>$null
  if ($LASTEXITCODE -eq 3) { Write-Host "      WARNING: boot hooks not checked - $hooks" }
  if ($LASTEXITCODE -eq 2) { Fail "boot hooks on the bed disk: $($hooks -join ', ') - remove them or pass -AllowStartup" }
}
if ($DryRun) { Write-Host "DRY RUN: all checks passed, nothing launched"; exit 0 }

# 3b. Window size. 86Box rewrites the config on exit, so set it on every launch.
$text = [IO.File]::ReadAllText($cfg)
$nl = if ($text.Contains("`r`n")) { "`r`n" } else { "`n" }
$scaleLine = [regex]'(?m)^scale[ \t]*=[^\r\n]*'
$general = [regex]'\[General\]\r?\n'
if ($scaleLine.IsMatch($text)) {
  $text = $scaleLine.Replace($text, "scale = $Scale", 1)
} elseif ($general.IsMatch($text)) {
  $text = $general.Replace($text, "[General]$nl" + "scale = $Scale$nl", 1)
} else { Fail "no [General] section in $cfg to hold scale" }
[IO.File]::WriteAllText($cfg, $text, (New-Object Text.UTF8Encoding($true)))
Write-Host "scale $Scale"

# 4. Launch with the MSYS2 runtime on PATH; -P and -L, plus the automation socket when asked (see src/86box.c).
$env:PATH = "$msys;$env:PATH"
if (Test-Path $Log) { Remove-Item $Log }
# Each running bed needs a GDB stub port of its own. Windows lets a second bed listen on a port
# another bed holds, and the release below then reaches the first bed: the second stays paused.
$cfgText = [IO.File]::ReadAllText($cfg)
$gm = [regex]::Match($cfgText, '(?m)^gdbstub_port\s*=\s*(\d+)')
$want = if ($gm.Success) { [int]$gm.Groups[1].Value } else { 12345 }
$held = @(Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue | ForEach-Object { $_.LocalPort })
if ($held -contains $want) {
  $free = 12346..12445 | Where-Object { $held -notcontains $_ } | Select-Object -First 1
  if ($gm.Success) { $cfgText = $cfgText.Remove($gm.Index, $gm.Length).Insert($gm.Index, "gdbstub_port = $free") }
  elseif ($cfgText -match '(?m)^\[General\]\r?$') { $cfgText = $cfgText -replace '(?m)^\[General\]\r?$', "[General]`r`ngdbstub_port = $free" }
  else { $cfgText = "[General]`r`ngdbstub_port = $free`r`n`r`n" + $cfgText }
  $tmp = "$cfg.tmp"
  [IO.File]::WriteAllText($tmp, $cfgText)
  Move-Item -Force $tmp $cfg
  Write-Host "gdb   port $want held by another bed: this bed uses $free"
}
$launchArgs = @('-P', $VmPath, '-L', $Log)
if ($Automation -gt 0) { $launchArgs += @('--automation', "tcp:127.0.0.1:$Automation", '--automation-token-file', (Join-Path $VmPath 'automation.token')) }
$p = Start-Process $Exe -ArgumentList $launchArgs -WorkingDirectory $VmPath -PassThru
Write-Host "pid   $($p.Id)"
# A GDB-stub build starts with the CPU paused (gdbstub_init) and runs once its last client leaves:
# connect and close so the bed boots. An automation client still gets the machine held, as asked.
if ($Automation -le 0 -and (Select-String -Path $Exe -SimpleMatch 'GDB Stub: Listening' -Quiet)) {
  for ($i = 0; $i -lt 40 -and -not ((Test-Path $Log) -and (Select-String -Path $Log -SimpleMatch 'GDB Stub: Listening' -Quiet)); $i++) {
    if ($p.HasExited) { break }
    Start-Sleep -Milliseconds 250
  }
  $m = if (Test-Path $Log) { Select-String -Path $Log -Pattern 'GDB Stub: Listening on port (\d+)' } else { $null }
  if ($m) {
    $gdb = [int]$m.Matches[0].Groups[1].Value
    try { $c = New-Object Net.Sockets.TcpClient('127.0.0.1', $gdb); Start-Sleep -Milliseconds 500; $c.Close(); Write-Host "gdb   stub on $gdb unpaused" }
    catch { Write-Host "WARNING: GDB stub on $gdb not reached - the bed stays paused at a black screen" }
  }
}
if ($Seconds -le 0) { exit 0 }
Start-Sleep $Seconds
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; $p.WaitForExit(5000) | Out-Null }
$n = if (Test-Path $Log) { (Get-Content $Log).Count } else { 0 }
Write-Host "log   $Log ($n lines)"
if ($n -le 20) { Write-Host "NOTE: little past the header - an absent line means nothing without a positive control run" }
