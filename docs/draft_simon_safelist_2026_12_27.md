# Draft to Simon - NOT SENT, owner approves

```
Hi Simon,

I think I have found why the Windows SCSI driver fails on your PC, and it's our fault rather than yours.

I built a copy of your machine in the emulator from the files you sent, including your BIOS. It gave the same two lines as your BOOTLOG: "Initing fd8xx.mpd", then "Init Failure scsiport.pdr". Windows has a list of DOS drivers it trusts, and the Inboard's own driver is not on it. When Windows finds a driver it doesn't know, it refuses the SCSI driver and runs the disk through DOS. The Windows image I published was missing that line. With it added, the driver starts and drive C: leaves DOS mode.

To try it:
1. Copy anything you can't afford to lose from the SCSI disk, as this changes the driver that writes to it.
2. Open C:\WINDOWS\IOS.INI in Notepad and find the line [SafeList]. If inbrdpc.sys is already under it, stop there and let me know.
3. Add this on a new line straight under [SafeList]:
inbrdpc.sys
4. Save and restart.
5. In Control Panel, System, Performance, see if C: is still listed as using MS-DOS compatibility mode. If it is, please send me C:\WINDOWS\IOS.LOG.

To undo it, delete that line and restart. If Windows won't start, press F8 at "Starting Windows 95", choose "Command prompt only", and delete it with EDIT.

The address and interrupt questions from before can wait. I would still like the FDPROBE report, as it tells me how your real card behaves.

Thanks again for all your help, the files you sent made this possible,
Mike
```
