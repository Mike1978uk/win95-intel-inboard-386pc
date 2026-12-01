# Start one DirectDraw/Direct3D demo or test on the 5160 or a bed through the V9x agent, let it run,
# close it, and collect what it wrote. The same start every time, for A/B runs and for recordings.
#
#   tools\demo_run.ps1 -Demo twist|tunnel|m8d3df|m8ddb|pg640 [-Target card|bed] [-Label x] [-Seconds 30]
#                      [-Hog 512] [-Grab] [-OutDir dir]
#
# twist and tunnel run until Esc: they start detached and get Esc after -Seconds, then M8CENSUS reads
# M8DD32's counters for them. m8d3df, m8ddb and pg640 end by themselves. -Grab makes m8d3df dump both
# card pages (C:\M8D3DF.GRB, copied out as <Label>.GRB). Results land in -OutDir (default: %TEMP%\demo_run).
param(
  [Parameter(Mandatory)][ValidateSet('twist', 'tunnel', 'm8d3df', 'm8ddb', 'pg640')][string]$Demo,
  [ValidateSet('card', 'bed')][string]$Target = 'card',
  [string]$Label = '',
  [int]$Seconds = 30,
  [int]$Hog = 0,
  [switch]$Grab,
  [string]$OutDir = (Join-Path $env:TEMP 'demo_run')
)
$ErrorActionPreference = 'Stop'
$ctl = 'C:\Users\lycet\tools\v9x-remote-agent\host\v9xremote-0.12.0\scripts\v9xctl.ps1'
$agentHost = if ($Target -eq 'card') { '192.168.68.62' } else { '127.0.0.1' }
if (-not $Label) { $Label = '{0}_{1}_{2}' -f $Target, $Demo, (Get-Date -Format 'HHmm') }
New-Item -ItemType Directory -Force $OutDir | Out-Null

function Agent([string]$verb, [hashtable]$a) {
  $out = & $ctl $verb @a -Host $agentHost -ConnectTimeoutSeconds 60 -Json
  if ($LASTEXITCODE -ne 0) { throw "v9xctl $verb failed ($LASTEXITCODE): $out" }
  $out
}
# The desktop's width, to see a full-screen program end: the next one must not start while the
# last still holds the screen, as two exclusive DirectDraw programs fight over the card.
$desk = (Agent info @{} | ConvertFrom-Json).ScreenWidth
function WaitDesktop([int]$seconds) {
  for ($t = 0; $t -lt $seconds; $t += 5) {
    $w = (Agent info @{} | ConvertFrom-Json).ScreenWidth
    if ($w -eq $desk) { return }
    Start-Sleep -Seconds 5
  }
  throw "$Demo still holds the screen ($w wide, desktop $desk) after $seconds s: stopped, nothing else started"
}
function Fetch([string]$guest, [string]$name) {
  $st = Agent stat @{ Path = $guest } | ConvertFrom-Json
  if ($st.Exists) { Agent get @{ Source = $guest; Destination = (Join-Path $OutDir $name) } | Out-Null; $name }
}

$interactive = @{
  twist  = @{ Exe = 'C:\TWIST\M8TWIST.EXE'; Dir = 'C:\TWIST' }
  tunnel = @{ Exe = 'C:\D3DS\M8TUNF.EXE'; Dir = 'C:\D3DS' }
}
if ($interactive.ContainsKey($Demo)) {
  $d = $interactive[$Demo]
  Agent exec @{ Application = $d.Exe; WorkingDirectory = $d.Dir; Detach = $true; TimeoutSeconds = 60 } | Out-Null
  Start-Sleep -Seconds $Seconds
  # Esc ends the SDK samples; a second Esc covers one that showed a message first.
  Agent input @{ Sequence = 'key ESC; delay 2000; key ESC' } | Out-Null
  WaitDesktop 120
  Agent exec @{ Application = 'C:\M8CENSUS.EXE'; Arguments = $Label; TimeoutSeconds = 60 } | Out-Null
  $got = Fetch 'C:\M8CENSUS.TXT' "$Label.census.txt"
} else {
  switch ($Demo) {
    'm8d3df' {
      $args_ = "$Label 3 norm " + $(if ($Grab) { 'grab' } else { 'hal' })
      Agent exec @{ Application = 'C:\M8D3DF.EXE'; Arguments = $args_; TimeoutSeconds = $(if ($Grab) { 3600 } else { 900 }) } | Out-Null
      $got = @(Fetch 'C:\M8D3DF.TXT' "$Label.M8D3DF.txt")
      if ($Grab) { $got += Fetch 'C:\M8D3DF.GRB' "$Label.GRB" }
    }
    'm8ddb' {
      Agent exec @{ Application = 'C:\M8DDB.EXE'; Arguments = $Label; TimeoutSeconds = 300 } | Out-Null
      $got = Fetch 'C:\M8DDB.TXT' "$Label.M8DDB.txt"
    }
    'pg640' {
      Agent exec @{ Application = 'C:\M8DDB.EXE'; Arguments = "pg640 $Hog $Label"; TimeoutSeconds = 900 } | Out-Null
      $got = Fetch 'C:\M8DDB.TXT' "$Label.M8DDB.txt"
    }
  }
  WaitDesktop 120
}
"$Demo on $Target as $Label -> $OutDir : $($got -join ', ')"
