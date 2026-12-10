# RP2350 native USB host: bulk throughput research (2026-12-10)

Question: the Pico 2 W (RP2350) native USB host, run by the TinyUSB bundled
with pico-sdk, gives bulk about 64 KB/s per direction (measured 32 KB/s). Is
there an upstream fix, and in which version?

Short answer: yes. TinyUSB 0.21.0 (2026-06-29) moves bulk onto EPX with
ping-pong double buffering. pico-sdk 2.3.1 (latest) still pins TinyUSB
0.18.0, so the fix has to be taken by pointing `PICO_TINYUSB_PATH` at a
newer TinyUSB.

## 0. What is on the build machine

- `C:\Users\lycet\bluescsi-toolchain\pico-sdk-internal` is pico-sdk 2.2.0
  (tag `v2.2.0-UltraSupport-rel2`). Its `lib/tinyusb` is commit
  `86ad6e56c1700e85f1c5678607a762cfe3aa2f47`, whose `tusb_option.h` reads
  0.18.0 (merge of release-0.18.0, 2024-12-25). The brief said 0.17; the
  checked-out tree is 0.18.0. Both behave the same here: bulk goes to
  hardware interrupt endpoints (`_hw_endpoint_allocate()` takes
  `_next_free_interrupt_ep()` for every non-control type).
- Release tag to commit: 0.18.0 = `86ad6e56`, 0.19.0 = `331c2634`, 0.20.0 =
  `3af1bec1`, 0.21.0 = `dae3f9a3`
  (https://api.github.com/repos/hathach/tinyusb/git/refs/tags).

## 1. Upstream TinyUSB history

Origin of the limit:
- PR #1434, merged 2022-11-05, added RP2040 host bulk using the hardware
  "interrupt" endpoints. The reviewer's own estimate in that thread:
  one 64-byte packet per 1 ms frame, "max throughput would be 64 bytes/1ms
  --> 64KB/s". It had no measurement.
  https://github.com/hathach/tinyusb/pull/1434
- Issue #1766 "RP2040 Host Bulk is limited to 64 KB/s" (open, no comments)
  proposes "implement bulk using epx instead".
  https://github.com/hathach/tinyusb/issues/1766
- Discussion #1261 records the design background: one shared EPX block for
  control, bulk and isochronous, dedicated hardware for interrupt
  endpoints; the hardware retries a NAKed EPX transfer until it completes,
  so an idle bulk IN would block the shared endpoint.
  https://github.com/hathach/tinyusb/discussions/1261

Attempts that did not merge:
- Issue #2776 (2024-08-26): interrupt-endpoint hardware freezes on a data
  sequence error (devices that start IN with DATA1). Proposed fix: send all
  bulk and interrupt IN through EPX with software scheduling.
  https://github.com/hathach/tinyusb/issues/2776
- PR #2814 "Implement EPx-only RP2040 USB Host" (rppicomidi, opened
  2024-09-24). Reported bulk more than 2x faster, and wbcbz7 reported about
  1.0-1.1 MB/s reading 4K/8K sectors from a USB stick. Needed the CPU to
  take the SOF interrupt every 1 ms. Reported problems: control and bulk
  corrupting each other's EPX state, NAK retries stalling the bus, hangs when
  bulk interleaved with control, a panic when USB tasks ran on both cores.
  Closed unmerged 2026-04-02 "in favor of #3561".
  https://github.com/hathach/tinyusb/pull/2814

