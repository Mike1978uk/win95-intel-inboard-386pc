# Flash the 5160's BlueSCSI from Windows: send the image, have the BlueSCSI check it (TBGET -flash),
# restart the BlueSCSI so its bootloader flashes it, then check its log for the image's FW Version.
#   pwsh tools\bluescsi\card_flash.ps1 C:\bs\P2H21_snd2.bin
# -Plain is for running firmware from before patch 0088, which cannot check: 512-byte blocks under the
# bootloader's name, then read back and compared here. Slower by minutes.
# The BlueSCSI's devices, the agent's own network among them, leave the bus for about 15-30 s
# during the restart; the script waits for the agent to answer again.
param([Parameter(Mandatory)][string]$Image,
      [string]$Pattern = 'FW Version|Firmware update|attached|Serial|CH340|Sound|Parallel|Wired|failed|timeout',
      [string]$WindowsHost = '192.168.68.71', [switch]$Plain)
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$sdName = 'BlueSCSI_Pico_2_DaynaPORT_o.bin'     # TBGET keeps 31 characters of a name: this is 31
# A put has stopped part-way while TBGET exited 0, so the copy on the SD card is checked by size and
# by read-back, never by exit code alone.
function Invoke-Tb([string]$a, [int]$t = 900) {
    $r = & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 exec -Application 'C:\TBGET.EXE' -Arguments $a -TimeoutSeconds $t -Json | ConvertFrom-Json
    # Just after the BlueSCSI restarts, the agent's network can drop one call: no result at all
    if ($null -eq $r -or $null -eq $r.ExitCode) {
        Start-Sleep 10
        $r = & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 exec -Application 'C:\TBGET.EXE' -Arguments $a -TimeoutSeconds $t -Json | ConvertFrom-Json
    }
    if ($r.ExitCode -ne 0) { throw "TBGET $a failed: exit $($r.ExitCode) $($r.Stdout)" }
    $r.Stdout
}
function Get-Staged { ([regex]"(?m)^\s*(\d+) file\s+(\d+) $([regex]::Escape($sdName))").Match((Invoke-Tb '1 5' 120)) }
# A partial image on the SD card would be flashed at the next power-up: never leave one there.
function Remove-Staged([string]$why) { Invoke-Tb "1 5 -del $sdName" 120 | Out-Null; throw "$why; the staged file was deleted" }

$want = [regex]::Match([IO.File]::ReadAllText($Image, [Text.Encoding]::ASCII), '\d{4}\.\d\d\.\d\d-\w+ \w{3} [ \d]\d \d{4} \d\d:\d\d:\d\d( build \w+)?').Value
if (-not $want) { throw "no FW Version string in $Image" }
$len = (Get-Item $Image).Length
"image: $Image, $len bytes, FW Version $want"
if ((Invoke-Tb '1 5' 120) -match 'BlueSCSI_\S*\.bin') { throw 'a firmware file is already on the SD card: look at it first' }

# 1. Stage. 5160-side names from the image's md5 (8.3, in C:\WINDOWS\TEMP, not the crowded root).
$tag = (Get-FileHash $Image -Algorithm MD5).Hash.Substring(0, 6)
$fw = "C:\WINDOWS\TEMP\FW$tag.BIN"; $back = "C:\WINDOWS\TEMP\FB$tag.BIN"
$p = & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 put -Source $Image -Destination $fw -Json | ConvertFrom-Json
if (-not $p.Success -or $p.Bytes -ne $len) { throw "upload of $Image to $fw failed" }
$t0 = Get-Date
if (-not $Plain) {
    (Invoke-Tb "1 5 -flash $fw" 300).Trim() + " ($([int]((Get-Date) - $t0).TotalSeconds) s)"
}
else {
# A put has sent too few blocks while reporting success, each time straight after the upload
# above: the SD copy is checked, and a short one is deleted and sent once more.
$blocks = [math]::Ceiling($len / 512)
for ($try = 1; ; $try++) {
    $t0 = Get-Date
    $out = (Invoke-Tb "1 5 -put $fw $sdName").Trim()
    $s = [int]((Get-Date) - $t0).TotalSeconds
    "put $try ($s s): $out"
    $m = Get-Staged
    if ($m.Success -and [int64]$m.Groups[2].Value -eq $len) { break }
    $got = if ($m.Success) { $m.Groups[2].Value } else { 'none' }
    if ($m.Success) { Invoke-Tb "1 5 -del $sdName" 120 | Out-Null }
    if ($try -ge 2) { throw "only $got of $len bytes ($blocks blocks) reached the SD card twice; the staged file was deleted" }
    "short: $got of $len bytes; deleted, sending again"
    Start-Sleep 10
}
Invoke-Tb "1 5 $($m.Groups[1].Value) $back" | Out-Null
$fc = (& $ctl -EndpointHost $WindowsHost shell -Command "FC /B $fw $back" -TimeoutSeconds 300 -Json | ConvertFrom-Json).Stdout
if ($fc -notmatch 'no differences') { Remove-Staged "read-back differs: $fc" }
"staged in $s s and verified"
# The 5160's copies are not needed once the SD copy is verified; each is ~1 MB of a small disk.
& $ctl -EndpointHost $WindowsHost shell -Command "DEL $back" -Json | Out-Null
}

