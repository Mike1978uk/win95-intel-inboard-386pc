# Where SCSI command time goes, as the BlueSCSI saw it: one settled run each of idle, network, disk
# and dock sound. Needs firmware built with BLUESCSI_SCSI_TIMING (0058) and this tree's DNTEST.EXE.
#   pwsh tools\bluescsi\scsi_time.ps1 -Out docs\captures\<folder>
param([string]$Out = $env:TEMP, [string]$WindowsHost = '192.168.68.71', [string]$DiskSerial = '5A91-4911')
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$dnt = Join-Path $PSScriptRoot '..\..\drivers\daynaport\DNTEST.EXE'
function Invoke-Exe([string]$app, [string]$a, [int]$t = 200) {
    (& $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 exec -Application $app -Arguments $a -TimeoutSeconds $t -Json | ConvertFrom-Json).Stdout
}
function Invoke-Dos([string]$c) {
    (& $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 shell -Command $c -TimeoutSeconds 200 -Json | ConvertFrom-Json).Stdout
}
& $ctl -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 put -Source $dnt -Destination 'C:\WINDOWS\TEMP\DNTEST.EXE' -Json | Out-Null
$drive = 'D', 'E', 'F', 'G', 'H', 'I', 'J' | Where-Object { (Invoke-Dos "VOL ${_}:") -match $DiskSerial } | Select-Object -First 1
if (-not $drive) { Write-Warning 'BlueSCSI disk not found by serial: the disk step is skipped' }
Invoke-Exe 'C:\M8IDLE.EXE' '10 10 600' 640 | Select-Object -Last 1

$mb = Join-Path $env:TEMP 'SCSITIME.BIN'
$r = [byte[]]::new(1MB); [Random]::new(1).NextBytes($r); [IO.File]::WriteAllBytes($mb, $r)
$steps = [ordered]@{
    idle    = { Start-Sleep 60 }
    network = { & $ctl -EndpointHost $WindowsHost put -Source $mb -Destination 'C:\WINDOWS\TEMP\ST.BIN' -Json | Out-Null }
    sound   = { Invoke-Exe 'C:\WINDOWS\TEMP\WAVPLAY.EXE' 'C:\WINDOWS\TEMP\BEEPL.WAV' 170 | Out-Null }
}
if ($drive) { $steps.Insert(2, 'disk', { Invoke-Dos "COPY /B C:\WINDOWS\TEMP\ST.BIN ${drive}:\SCRATCH\ST.BIN" | Out-Null; Invoke-Dos "COPY /B ${drive}:\SCRATCH\ST.BIN NUL" | Out-Null }) }
$text = foreach ($s in $steps.Keys) {
    Invoke-Exe 'C:\WINDOWS\TEMP\DNTEST.EXE' 'time0' | Out-Null
    & $steps[$s]
    "== $s"; Invoke-Exe 'C:\WINDOWS\TEMP\DNTEST.EXE' 'time'
}
$text | Tee-Object (Join-Path $Out 'scsi_time.txt')
