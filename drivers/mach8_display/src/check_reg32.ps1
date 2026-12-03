# Refuse a 16-bit driver object that changes ESI, EDI, EBX or EBP without saving it first.
# Win95's 16-bit USER and GDI keep 32-bit values in those registers across calls into the
# driver, and Watcom only tracks their low halves, so a .386 inline helper that leaves a high
# word set makes USER fault later, far from the helper (Explorer, 2026-12-03).
#
#   .\check_reg32.ps1 -Out <build dir>      (build.ps1 runs it on every build)
#
# Reads each object's disassembly in order. A push of the register (or pushad) opens a saved
# region, the matching pop closes it; a write outside any saved region fails the build.

param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'

$objs = 'enable', 'screen', 'm8hw', 'dd16', 'fb16', 'poly3d', 'thunks', 'switch', 'spans',
        'hash', 'xlat', 'fb16cv', 'text', 'pixel', 'blt'
$regs = 'esi', 'edi', 'ebx', 'ebp'
# Destination-writing instructions; string ops write ESI/EDI through 32-bit addressing.
$write = '^(mov|movzx|movsx|xor|add|sub|adc|sbb|and|or|not|neg|inc|dec|shl|shr|sal|sar|rol|ror|rcl|rcr|shld|shrd|lea|imul|xchg|xadd|bswap|cmov[a-z]+|set[a-z]+|pop)$'
$bad = @()

foreach ($o in $objs) {
  $f = Join-Path $Out "$o.obj"
  if (-not (Test-Path $f)) { throw "check_reg32: $f not found" }
  $depth = @{}; foreach ($r in $regs) { $depth[$r] = 0 }
  foreach ($line in (& wdis $f 2>$null)) {
    # "  0012    66 89 CE   mov   esi,ecx" -> mnemonic and operands
    if ($line -notmatch '^\s*[0-9A-F]{4,8}\s+(?:[0-9A-F]{2}\s)+\s*(?:rep[a-z]*\s+)?([a-z]+)\s*(.*)$') { continue }
    $m = $Matches[1]; $ops = $Matches[2].Trim()
    if ($m -eq 'pushad') { foreach ($r in $regs) { $depth[$r]++ }; continue }
    if ($m -eq 'popad')  { foreach ($r in $regs) { if ($depth[$r] -gt 0) { $depth[$r]-- } }; continue }
    if ($m -eq 'push' -and $regs -contains $ops) { $depth[$ops]++; continue }
    if ($m -eq 'pop'  -and $regs -contains $ops) { if ($depth[$ops] -gt 0) { $depth[$ops]-- }; continue }
    $hit = @()
    $dst = ($ops -split ',')[0].Trim()
    if ($m -match $write -and $regs -contains $dst) { $hit += $dst }
    if ($m -eq 'xchg') { $src = ($ops -split ',')[1]; if ($src -and $regs -contains $src.Trim()) { $hit += $src.Trim() } }
    if ($m -match '^(movs|cmps|lods|outs)$' -and $ops -match '\[esi\]') { $hit += 'esi' }
    if ($m -match '^(movs|cmps|stos|scas|ins)$' -and $ops -match '\[edi\]') { $hit += 'edi' }
    foreach ($r in $hit) { if ($depth[$r] -eq 0) { $bad += "$o.obj: $($line.Trim())" } }
  }
}
if ($bad) { throw "16-bit code changes a 32-bit register it did not save (see check_reg32.ps1):`n$($bad -join "`n")" }
"check_reg32: no unsaved ESI/EDI/EBX/EBP writes in $($objs.Count) objects"
