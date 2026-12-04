# Next session (written 2026-12-04)

**Standing:** prescribed tasks (commits/pushes, research, write-ups, bed chores) go to cheaper agents —
Haiku commits, Sonnet researches. See `CLAUDE.md` "Models and agents".

Streams and order unchanged from `docs/next_session_2026_12_04.md` (BlueSCSI/T130B first, USB LUN when
the hub arrives, graphics on the bed in tandem).

## Goal next session (owner, 12-04): finish the driver and take polling down, ideally away

- Today: an empty READ costs 3 ms and blocks the CPU (T130X waits by polling the 53C400). Idle back-off
  4 -> 32 ms, so idle polling takes about 10% of the 5160.
- Removing it: async API (done) + T130X stage 2 (IRQ 3, disconnect/reselection; the bed model is done, the
  driver is not) + held READ in the firmware (BlueSCSI holds the READ open and answers when a frame arrives).
  Then DAYNANET submits one READ and waits for the interrupt; no timer.
- Steps short of that: lengthen the idle back-off; stop polling when no protocol has the adapter open;
  pause via 0x0E (receiver off).
- Tray utility after the driver works: pause switch (0x0E) and WiFi scan/join (opcode 1C through DAYNAIOS);
  it queries the driver only when opened, never polls. Keep it tiny.
- Package: DAYNAIOS + DAYNANET installed by one INF; release write-up lists both with the firmware.

## Where DAYNANET stands (#50, branch `t130b-miniport`)

- Done and pushed: DAYNAIOS async ring-0 API (`61e3fa43`); 3.02 ms per empty READ on the card.
- Built, **uncommitted**: `drivers/daynaport/DAYNANET.ASM/.DEF/.INF/.VXD`, `build.ps1`, `dntest.c` +
  `DNTEST.EXE` (`net` mode), plan doc update, `docs/captures/2026-12-04_bed_root_tidy/README.md`.
- Bed `vm_5160_dbg`: installed from the Network panel (Add > Adapter > Have Disk > `C:\DAYNA`); class key
  `Net\0002`, devnode `ROOT\NET\0002`. Live status: `REGEDIT /E` of `HKEY_DYN_DATA\Config Manager\Enum`.
- **Works on the bed (12-04):** stage 17, DHCP 10.0.3.15 over the DaynaPORT, ping 4/4 at 6 ms
  (`docs/captures/2026-12-04_daynanet_bed/`). Three fixes: byte-packed MAC characteristics, driver on the
  SCSI devnode (root starts before the bus scan), non-zero adapter context to NdisRegisterAdapter.
- Shutdown hang: cause found in our code (no System_Exit handler; a late READ completion re-armed the
  poll timer after RemoveAdapter). Fixed with `ND_Stop`; one clean restart with ping after it. Repeat a few.
- **Next:** (1) the card: copy DAYNANET.VXD to SYSTEM and DAYNANET.INF to INF, add the adapter in the
  Network panel, then bind it to `Enum\SCSI\DAYNA...` as in `docs/captures/2026-12-04_daynanet_bed/move.reg`
  (card instance key differs: export it first; ID 5 LUN 1), disable the root devnode, reboot, `DNTEST net`,
  WINIPCFG, ping; keep the 3C509B until the agent runs over the DaynaPORT; (2) INF onto the SCSI devnode
  directly; (3) transfer test against the 3C509B.
- Tools: `build.ps1` from PowerShell only (LINK fails from bash). NDIS.VXD disassembly: a small LE loader
  `tools/le_image.py` (applies fixups, object k at 0x100000*k; `dis()`, `refs()`).
- Never run a v9x exec in parallel with a reboot (BSOD 0D on 12-04).

## Session end chores still owed

- Bed: restore `vm_5160_dbg/86box.cfg` from `86box.cfg.pre_dayna` when DaynaPORT work on the bed ends;
  clean shutdown and close it.
- Card: DAYNAIOS 404C1BA9 in IOSUBSYS, DNTEST in `C:\V9XREMOTE`.
- Haiku agent: commit the uncommitted list above to `t130b-miniport` and push.
