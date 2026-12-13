# Flash the 5160's BlueSCSI over Toolbox: stage the image, read it back and compare, restart, then
# print the log lines that show what came up. The restart is a watchdog reset: no hands needed.
#   pwsh tools\bluescsi\card_flash.ps1 C:\bs\P2H21_wt2.bin
# -AgentHost 192.168.68.62 drives it over the 3Com: the DaynaPORT goes away while the BlueSCSI
# restarts, and an agent connection lost then can deliver the restart request twice.
param([Parameter(Mandatory)][string]$Image, [string]$Pattern = 'Firmware update|WiredTest|ADM8515|Wired|attached',
      [string]$AgentHost = '192.168.68.71')
$ErrorActionPreference = 'Stop'
$s = 'C:\Users\lycet\tools\v9x-remote-agent\host\v9xremote-0.12.0\scripts\v9xctl.ps1'
$c = @{ Host = $AgentHost; ConnectTimeoutSeconds = 60; Json = $true }
function Invoke-Tb([string]$a, [int]$t = 400) { (& $s exec -Application 'C:\TBGET.EXE' -Arguments $a -TimeoutSeconds $t @c | ConvertFrom-Json).Stdout }

# Names from the image's md5: an upload or read-back that fails cannot leave an older file under the
# name the next step uses, which would then be staged and "verified" against itself.
$tag = (Get-FileHash $Image -Algorithm MD5).Hash.Substring(0, 6)
# Not the root of C:, whose 512 entries fill up with test files.
$fw = "C:\WINDOWS\TEMP\FW$tag.BIN"; $back = "C:\WINDOWS\TEMP\FB$tag.BIN"
$p = & $s put -Source $Image -Destination $fw @c | ConvertFrom-Json
if (-not $p.Success -or $p.Bytes -ne (Get-Item $Image).Length) { throw "upload of $Image to $fw failed" }
Invoke-Tb "1 5 -put $fw BlueSCSI_Pico_2_DaynaPORT_o.bin"
$m = ([regex]'(?m)^\s*(\d+) file\s+(\d+) BlueSCSI_Pico_2_DaynaPORT_o\.bin').Match((Invoke-Tb '1 5' 120))
if (-not $m.Success) { throw 'staged image not listed' }
Invoke-Tb "1 5 $($m.Groups[1].Value) $back" | Out-Null
$fc = (& $s shell -Command "FC /B $fw $back" -TimeoutSeconds 300 @c | ConvertFrom-Json).Stdout
if ($fc -notmatch 'no differences') { throw "read-back differs: $fc" }
'staged and verified'
try { & $s exec -Application 'C:\TBGET.EXE' -Arguments '1 5 -reboot' -TimeoutSeconds 60 @c | Out-Null } catch {}
Start-Sleep 30
for ($i = 0; $i -lt 20; $i++) { try { & $s ping @c | Out-Null; break } catch { Start-Sleep 3 } }
$log = Join-Path $env:TEMP 'card_flash_log.txt'
Invoke-Tb '1 5 1 C:\WINDOWS\TEMP\BSLOG.TXT' 200 | Out-Null
& $s get -Source 'C:\WINDOWS\TEMP\BSLOG.TXT' -Destination $log @c | Out-Null
Get-Content $log | Select-String $Pattern | ForEach-Object { $_ -replace 'SSID "[^"]*"', 'SSID "[ssid]"' }
# The DaynaPORT agent must come back after the restart; if it does not, the 5160's DaynaPORT
# driver has not recovered and the machine can crawl: stop and restart Windows.
# It takes about two minutes after the BlueSCSI restarts.
for ($i = 0; $i -lt 6; $i++) { & $s ping -Host '192.168.68.71' -ConnectTimeoutSeconds 30 2>&1 | Out-Null; if ($LASTEXITCODE -eq 0) { break } }
if ($LASTEXITCODE -eq 0) { 'DaynaPORT agent (.71) answers' }
else { Write-Warning 'DaynaPORT agent (.71) does not answer after the restart: restart Windows on the 5160 before anything else' }
