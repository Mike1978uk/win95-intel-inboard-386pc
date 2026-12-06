# Prior art: Windows drivers for the DaynaPORT SCSI/Link

Searched 2026-12-06, before the project's pages called DaynaPORT+ for Windows a first. Web searches for
DaynaPORT, SCSI/Link, BlueSCSI, ZuluSCSI and Windows 95/98/NDIS, then the pages below read directly.

## Found

| Source | What it is | Bearing on our claim |
|---|---|---|
| [avkghost/daynaport-scsilink-windows-driver](https://github.com/avkghost/daynaport-scsilink-windows-driver), post [iamavk.info, 2026-08-16](https://iamavk.info/blog/bluescsi-daynaport-linux-windows/) | Andrei Kazialetski's Windows drivers for the emulated DaynaPORT, ported from Jeff Flitton's Linux drivers; trees for Windows 95/98/ME (NDIS 4 miniport and a SCSI VxD), NT 4.0, 2000/XP, 10/11. GPL-2.0 | A Windows 9x driver project exists and predates ours. The post says the 9x tree's "ASPI VxD dispatch is still a stub and is not ready for hardware validation"; no binaries or hardware test records in the repository when read. No tray utility |
| [cml37/daynaport-dos-packet-driver](https://github.com/cml37/daynaport-dos-packet-driver) | Chris Lenderman's DOS packet driver | DOS, not Windows; our notes on it: [`bluescsi/LENDERMAN.md`](../bluescsi/LENDERMAN.md) |
| [RobSmithDev/daynaport-amiga](https://github.com/RobSmithDev/daynaport-amiga) | Amiga SANA-II driver | Not a PC |
| [BlueSCSI wiki, WiFi DaynaPORT](https://github.com/BlueSCSI/BlueSCSI-v2/wiki/WiFi-DaynaPORT) | Emulation, with drivers for Mac, Atari, Amiga and DOS | No Windows driver listed |
| [ZuluSCSI wiki, WiFi DaynaPORT for DOS](https://github-wiki-see.page/m/ZuluSCSI/ZuluSCSI-firmware/wiki/WiFi-DaynaPORT-Ethernet-for-DOS) | DOS set-up with Lenderman's driver | No Windows driver |

## Conclusion

Not the first Windows driver project: avkghost's started earlier. As far as these searches found, ours is
the first DaynaPORT driver for Windows 95 shown working on real hardware (an IBM 5160, 2026-12-05), and the
only one with a Wi-Fi tray icon. This is a statement about these searches: the avkghost repository may have
moved on since it was read, and forums (VOGONS, TinkerDifferent, the BlueSCSI Discord) were not searched.
