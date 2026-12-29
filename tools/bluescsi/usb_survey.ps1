# Lists every USB storage unit (slot) on this PC each time one changes: reader, slot, card size,
# partitions, file system. Reads only. For the USB storage work: which shapes must the BlueSCSI handle?
#   pwsh tools\bluescsi\usb_survey.ps1 -Minutes 30 -Out survey.txt
param([int]$Minutes = 30, [string]$Out = (Join-Path $env:TEMP 'usb_survey.txt'))
function Get-Units {
    foreach ($d in Get-CimInstance Win32_DiskDrive | Where-Object { $_.PNPDeviceID -like 'USBSTOR*' -or $_.PNPDeviceID -like 'SCSI*UAS*' } | Sort-Object PNPDeviceID) {
        $line = '{0} | slot {1} | ' -f $d.Model, $d.SCSILogicalUnit
        if (-not $d.Size) { "$line no card"; continue }
        $line += '{0:n0} MB, {1}-byte sectors, ' -f ($d.Size / 1MB), $d.BytesPerSector
        $disk = Get-Disk -Number $d.Index -ErrorAction SilentlyContinue
        $line += "$($disk.PartitionStyle)"
        foreach ($p in Get-Partition -DiskNumber $d.Index -ErrorAction SilentlyContinue) {
            $v = $p | Get-Volume -ErrorAction SilentlyContinue
            $line += '; partition {0} type {1:X2}h at {2}, {3:n0} MB, {4} "{5}" clusters {6} KB' -f $p.PartitionNumber, [int]$p.MbrType, ($p.Offset / 512), ($p.Size / 1MB), $v.FileSystem, $v.FileSystemLabel, ($v.AllocationUnitSize / 1KB)
        }
        $line
    }
}
$last = $null; $end = (Get-Date).AddMinutes($Minutes)
while ((Get-Date) -lt $end) {
    $now = @(Get-Units) -join "`n"
    if ($now -ne $last) {
        # A card can appear before its partitions do: take the list once it has settled
        Start-Sleep 3; $now = @(Get-Units) -join "`n"
        $text = "== $(Get-Date -Format HH:mm:ss)`n$(if ($now) { $now } else { 'nothing plugged in' })"
        $text; Add-Content -Path $Out -Value $text; $last = $now
    }
    Start-Sleep 2
}
