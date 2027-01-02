param($Name,$Pkg,$Port,$Mode)
$S='C:\Users\lycet\AppData\Local\Temp\claude\s\810117941250\scratchpad'; $R='C:\Users\lycet\RiderProjects\86Box-Inboard'; $b="$S\beds\$Name"; $v='C:\Users\lycet\RiderProjects\V9x-lighter\scripts\v9xctl.ps1'; $K="$R\tools\stickcon"
$out="$S\trial_$Name.txt"; Remove-Item $out -EA 0
function L($s){ "$(Get-Date -f HH:mm:ss) $s" | Add-Content $out }
New-Item -ItemType Directory -Force $b | Out-Null; Copy-Item "$R\vm_5160_dbg\card.img","$R\vm_5160_dbg\c400test.img" $b -Force; if(-not(Test-Path "$b\nvr")){Copy-Item -Recurse "$R\vm_5160_dbg\nvr" $b}
$g=12300+$Port-9800
[IO.File]::WriteAllLines("$b\86box.cfg",((Get-Content "$R\vm_5160_dbg\86box.cfg"|?{$_ -notmatch '^uuid'}) -replace '^0_external = 9869',"0_external = $Port" -replace '^gdbstub_port.*',"gdbstub_port = $g"))
if(-not(Test-Path "$b\roms")){ cmd /c mklink /J "$b\roms" "$R\vm_5160_dbg\roms" | Out-Null }
foreach($f in @("$S\$Pkg\V9XAGNT.EXE",'C:\V9XREM~1\V9XAGNT.EXE'),@("$K\STICKCON.EXE",'C:\WINDOWS\TEMP\STICKCON.EXE'),@("$K\WOAEND.EXE",'C:\WINDOWS\TEMP\WOAEND.EXE')){ $o=python "$R\tools\fatcp.py" "$b\card.img" $f[1] $f[0] --yes 2>&1; if($LASTEXITCODE){ L "fatcp $($f[1]): $o"; exit } }
& pwsh -NoProfile -File "$R\tools\bed_launch.ps1" -Exe "$R\86box_next\build_1230\src\86Box.exe" -VmPath $b -Seconds 0 -AllowMouse *> "$b\launch.txt"
$id=[int]([regex]::Match((Get-Content "$b\launch.txt" -Raw),'(?m)^pid\s+(\d+)').Groups[1].Value); if(-not $id){ L (Get-Content "$b\launch.txt" -Raw); exit }
$c=@{Host='127.0.0.1';Port=$Port;ConnectTimeoutSeconds=12}
function J($sb){ $r=(& $sb 2>$null|Out-String); $script:x=$LASTEXITCODE; try{$r|ConvertFrom-Json}catch{$null} }
function Ping($w){ $q=J { & $v ping @c -Json }; L "$w ping: $(if($q.Success){"yes $($q.AgentBuild)"}else{'NO ANSWER'})"; [bool]$q.Success }
$t=Get-Date; do{ Start-Sleep 4; $q=J { & $v ping @c -Json } } until($q.Success -or ((Get-Date)-$t).TotalSeconds -gt 260); if(-not(Ping 'start')){ } else {
Start-Sleep 20
function X($app,$a,$lim){ $t=Get-Date; $q=J { & $v exec -Application "C:\WINDOWS\TEMP\$app" -Arguments $a -TimeoutSeconds $lim @c -Json }; L ("$a (limit $lim): host exit $x after {0:N1} s, timed out $($q.TimedOut), agent ms $($q.ElapsedMilliseconds), pid $($q.Pid)" -f ((Get-Date)-$t).TotalSeconds); $q }
function V($cmd,$lim){ $t=Get-Date; $q=J { & $v shell -Command $cmd -TimeoutSeconds $lim @c -Json }; L ("shell $cmd (limit $lim): host exit $x after {0:N1} s, timed out $($q.TimedOut), agent ms $($q.ElapsedMilliseconds), out '$(($q.Stdout -replace '\s+',' ').Trim())'" -f ((Get-Date)-$t).TotalSeconds) }
if($Mode -eq 'fake'){ V 'VER' 40; V 'ECHO ~' 8; $null=Ping 'after'; V 'VER' 40; V 'ECHO ~' 60; Start-Sleep 20; V 'VER' 40; $q=X WOAEND.EXE list 20; L (($q.Stdout -split "`n"|Select-String 'WINOA|tty') -join ' / ')}
else { $null=X STICKCON.EXE 'sleep 60' 3; Start-Sleep 4; if($Mode -eq 'two'){ $null=X STICKCON.EXE 'sleep 60' 1; Start-Sleep 5 }; $q=X WOAEND.EXE list 20; $m=[regex]::Matches($q.Stdout,'window \w+ pid (\w+) thread \w+ class tty visible 0'); L "hidden sessions $($m.Count)"
 if($m.Count){ foreach($h in $m){ $null=X WOAEND.EXE "quit $($h.Groups[1].Value)" 20 }; Start-Sleep 2; if(Ping 'after quit'){ V 'VER' 10; if(Ping 'after hang'){ Start-Sleep 8; $null=X WOAEND.EXE list 20; V 'VER' 10; $null=Ping 'second hang'; $q=(& $v reboot -JobId hang1 -WaitSeconds 170 @c 2>&1|Out-String) -replace '\s+',' '; L "restart asked: exit $LASTEXITCODE $($q.Substring(0,[Math]::Min(200,$q.Length)))" } } } }
if($q=(& $v cat -Path C:\V9XREMOTE\AGENT.LOG -Tail 60 @c 2>$null)){ $q|Select-String 'mode=1|abandon|result=[^0]'|Select-Object -Last 8|%{ L "log $_" } }; $q=(& $v list -Path 'C:\V9XREMOTE\AGENT.*' @c -Json 2>$null|ConvertFrom-Json); L (($q.Entries|%{"$($_.Name) $($_.Size)"}) -join ', ') }
& pwsh -NoProfile -File "$S\shotid.ps1" -Out "$S\trial_$Name.png" -Id $id | Out-Null
Stop-Process -Id $id -Force; L 'bed closed'
