# Flash the 5160's BlueSCSI from the DOS boot: stage the image from Windows and read it back,
# restart into DOS, restart the BlueSCSI there, check its log, and restart into Windows.
#   pwsh tools\bluescsi\card_flash.ps1 C:\bs\P2H21_snd1.bin
# The BlueSCSI's devices leave the SCSI bus while it restarts. Windows' SCSI layer does not
# expect that and the machine crawls or restarts, so the restart happens under DOS only.
param([Parameter(Mandatory)][string]$Image,
      [string]$Pattern = 'FW Version|Firmware update|attached|Serial|CH340|Sound|Parallel|failed|timeout',
      [string]$WindowsHost = '192.168.68.71', [string]$DosHost = '192.168.68.62')
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$bootmode = Join-Path $PSScriptRoot '..\dosagent\bootmode.ps1'
function Invoke-Win([string]$a, [int]$t = 400) {
    $r = & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 exec -Application 'C:\TBGET.EXE' -Arguments $a -TimeoutSeconds $t -Json | ConvertFrom-Json
    if ($r.ExitCode -ne 0) { throw "TBGET $a failed: exit $($r.ExitCode) $($r.Stdout)" }
    $r.Stdout
}
# DOS programs run detached: the agent exits, V9XLOOP.BAT runs the job, the agent restarts.
function Invoke-Dos([string]$bat, [string]$done, [int]$wait = 300) {
    $f = Join-Path $env:TEMP 'bsflash.bat'
    [IO.File]::WriteAllText($f, "@ECHO OFF`r`n$bat`r`nECHO DONE > $done`r`n")
    $p = & $ctl -EndpointHost $DosHost put -Source $f -Destination 'C:\WINDOWS\TEMP\BSFLASH.BAT' -Json | ConvertFrom-Json
    if (-not $p.Success) { throw 'could not stage BSFLASH.BAT' }
    & $ctl -EndpointHost $DosHost exec -Application 'C:\WINDOWS\TEMP\BSFLASH.BAT' -Detach -WaitForFile $done -WaitSeconds $wait -Json | Out-Null
}

# The image's own FW Version, to check that the BlueSCSI runs it afterwards
$want = [regex]::Match([IO.File]::ReadAllText($Image, [Text.Encoding]::ASCII), '\d{4}\.\d\d\.\d\d-\w+ \w{3} [ \d]\d \d{4} \d\d:\d\d:\d\d').Value
if (-not $want) { throw "no FW Version string in $Image" }
"image: $Image, FW Version $want"

# 1. Stage from Windows. Names from the image's md5: a failed upload or read-back cannot leave an
#    older file under the name the next step uses. Not in C:\, whose 512 root entries fill up.
$tag = (Get-FileHash $Image -Algorithm MD5).Hash.Substring(0, 6)
$fw = "C:\WINDOWS\TEMP\FW$tag.BIN"; $back = "C:\WINDOWS\TEMP\FB$tag.BIN"
$p = & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 put -Source $Image -Destination $fw -Json | ConvertFrom-Json
if (-not $p.Success -or $p.Bytes -ne (Get-Item $Image).Length) { throw "upload of $Image to $fw failed" }
Invoke-Win "1 5 -put $fw BlueSCSI_Pico_2_DaynaPORT_o.bin" | Out-Null
$m = ([regex]'(?m)^\s*(\d+) file\s+(\d+) BlueSCSI_Pico_2_DaynaPORT_o\.bin').Match((Invoke-Win '1 5' 120))
if (-not $m.Success) { throw 'staged image not listed' }
Invoke-Win "1 5 $($m.Groups[1].Value) $back" | Out-Null
$fc = (& $ctl -EndpointHost $WindowsHost shell -Command "FC /B $fw $back" -TimeoutSeconds 300 -Json | ConvertFrom-Json).Stdout
if ($fc -notmatch 'no differences') { throw "read-back differs: $fc" }
'staged and verified on the SD card'

# 2. Into DOS; bootmode keeps the current Windows menu entry for the way back
$entry = ([regex]'menudefault: ([A-Z0-9]+)').Match((& $bootmode status | Out-String)).Groups[1].Value
& $bootmode dos

# 3. Restart the BlueSCSI under DOS; the bootloader flashes the staged image
Invoke-Dos 'C:\TBGET.EXE 1 5 -reboot > C:\WINDOWS\TEMP\BSRB.TXT' 'C:\WINDOWS\TEMP\BSRB.OK' 120
'BlueSCSI restart sent; waiting 60 s'
Start-Sleep 60
$list = Join-Path $env:TEMP 'bsflash_list.txt'
Invoke-Dos 'C:\TBGET.EXE 1 5 > C:\WINDOWS\TEMP\BSLIST.TXT' 'C:\WINDOWS\TEMP\BSLIST.OK'
& $ctl -EndpointHost $DosHost get -Source 'C:\WINDOWS\TEMP\BSLIST.TXT' -Destination $list -Json | Out-Null
$li = ([regex]'(?m)^\s*(\d+) file\s+\d+ log\.txt').Match((Get-Content $list -Raw)).Groups[1].Value
if (-not $li) { throw "log.txt not listed: $(Get-Content $list -Raw)" }
Invoke-Dos "C:\TBGET.EXE 1 5 $li C:\WINDOWS\TEMP\BSLOG.TXT > NUL" 'C:\WINDOWS\TEMP\BSLOG.OK'
$log = Join-Path $env:TEMP 'card_flash_log.txt'
& $ctl -EndpointHost $DosHost get -Source 'C:\WINDOWS\TEMP\BSLOG.TXT' -Destination $log -Json | Out-Null
Get-Content $log | Select-String $Pattern | ForEach-Object { $_ -replace 'SSID "[^"]*"', 'SSID "[ssid]"' }
$ok = (Get-Content $log -Raw) -match [regex]::Escape($want)
if ($ok) { "BlueSCSI runs FW Version $want" } else { Write-Warning "BlueSCSI does not report FW Version ${want}: staying in DOS for a look" ; return }

# 4. Back into Windows on the entry it came from
& $bootmode windows -WindowsEntry $entry
"log: $log"
