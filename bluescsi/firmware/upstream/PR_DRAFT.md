# Draft, not sent: the hosted-LUN patch for BlueSCSI-v2

Waiting for: this version run on the 5160, and the owner's wording.
Patch applies to `main` at `14cf3498`. Text to paste:

```
Title: Add hosted LUNs behind one SCSI ID (EnableLUNs)

BlueSCSI answers one LUN per SCSI ID, so a machine with a full SCSI chain has no room for a second image or the network device. This adds an option that lets several images share one ID as separate LUNs. It is off by default.

With EnableLUNs=1 under [SCSI], the fourth character of an image name is its LUN: HD50.hda is ID 5 LUN 0, HD51.hda is ID 5 LUN 1, NE52 is a DaynaPORT at ID 5 LUN 2. Settings for a LUN go in [SCSI5L1].

Each extra LUN takes a spare device slot that never answers selection. When a command names that LUN, by IDENTIFY or in the CDB, it is passed to that slot, so the existing disk, CD, network and other handlers run as they are.

Limits: all LUNs share the 8 device slots (16 on Ultra Wide), and a ROM drive cannot be a hosted LUN.

With the option off, image names and SCSI behaviour are as before. The one visible difference is that the debug log adds the LUN to each COMMAND line.

Tested on: IBM 5160 with a Trantor T130B (53C400), Windows 95, Pico 2 W: a disk at LUN 0 and a DaynaPORT at LUN 1. [fill in after the run of this version]
Built, not run: Pico_DaynaPORT, Ultra_Wide.
Not tested: hosted CD, tape or removable images; any other host.

Written with AI help (Claude), reviewed and tested by me.
```
