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

1. **Frame throughput in block mode** - tried 12-04 (owner approved): 1,400-byte UDP from the PC, broadcast
   (64/s) and unicast to a static neighbour 192.168.68.250 = `00:80:19:8B:9E:8F` (200/s), 30 s each. None
   reached DAYNAPRB (only ~20 small frames of other traffic); the Pico's Wi-Fi MAC is that same address, so the
   cause is not the MAC. Look at the router (client without an IP or DHCP lease) and the firmware's receive
   filter before trying again. Captures `docs/captures/2026-12-04_blk2_card/DAYNAPRB_flood_*.txt`, `..._uni_blk.txt`.
2. **NDIS driver** for the DaynaPORT (uses the flagged READ), then the DOS route (own ASPI manager + DP.COM),
   measure against the 3C509B, then pull the 3C509B (`docs/t130b_miniport_plan.md`).
3. **Before publishing T130X**: card run with the whole chain plus a soak, `dist/` + install notes, owner verifies.
4. Footprint: code is 4.7 KB; file size is mostly section alignment.
5. Small: the stale `BlueSCSI_Pico_2_DaynaPORT_fw4.bi` on the SD (Toolbox cannot delete); the live SD
   `bluescsi.ini` comment still says "flashed at the next power-up".
6. Later firmware: held READ with the phase-mismatch IRQ (bed first, opt-in); upstream the ring-full fix.

Card state: T130X `8202A7B1...` loaded, backup of the stage 2 driver at `C:\T130X_S2.MPD`; `GPKEY.VXD` in
`SYSTEM.INI` (backup `SYSTEM.BSR`). Bed `vm_5160_dbg` closed at session end.
