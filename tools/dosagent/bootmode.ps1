<#
Switch the 5160 between the Windows boot and the DOS agent boot, unattended.

  tools\dosagent\bootmode.ps1 dos            # Windows -> DOSNET (packet driver + V9x DOS agent)
  tools\dosagent\bootmode.ps1 windows        # DOS agent -> Windows (menu entry LEAN unless -WindowsEntry)
  tools\dosagent\bootmode.ps1 status         # which agent answers, and CONFIG.SYS menudefault

Both agents listen on 9869 and both move files, so CONFIG.SYS's menudefault is edited through
whichever one is up: read, back up to C:\CONFIG.BMD, change one line, write, read back and
compare. Then reboot: the Windows agent's reboot verb, or the DOS agent's reboot probe
(v9xdos.py). Waits for the other agent to answer before returning.

Switching to dos also writes C:\CONFIG.WIN, the same file with the Windows entry as default.
DOSNET never starts Windows itself: every way out copies CONFIG.WIN back and restarts, so
Windows never runs over the DOS SCSI drivers DOSNET loads.
#>
param(
    [Parameter(Mandatory = $true, Position = 0)][ValidateSet('dos', 'windows', 'status')][string]$Mode,
    [string]$WindowsHost = '192.168.68.71',     # Windows agent, on the DaynaPORT
    [string]$DosHost = '192.168.68.62',         # DOS agent, on the 3Com
    [string]$WindowsEntry = 'LEAN',               # from Windows to dos: the current default unless given
    [int]$WaitSeconds = 600
)
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$probe = Join-Path $PSScriptRoot 'v9xdos.py'
$work = Join-Path $env:TEMP 'bootmode'
New-Item -ItemType Directory -Force $work | Out-Null

# The two boots answer on different addresses; $EndpointHost becomes the one that answered.
function Get-Agent {
    foreach ($h in $DosHost, $WindowsHost) {
        # The build ID does not name the platform in release builds; the OS version does.
        $r = & $ctl info -EndpointHost $h -ConnectTimeoutSeconds 15 -Json 2>$null | ConvertFrom-Json
        if ($r -and $r.Success) {
            $script:EndpointHost = $h
            if ($r.WindowsVersion -like 'DOS*') { return 'dos' } else { return 'windows' }
        }
    }
    $null
}

function Get-Config {
    $f = Join-Path $work 'CONFIG.SYS'
    $r = & $ctl get -EndpointHost $EndpointHost -Source 'C:\CONFIG.SYS' -Destination $f -Json | ConvertFrom-Json
    if (-not $r.Success) { throw 'could not read C:\CONFIG.SYS' }
    $f
}

$agent = Get-Agent
if (-not $agent) { throw "no agent answers at ${DosHost} or ${WindowsHost}:9869" }
$cfg = Get-Config
$latin = [Text.Encoding]::GetEncoding(28591)   # byte-preserving
$text = $latin.GetString([IO.File]::ReadAllBytes($cfg))
$m = [regex]::Matches($text, '(?im)^menudefault=([A-Z0-9]+)(,\d+)?')
if ($m.Count -ne 1) { throw "expected one menudefault line, found $($m.Count)" }
"agent: $agent   menudefault: $($m[0].Groups[1].Value)$($m[0].Groups[2].Value)"
if ($Mode -eq 'status') { return }

if ($Mode -eq 'dos' -and $agent -eq 'windows' -and -not $PSBoundParameters.ContainsKey('WindowsEntry')) {
    $WindowsEntry = $m[0].Groups[1].Value
}
$want = if ($Mode -eq 'dos') { 'DOSNET' } else { $WindowsEntry }
if ($Mode -eq 'dos') {
    $winText = $text.Substring(0, $m[0].Index) + "menudefault=$WindowsEntry$($m[0].Groups[2].Value)" +
               $text.Substring($m[0].Index + $m[0].Length)
    $winOut = Join-Path $work 'CONFIG.WIN'
    [IO.File]::WriteAllBytes($winOut, $latin.GetBytes($winText))
    $w = & $ctl put -EndpointHost $EndpointHost -Source $winOut -Destination 'C:\CONFIG.WIN' -Json | ConvertFrom-Json
    if (-not $w.Success) { throw 'write of C:\CONFIG.WIN failed' }
    $wBack = Join-Path $work 'CONFIG.WRB'
    $r = & $ctl get -EndpointHost $EndpointHost -Source 'C:\CONFIG.WIN' -Destination $wBack -Json | ConvertFrom-Json
    if (-not $r.Success -or (Get-FileHash $wBack).Hash -ne (Get-FileHash $winOut).Hash) { throw 'C:\CONFIG.WIN read back different' }
    "C:\CONFIG.WIN written (menudefault=$WindowsEntry): DOSNET restarts into it"
}
if ($Mode -eq $agent) { "already in $Mode" }
if ($m[0].Groups[1].Value -ne $want) {
    $new = $text.Substring(0, $m[0].Index) + "menudefault=$want$($m[0].Groups[2].Value)" +
           $text.Substring($m[0].Index + $m[0].Length)
    $out = Join-Path $work 'CONFIG.NEW'
    [IO.File]::WriteAllBytes($out, $latin.GetBytes($new))
    $b = & $ctl put -EndpointHost $EndpointHost -Source $cfg -Destination 'C:\CONFIG.BMD' -Json | ConvertFrom-Json
    if (-not $b.Success) { throw 'backup to C:\CONFIG.BMD failed' }
    $p = & $ctl put -EndpointHost $EndpointHost -Source $out -Destination 'C:\CONFIG.SYS' -Json | ConvertFrom-Json
    if (-not $p.Success) { throw 'write of C:\CONFIG.SYS failed' }
    $back = Get-Config
    if ((Get-FileHash $back).Hash -ne (Get-FileHash $out).Hash) { throw 'C:\CONFIG.SYS read back different; backup is C:\CONFIG.BMD' }
    "menudefault -> $want (backup C:\CONFIG.BMD)"
}
if ($Mode -eq $agent) { return }

if ($agent -eq 'windows') {
    & $ctl reboot -EndpointHost $EndpointHost -WaitSeconds 30 -Json 2>$null | Out-Null
} else {
    python $probe --host $EndpointHost reboot | Out-Null
}
"rebooting into $Mode ..."
$t = [Diagnostics.Stopwatch]::StartNew()
Start-Sleep 20
while ($t.Elapsed.TotalSeconds -lt $WaitSeconds) {
    if ((Get-Agent) -eq $Mode) { "$Mode agent up after $([int]$t.Elapsed.TotalSeconds) s"; return }
    Start-Sleep 10
}
throw "no $Mode agent after $WaitSeconds s"
