# Network and BlueSCSI-disk rates, one settled run, for an A/B across two firmware builds.
# 1 MB each way over the DaynaPORT (agent put/get), then the same file written to and read from the BlueSCSI disk.
#   pwsh tools\bluescsi\ab_rates.ps1 -Label bc1
param([string]$Label = 'run', [string]$WindowsHost = '192.168.68.71', [string]$DiskSerial = '5A91-4911', [string]$Drive = 'F', [int]$Rounds = 3)
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
function Invoke-Ctl { & $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 @args -Json | ConvertFrom-Json }
function Invoke-Dos([string]$c) { Invoke-Ctl shell -Command $c -TimeoutSeconds 300 }

# The letter moves between boots: check the serial rather than trust it (VOL on an empty drive errors).
$drive = $Drive
if ((Invoke-Dos "VOL ${drive}:").Stdout -notmatch $DiskSerial) { throw "${drive}: is not the BlueSCSI scratch disk $DiskSerial" }
(Invoke-Ctl exec -Application 'C:\M8IDLE.EXE' -Arguments '10 10 600' -TimeoutSeconds 640).Stdout -split "`n" | Select-Object -Last 1

$src = Join-Path $env:TEMP 'ABRATE.BIN'; $back = Join-Path $env:TEMP 'ABRATE_BACK.BIN'
$r = [byte[]]::new(1MB); [Random]::new(1).NextBytes($r); [IO.File]::WriteAllBytes($src, $r)
$tmp = 'C:\WINDOWS\TEMP\ABRATE.BIN'; $onDisk = "${drive}:\ABRATE.BIN"
for ($i = 1; $i -le $Rounds; $i++) {
    $t = Get-Date; $p = Invoke-Ctl put -Source $src -Destination $tmp; $down = 1024 / ((Get-Date) - $t).TotalSeconds
    $t = Get-Date; Invoke-Ctl get -Source $tmp -Destination $back | Out-Null; $up = 1024 / ((Get-Date) - $t).TotalSeconds
    if ((Get-FileHash $back).Hash -ne (Get-FileHash $src).Hash) { throw 'round trip differs' }
    $w = Invoke-Dos "COPY $tmp $onDisk"; $rd = Invoke-Dos "COPY $onDisk NUL"
    '{0} round {1}: to 5160 {2:N1} KB/s, from 5160 {3:N1} KB/s, disk write {4:N1} KB/s, disk read {5:N1} KB/s' -f `
        $Label, $i, $down, $up, (1024000 / $w.ElapsedMilliseconds), (1024000 / $rd.ElapsedMilliseconds)
}
Invoke-Dos "DEL $onDisk" | Out-Null; Invoke-Dos "DEL $tmp" | Out-Null
