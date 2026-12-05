# Flash a BlueSCSI firmware image from the 5160, through the V9x agent and TBGET's Toolbox
# commands, and return the BlueSCSI's log.txt after the reboot. Refuses to reboot unless the
# image read back from the SD card matches the local file.
#   tools\bs_flash.ps1 -Image C:\bs\P2H\BlueSCSI_Pico_2_DaynaPORT.bin -Suffix v
param(
    [Parameter(Mandatory)][string]$Image,
    [Parameter(Mandatory)][string]$Suffix,
    [string]$AgentHost = '192.168.68.71',
    [int]$LogWaitSeconds = 60,
    [string]$LogOut = ''
)
$ErrorActionPreference = 'Stop'
$c = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$H = @{ EndpointHost = $AgentHost; ConnectTimeoutSeconds = 60 }
$name = "BlueSCSI_Pico_2_DaynaPORT_$Suffix.bin"
$bytes = [IO.File]::ReadAllBytes($Image)
$local = (Get-FileHash -Algorithm SHA256 $Image).Hash

function Invoke-Tb([string]$TbArgs, [int]$Timeout = 300) {
    $r = & $c @H exec -Application 'C:\TBGET.EXE' -Arguments $TbArgs -TimeoutSeconds $Timeout -Json | ConvertFrom-Json
    if ($r.ExitCode -ne 0) { throw "TBGET $TbArgs failed: exit $($r.ExitCode) $($r.Stdout)" }
    $r.Stdout
}
function Get-RemoteSha([string]$Path) {
    (& $c @H hash -RemotePath $Path -Json | ConvertFrom-Json).Sha256
}

& $c @H put -Source $Image -Destination 'C:\FW.BIN' -Json | Out-Null
if ((Get-RemoteSha 'C:\FW.BIN') -ne $local) { throw 'upload to C:\FW.BIN differs' }
"put: " + (Invoke-Tb "1 5 -put C:\FW.BIN $name")

$list = Invoke-Tb '1 5' 60
$line = ($list -split "`n") | Where-Object { $_ -match [regex]::Escape($name.Substring(0, [Math]::Min(32, $name.Length))) } | Select-Object -First 1
if (-not $line) { throw "$name not listed:`n$list" }
$index = ($line.Trim() -split '\s+')[0]
Invoke-Tb "1 5 $index C:\FWBACK.BIN" | Out-Null
if ((Get-RemoteSha 'C:\FWBACK.BIN') -ne $local) { throw "read-back of $name differs; not rebooting" }
"verified: $name, $($bytes.Length) B, SD index $index"

& $c @H shell -Command 'start C:\TBGET.EXE 1 5 -reboot' -Json | Out-Null
Start-Sleep -Seconds $LogWaitSeconds
$list = Invoke-Tb '1 5' 60
$logIndex = (($list -split "`n") | Where-Object { $_ -match '\slog\.txt\s*$' } | Select-Object -First 1).Trim().Split(' ')[0]
Invoke-Tb "1 5 $logIndex C:\BSLOG.TXT" 120 | Out-Null
if (-not $LogOut) { $LogOut = Join-Path $env:TEMP 'bslog.txt' }
& $c @H get -Source 'C:\BSLOG.TXT' -Destination $LogOut -Json | Out-Null
"log: $LogOut"
