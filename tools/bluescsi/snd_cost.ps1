# What dock sound costs the 5160: SCSI commands to the DaynaPORT LUN and free CPU (SPIN passes per
# 10 s) over 20 s at rest and 20 s of BEEPL.WAV (11,025 Hz, 8-bit mono, 100 s; on the 5160 already).
# -Full also waits for the end and gives the player's own report: did it play in the time it lasts?
#   pwsh tools\bluescsi\snd_cost.ps1 -Label before [-Full]
param([string]$Label = 'run', [string]$WindowsHost = '192.168.68.71', [switch]$Full)
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$t = 'C:\WINDOWS\TEMP'
function A([string]$verb, [hashtable]$h) { & $ctl $verb -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 -Json @h | ConvertFrom-Json }
function Run([string]$app, [string]$a, [int]$s = 60) { (A exec @{ Application = $app; Arguments = $a; TimeoutSeconds = $s }).Stdout }
function Measure-Window([string]$what) {
    Run 'C:\DAYNA\DNTEST.EXE' 'time0' | Out-Null
    A shell @{ ShellCommand = "IF EXIST $t\SNDSPIN.TXT DEL $t\SNDSPIN.TXT" } | Out-Null
    Run "$t\SPIN.EXE" "20 $t\SNDSPIN.TXT" 60 | Out-Null
    $o = Run 'C:\DAYNA\DNTEST.EXE' 'time'
    $ms = [int][regex]::Match($o, 'over (\d+) ms').Groups[1].Value
    $n = [int][regex]::Match($o, 'slot 1: (\d+) commands').Groups[1].Value
    $spin = (A shell @{ ShellCommand = "TYPE $t\SNDSPIN.TXT" }).Stdout -replace '\s+', ' '
    $script:rate = $n * 1000 / $ms
    '{0} {1}: {2} commands in {3} s = {4:n1}/s; SPIN {5}' -f $Label, $what, $n, [int]($ms / 1000), ($n * 1000 / $ms), $spin
}
# An old report or a missing player would pass for a run that never played
A shell @{ ShellCommand = "IF EXIST $t\WAVPLAY.TXT DEL $t\WAVPLAY.TXT" } | Out-Null
$p = A put @{ Source = (Join-Path $PSScriptRoot '..\..\dist\docksnd\WAVPLAY.EXE'); Destination = "$t\WAVPLAY.EXE" }
if (-not $p.Success) { throw 'WAVPLAY.EXE did not reach the 5160' }
Measure-Window 'at rest'; $rest = $rate
& $ctl exec -EndpointHost $WindowsHost -ConnectTimeoutSeconds 60 -Application "$t\WAVPLAY.EXE" -Arguments "$t\BEEPL.WAV BlueSCSI" -Detach -Json | Out-Null
Start-Sleep 5
Measure-Window 'playing'
# The player's report cannot be read until it ends. 2 a second is under what 4 KB pieces take.
if ($rate -lt $rest + 2) { throw 'nothing reached the BlueSCSI while playing' }
if (-not $Full) { return }
"$Label dock status: " + ((Run 'C:\DAYNA\DNTEST.EXE' 'dock') -split "`r?`n" | Select-String -Pattern 'sound' | Out-String).Trim()
for ($i = 0; $i -lt 12; $i++) {     # the file lasts 100 s
    $w = (A shell @{ ShellCommand = "TYPE $t\WAVPLAY.TXT" }).Stdout
    if ($w -match 'close:') { break }
    Start-Sleep 5
}
"$Label player: " + (($w -split "`r?`n" | Select-String 'open|returned|close') -join ' | ')
