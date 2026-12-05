# T130B miniport (#61, for #50): our own SCSIPORT driver for the Trantor T130B

Owner, 2026-12-03: build our own miniport instead of patching around Trantor's `T130.MPD` - "best control and fix
the issue properly rather than a sticking plaster", and "it may also give us some improvements because we control it
fully".

## Why

Measured on the 5160 on 12-03 through `T130.MPD` (`docs/captures/2026-12-03_daynaport_card/`, `cloud/bluescsi/T130MPD.md`):

| Fault | Effect |
|---|---|
| A read shorter than its allocation length | The host gets stale bytes, not the target's: every DaynaPORT packet is lost |
| A write whose length is not a multiple of 128 | Tail corrupt (276 B), or the adapter wedges until restart (33 B) |
| Short reads | The driver keeps waiting for 128-byte blocks: ~127 ms lost per command, ~139 ms per empty network poll |
| No disconnect or reselection | A network READ cannot wait at the target, so receive must poll the bus |
| One request at a time | No overlap between devices |

Disk reads and writes fill whole sectors, which is why storage has always worked.

## Goals, in order

1. **Every transfer length correct.** Block (pseudo-DMA) mode only for whole 128-byte blocks the target is known to
   send; PIO for the rest and for any read of unknown length; reset the 53C400 logic after a short transfer. The rule
   comes from the 53C400 datasheet as quoted in Linux's g_NCR5380 work (`cloud/bluescsi/T130MPD.md`).
2. **Drop-in for T130.MPD.** Same disks, Zip, Jaz, CD-ROM and BlueSCSI working; boot from it is not needed (the boot
   disk is the XT-CF).
3. **Reselection.** IDENTIFY with disconnect privilege; arm Select Enable; IRQ 3 brings the target back. Then the
   BlueSCSI firmware holds a DaynaPORT READ until a packet arrives: no polling.
4. **Speed.** Word-wide block transfers (09-20: word 3.8 us/B vs byte 5.7 us/B); no stalls; disk disconnect while
   seeking.

## Sources (read before code: `docs/mach8_driver_method.md` applies here too)

- `T130.MPD` disassembly: what Trantor does, register by register; the write and read routines are mapped in
  `cloud/bluescsi/T130MPD.md` (block loop `0x118bd`/`0x11a23`, byte routines `0x10dd9`/`0x10e3b`).
- NCR 53C80 and 53C400 datasheets - to fetch.
- Linux `NCR5380.c` / `g_NCR5380.c`: a working 53C400 PDMA path with the short-transfer handling and reselection -
  read for method (GPL: we do not copy code).
- `drivers/xtide_mpd/`: our own SCSIPORT miniport (MASM 6.11c + DDK LINK, build ledger) - the skeleton.
- 86Box `src/scsi/scsi_ncr5380.c` and `scsi_ncr53c400.c`: the bed's model of the card.

## Method

1. **Bed first.** The bed's T130B model and an emulated disk exercise PIO, block mode and short reads (INQUIRY with
   allocation 255 returns 36 bytes, a short read). Check first that the model reproduces T130.MPD's short-read junk;
   if it does not, the model is missing that behaviour and gets it before the driver is trusted on it.
2. **Stage 1 on the card:** the driver alongside, selected by INF, `T130.MPD` kept for a one-step rollback.
3. **Reselection** needs a target that disconnects. 86Box's SCSI devices may not; the BlueSCSI does. Model it in the
   fork if the bed cannot show it.
4. **Firmware:** DaynaPORT READ held with disconnect, in one flash with the USB host work.

## Status

- 12-03: plan written; sources being fetched.
- 12-03, the bed's model (`86box_auto/src/scsi/scsi_ncr53c400.c`, `scsi_ncr5380.c`): the 53C400 buffer is filled from
  the device's whole transfer buffer, `MIN(128, dev->buffer_length)` a block (`:187`, `:336`), so a short read is
  served cleanly - the bed will **not** reproduce T130.MPD's junk, and a driver tested only there proves nothing about
  short transfers. No reselection anywhere in the model (no Select Enable handling; 86Box targets never disconnect).
  Both are bed/card gaps to close in the fork before the bed can judge this driver.
