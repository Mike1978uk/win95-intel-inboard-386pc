# Win95 CD-ROM media poll: research, 2026-12-01

Tags: [read] page opened, [snippet] search result only, [memory] recollection, unverified.

Measured (bed, from coordinator): TEST UNIT READY + REQUEST SENSE about once a second to
CD-ROM-class targets only. The removable disk target (ID 3) is not on the timer.
AutoInsertNotification=0 already set under Enum\SCSI and the poll continues.

## 1. Who polls

Most likely: CDVSD.VXD, the CD-ROM type-specific driver, driven by Auto Insert Notification
(AIN). [snippet] Search summaries name Cdvsd.vxd as the poller; no page opened states it
in those words.

- https://techshelps.github.io/MSDN/KB/Source/win95x/q148725.htm [read] - Q148725: with AIN on,
  the CD-ROM "is polled every two seconds"; poll uses SCSI commands that outrank front-panel
  controls. Workaround: disable AIN (points to Q141059).
- https://techshelps.github.io/MSDN/KB/Source/win95x/q138598.htm [read] - Q138598: AIN on means
  Win95 checks "every few seconds". On a SCSI controller Win95 also polls the bus, so
  clearing AIN "may not stop the blinking". No interval value, no registry value given.
- https://techshelps.github.io/MSDN/KB/Source/win95x/q164103.htm [read] - Q164103: AIN polling
  on IDE CD-ROM defeats auto suspend (PIIX3). Fix exists but is unreleased/untested. No
  interval or registry value.
- Interval: 2 s (Q148725) against 1 s measured here. Not reconciled. How it is set: no source
  found. [memory] The timer is internal to CDVSD or the IOS layer; no documented knob.
- VOLTRACK.VXD: https://techshelps.github.io/MSDN/KB/Source/win95x/q153471.htm [read] -
  Q153471 names Voltrack.vxd 4.00.954 (Win95 retail only, not OSR2) as the fix for removable
  IDE media changes going undetected. Says nothing about polling or registry values.
  https://techshelps.github.io/MSDN/DNWIN95/HTML/S6564.HTM [snippet] and the snippet from
  search say Voltrack checks the right media is in a removable device. Per the new
  measurement VOLTRACK is not the CD poller, as the disk target is quiet. [memory] it acts
  on I/O and on media-change reports rather than a timer.
- CDFS, SCSIPORT: no source ties either to a timer. [memory] SCSIPORT only passes SRBs.
  Treat as unlikely.

## 2. Settings that change it

- AIN check box (Device Manager, CD-ROM, Settings), restart required:
  https://techshelps.github.io/MSDN/KB/Source/win95x/q138598.htm [read].
- Registry: HKLM\Enum\SCSI\<device>\<instance>\AutoInsertNotification, binary, default 01,
  00 disables. https://seclists.org/bugtraq/2000/Feb/342 [snippet] - Bugtraq post, key
  path truncated, not Microsoft documentation. Already 0 here, and polling continues.
- Why AIN=0 may not stop it: Q138598 [read] says SCSI bus polling continues regardless.
  [memory] AIN only gates the Explorer/shell autorun notification; CDVSD or IOS may still
  check TUR to keep its own media-change state. Unverified.
- Q126025 (disable autorun/audio CD play, Autorun in registry/TweakUI) is a different
  feature (shell autorun, not bus polling):
  https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/126/025.HTM [snippet].
- Sony note says TweakUI does not stop AIN:
  https://www.sony.co.th/en/electronics/support/personal-computers-laptop-pc/articles/S500020531 [snippet].
- Not found: any documented IOS or VOLTRACK media-change polling interval value; any
  effect of "Removable", "Int 13 unit" or Sync data transfer on CD polling (these are
  [memory]-level: they affect drive-letter/geometry handling and SCSI negotiation, not
  polling). Device Manager "disable in this hardware profile" for the CD-ROM: no source;
  [memory] removes the device from IOS, so no poll, but the drive then disappears. Cheap to
  test on the bed.

## 3. Patches, tools, VxDs

- Q153471 Voltrack.vxd/Esdi_506.pdr update (IDE removable, unrelated to SCSI CD) [read].
- Q164103 fix unreleased [read].
- https://infopackets.com/node/172 [snippet] - "Disable CD drive Spin Up in Explorer"; a
  shell-side tweak, not the bus poll. Not opened.
- Laptop battery-life CD poll tools: searched, nothing found. Dead end.
- Third-party Win95 CD VxD replacements: not found in searches run. Dead end.

## 4. Event-based notification

- GET EVENT STATUS NOTIFICATION (MMC-2) was used by Windows XP and later per
  https://msdn.microsoft.com/ko-kr/library/windows/hardware/dn653572 [snippet]. Even then
  TUR remains the required baseline: https://community.osr.com/t/scsi-test-unit-ready-get-event/23791
  [snippet].
- Win95 predates it. [memory] Win95 relies on TUR plus sense UNIT ATTENTION (06/28 medium
  changed). Not confirmed by any page opened.
- SCSI-2 Asynchronous Event Notification is a host-adapter feature; [memory] no Win95 or
  SCSIPORT use of it.
- Unit Attention gives no push: the host only sees it on its next command, so polling is the
  only way Win95 learns of a change.

## Next cheap tests (suggestions, not run)

1. Confirm AIN=0 applied at the right Enum instance (a changer has two LUNs); check the
   value on each.
2. Disable one CD-ROM in a hardware profile; see if its TURs stop.
3. Check whether polled commands target all CD LUNs or only the LUN with AIN set.
4. Search CDVSD.VXD binary for a timer call and the string AutoInsertNotification (static
   disassembly; the disk target being quiet points the poller at the CD path).
