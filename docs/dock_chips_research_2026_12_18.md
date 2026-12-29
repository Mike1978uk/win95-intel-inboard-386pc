# Dock chips research, 2026-12-18

Research only. Nothing here was tested on the card.

## 1. Prolific PL2305 (067B:2305)

- Descriptor layout matches ours exactly. Datasheet section 4.3: one interface, three alternates. A0/A1 are USB printer class (uni/bidirectional). A2 is class FF, protocol FF, "vendor specific to support more complicate IEEE-1284 device operations": bulk OUT 1, bulk IN 82, interrupt IN 83 (4 bytes, every frame).
  - https://www.prolific.com.tw/wp-content/uploads/2025/09/DS-23140501_PL2305I.pdf (PL-2305I, Rev 1.2, 2021; read locally with pdftotext): descriptor tables and the sentence above.
- The datasheet does NOT define the A2 protocol. It has no vendor request list, no register map. The text says "Full compliance with Nibble mode and Compatible mode" and "default to negotiate ... Nibble mode for upstream and Compatible mode for downstream".
- EPP and ECP appear only in the chip revision history (section 10): Rev E2 "additional mode selection options defined in MSM register"; Rev F "option to enable fast upstream data transfer in ECP mode" and "Modified the EPP mode related requests"; Rev H adds GET_CHIP_VERSION. So the silicon has EPP/ECP-related vendor requests and an MSM (mode select) register, but they are not documented in any public file found. The feature list claims only Nibble and Compatible.
- Not a register-mode bridge like the USS720 as far as any public source shows. No Linux driver binds A2: usblp only picks A0/A1. A 2006 LKML post shows 067B:2305 with the three alternates (A2 = vendor class, bulk OUT/IN + interrupt IN):
  - https://lkml.iu.edu/hypermail/linux/kernel/0603.0/1586.html : /proc/bus/usb/devices dump only; no protocol info.
- Plain answer: the A2 protocol is undocumented publicly. Zip/LS-120/scanner-style direct parallel access through the PL2305 is not documented and no open driver exists. Reverse engineering would need the Prolific Windows driver (not obtained) or a USB capture of it.
- Sources without the answer: https://manualmachine.com/prolific/pl2305/4278545-datasheet (403 to fetch); https://stuff.mit.edu/afs/sipb/contrib/doc/specs/ic/usb/ds_pl2305_v11.pdf (timed out; search snippet shows the 2002 datasheet lists the same three alternates); web searches for "PL2305 linux EPP/ECP" returned only generic parport docs. Local `references/linux_usblp/usblp.c` has no PL2305 handling (only HP vendor requests and quirks).

## 2. C-Media 0D8C:0105

- Chip: CM108 (see `docs/dock_sound_bt_research_2026_12_13.md` section 4 for the ID-database sources). Not CM102/CM119 per those sources; the ID database entries name it CM108.
- Datasheet (read locally with pdftotext): https://mikrocontroller.net/attachment/192639/CM108_DataSheet_v1.6.pdf
  - Speaker mode (MODE pin high): playback only, 1 input terminal, 1 output terminal, 1 feature unit. Headset mode (MODE low): playback + record, 2 IT, 2 OT, 1 mixer, 1 selector, 3 feature units. Jumper-set per board, so which one the dock uses must come from its descriptors.
  - Topology figure (7.1.4) shows unit IDs 01 (USB OUT IT), 02 (mic IT), 06 (speaker OT), 07 (USB IN OT), 08 (selector), 09/0A/0D (feature units, volume + mute), 0F (mixer). The figure is garbled in text extraction; which of 09/0A/0D is the playback feature unit is NOT certain (09 is drawn next to the speaker OT path). Read the real descriptor from the dock before hardcoding.
  - MSEL=1 enables the mixer "with default mute setting" (section 7.2.1). That is the analog loopback path, not the USB playback unit.
  - Default volume/mute of the USB playback feature unit at power-up: not stated in the datasheet text found. HID interface reports volume up/down/mute button pins (section 7.3).
