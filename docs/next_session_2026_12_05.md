# Next session (written 2026-12-04)

**Standing:** prescribed tasks (commits/pushes, research, write-ups, bed chores) go to cheaper agents —
Haiku commits, Sonnet researches. See `CLAUDE.md` "Models and agents".

Streams and order unchanged from `docs/next_session_2026_12_04.md` (BlueSCSI/T130B first, USB LUN when
the hub arrives, graphics on the bed in tandem).

## Where DAYNANET stands (#50, branch `t130b-miniport`)

- Done and pushed: DAYNAIOS async ring-0 API (`61e3fa43`); 3.02 ms per empty READ on the card.
- Built, **uncommitted**: `drivers/daynaport/DAYNANET.ASM/.DEF/.INF/.VXD`, `build.ps1`, `dntest.c` +
  `DNTEST.EXE` (`net` mode), plan doc update, `docs/captures/2026-12-04_bed_root_tidy/README.md`.
- Bed `vm_5160_dbg`: installed from the Network panel (Add > Adapter > Have Disk > `C:\DAYNA`); class key
  `Net\0002`, devnode `ROOT\NET\0002`. Live status: `REGEDIT /E` of `HKEY_DYN_DATA\Config Manager\Enum`.
- **Works on the bed (12-04):** stage 17, DHCP 10.0.3.15 over the DaynaPORT, ping 4/4 at 6 ms
  (`docs/captures/2026-12-04_daynanet_bed/`). Three fixes: byte-packed MAC characteristics, driver on the
  SCSI devnode (root starts before the bus scan), non-zero adapter context to NdisRegisterAdapter.
- **Next:** (1) restart hangs at shutdown with DAYNANET loaded: check Unload/RemoveAdapter/Close and the
  poll timer at shutdown; (2) INF to install on the SCSI devnode (Update Driver), drop the Network-panel
  route; (3) transfer test vs the 3C509B; (4) the card.
- Tools: `build.ps1` from PowerShell only (LINK fails from bash). NDIS.VXD disassembly: a small LE loader
  `tools/le_image.py` (applies fixups, object k at 0x100000*k; `dis()`, `refs()`).
- Never run a v9x exec in parallel with a reboot (BSOD 0D on 12-04).

## Session end chores still owed

- Bed: restore `vm_5160_dbg/86box.cfg` from `86box.cfg.pre_dayna` when DaynaPORT work on the bed ends;
  clean shutdown and close it.
- Card: DAYNAIOS 404C1BA9 in IOSUBSYS, DNTEST in `C:\V9XREMOTE`.
- Haiku agent: commit the uncommitted list above to `t130b-miniport` and push.
