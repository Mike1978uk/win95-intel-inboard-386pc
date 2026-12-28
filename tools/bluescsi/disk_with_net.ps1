<#  disk_with_net.ps1 - the BlueSCSI's disk and network rates on the 5160, alone and together.

      -Mode setup   make the test files on the scratch disk (serial 5A91-4911)
      -Mode net     512 KB each way over the network, compared
      -Mode disk    one 4 MB copy to NUL, timed
      -Mode both    the network test while the copy repeats
      -Mode clean   remove the test files

    Each test prints the BlueSCSI's own command counters (DNTEST time). Settle the machine first (M8IDLE).
    The repeating copy must end before anything else is measured, and before a restart: a DOS session still
    running makes Windows refuse to shut down. #>
param([ValidateSet('setup','net','disk','both','clean')][string]$Mode='setup', [string]$Disk='G:', [string]$Card='192.168.68.71')
$ctl='C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1'; $c=@{EndpointHost=$Card;ConnectTimeoutSeconds=60;Json=$true}; $t='C:\WINDOWS\TEMP'
$src="$env:TEMP\DN512.BIN"; if(-not(Test-Path $src)){ $r=[byte[]]::new(512KB); [Random]::new(2).NextBytes($r); [IO.File]::WriteAllBytes($src,$r) }
function Sh($x,$s=60){ (& $ctl shell @c -ShellCommand $x -TimeoutSeconds $s 2>$null 6>$null | ConvertFrom-Json).Stdout }
function Dn($a){ (& $ctl exec @c -Application 'C:\DAYNA\DNTEST.EXE' -Arguments $a -TimeoutSeconds 40 2>$null 6>$null | ConvertFrom-Json).Stdout }
function Looping { (& $ctl ps @c 2>$null 6>$null | Out-String) -match 'WINOA386' }
if((Sh "VOL $Disk") -notmatch '5A91-4911'){ throw "$Disk is not the scratch disk" }
if($Mode -eq 'setup'){
  $b="@ECHO OFF`r`n:AGAIN`r`nIF NOT EXIST $t\DNLOOP.ON GOTO DONE`r`nCOPY /B $Disk\DN4M.BIN NUL`r`nGOTO AGAIN`r`n:DONE`r`n"; [IO.File]::WriteAllText("$env:TEMP\DNLOOP.BAT",$b)
  & $ctl put @c -Source "$env:TEMP\DNLOOP.BAT" -Destination "$t\DNLOOP.BAT" | Out-Null; & $ctl put @c -Source $src -Destination "$Disk\DNA.BIN" | Out-Null
  Sh "COPY /B $Disk\DNA.BIN+$Disk\DNA.BIN+$Disk\DNA.BIN+$Disk\DNA.BIN $Disk\DNB.BIN" 90 | Out-Null; Sh "COPY /B $Disk\DNB.BIN+$Disk\DNB.BIN $Disk\DN4M.BIN" 90 | Out-Null; Sh "DIR $Disk\DN*.BIN"
}
elseif($Mode -eq 'clean'){ foreach($f in "$Disk\DNA.BIN","$Disk\DNB.BIN","$Disk\DN4M.BIN","$t\DNLOOP.BAT","$t\DN512.BIN"){ Sh "DEL $f" | Out-Null }; Sh "DIR $Disk\DN*.*" }
elseif($Mode -eq 'disk'){
  Dn 'time0' | Out-Null; $x=Get-Date; $o=Sh "COPY /B $Disk\DN4M.BIN NUL" 90; $s=((Get-Date)-$x).TotalSeconds
  'disk: 4 MB in {0:n1} s, {1:n0} KB/s, {2}' -f $s,(4096/$s),$o.Trim(); Dn 'time'
}
else{
  if($Mode -eq 'both'){ Sh "ECHO on> $t\DNLOOP.ON" | Out-Null; & $ctl exec @c -Detach -ShowWindow -Application 'C:\COMMAND.COM' -Arguments "/F /C $t\DNLOOP.BAT" | Out-Null; Start-Sleep 3 }
  try {
    Dn 'time0' | Out-Null
    $x=Get-Date; & $ctl put @c -Source $src -Destination "$t\DN512.BIN" | Out-Null; $d=512/((Get-Date)-$x).TotalSeconds
    $x=Get-Date; & $ctl get @c -Source "$t\DN512.BIN" -Destination "$env:TEMP\DNBACK.BIN" | Out-Null; $u=512/((Get-Date)-$x).TotalSeconds
    '{0}: to 5160 {1:n0} KB/s, from 5160 {2:n0} KB/s, same {3}' -f $Mode,$d,$u,((Get-FileHash $src).Hash -eq (Get-FileHash "$env:TEMP\DNBACK.BIN").Hash)
    Dn 'time'
  } finally {
    if($Mode -eq 'both'){
      Sh "DEL $t\DNLOOP.ON" | Out-Null
      for($i=0; $i -lt 12 -and (Looping); $i++){ Start-Sleep 5 }
      if(Looping){ 'WARNING: the copy loop is still running on the 5160' } else { 'copy loop ended' }
    }
  }
}
