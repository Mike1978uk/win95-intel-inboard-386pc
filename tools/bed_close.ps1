# Close an 86Box bed once Windows 95 has finished shutting down.
#
#   pwsh -File tools/bed_close.ps1 -ProcessId <pid> [-WaitSeconds 600]
#
# Run after a clean shutdown (v9x_shutdown or Start > Shut Down). 86Box does not exit by
# itself at "It's now safe to turn off your computer", so a bed otherwise sits there.
# Closes the process only when the window is at least 85% near-black and unchanged for
# 10 s: the "safe to turn off" screen is orange text on black, while the colourful
# "shutting down" logo is still up as long as disks are being flushed.
# Exit 0 closed, 1 not reached in time (process left alone), 2 process already gone.
param(
  [Parameter(Mandatory)] [int]$ProcessId,
  [int]$WaitSeconds = 600
)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class BC {
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out R r);
  public struct R { public int L, T, Rt, B; }
}
"@

# Fraction of near-black pixels and a coarse signature of the frame, sampled on a grid.
# The top 80 px are skipped: they hold the 86Box menu and toolbar, not the guest.
function Get-Frame($p) {
  $h = $p.MainWindowHandle
  if ($h -eq 0) { return $null }
  [BC+R]$r = New-Object BC+R
  [void][BC]::GetClientRect($h, [ref]$r)
  $w = $r.Rt - $r.L; $ht = $r.B - $r.T
  if ($w -le 0 -or $ht -le 100) { return $null }
  $bmp = New-Object System.Drawing.Bitmap $w, $ht
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $dc = $g.GetHdc(); [void][BC]::PrintWindow($h, $dc, 3); $g.ReleaseHdc($dc); $g.Dispose()
  $dark = 0; $n = 0; $sig = New-Object System.Text.StringBuilder
  for ($y = 80; $y -lt $ht; $y += 8) {
    for ($x = 0; $x -lt $w; $x += 8) {
      $c = $bmp.GetPixel($x, $y); $n++
      if ($c.R -lt 24 -and $c.G -lt 24 -and $c.B -lt 24) { $dark++ }
      [void]$sig.Append([char](65 + (($c.R + $c.G + $c.B) -shr 5)))
    }
  }
  $bmp.Dispose()
  return @{ Dark = $dark / $n; Sig = $sig.ToString() }
}

$deadline = (Get-Date).AddSeconds($WaitSeconds)
$lastSig = $null; $stableSince = $null
while ((Get-Date) -lt $deadline) {
  $p = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
  if (-not $p) { Write-Host "process $ProcessId already gone"; exit 2 }
  $f = Get-Frame $p
  if ($f -and $f.Dark -ge 0.85) {
    if ($f.Sig -eq $lastSig) {
      if (((Get-Date) - $stableSince).TotalSeconds -ge 10) {
        Write-Host ("safe-to-turn-off screen held 10 s ({0:P0} dark): closing {1}" -f $f.Dark, $ProcessId)
        Stop-Process -Id $ProcessId -Confirm:$false
        exit 0
      }
    } else { $lastSig = $f.Sig; $stableSince = Get-Date }
  } else { $lastSig = $null }
  Start-Sleep -Seconds 2
}
Write-Host "shutdown screen not reached in $WaitSeconds s; $ProcessId left running"
exit 1
