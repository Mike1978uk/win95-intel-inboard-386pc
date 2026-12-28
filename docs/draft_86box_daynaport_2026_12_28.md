# Draft: DaynaPORT for 86Box (branch `daynaport-pr`, base `version/next`): approved and opened as #10619

Left out when posted: the paragraph on `version/next` not building; #10618 was merged before we posted.

Title: `Network: Add the Dayna DaynaPORT SCSI/Link`

```
Summary
=======
Adds the Dayna DaynaPORT SCSI/Link, an Ethernet adapter that connects to a SCSI card instead of a slot. It is best known from Macs. BlueSCSI and similar devices imitate it today, so there are also drivers for PCs.

It is chosen as a network card, and its settings are the SCSI bus and ID. The ID must be one that no drive uses; 5 is the default. No ROM is needed.

The commands follow the DaynaPORT emulation in the BlueSCSI v2 firmware, not a real adapter.

Testing
=======
IBM XT with the Inboard 386/PC, Seagate ST01, Windows 95 with our DaynaPORT driver, SLiRP:
- The adapter is found and gets its address by DHCP.
- 1 MB files copied each way are identical, also while a disk on the same card is being written and read.
- It still works after a hard reset.
- A machine without the adapter starts as before.

Not tested: Dayna's own drivers, other SCSI cards, or against a real adapter.
Not modelled: the multicast filter (every frame is passed on), setting the MAC address, and the error counters (always zero).

version/next does not build for me at 16350c46d, because SettingsPcmcia has two destructors. I built with one of them removed; that is not part of this pull request, and #10618 fixes it.

Checklist
=========
* [x] I have tested my work with the steps I detailed above
* [ ] I have discussed this with core contributors already
* [ ] This pull request requires changes to the ROM set

🤖 Generated with [Claude Code](https://claude.com/claude-code)
```
