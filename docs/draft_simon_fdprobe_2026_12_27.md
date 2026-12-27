# Draft to Simon - SENT by the owner 2026-12-27, with the download link in step 1

```
Hi Simon,

I've now got your type of SCSI card running in the emulator, and Windows 95's own driver works with it there on the same kind of machine. One possible cause of your "Init Failure" is that Windows has a different address for the card than its jumpers; the driver itself does not refuse an XT.

When you have a moment, could you run this small DOS program? It answers the BIOS version and address questions from my last message by itself, so there is no need to look those up.

1. Copy FDPROBE.EXE to the hard disk or a floppy.
2. Start plain DOS, without Windows or EMM386.
3. Type FDPROBE and wait for "Done", under a minute with one or two drives.
4. Send me the FDPROBE.TXT file it makes.

It only reads from your drives and never writes to them. The one file it makes is that report. So far it has only run in the emulator, not on a real card.

It also times how fast the card can move data, which tells me how to write a faster driver for it.

Thanks again for all your help,
Mike
```

Attach: `tools/fdprobe/FDPROBE.EXE`