- Power-up muted: no CM108-specific source. General Linux reports exist of USB audio devices needing a set-volume to unmute (https://lore.kernel.org/all/cf7dd2f0-512c-1b8c-efb1-53f79ddfb41e@redhat.com/, Hans de Goede, not CM108-specific) and a kernel commit "ALSA: usb-audio: Add mute TLV for playback volumes on C-Media devices" (seen as a search title only, not opened). Safe approach: always send explicit mute=0 and a volume at start (we already added volume in DOCKSND).
- Sources without the answer: the Arch/launchpad/PulseAudio hits from the mute search (generic ALSA, one CM108 0D8C:010F report about volume range, not 0105); Targus pages.

## 3. USS720 (047E:1001 and others)

- Datasheet: https://usb-quickcam-vc.sourceforge.io/uss-720.pdf (Lucent USS-720 Rev 3, read locally).
  - Two operating paradigms: Automatic Mode (IEEE 1284 handled in hardware: Compatibility, Nibble, ECP with or without RLE) and Register Mode (emulates PC parallel port registers over USB: vendor requests GET/SET_1284_REGISTER; ECR mode field 000 SPP, 001 PS2, 010 Compat/PPF, 011 ECP, 100 EPP).
  - In Register Mode, ECP and EPP data transfers are "hardware-based"; negotiation is manual in software. Max throughput stated 1.216 MB/s (ECP).
  - EPP rates: forward about 1 MB/s; reverse 250 B/s (UHCI) or 1 KB/s (OHCI), because reverse EPP reads go through the control pipe, one register read each.
  - Alternates: A0 bulk OUT; A1 bulk OUT+IN; A2 bulk OUT+IN+interrupt (matches the register-mode alternate we use).
- Linux driver (https://sources.debian.org/src/linux/6.1.4-1/drivers/usb/misc/uss720.c, read via fetch summary, not line by line):
  - Advertises PCSPP, TRISTATE, EPP, ECP, COMPAT; no DMA.
  - Real (bulk): EPP data write (bulk OUT ep1), ECP data write (bulk OUT) and read (bulk IN ep2), compat write.
  - Per byte through control register requests: EPP address write/read, EPP data read, ECP address write, plain data/control/status.
  - Interrupt URB handler is compiled out (`#if 0`); nAck is found by polling register reads.
  - Probe needs three alternates and selects alt 2. ECP was "untested" at v0.2 per the changelog.
  - Supported IDs include 047e:1001, 04b8:0002/0003, 050d:0002/1202, 0557:2001, 05ab:0002, 06c6:0100, 0729:1284, 1293:0002.
- Linux USB guide (https://linuxusbguide.sourceforge.net/USB-guide-1.0.8/x517.html): "emulation is rather slow", timing-sensitive applications may not work. Says anything needing a parallel port should work, with that caveat.
- Zip/imm/ppa over USS720: no source found confirming or refuting. The ppa README (https://mirrors.edge.kernel.org/slackware/slackware-10.0/zipslack/README.ppa) says ppa handles 4- and 8-bit modes only, no EPP/ECP, so a Zip would use per-byte register traffic (slow) on this chip. Inference only.
- Sources without the answer: Red Hat bug 85640 (native parallel Zip slowness), Ubuntu IomegaZIPDrive wiki, Debian list posts (all native-port Zip).

## 4. Targus ACP45EUZ

- No teardown, chip list, lsusb dump or fault report found for ACP45EUZ or ACP45EU. The chip list (AX88772A 0B95:772A, PL2305, PL2303 067B:2303, CM108 0D8C:0105, hub) rests on our own enumeration only (`docs/dock_hubs_2026_12_14.md`).
- Manual facts: 2 normal + 2 always-on USB 2.0 ports, Ethernet, audio, USB-emulated RS-232, parallel; driver must be installed before first connect; tied to Windows 2000/XP. https://manualmachine.com/targus/acp45/456438-user-manual ; spec sheet https://cdn.inet.se/pdf/2901227_0.pdf
- Sources without the answer: icecat listing, manualslib ACP45EU pages, Targus driver support page, eBay listings, search for AX88772/PL2303 with the model.

## Summary

1. PL2305 alt 2 (FF/00/FF) is vendor specific; protocol not published anywhere found.
2. The PL2305 datasheet claims only Nibble and Compatible mode; its revision history mentions EPP requests and ECP fast upstream, so hardware support exists but is undocumented.
3. No open driver for PL2305 alt 2; Linux usblp never selects it. Needs a Windows driver capture to learn it.
4. CM108 confirmed by ID databases; datasheet gives topology with feature-unit IDs 09/0A/0D (playback unit unconfirmed), read the real descriptor.
5. CM108 power-up mute state not documented; always send mute off plus volume.
6. USS720 Register Mode: EPP and ECP are hardware transfers, driven through vendor GET/SET_1284_REGISTER plus bulk 1/2.
7. USS720 limits: EPP reverse reads 250 B/s (UHCI) to 1 KB/s through the control pipe; forward ~1 MB/s; ECP up to 1.2 MB/s.
8. Linux uss720: bulk for EPP/ECP/compat data writes and ECP reads; control pipe for addresses and EPP reads; no interrupt, no DMA.
9. No source on Zip or LS-120 through a USS720; inference is slow for EPP-read-heavy devices.
10. Nothing found on ACP45EUZ internals beyond our own enumeration.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 Parallel devices through the Pico (owner, 12-13)** - Zip, LS-120, webcam in EPP/ECP with the Pico doing the protocol. First check: the ACP45EUZ's PL2305 is printer class only (no register access; its EPP/ECP requests are unpublished, 12-18 research: docs/dock_chips_research_2026_12_18.md); read the PA075's parallel chip descriptors, else a USB-parallel adapter with a register mode, or the USB versions of the drives as LUNs. -> same doc
