# Next session (written 2026-12-04)

**Standing:** prescribed tasks (commits/pushes, research, write-ups, bed chores) go to cheaper agents —
Haiku commits (push from PowerShell), Sonnet researches. See `CLAUDE.md` "Models and agents".

Branch `t130b-miniport`. Streams unchanged from `next_session_2026_12_04.md`: (1) T130X/BlueSCSI first,
(2) USB-via-SCSI LUN when the hub arrives, (3) graphics on the bed in tandem.

## Done 12-04, all on the card

- **T130X stage 2** (IRQ 3, disconnect/reselection): bed and card, `docs/captures/2026-12-04_t130x_stage2_*`.
- **BlueSCSI firmware**, our patches `cloud/bluescsi/firmware/0002-0004`: padded multi-packet reads, 64-deep
  queue that drops when full, Toolbox reboot (DBh "BOOT"), whole-128-byte-block replies for a flagged READ.
  `Debug=0` in `bluescsi.ini`. Flash from the 5160: `TBGET 1 5 -put file BlueSCSI_Pico_2_DaynaPORT4.bin`
  (name 32 characters at most), read back, `TBGET 1 5 -reboot` (`cloud/bluescsi/REMOTE_ACCESS.md`).
- **T130X tightening**: one bus read per byte fewer, data bus held per phase, no arm/reset when nothing parked,
  inline IN/OUT, block mode for flagged DaynaPORT READs. Empty READ 5.44 -> 4.06 ms; 8,192 B.
  C400PRB identical, WRTEST PASS on bed and card (`docs/captures/2026-12-04_t130x_tighten_bed/`, `..._blk2_card/`).
- **GlidePoint keypad**: `drivers/gpkey/GPKEY.VXD` works on the card, all 17 keys (`docs/glidepoint_keypad.md`).

## Outstanding, in order

1. Done 12-04: **frame throughput** - a READ with two full frames takes ~13 ms in block mode against ~175 ms
   by PIO (~190 vs ~16 KB/s). Traffic only reaches the BlueSCSI once it has an IP: DAYNAPRB `-arp <pc> -src <ip>`
   (`docs/captures/2026-12-04_blk2_card/README.md`). The NDIS driver must use the flagged READ.
2. Done 12-04: **SCSI command layer** `drivers/daynaport/DAYNAIOS.VXD` (IOSUBSYS, IOS pass-through, asm, 5.8 KB):
   MAC read and empty block READ on the card (`docs/captures/2026-12-04_daynaios_card/`). Next: a DaynaPORT device in
   the fork on 86Box's network backend so the NDIS layer is written on the bed; NDIS layer in asm, full NDIS 3.0 MAC.
   **NDIS driver** for the DaynaPORT (uses the flagged READ), then the DOS route (own ASPI manager + DP.COM),
   measure against the 3C509B, then pull the 3C509B (`docs/t130b_miniport_plan.md`).
3. **Before publishing T130X**: card run with the whole chain plus a soak, `dist/` + install notes, owner verifies.
4. Footprint: code is 4.7 KB; file size is mostly section alignment.
5. Small: the stale `BlueSCSI_Pico_2_DaynaPORT_fw4.bi` on the SD (Toolbox cannot delete); the live SD
   `bluescsi.ini` comment still says "flashed at the next power-up".
6. Later firmware: held READ with the phase-mismatch IRQ (bed first, opt-in); receive filter (broadcast/multicast
   not asked for never crosses the bus, owner 12-04). Owner 12-04: the firmware work is given back - patches
   0001-0004 and what follows offered to BlueSCSI (and ZuluSCSI), each opt-in so stock hosts see no change;
   owner sends.

Card state: T130X `8202A7B1...` loaded, backup of the stage 2 driver at `C:\T130X_S2.MPD`; `GPKEY.VXD` in
`SYSTEM.INI` (backup `SYSTEM.BSR`). Bed `vm_5160_dbg` closed at session end.
