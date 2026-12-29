param($Proto)
. $Proto
foreach($n in 0,1,2,300){ try { $p=[byte[]]::new($n); $m=[IO.MemoryStream]::new([byte[]](New-V9xFrameBytes -Type 0x9010 -RequestId 7 -Payload $p)); $f=Read-V9xFrame -Stream $m; $o=[IO.MemoryStream]::new(); $o.Write($f.Payload,0,$f.Payload.Length); "$n bytes: ok, got $($o.Length)" } catch { "$n bytes: FAIL $($_.Exception.Message)" } }