The change that landed:
- PR #3561 "RP2 HCD rework (EPX for non-interrupt endpoints, ping-pong
  double buffering)", by hathach, merged 2026-04-02 (merge commit `871b843`).
  Reported throughput: host read/write about 1100 kB/s; device about
  620 kB/s. A tester (rumbledethumps) reported FatFs over MSC-BOT at 679 KB/s
  write, 559 KB/s read and "10X faster".
  https://github.com/hathach/tinyusb/pull/3561
  - Control and bulk share EPX. Transfers queue when EPX is busy; start and
    switch are guarded by a critical section. Interrupt endpoints stay on
    the hardware poller in 0.21.0 (see the code below).
  - Host EPX is double buffered. The PR says single buffering raced with
    RP2040-E4 and duplicated transactions.
  - RP2350: uses the new hardware STOP_EPX_ON_NAK, so EPX stops cleanly at a
    NAK and the driver saves context and switches to another endpoint.
  - RP2040: no such bit. SOF-based preemption over two frames: first SOF with
    a pending endpoint sets a switch flag, any packet completion clears it,
    second SOF with the flag still set means the transfer is NAK-retrying so
    STOP_TRANS is safe. FS/LS NAK poll delay raised to 300 us.
  - Known issues listed in the PR: HIL failures on imxrt and stm32f7 (said
    not caused by it); E15 and ping-pong during slow reads (addressed by
    later commits).
- Verified in source, not just the PR text. `hcd_rp2040.c` at tag 0.21.0 has
  the comment "Host mode uses one shared endpoint register for non-interrupt
  endpoint", `HAS_STOP_EPX_ON_NAK` defined for `PICO_RP2350`, and
  `nak_poll` writes: `STOP_EPX_ON_NAK` set, and FS/LS delay set to 300 us
  (lines 640-643, 684-686). Tags 0.19.0 and 0.20.0 have no `NAK_POLL` use and
  still call `_next_free_interrupt_ep()`.
  https://raw.githubusercontent.com/hathach/tinyusb/0.21.0/src/portable/raspberrypi/rp2040/hcd_rp2040.c
  https://raw.githubusercontent.com/hathach/tinyusb/0.20.0/src/portable/raspberrypi/rp2040/hcd_rp2040.c

Release that contains it:
- 0.18.0 (2024-12-25), 0.19.0 (2025-10-06), 0.20.0 (2025-11-19/20): no. The
  release notes for these carry no RP2040 host or EPX entry.
- 0.21.0, released 2026-06-29: yes. Notes: "HCD rework: EPX for
  non-interrupt endpoints and ping-pong double buffering", "Refactor RP2
  driver", "Fix RP2350 hard fault in unaligned memcpy to USB DPRAM", "Host:
  fix OUT-data control transfers sending DATA0 instead of DATA1".
  https://pigweed.googlesource.com/third_party/github/hathach/tinyusb/+/dfd197ff0c83a01ac55a99b85f2e8f3794ea0a47/docs/changelog/0.21.0.md
  https://github.com/hathach/tinyusb/releases

Master after 0.21.0 (more changes, not in any release at 2026-12-10):
- A run of "rp2 hcd" commits by HiFiPhile, 2026-11-09 to 11-11, including
  "poll interrupt IN endpoints on EPX too", "send interrupt OUT on EPX, not
  the hardware poller", "remove the unused hardware interrupt endpoint
  poller", plus NAK-handling and yield/round-robin fixes. Master's file is
  1453 lines against 710 in 0.21.0. Latest commit touching the file:
  `bbade49`, 2026-12-08.
  https://github.com/hathach/tinyusb/commits/master/src/portable/raspberrypi/rp2040/hcd_rp2040.c
  I did not find a PR page for this series and did not read the diffs.
  Treat master as unreviewed for this purpose.

Known issues in the 0.21.0 line:
- Issue #4348 (closed 2026-10-31 by PR #4349): the RP2040-E15 workaround in
  the device driver (`dcd_rp2040.c`) could stall a bulk IN after a deferred
  ZLP; affects 0.21.0 and master, not 0.20.0. Device side only; the report
  came from RNDIS use.
  https://github.com/hathach/tinyusb/issues/4348
- Issue #3805, MIDI host panic on device unplug, is listed as open on the
  #3561 page. I did not open it.
  https://github.com/hathach/tinyusb/issues/3805
