# BlueSCSI TLS offload (jcs tls-new), assessed 2026-11-30

Suggested by @andrew-hoffman on [#50](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50). Status: under review.

## What the branch is
- Fork branch https://github.com/jcs/BlueSCSI-v2/tree/tls-new, 9 commits on a rebased main. Last commit 2026-11-05; sibling branch `tls-new-sd-roots` pushed 2026-11-30 (loads root certs from `tls/*.pem` on the SD card).
- Core commit https://github.com/jcs/BlueSCSI-v2/commit/e9ecb4bbe7d9e03097737dc837bfc0015f0252f1: "TLS offloading device using BearSSL". Message: "The host does its own TCP and shuffles packets between TCP sockets and this offloading device over SCSI."
- Device: image named `TLS<id>.hda`, reports as SCSI communications device (type 0x09). Not DaynaPORT; separate from it.
- Protocol (https://github.com/jcs/BlueSCSI-v2/blob/tls-new/lib/SCSI2SD/src/firmware/tls.h): vendor CDB opcode 0x1D, sub-commands INIT (hostname, unix time, no-verify flag), STATUS, READ/WRITE_PLAIN, READ/WRITE_CIPHER, CLOSE. The host pumps ciphertext between its own TCP socket and the device; the device runs the BearSSL client engine and returns plaintext. Certificate validation uses 13 built-in root anchors.
- Hardware: build.sh/CMake enables it only for Pico W, Pico 2 W DaynaPORT and Ultra targets (https://github.com/jcs/BlueSCSI-v2/blob/tls-new/CMakeLists.txt). One TLS context (`TLS_CONTEXT_COUNT 1`); packet queue cut to 10 to fit RAM.
- Maturity: personal fork, no PR to BlueSCSI/BlueSCSI-v2 (open PRs from jcs are #462, #463 only, https://github.com/BlueSCSI/BlueSCSI-v2/pulls). Same branch carries VHD-as-target and PIO fixes.

## Fit here
- The SCSI side is a plain command set; the T130B only needs to issue CDBs with data phases. T130.MPD is a SCSIPORT miniport, so a Win95 IOS client could in principle send opcode 0x1D.
- Missing, in order: (1) any host client for the protocol on Win95; (2) a Win95 TCP/IP stack running over a NIC. The 5160 already has a 3C509B on IRQ 9, so plain TCP is available and the Pico would only do the TLS crypto; (3) a Winsock-level shim (a proxy DLL or local proxy) so Win95 apps get TLS without knowing; (4) a Win95 path to send vendor CDBs (SCSI pass-through via ASPI, or a custom IOS client).
- Bus cost: every handshake and record moves through the 8-bit T130B at about 5.7 us/byte for I/O (iowidth note), and BlueSCSI does not disconnect or reselect, so STATUS must be polled.
- Benefit is real in principle: BearSSL on a 83.5 MHz 486 class CPU is slow and Win95 era TLS 1.2 stacks are absent. It does not fix browsers, which still need a TLS-aware client.

## Not in the sources
- Any host-side client, driver, README or write-up for the TLS device; no DOS, Win9x or Mac software found on jcs's repos (https://github.com/jcs?tab=repositories; a code search for the opcode returned nothing). Target host OS is unstated; jcs's `pce` fork targets classic Mac SCSI DaynaPORT (https://github.com/jcs/pce), which suggests Mac.
- No performance numbers, no blog post linked from the README.
- Whether T130.MPD passes vendor CDBs to a communications-class device untouched: untested.
- LUN visibility on the T130B (#50 REPORT.md test 1) still comes first.

## Next
Nothing built. Order if pursued: LUN test, DaynaPORT NDIS question, then read jcs's host client once published.

Host client (Andrew, #50, 2026-11-30 18:05): Detritus, jcs's browser for classic Mac System 6, https://jcs.org/2026/11/25/detritus - the intended client of the TLS device. Mac-only; nothing for Win9x yet. Not read in detail.
