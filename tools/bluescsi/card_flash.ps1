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

& $s put -Source $Image -Destination 'C:\FW.BIN' @c | Out-Null
Invoke-Tb '1 5 -put C:\FW.BIN BlueSCSI_Pico_2_DaynaPORT_o.bin'
$m = ([regex]'(?m)^\s*(\d+) file\s+(\d+) BlueSCSI_Pico_2_DaynaPORT_o\.bin').Match((Invoke-Tb '1 5' 120))
if (-not $m.Success) { throw 'staged image not listed' }
Invoke-Tb "1 5 $($m.Groups[1].Value) C:\FWBACK.BIN" | Out-Null
$fc = (& $s shell -Command 'FC /B C:\FW.BIN C:\FWBACK.BIN' -TimeoutSeconds 300 @c | ConvertFrom-Json).Stdout
if ($fc -notmatch 'no differences') { throw "read-back differs: $fc" }
'staged and verified'
try { & $s exec -Application 'C:\TBGET.EXE' -Arguments '1 5 -reboot' -TimeoutSeconds 60 @c | Out-Null } catch {}
Start-Sleep 30
for ($i = 0; $i -lt 20; $i++) { try { & $s ping @c | Out-Null; break } catch { Start-Sleep 3 } }
$log = Join-Path $env:TEMP 'card_flash_log.txt'
Invoke-Tb '1 5 1 C:\BSLOG.TXT' 200 | Out-Null
& $s get -Source 'C:\BSLOG.TXT' -Destination $log @c | Out-Null
Get-Content $log | Select-String $Pattern | ForEach-Object { $_ -replace 'SSID "[^"]*"', 'SSID "[ssid]"' }
