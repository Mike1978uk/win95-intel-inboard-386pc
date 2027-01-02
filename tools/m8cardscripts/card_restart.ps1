# Restart the card the way a person does (Start, Shut Down, Restart): the agent's own reboot can end
# in a fatal exception here. Dot-source, then call Restart-Card. Keys sent by the agent can be lost
# while the Shut Down dialog is opening, leaving it waiting: so each attempt checks that the agent
# stopped answering, and if it did not within 60 s, closes the dialog and tries again.
#
# First it closes every open window and takes the USB card drives away, and it does not start while a
# DOS session or a window stays open: either one stops Windows shutting down, and only the power
# switch gets past it.
#
#   . "$PSScriptRoot\card_restart.ps1"
#   $r = Restart-Card -Ctl $ctl -Target $Target -Name $Name    # .Ok, .Boot, .Before

# What would stop a shutdown, or '' when nothing would. WINLIST.EXE, UDTEST.EXE and DOSEND.EXE are
# expected in C:\WINDOWS\TEMP; a missing one counts as a reason.
function Clear-Card([string]$Ctl, [string]$Target) {
  $run = { param($exe, $a, $s) & $Ctl exec -Host $Target -ConnectTimeoutSeconds 30 -Application "C:\WINDOWS\TEMP\$exe" -Arguments $a -TimeoutSeconds $s -Json 2>$null 6>$null | ConvertFrom-Json }
  $w = & $run 'WINLIST.EXE' 'close all' 30
  if ($null -eq $w -or $w.TimedOut -or $w.ExitCode -ne 0) { return "windows still open: $($w.ExitCode)" }
  $drives = (& $Ctl inventory -Host $Target -ConnectTimeoutSeconds 30 -Json | ConvertFrom-Json).Records |
    Where-Object { $_.Record -eq 'drive' -and $_.Fields.type -eq 'network' } | ForEach-Object { $_.Fields.letter }
  foreach ($d in $drives) {
    $r = & $run 'UDTEST.EXE' "detach $d" 60
    if ($null -eq $r -or $r.TimedOut -or $r.Stdout -notmatch ' 0\s*$') { return "drive ${d}: would not go: $($r.Stdout)" }
  }
  # closes the hidden session Windows keeps after a console program is ended by force, then lists the rest.
  # Keep it last: a DOS or console program started after it can crash Windows
  $s = & $run 'DOSEND.EXE' 'spare' 40
  if ($null -eq $s -or $s.TimedOut -or $s.ExitCode -ne 0) { return "DOS sessions open: $($s.Stdout)" }
  ''
}

function Restart-Card([string]$Ctl, [string]$Target, [string]$Name, [int]$Attempts = 3) {
  $h = @{ Host = $Target; ConnectTimeoutSeconds = 30 }
  $before = (& $Ctl info @h -Json | ConvertFrom-Json).BootCounter
  $down = $false
  $why = Clear-Card $Ctl $Target
  if ($why) { return [pscustomobject]@{ Ok = $false; Boot = '-'; Before = $before; WentDown = $false; Why = $why } }
  for ($a = 1; $a -le $Attempts -and -not $down; $a++) {
    & $Ctl input -Sequence 'key ESCAPE; delay 500; key CTRL+ESC; delay 1500; key U' @h 2>&1 | Out-Null
    Start-Sleep -Seconds 25
    & $Ctl input -Sequence 'key R; delay 500; key ENTER' @h 2>&1 | Out-Null
    for ($t = 0; $t -lt 12; $t++) {
      Start-Sleep -Seconds 5
      $i = & $Ctl info -Host $Target -ConnectTimeoutSeconds 5 -Json 2>$null 6>$null
      if ($LASTEXITCODE -ne 0 -or ($i | ConvertFrom-Json).BootCounter -ne $before) { $down = $true; break }
    }
    if (-not $down) { "restart attempt ${a}: card still up after 60 s, retrying" }
  }
  $ok = $false
  $boot = '-'
  if ($down) {
    for ($t = 0; $t -lt 30 -and -not $ok; $t++) {
      Start-Sleep -Seconds 10
      $i = & $Ctl info -Host $Target -ConnectTimeoutSeconds 5 -Json 2>$null 6>$null
      if ($LASTEXITCODE -eq 0) { $i = $i | ConvertFrom-Json; $ok = $i.BootCounter -ne $before -and $i.DesktopReady; $boot = $i.BootCounter }
    }
  }
  Add-Content -Path (Join-Path $env:TEMP 'm8_card_restarts.log') -Value ('{0}  {1}  boot {2} -> {3}  {4}' -f (Get-Date -Format 'yyyy-MM-dd HH:mm'), $Name, $before, $(if ($ok) { $boot } else { '-' }), $(if ($ok) { 'ok' } elseif ($down) { 'did not come back' } else { 'never went down' }))
  [pscustomobject]@{ Ok = $ok; Boot = $boot; Before = $before; WentDown = $down }
}
