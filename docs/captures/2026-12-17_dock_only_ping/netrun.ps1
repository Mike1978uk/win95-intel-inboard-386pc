param([string]$Label, [string]$Wav, [int]$Seconds = 118)
$ctl = 'C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'
$dir = $PSScriptRoot
$job = $null
if ($Wav) {
    $job = Start-Job { param($c, $w) & $c -EndpointHost 192.168.68.71 -ConnectTimeoutSeconds 60 exec -Application 'C:\WINDOWS\TEMP\WAVPLAY.EXE' -Arguments $w -TimeoutSeconds 170 -Json } -ArgumentList $ctl, $Wav
}
$p = [System.Net.NetworkInformation.Ping]::new()
$q = [System.Net.NetworkInformation.Ping]::new()
$rows = for ($i = 0; $i -lt $Seconds; $i++) {
    $t0 = [DateTime]::Now
    $a = $p.SendPingAsync('192.168.68.71', 1000); $b = $q.SendPingAsync('192.168.68.62', 1000)
    [void][Threading.Tasks.Task]::WaitAll($a, $b)
    [pscustomobject]@{ t = $t0.ToString('HH:mm:ss'); dayna = $(if ($a.Result.Status -eq 'Success') { $a.Result.RoundtripTime } else { -1 }); tcom = $(if ($b.Result.Status -eq 'Success') { $b.Result.RoundtripTime } else { -1 }) }
    $left = 1000 - ([DateTime]::Now - $t0).TotalMilliseconds
    if ($left -gt 0) { Start-Sleep -Milliseconds $left }
}
$rows | Export-Csv "$dir\net_$Label.csv" -NoTypeInformation
foreach ($c in 'dayna', 'tcom') {
    $v = $rows.$c; $ok = @($v | Where-Object { $_ -ge 0 } | Sort-Object)
    "{0,-12} {1,-6} lost {2}/{3}  median {4} ms  over60 {5}  max {6}" -f $Label, $c, ($v.Count - $ok.Count), $v.Count, $ok[[int]($ok.Count / 2)], @($ok | Where-Object { $_ -gt 60 }).Count, $ok[-1]
}
if ($job) { $r = $job | Wait-Job -Timeout 180 | Receive-Job; $r | Set-Content "$dir\play_$Label.json"; ($r | Out-String | ConvertFrom-Json).Stdout }