# 2. Restart the BlueSCSI; its bootloader flashes the staged image
$rb = Invoke-Tb '1 5 -reboot' 60
if ($rb -notmatch 'reboot accepted') { throw "restart not accepted: $rb (the image stays staged for the next power-up)" }
$t0 = Get-Date; $away = $false
while (((Get-Date) - $t0).TotalSeconds -lt 600) {
    $q = & $ctl info -EndpointHost $WindowsHost -ConnectTimeoutSeconds 5 -Json 2>$null | ConvertFrom-Json
    if ($q -and $q.Success) { if ($away -or ((Get-Date) - $t0).TotalSeconds -gt 60) { break } } else { $away = $true }     # over the 3Com the agent never goes away
    Start-Sleep 3
}
if (-not ($q -and $q.Success)) { throw 'the agent did not answer within 10 minutes of the restart: the 5160 needs a look' }
"agent back after $([int]((Get-Date) - $t0).TotalSeconds) s"

# 3. Check the log for this image's version and that the staged file is gone
Start-Sleep 15
$list = Invoke-Tb '1 5' 120
$li = ([regex]'(?m)^\s*(\d+) file\s+\d+ log\.txt').Match($list).Groups[1].Value
if (-not $li) { throw "log.txt not listed: $list" }
Invoke-Tb "1 5 $li C:\WINDOWS\TEMP\BSLOG.TXT" 120 | Out-Null
$log = Join-Path $env:TEMP 'card_flash_log.txt'
& $ctl -EndpointHost $WindowsHost get -Source 'C:\WINDOWS\TEMP\BSLOG.TXT' -Destination $log -Json | Out-Null
Get-Content $log | Select-String $Pattern | ForEach-Object { $_ -replace 'SSID "[^"]*"', 'SSID "[ssid]"' -replace '(WiFiSSID = |connection to ).*?(\s*failed)?$', '$1[ssid]$2' }
if ($list -match [regex]::Escape($sdName)) { Write-Warning 'the staged file is still on the SD card: the bootloader did not take it' }
# The log's FW Version time is a few seconds later than the string found in the image, so the two
# are compared as times, within a minute.
$fmt = 'MMM d yyyy HH:mm:ss'
function Get-BuildTime([string]$v) {
    $t = (($v -replace ' build \w+$', '') -replace '^\S+ ', '') -replace '\s+', ' '
    [datetime]::ParseExact($t, $fmt, [Globalization.CultureInfo]::InvariantCulture)
}
$got = [regex]::Match((Get-Content $log -Raw), 'FW Version: (\d{4}\.\d\d\.\d\d-\w+ \w{3} [ \d]\d \d{4} \d\d:\d\d:\d\d( build \w+)?)').Groups[1].Value
if (-not $got) { throw "no FW Version line in the log: $log" }
# A named build must match by name too: two builds can share a build time.
$sameName = ([regex]::Match($got, ' build (\w+)$').Value -eq [regex]::Match($want, ' build (\w+)$').Value)
if ($sameName -and [math]::Abs(((Get-BuildTime $got) - (Get-BuildTime $want)).TotalSeconds) -le 60) {
    "BlueSCSI runs FW Version $got"
    & $ctl -EndpointHost $WindowsHost shell -Command "DEL $fw" -Json | Out-Null
}
else { throw "BlueSCSI reports FW Version $got, not ${want}: log at $log" }