- 12-03, card measured (`docs/captures/2026-12-03_c400_card/`, `tools/c400prb/`): a 53C400 block reaches the host only
  when all 128 bytes are in; a block the target leaves part-way is lost, and the buffer port then hands out the last
  whole block again. T130.MPD's error path reads that block into the caller's buffer: the DaynaPORT junk.
- 12-03, model fixed in the fork (`scsi_ncr53c400.c`): blocks fill from the bus into a second buffer and become
  visible only when full; a short block is dropped; not-ready reads give the last whole block; the 53C80 is reported
  accessible only once the block transfer has stopped. The bed's C400PRB output matches the card's line for line.
- 12-03, `drivers/t130b_mpd/` stage 1 builds: C, gcc `-mrtd` + the DDK's LINK and SCSIPORT.LIB (import names in
  `src/port.h`). Polled; IDENTIFY sent; block mode only for READ/WRITE to block devices; PIO for the rest. On the bed
  it loads, shuts down cleanly, and returns every short read correctly (READ CAPACITY 8 bytes, MODE SENSE 210).
  Source the owner hoped for: Trantor's NT miniport T13B.SYS was built from the NT DDK's
  `private/ntos/miniport/t13b/` (`n53c400.c`, `n5380.c`, `card.c`); a published DDK copy is being looked for.
