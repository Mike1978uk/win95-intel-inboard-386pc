# Fetches the BlueSCSI's log.txt through the Toolbox (TBGET on the 5160) and prints the lines matching
# -Pattern, newest boot only. Wi-Fi network names are masked.
param([string]$Pattern = '.',
      [string]$WindowsHost = '192.168.68.71',
      [string]$Out = (Join-Path $env:TEMP 'card_log.txt'))
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
function Invoke-Tb([string]$a) {
    $r = & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 exec -Application 'C:\TBGET.EXE' -Arguments $a -TimeoutSeconds 120 -Json | ConvertFrom-Json
    if ($r.ExitCode -ne 0) { throw "TBGET $a failed: exit $($r.ExitCode) $($r.Stdout)" }
    $r.Stdout
}
$list = Invoke-Tb '1 5'
$li = ([regex]'(?m)^\s*(\d+) file\s+\d+ log\.txt').Match($list).Groups[1].Value
if (-not $li) { throw "log.txt not listed: $list" }
Invoke-Tb "1 5 $li C:\WINDOWS\TEMP\BSLOG.TXT" | Out-Null
& $ctl -EndpointHost $WindowsHost get -Source 'C:\WINDOWS\TEMP\BSLOG.TXT' -Destination $Out -Json | Out-Null
$lines = Get-Content $Out
$start = 0
for ($i = $lines.Count - 1; $i -ge 0; $i--) { if ($lines[$i] -match 'FW Version:') { $start = $i; break } }
$lines[$start..($lines.Count - 1)] | Select-String $Pattern | ForEach-Object { $_ -replace 'SSID "[^"]*"', 'SSID "[ssid]"' -replace '(WiFiSSID = |connection to ).*?(\s*failed)?$', '$1[ssid]$2' }
