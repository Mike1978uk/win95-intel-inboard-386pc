# Read-only health check of a USB card or stick. Never writes.
#   pwsh tools\bluescsi\usb_check.ps1 -Drive D            about a minute: 1 MB blocks spread over the whole card
#   pwsh tools\bluescsi\usb_check.ps1 -Drive D -Full      every byte
# Reads the raw disk when run as administrator, otherwise the raw volume or, if refused, every file.
# It cannot tell a card that lies about its size: that needs a test that overwrites the card.
param([Parameter(Mandatory)][ValidatePattern('^[D-Zd-z]$')][string]$Drive, [switch]$Full, [int]$Seconds = 50)
$ErrorActionPreference = 'Stop'
$part = Get-Partition -DriveLetter $Drive
$disk = Get-Disk -Number $part.DiskNumber
if ($disk.BusType -ne 'USB') { throw "${Drive}: is not a USB disk" }
if ($part.Size -lt 2MB) { "${Drive}: is only $($part.Size) bytes, not checked"; exit 0 }
$block = 1MB; $buf = [byte[]]::new($block)
$bad = [Collections.Generic.List[string]]::new(); $slow = 0; $worst = 0; $done = 0L
$s = $null
foreach ($try in @(@("\\.\PhysicalDrive$($disk.Number)", $disk.Size), @("\\.\${Drive}:", $part.Size))) {
    try {
        # No buffering in Windows: a second read must come from the card
        $s = [IO.FileStream]::new($try[0], 'Open', 'Read', 'ReadWrite', 4096, [IO.FileOptions]0x20000000)
        $name = $try[0]; $size = $try[1]; break
    } catch { $why = $_.Exception.Message }
}
$clock = [Diagnostics.Stopwatch]::StartNew()
if ($s) {
    $blocks = [int][math]::Floor($size / $block)
    # Spread order: ends first, then ever finer steps, so a short run still covers the whole card
    $order = if ($Full) { 0..($blocks - 1) } else {
        $seen = [Collections.Generic.HashSet[int]]::new()
        $o = [Collections.Generic.List[int]]::new()
        foreach ($i in 0, ($blocks - 1)) { if ($seen.Add($i)) { $o.Add($i) } }
        for ($step = $blocks / 2; $step -ge 1 -and $o.Count -lt 4000; $step /= 2) { for ($x = $step; $x -lt $blocks; $x += 2 * $step) { if ($seen.Add([int][math]::Floor($x))) { $o.Add([int][math]::Floor($x)) } } }
        $o
    }
    foreach ($i in $order) {
        if (-not $Full -and $clock.Elapsed.TotalSeconds -gt $Seconds) { break }
        $t = $clock.ElapsedMilliseconds
        try { [void]$s.Seek([long]$i * $block, 'Begin'); $n = $s.Read($buf, 0, $block); if ($n -ne $block) { $bad.Add("$i MB: $n bytes") } else { $done += $n } }
        catch { $bad.Add("$i MB: $($_.Exception.InnerException.Message ?? $_.Exception.Message)"); if ($bad.Count -ge 20) { break } }
        $ms = $clock.ElapsedMilliseconds - $t; if ($ms -gt $worst) { $worst = $ms }; if ($ms -gt 1000) { $slow++ }
    }
    $s.Close()
    $what = "{0}: {1:n0} of {2:n0} MB" -f $name, ($done / 1MB), ($size / 1MB)
} else {
    $files = Get-ChildItem "${Drive}:\" -Recurse -File -Force -ErrorAction SilentlyContinue
    foreach ($f in $files) {
        if (-not $Full -and $clock.Elapsed.TotalSeconds -gt $Seconds) { break }
        try { $r = $f.Open('Open', 'Read', 'ReadWrite'); $t = $clock.ElapsedMilliseconds
              while (($n = $r.Read($buf, 0, $block)) -gt 0) { $done += $n; $ms = $clock.ElapsedMilliseconds - $t; if ($ms -gt $worst) { $worst = $ms }; if ($ms -gt 1000) { $slow++ }; $t = $clock.ElapsedMilliseconds }
              $r.Close() } catch { $bad.Add("$($f.FullName): $($_.Exception.Message)") }
    }
    $what = "files only (not administrator: $why): {0:n0} MB of {1} files" -f ($done / 1MB), $files.Count
}
'{0} in {1:n0} s, {2:n1} MB/s; slowest megabyte {3} ms, {4} over a second; {5} unreadable' -f $what, $clock.Elapsed.TotalSeconds, ($done / 1MB / [math]::Max(0.1, $clock.Elapsed.TotalSeconds)), $worst, $slow, $bad.Count
$bad | Select-Object -First 20
if ($bad.Count) { exit 1 }