- PR #3533 (rumbledethumps, closed, folded into #3561) documents a
  silicon quirk: on RP2040 the SIE shares handshake latches between EPX and
  interrupt-endpoint transactions, so a hardware poll right after an EPX
  transaction can overwrite its status (looks like RX_TIMEOUT or
  DATA_SEQ_ERROR). Workaround there: disable interrupt-endpoint polling
  before each EPX START_TRANS. Stated for RP2040; I did not confirm whether
  RP2350 has the same behaviour or what #3561 finally did about it.
  https://github.com/hathach/tinyusb/pull/3533

## 2. Datasheet facts

Source: RP2350 datasheet (release 9, build 19/11/2026) and RP2040 datasheet,
both from https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf and
https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf (section
12.7.3.9 in the RP2350 book, 4.1.2.9 in RP2040).

- Interrupt endpoints: up to 15 slots, polled in the background "once a SOF
  packet has been sent". The controller loops slots 1 to 15, and for each
  active one with an available buffer does a normal IN or OUT. One pass
  per frame therefore gives at most one transaction per slot per frame; with
  64-byte full-speed bulk packets, that is 64 KB/s per endpoint. They are
  "single-buffered, the BUF1 part of the buffer control register is
  invalid". Host interrupt endpoints have no double buffering.
- EPX: one endpoint control and one buffer control register. The host state
  machine keeps doing IN transactions until LAST_BUFF is seen; in double
  buffered mode it alternates BUF0 and BUF1, otherwise it waits for FULL
  clear and AVAILABLE set between packets. No per-frame limit is stated, so
  several packets per frame are possible.
- NAK on EPX: for IN and OUT, the host "raises SIE_STATUS.NAK_REC and sends
  the data packet again". Retry delay is NAK_POLL.DELAY_FS (bits 25:16) and
  DELAY_LS (9:0), reset value 0x010 (16 us) each, maximum 1023 us.
  `NAK_POLL` on RP2040 is only those two fields (mask 0x03ff03ff).
- RP2350 changes in the host (section 12.7.2.2.2):
  - `NAK_POLL.STOP_EPX_ON_NAK` (bit 26, RW) stops EPX at a NAK instead of
    retrying; `NAK_POLL.EPX_STOPPED_ON_NAK` (bit 27, write-clear status) and
    a matching interrupt `INTS.EPX_STOPPED_ON_NAK`. The datasheet's reason:
    stopping in hardware "guarantee[s] no data has been dropped" for bulk
    devices that NAK until data is ready. `NAK_POLL` also gains a read-only
    retry counter (RETRY_COUNT_LO bits 15:10, HI bits 31:28).
  - Inter-packet and turnaround timeouts increased for long hub chains
    (`LINESTATE_TUNING.MULTI_HUB_FIX`).
  - Fixes RP2040-E3 (interrupt-endpoint buffer-done flag with wrong buffer
    select) and RP2040-E4 (host writes status to the upper half in single
    buffered mode), and E15 (device). Section 12.7.2.1.
  - Must clear `MAIN_CTRL.PHY_ISO` at startup.
- I found no RP2350 erratum in the datasheet's USB section against host
  bulk throughput. RP2350-E12 (USB status signal synchronisation, bootrom)
  and E16 (USB_OTP_VDD) are the only USB-named ones; neither is a host-bus
  item.
- RP2040-E3 and E4 text: RP2040 datasheet appendix B.5.2 and B.5.3.

## 3. Other projects and numbers

- TinyUSB PR #2814 branch (rppicomidi) and the wbcbz7 fork: "more than 2x
  faster" bulk and about 1.0-1.1 MB/s sector reads from a USB stick (RP2040
  at the time), as quoted on the #2814 page. The wbcbz7 fork is described
  there as "commit 77c6925 (May 8, 2025)"; I did not open the fork.
  https://github.com/hathach/tinyusb/pull/2814
- hathach, #3561: host about 1100 kB/s (MSC, full speed).
  https://github.com/hathach/tinyusb/pull/3561
