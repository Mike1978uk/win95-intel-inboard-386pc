# What is new

Since 2026-12-01, newest first. **Preview** and **Shipped** are as [the install index](../dist/README.md) says;
**Tool** means it gives no status there. Tested on one IBM 5160 unless a line says otherwise: read the page before installing.

Last checked against the work: 2027-01-02

| Date | What is new | What you need | Get it | Status |
|---|---|---|---|---|
| 01-02 | Our five Windows disk drivers show their version: right-click the file, Properties, Version. The DOS ones show it when they start | The card each is for | [Storage drivers](storage-drivers.md) | As each page says |
| 01-02 | Trantor T130B DOS driver 6: no hang when the card's BIOS and a network driver use the card together. Future Domain and Seagate DOS driver 7: a stuck drive no longer takes the others away | One of those cards | [T130B](../dist/t130b/README.md), [Future Domain and Seagate](../dist/tmc850_st01/README.md) | Shipped; Preview |
| 01-02 | The WD33C93 DOS driver runs on a real CE-Infosys 3Plus (Vortex286). With a BlueSCSI, set `PhaseChangeDelay=30` | One of those cards | [SCSI drivers](../dist/wd33c93/README.md) | Preview |
| 01-02 | The XT-IDE disk driver works with cards in their default "Hi-Speed" setting; the one before stopped Windows starting on them | An XT-IDE Rev 2, 3 or 4; tried in the 86Box emulator only. Lo-tech XT-CF: no change | [Disk driver](../dist/xtide_mpd/README.md) | Shipped |
| 01-02 | No more blue screen now and then when Windows shuts down or restarts with our Mach8 display driver | ATI Graphics Ultra (Mach8) | [Mach8 driver](../dist/mach8/README.md) | Preview |
| 01-02 | T130B SCSI drivers, Windows 95 and DOS: a write with too little data no longer spoils the next sector | Trantor T130B | [SCSI drivers](../dist/t130b/README.md) | Shipped |
| 01-02 | The same fix for the [Rancho, Longshine and Corel](../dist/n53c400/README.md) drivers, and the [Future Domain and Seagate](../dist/tmc850_st01/README.md) Windows one | One of those cards | Links at left | Preview; tested in 86Box only |
| 01-02 | DOS drivers for the [Future Domain and Seagate](../dist/tmc850_st01/README.md) and the [WD33C93](../dist/wd33c93/README.md) SCSI cards: a disk read that loses bytes is noticed and run again on the slow way too | One of those cards | Links at left | Preview; tested in 86Box only |
| 01-02 | BlueSCSI tray icon closes itself when there is no BlueSCSI | BlueSCSI with our firmware | [DaynaPORT+](../dist/daynaport/README.md) | Shipped |
| 01-01 | Version 2 of the WD33C93 SCSI drivers (WDATXT-FASST, CE-Infosys 3Plus, Maynard): drives that ignore the attention signal now work; the DOS one steps aside for the card's own driver | One of those cards | [SCSI drivers](../dist/wd33c93/README.md) | Preview; runs on a real WDATXT-FASST (DOS) |
| 12-30 | Windows 95 and DOS drivers for Rancho RT1000B, Longshine LCS-6821N and Corel LS2000 SCSI cards; the DOS one runs on an 8088 XT | One of those cards; tried in the 86Box emulator only | [SCSI drivers](../dist/n53c400/README.md) | Emulator only |
| 12-30 | Windows 95 and DOS drivers for Western Digital WDATXT-FASST, CE-Infosys 3Plus and Maynard 16-bit SCSI cards | One of those cards; tried in the 86Box emulator only | [SCSI drivers](../dist/wd33c93/README.md) | Emulator only |
| 12-29 | A patterned wallpaper with your own colours and text, in little memory | Windows 95, any graphics card (tried: Mach8; in an emulator Mach32, Tseng, Trident, VGA) | [Painted Desktop](../dist/paintdesk/README.md) | Preview |
| 12-29 | USB memory cards appear as drives, to read and write | BlueSCSI v2 (Pico 2 W), a USB card reader, our firmware and network driver | [USB cards](../dist/usbcards/README.md) | Preview |
| 12-29 | The Sound Blaster Pro installer includes the stutter fix | SB Pro; tried in the 86Box emulator only | [Installer](../dist/havedisk-sbpro/README.md) | Emulator only |
| 12-28 | Windows 95 and DOS drivers for Future Domain TMC-840 to 881 and Seagate ST01, ST02 SCSI cards | One of those cards; only a TMC-850 has been tried for real | [SCSI drivers](../dist/tmc850_st01/README.md) | Preview |
| 12-28 | The network keeps moving better during long disk copies, with one SCSI card driving both | Trantor T130B and BlueSCSI | [Network over SCSI](../dist/daynaport/README.md) | Shipped |
| 12-28 | A Blue Lightning CPU's cache and double clock switched on at start-up | Inboard 386/PC with that CPU | [BLCPU.SYS](../dist/blcpu/README.md) | Shipped |
| 12-28 | A way out of a DOS window stuck on a prompt, without switching off | Windows 95 | [DOSEND](../dist/dosend/README.md) | Tool |
| 12-28 | The 86Box emulator itself gained these SCSI cards and the SCSI network adapter | 86Box's next version (`version/next`) | [What we gave back](upstream.md) | Merged into 86Box |
| 12-27 | Windows' volume control works on the dock and headset; a printer that moved is found, a failed page says so | BlueSCSI; a USB dock or headset for sound | [Sound](../dist/docksnd/README.md), [printing](../dist/bsmon/README.md) | Preview |
| 12-22 | Sound on a Bluetooth headset, set up from the tray icon | BlueSCSI on a Pico 2 W and a headset | [Details](bluescsi.md#bluetooth-headset) | Preview |
| 12-21 | The XT-IDE / XT-CF disk driver writes a little faster | An XT-IDE or XT-CF card | [Disk driver](../dist/xtide_mpd/README.md) | Shipped |
| 12-14 | Windows sound through a USB laptop dock | BlueSCSI and a dock with a sound chip | [Dock sound](../dist/docksnd/README.md) | Preview |
| 12-13 | A printer and serial port in DOS from the dock | BlueSCSI, a dock, our DOS SCSI driver | [DOCKDOS](../dist/dockdos/README.md) | Tool |
| 12-11 | A small DOS SCSI driver for the T130B, runs on an 8088 | Trantor T130B | [T130B drivers](../dist/t130b/README.md) | Shipped |
| 12-10 | Print from Windows 95 to a network printer or a dock's printer | BlueSCSI; one network printer tried | [Printing](../dist/bsmon/README.md) | Preview |
| 12-07 | Set the clock from the internet, for PCs with or without a clock chip | BlueSCSI with Wi-Fi, or any network | [TBGET](../dist/tbget/README.md), [TIMESYNC](../dist/timesync/README.md) | Tool |
| 12-07 | Secure web pages fetched by the BlueSCSI for an old browser | BlueSCSI and our network driver | [Guide](../docs/bluescsi_extras_guide.md) | Preview |
| 12-05 | Networking through the SCSI card, with a tray icon (Wi-Fi; a USB dock adds a cable) | BlueSCSI v2 (Pico 2 W) and a T130B | [Network over SCSI](../dist/daynaport/README.md) | Shipped |
| 12-01 | The Mach8 display driver can paint the desktop with no wallpaper file | ATI Graphics Ultra (Mach8) at 16-bit colour | [Mach8 driver](../dist/mach8/README.md) | Preview |
