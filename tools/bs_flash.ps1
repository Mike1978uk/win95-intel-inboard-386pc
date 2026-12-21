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
# TBGET keeps 31 characters of a name: a suffix would cut ".bin" off and the bootloader would
# never see the image. $Suffix only labels the local copy.
$name = "BlueSCSI_Pico_2_DaynaPORT.bin"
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

& $c @H put -Source $Image -Destination 'C:\WINDOWS\TEMP\FW.BIN' -Json | Out-Null
if ((Get-RemoteSha 'C:\WINDOWS\TEMP\FW.BIN') -ne $local) { throw 'upload to C:\WINDOWS\TEMP\FW.BIN differs' }
# A stale or partial image of the same name would be flashed at the next power-up: clear it first.
try { Invoke-Tb "1 5 -del $name" 60 | Out-Null } catch {}
"put: " + (Invoke-Tb "1 5 -put C:\WINDOWS\TEMP\FW.BIN $name")

$list = Invoke-Tb '1 5' 60
$line = ($list -split "`n") | Where-Object { $_ -match [regex]::Escape($name.Substring(0, [Math]::Min(32, $name.Length))) } | Select-Object -First 1
if (-not $line) { throw "$name not listed:`n$list" }
$index = ($line.Trim() -split '\s+')[0]
Invoke-Tb "1 5 $index C:\WINDOWS\TEMP\FWBACK.BIN" | Out-Null
# A partial image left on the SD card would be flashed at the next power-up: delete it.
if ((Get-RemoteSha 'C:\WINDOWS\TEMP\FWBACK.BIN') -ne $local) {
    Invoke-Tb "1 5 -del $name" 60 | Out-Null
    throw "read-back of $name differs; deleted from the SD card, not rebooting"
}
"verified: $name, $($bytes.Length) B, SD index $index"

# exec, never shell: a DOS session the agent's shell leaves behind cannot be ended from Win32,
# holds the CPU and stops Windows shutting down. The restart may cut TBGET off: ignore its result.
& $c @H exec -Application 'C:\TBGET.EXE' -Arguments '1 5 -reboot' -TimeoutSeconds 30 -Json | Out-Null
Start-Sleep -Seconds $LogWaitSeconds
$list = Invoke-Tb '1 5' 60
$logIndex = (($list -split "`n") | Where-Object { $_ -match '\slog\.txt\s*$' } | Select-Object -First 1).Trim().Split(' ')[0]
Invoke-Tb "1 5 $logIndex C:\WINDOWS\TEMP\BSLOG.TXT" 120 | Out-Null
if (-not $LogOut) { $LogOut = Join-Path $env:TEMP 'bslog.txt' }
& $c @H get -Source 'C:\WINDOWS\TEMP\BSLOG.TXT' -Destination $LogOut -Json | Out-Null
"log: $LogOut"