- rumbledethumps (Picocomputer 6502, RP2350): FatFs over MSC-BOT 679 KB/s
  write, 559 KB/s read after #3561 (about 10x before).
  https://github.com/hathach/tinyusb/pull/3561
  https://github.com/hathach/tinyusb/pull/3533
- rppicomidi `pico-usb-host-msc-demo`: README expects "a bit less than
  64 Kbytes/second" with the interrupt-endpoint design. This is the old
  number, from before #3561.
  https://github.com/rppicomidi/pico-usb-host-msc-demo
- Pico-PIO-USB is a PIO bit-banged host, different silicon path; I did not
  collect numbers for it.
  https://github.com/sekigon-gonnoc/Pico-PIO-USB

## 4. pico-sdk bundled TinyUSB

pico-sdk release notes and submodule pointers
(https://github.com/raspberrypi/pico-sdk/releases, and the contents API
`.../contents/lib/tinyusb?ref=<tag>`):

- 2.1.0 (2024-11-25): "Updated TinyUSB to 0.17.0".
- 2.1.1 (2025-02-19): updated to 0.18.0 (from 0.17.0).
- 2.2.0 (2025-07-29), 2.3.0 (2026-07-03), 2.3.1 (2026-09-04): submodule is
  still `86ad6e56` (0.18.0). 2.3.1 notes: "TinyUSB is not updated in this
  release (it is intended to be in 2.3.2), however a few minor changes were
  made to support the latest upstream TinyUSB, which may be used by cloning
  it and setting `PICO_TINYUSB_PATH` (or by updating the submodule in
  `lib/tinyusb`)."
- So no pico-sdk release contains the EPX change. The SDK documents
  `PICO_TINYUSB_PATH` in `src/rp2_common/tinyusb/CMakeLists.txt` for
  using another copy.
- The local SDK's RP2350 register header already defines
  `USB_NAK_POLL_STOP_EPX_ON_NAK_BITS` and `USB_NAK_POLL_EPX_STOPPED_ON_NAK_BITS`
  (`src/rp2350/hardware_regs/include/hardware/regs/usb.h`), which 0.21.0
  uses. Whether 0.21.0 also needs the "minor changes" 2.3.1 mentions was not
  tested. Local SDK is 2.2.0, older than 2.3.1.

## Options that follow

- Cheapest to try: clone TinyUSB tag 0.21.0, set `PICO_TINYUSB_PATH`, build.
  Check config keys and API drift against 0.18.0 (0.19 to 0.21 changed other
  things; not surveyed here). Possibly move to pico-sdk 2.3.1 first.
- 0.21.0 uses the hardware interrupt endpoints only for interrupt transfers
  (hubs, HID) and EPX for bulk and control, queued, with STOP_EPX_ON_NAK on
  RP2350. It needs the CPU to take SOF interrupts (PR #2814 noted this cost;
  #3561 does SOF handling on RP2040 only, per its description).
- Master is a larger moving rewrite; not recommended without reading it.
- Fallback with no upstream: a local patch of the 0.18.0 file along the
  lines of #1766 and #2814.

## What was looked for and not found

- A merged fix in 0.18.0, 0.19.0 or 0.20.0: none.
- Any host-side bulk throughput number for an RP2040/RP2350 with a USB
  Ethernet adapter (ADM8515, Pegasus, RTL8152, ASIX, CDC-ECM): none found.
  The only numbers are MSC (mass storage) ones. Ethernet adapters use more
  small packets and NAK idle IN endpoints, which is the case STOP_EPX_ON_NAK
  and the preemption logic target, but no measurement confirms it.
- An RP2350 erratum in the datasheet that limits host bulk throughput: none.
- A PR page for the HiFiPhile Nov 2026 series on master: not found; only the
  commit list was read.
- Diffs of #3561 and of the 0.21.0 file beyond the NAK_POLL lines: not read
  in full. Statements about driver behaviour come from the PR text and
  source comments.
- Whether the RP2350 shares handshake latches between EPX and interrupt
  endpoints as the RP2040 does (#3533): not determined.
- Hardware tests: none done here; nothing was built or run.