- 12-03, no published Trantor source: the NT 3.1/3.5/3.51 DDKs ship T13B.SYS/T128.SYS and `.DBG` symbols only
  (`references/scsi_53c400/ddk_trantor/README.md`); the 1994 build tree was `nt\private\ntos\miniport\trantor\`.
- 12-03, **on the 5160** (`docs/captures/2026-12-03_t130x_card/`): short reads exact, writes read back exact,
  DaynaPORT ARP answered in 28.8 ms; empty network poll ~12 ms (T130.MPD ~139 ms). Card left on T130X.MPD
  (`C:\T130X_OFF.REG` rolls back).
- Next, stage 2 (owner: get rid of polling): IRQ 3 handler (53C80 interrupt, 53C400 gated IRQ), IDENTIFY with
  disconnect, Select Enable for reselection; fork model needs a target that disconnects before the bed can test it.
  Open: bed MODE SELECT returned target status FC (card 00) - unexplained.
- 12-03, stage 2 step a: **the card's interrupt reaches IRQ 3**, gated by 53C400 control bit 4; IRQ 3 is free under
  Win95 (`docs/captures/2026-12-03_irq3_card/`, `tools/c400prb/prbirq.c`). Next: a disconnecting target and
  reselection in the fork's model, then the IRQ 3 handler on the bed.
- 12-04, stage 2 step b: **the fork's model disconnects and reselects** (T130B option `disconnect = 1`); `RESELTST`
  completes a disconnected READ on the bed with IRQ 3. The BlueSCSI does not disconnect (measured), so on the card this
  waits for firmware (step d). `docs/captures/2026-12-04_reselect/`. Next: T130X IRQ 3 handler, then disconnect.

## Stage 2 step c: done 12-04

Bed: disconnect and reselection through IRQ 3, data exact, `disconnect = 0` identical
(`docs/captures/2026-12-04_t130x_stage2_bed/`). Card: same results as stage 1 (BlueSCSI does not disconnect)
(`docs/captures/2026-12-04_t130x_stage2_card/`). The fork's 53C400 gate raised a phantom IRQ that hid the real one;
fixed there. Next: step d (firmware), then tighten the driver (port accesses per byte, asm hot loop, footprint) once
the firmware has settled the command pattern.

### Design as built

Today `start_io` runs a whole command in `execute()` and completes it; no interrupt is connected
(`t130x.c` find_adapter: `BusInterruptLevel = 0`). The change, in `drivers/t130b_mpd/src/t130x.c`:

1. **Connect IRQ 3.** `BusInterruptLevel` from the INF/registry (default 3), `HwInterrupt = interrupt`. Not 0 with a
   handler: SCSIPORT would connect IRQ 0, the timer (comment at the top of the file).
2. **Grant disconnect.** IDENTIFY `0xC0 | lun` unless `SRB_FLAGS_DISABLE_DISCONNECT`.
3. **Park on DISCONNECT.** In `execute()`'s MESSAGE IN case, `04h` (after an optional `02h` SAVE DATA POINTER): save
   the SRB in `d->parked[target][lun]` with bytes done so far, wait for bus free, arm reselection (`R_BUS` select
   enable = `1 << OUR_ID`, 53C400 control bit 4 on), return "parked" so `start_io` calls only
   `ScsiPortNotification(NextRequest)`, not RequestComplete. Needs `MultipleRequestPerLu` FALSE still; other targets
   may start while one is parked.
4. **Interrupt.** `interrupt()`: read BAS; bit 4 clear = not ours (the bed raises one when the gate is set) - return
   FALSE. Reset with `R_RPI`. If the bus shows SEL + I/O and not BSY: target = data bits minus ours; assert BSY until
   SEL drops, release; take IDENTIFY in MESSAGE IN for the LUN; resume `execute()`'s phase loop for that parked SRB
   (same code as now, entered after selection), then RequestComplete + NextRequest.
5. **Own selection vs reselection.** Before arbitration: select enable 0, gate off; if the bus already shows a
   reselection, handle it first. After the command ends or parks, re-arm if anything is still parked.
6. **Reset and timeout.** `reset_bus` drops every parked SRB (complete with `SRB_STATUS_BUS_RESET`); SCSIPORT's
   per-SRB timer covers a target that never comes back.

Tests, bed `vm_5160_dbg` (T130B `disconnect = 1`, fork `bb94084a6`): RESELTST-style READ through ASPI, WRTEST on ID 6,
CD-ROM and Zip reads, then `disconnect = 0` to prove nothing regressed. Card: same driver, BlueSCSI never disconnects,
so it must behave as stage 1 there until the firmware (step d) does.

## Stage 2 step d: the doorbell (12-05)

The BlueSCSI cannot reselect (`cloud/bluescsi/RESELECT_PINS.md`), so the target needs another way to wake the host.

Ruled out on the card (`tools/c400prb/holdtst.c`, `docs/captures/2026-12-05_daynanet_card/HOLDTST_*.TXT`):
- A READ held by the firmware until a frame arrives: the hold works, but no edge on the bus reaches IRQ 3. The 53C80's
  DMA-mode phase-mismatch interrupt never latched (BAS bit 4 stayed 0 with a clean REQ edge after arming), and
  neither did the 53C400 buffer interrupt (CSR 0x20).

Works on the card (`DOORTST_3.TXT`):
- **Doorbell.** A DaynaPORT+ READ with CDB[5] bit 4 and the host's ID in CDB[2] (bit 3 set, ID in bits 0-2) arms it.
  An empty queue answers at once with header byte 2 = 0x80. When a frame arrives the firmware arbitrates, raises SEL
  with only the host's ID bit, drops BSY for 20 us, then frees the bus. The host's 53C80 latches a selection
  interrupt (`BAS 18 bus 02, data 80`), and the next READ carries the frame. The bus stays free while waiting.
- The PHY does not capture the initiator's ID at selection, hence CDB[2]. Ringing ID 7's default at the wrong host
  left the bus at `68` until a SCSI reset (`tools/c400prb/busrst.c`).
- The firmware rings again every 10 ms until a READ disarms it: the host cannot latch a ring while its driver has
  selection turned off.

Driver side, working on the card (`doorbell_result.txt`):
- T130X parks the armed empty READ, re-sends it on the selection interrupt, and hands it back empty after 2 s.
- Windows 95's SCSIPORT gives an LU one request at a time even with `MultipleRequestPerLu` (a send never reached
  StartIo while the READ was parked). So DAYNANET sends through another LU of the same target (the BlueSCSI disk,
  LUN 0) as private CDB `C7 'W' LUN LL LL 00`; T130X turns it into the WRITE(6) for the DaynaPORT LUN and leaves the
  READ parked. A target reached without T130X rejects opcode C7, so the send fails safe.
- After parking, T130X must notify NextRequest as well as NextLuRequest, or a request for another LU waits until
  something completes (each reply waited for the 2 s timeout).
- `DNTEST t130x 5 0` reads T130X's counters and last 32 events through private CDB `C7 'T'`.

Result, 5160, 20 pings from the PC: 18 answered, 33-309 ms, most 110-140; 2 lost. Polling (morning): 73-237 ms,
mean 128. 3C509B: 4-17 ms. Idle bus traffic fell from one READ per 4-32 ms to one per 2 s; 101 of 145 parked READs
ended on a doorbell. WiFi power save off (`cyw43_wifi_pm` PERFORMANCE) did not change latency and was not kept: the
~100 ms floor is on the WiFi side, polling had it too.

Open: the 2 s timeout still ends a third of the parks (idle with no frames - expected); 2 of 20 pings lost; one
earlier run sat at ~2 s per ping until the BlueSCSI was restarted (not reproduced). A Win16 fault 0D at
033F:000004F8 during one shutdown (photo `photos/bsod_latest_1.jpg`, owner's desktop) - ring 3, not yet tied to
these drivers.

12-05, DaynaPORT the only card: sends now use block mode (whole 128-byte blocks, 53C400 reset, PIO tail);
5160 -> PC 15 -> 65-69 KB/s, PC -> 5160 83 KB/s (3C509B: 166 and 36). DAYNANET stops at Sys_VM_Terminate
(shutdown fault 0E gone in two reboots) and re-enables the receiver after a target restart.
Then several frames per WRITE: 5160 -> PC 117-121 KB/s, PC -> 5160 85-90 KB/s.
`docs/captures/2026-12-05_blockwrite_card/`.

## DaynaPORT against the 3C509B (estimate 12-03, not measured)

Both sit on the same 8-bit XT bus: data costs ~3.8 us/B with word I/O (09-20), so either card tops out near
250 KB/s, below 10 Mbit Ethernet. The difference is the cost per packet.

| Cost | Now | Fix |
|---|---|---|
| Each packet is a whole SCSI command (select, CDB, status) | 12 ms empty poll (card, 12-03), incl. Windows and BlueSCSI response | Stage 2: one command per packet, no empty polls |
| Packet length unknown, so the read goes by PIO | ~tens of ms for 1,500 B (estimate) | Firmware pads each packet to a multiple of 128 so block mode carries it: ~6 ms for 1,500 B |
| One packet per READ | - | Firmware returns several queued packets per READ |
| Pico W WiFi latency | not measured | Cannot remove; hurts latency more than bulk |

Expected: bulk transfers close to the 3C509B; small-packet traffic slower. Measure before the 3C509B is pulled:
DAYNAPRB times full-size frame reads once the padding firmware is in; the same transfer on both cards once NDIS works.

Measured 12-04: DaynaPORT raw READ of two full frames ~13 ms in block mode, ~190 KB/s, ~16 KB/s by PIO
(`docs/captures/2026-12-04_blk2_card/`). 3C509B baseline, 1 MB through the V9x agent (Windows TCP, agent, disk):
5160 to PC ~170 KB/s, PC to 5160 38-70 KB/s. Repeat the same 1 MB put/get over the DaynaPORT once NDIS works.

## Network drivers, Windows and DOS (owner, 12-03: goal is to remove the 3C509B)

Windows NDIS design (12-04, from the Win95 DDK):
- Two layers: a SCSI command layer, and the NDIS miniport on top. TLS stays a separate device and client that
  reuses the command layer (owner, 12-04: network first, TLS coexists).
- Commands go as `IOR_SCSI_PASS_THROUGH` IORs through `IOS_SendCommand` (`INC32/IOR.H:373`; DDK sample
  `BLOCK/SAMPLES/VSD/HELPVSD/HELPREQ.ASM:509`), the same path WNASPI32 takes, so through T130X. The driver
  registers with IOS for an ILB and finds the DCB with `ISP_GET_FIRST_NEXT_DCB`. The SRB's TimeoutValue sets the
  IOP timer (`STORAGE.DOC`, AEP_IOP_TIMEOUT).
- The card's registry has the devnode: `Enum\SCSI\DAYNA___SCSI/LINK_______2`, ID 5 LUN 1, class Unknown, no
  driver. The INF matches `SCSI\DAYNA___SCSI/LINK_______2` as class Net, so NDIS loads the miniport normally.
- Completions arrive in IOS callbacks; frames are indicated from an NDIS timer, not from the callback.
- Any SCSI ID, LUN 0 or hosted LUN (owner, 12-04): the INF hardware ID carries neither, so the driver takes
  `SCSITargetID`/`SCSILUN` from its devnode. Advanced tab: SCSI ID and LUN, default Auto; a set value is checked
  by INQUIRY (vendor `Dayna`, product `SCSI/Link`) before use. Covers a real DaynaPORT, BlueSCSI/ZuluSCSI on
  their own ID (LUN 0) and ours (ID 5 LUN 1).
- Full NDIS 3.0 MAC on the DDK's NE2000 sample: the DDK's NDIS has no miniport interface.
- DaynaPORT+ (owner, 12-04): our extensions keep the device's identity (INQUIRY stays `Dayna SCSI/Link`) and
  are opt-in, so stock hosts see a stock DaynaPORT. Discovery: INQUIRY EVPD page C0h (version, queue depth,
  feature bits: 01h block reads, 02h drop-new queue, 04h filter, 08h held READ); stock firmware rejects the
  page. Fallback probe: an empty flagged READ returns 128 bytes on DaynaPORT+, 6 on stock. Bed model
  `86box_auto/src/network/net_daynaport.c`; command reference `docs/daynaport_command_spec.md`.
- Release write-up (owner, 12-04: a first for the PC, so complete): prerequisites (Win95 protected-mode SCSI
  driver for the card; BlueSCSI v2 Pico W / Pico 2 W with the DaynaPORT image, or stock firmware without the +
  features; WiFi set up in `bluescsi.ini`), firmware download and patch links, the SD card files, install
  steps (IOSUBSYS VxD, NDIS VxD + INF, DHCP or fixed IP), every `bluescsi.ini` key used (WiFi, `EnableLUNs`,
  `Debug`, one key per DaynaPORT+ feature so each can be switched off to test stock behaviour), what was tested on what and what was not (other SCSI
  cards), measured speed against the 3C509B, and credits with URLs: BlueSCSI, jcs (PCE model), Brutman and
  Lenderman (DOS route), the Win95 DDK samples used.
- No checksum offload: NDIS 3 has no interface for it. The offload that pays is a firmware receive filter.
- As built (12-04): `drivers/daynaport/DAYNANET.ASM` + `DAYNANET.INF` on `DAYNAIOS`'s ring-0 API. Installed
  from the Network panel (Add > Adapter > Dayna); the adapter is root-enumerated, and the driver finds the
  DaynaPORT itself (vendor `Dayna`, or the ScsiTarget/ScsiLun keys). The INF follows NETPPP.INF (Dial-Up
  Adapter), not NET3COM.INF: `CardType=FORCEENUM` for an adapter with no resources, and DevLoader/DeviceVxDs
  in the install section's AddReg (netdi writes DeviceVxDs from there; put elsewhere it came out empty).
  NDIS loaded the VxD and took NdisRegisterMac but never called AddAdapter (devnode problem 2), with
  either INF pattern. Cause, from NDIS.VXD's NdisRegisterMac (service 51, code at 0x400BA0 in our
  loader's flat image): the DDK builds NDIS with `-Zdp`, i.e. /Zp byte packing, so
  NDIS_MAC_CHARACTERISTICS has no pad after the two version bytes (handlers from +6, name pointer at
  +32h, length >= 36h). Ours had the pad, so NDIS registered a garbage name that never matched
  LogDriverName. The devloader looks the MAC up by LogDriverName, uppercased and padded to 8. Other NDIS
  structures DAYNANET uses are dword-aligned and unaffected. After the fix: problem 0Ah, so AddAdapter now
  runs and fails; the driver logs its stage to `HKLM\Software\DaynaPORT+` "Start" (stage, NDIS status)
  because NDIS unloads it and DeviceIoControl can no longer reach it.
  It failed at stage 11 on a root devnode: at boot the root adapter starts before IOS has scanned the SCSI
  bus. Moved to the SCSI devnode (`Enum\SCSI\DAYNA...`: Class Net, Driver Net\0002, Bindings copied; root
  devnode disabled), it reaches stage 16. NdisRegisterAdapter refuses a zero adapter context
  (C0000001). The INF should therefore install onto the SCSI devnode (Add New Hardware / Update Driver),
  not through the Network panel. A Provider string of 84 characters crashed the Add New Hardware wizard (RUNDLL32 in USER.EXE).
  `DNTEST net` reads how far DAYNANET's start-up got (stage 2 = MAC registered, 17 = adapter registered).

- **Windows:** NDIS 3 miniport for the DaynaPORT over SCSIPORT/ASPI through T130X.MPD (none exists anywhere). The V9x
  agent then reaches the card over it.
- **DOS:** a packet driver, so mTCP and anything else run unchanged. Lenderman's (MIT) and Brutman's (GPL asm) drivers
  go through a DOS ASPI manager (`cloud/bluescsi/LENDERMAN.md`); Trantor's DOS ASPI likely has the same short-read
  fault as T130.MPD (untested). Best route: our own small DOS ASPI manager for the T130B built on T130X's rules
  (block mode only for whole blocks), so both packet drivers work as published. Test with mTCP ping/ftp.
  VCFed thread (read 12-04 by a Sonnet agent, second-hand summary):
  https://forum.vcfed.org/index.php?threads/zuluscsi-and-bluescsi-a-dos-daynaport-packet-driver-is-available.1255245/
  - Brutman's driver (from Retrotech Chris's) is ASPI only; asm rewrite github.com/mbbrutman/daynaport-dos-packet-driver-asm
    (~29 KB down to 4-6.5 KB). Receive polls 18 times a second from the timer interrupt, or from INT 28h as an option.
  - Speed: Adaptec 2940 + real DaynaPORT ~400 KB/s send, ~300 KB/s receive; ZuluSCSI ~1,100/970 KB/s. No XT figures.
  - Lead for us: on parallel-port SCSI adapters (one a Trantor), the MAC read works but receive is garbled or the
    machine locks; Brutman suspects re-entrancy. Garbled receive with clean fixed-size reads is the pattern we
    found in T130.MPD's short-read handling; the thread names no 5380-family chip. Unconfirmed.
  - Not in it: T130B/53C400/5380, XT results, READ length or padding, tested ASPI managers, licence, Windows use.
  github.com/mbbrutman (read 12-04 by a Sonnet agent from the source): `daynaport-dos-packet-driver-asm` (DP.COM,
  GPL-3.0, pushed 2026-09-07) supersedes the C one (MIT). What our DOS route must give it:
  - **LUN 0 only** (`srb_lun` never set, dp.asm:835-846; ID 0-7 check dp.asm:1875): our DaynaPORT is LUN 1. Needs a
    LUN option in DP (small change; offering it upstream is the owner's call) or the DaynaPORT on its own ID.
  - Owner, 12-04: we change DP for the LUN option, offer the change to Brutman first, and credit Brutman (DP.COM,
    github.com/mbbrutman/daynaport-dos-packet-driver-asm) and Lenderman (the original C driver) with links. GPL-3.0:
    our copy ships with its source.
  - First ASPI adapter only, via `SCSIMGR$` (dp.asm:1398): our T130B ASPI manager must be the only/first one.
  - READ(6) always asks 1,524 bytes, CDB[5] = 80h, one packet per READ (batch removed: the device ignored the limit,
    dp.asm:46-49); reply length from bytes 0-1, pre-zeroed so any error reads as "no packet"; SRB status never
    checked (dp.asm:993-1004, 1131-1138). So every reply is a short read: PIO for unknown lengths, as T130X does.
  - WRITE(6) 0Ah sends the frame unpadded (dp.asm:578-600): any length must be exact (T130X: proven 12-04).
  - Waits 50 ms per command on the 8253, then gives up without aborting (dp.asm:869-892); an empty poll through
    T130X takes ~12 ms on the card. Polls once per INT 08h tick (~18.2/s), `-i` also every 4th INT 28h; re-entrancy
    gate byte and private stacks (dp.asm:129-133, 1213-1254). 4 KB resident.
  - Needs BlueSCSI firmware v2026.04.27 or later: check our hosted-LUNs build's base.
  - Tested: Adaptec 154x/2940, Future Domain TMC-850MEX, Mylex DCE376; parallel-port SCSI adapters "fail horribly"
    on data (README). No 5380-family card, no XT numbers. mTCP's `SPDTEST` and `PKTTOOL` are the benchmark tools.
- **Agents:** the DOS agent (COMrade) is on COM1 serial and does not need the network. The Windows agent (V9x) does:
  keep the 3C509B until the NDIS driver carries the V9x agent for a full session.
- **Final test:** pull the 3C509B, run both agents for a session, and measure the same transfer as on the 3C509B.
  The freed slot and IRQ 2/9 go to the owner's next cards.
