# Network rate while the CF card copies the same 4 MB file round and round, and the CF copy alone
param([string]$Card='192.168.68.71')
$ctl='C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'; $c=@{EndpointHost=$Card;ConnectTimeoutSeconds=60;Json=$true}; $t='C:\WINDOWS\TEMP'
$idle=((& $ctl exec @c -Application 'C:\M8IDLE.EXE' -Arguments '10 10 600' -TimeoutSeconds 660 2>$null 6>$null | ConvertFrom-Json).Stdout -split "`n" | ? { $_.Trim() })
"$(Get-Date -Format HH:mm:ss) $($idle[-1])"; if($idle[-1] -notmatch 'quiet\s+10'){ 'NOT IDLE'; return }
$src="$env:TEMP\DN512.BIN"; if(-not(Test-Path $src)){ $r=[byte[]]::new(512KB); [Random]::new(2).NextBytes($r); [IO.File]::WriteAllBytes($src,$r) }
function Dos($a,$s=90){ (& $ctl exec @c -Application 'C:\WINDOWS\COMMAND.COM' -Arguments "/F /C $a" -TimeoutSeconds $s 2>$null 6>$null|ConvertFrom-Json) }
# G: is the BlueSCSI's scratch disk with the file from disk_with_net.ps1 -Mode setup
Dos "COPY /B G:\DN4M.BIN $t\CF4M.BIN" | Out-Null
$s=& $ctl stat @c -Path "$t\CF4M.BIN" 2>$null 6>$null|ConvertFrom-Json; "CF test file $($s.Size) bytes"; if($s.Size -ne 4194304){ 'no test file'; return }
1..3 | % { $x=Get-Date; Dos "COPY /B $t\CF4M.BIN NUL" | Out-Null; 'CF alone: {0:n0} KB/s' -f (4096/((Get-Date)-$x).TotalSeconds) }
[IO.File]::WriteAllText("$env:TEMP\CFLOOP.BAT","@ECHO OFF`r`n:AGAIN`r`nIF NOT EXIST $t\CFLOOP.ON GOTO DONE`r`nCOPY /B $t\CF4M.BIN NUL`r`nGOTO AGAIN`r`n:DONE`r`n")
[IO.File]::WriteAllText("$env:TEMP\CFLOOP.ON",'on')
& $ctl put @c -Source "$env:TEMP\CFLOOP.BAT" -Destination "$t\CFLOOP.BAT" 2>$null 6>$null|Out-Null
& $ctl put @c -Source "$env:TEMP\CFLOOP.ON" -Destination "$t\CFLOOP.ON" 2>$null 6>$null|Out-Null
& $ctl exec @c -Detach -ShowWindow -Application 'C:\WINDOWS\COMMAND.COM' -Arguments "/F /C $t\CFLOOP.BAT" 2>$null 6>$null|Out-Null; Start-Sleep 4
1..8 | % { $x=Get-Date; & $ctl put @c -Source $src -Destination "$t\DN512.BIN" 2>$null 6>$null|Out-Null; $d=512/((Get-Date)-$x).TotalSeconds
  $x=Get-Date; & $ctl get @c -Source "$t\DN512.BIN" -Destination "$env:TEMP\DNBACK.BIN" 2>$null 6>$null|Out-Null; $u=512/((Get-Date)-$x).TotalSeconds
  'network, CF busy: to 5160 {0:n0} KB/s, from 5160 {1:n0} KB/s, same {2}' -f $d,$u,((Get-FileHash $src).Hash -eq (Get-FileHash "$env:TEMP\DNBACK.BIN").Hash) }
& $ctl exec @c -Application 'C:\WINDOWS\COMMAND.COM' -Arguments "/F /C DEL $t\CFLOOP.ON" -TimeoutSeconds 60 2>$null 6>$null|Out-Null
$i=0; do{ Start-Sleep 5; $b=@((& $ctl ps @c 2>$null 6>$null|ConvertFrom-Json).Processes|? Name -match 'WINOA386').Count; $i++ }while($b -and $i -lt 12); "loop still there: $b"
foreach($f in 'CF4M.BIN','CFLOOP.BAT'){ Dos "DEL $t\$f" | Out-Null }
"done $(Get-Date -Format HH:mm:ss)"

