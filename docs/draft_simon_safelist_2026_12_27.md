# To Simon - SENT by the owner 2026-12-27 (updated after the FDPROBE report, 2026-12-27)

```
Hi Simon,

Brilliant, thank you, this is just what I needed.

The probe results are good news. Every read from the disk came back right, and Device Manager has the correct address, interrupt 5 as in your settings, and no conflicts. So please leave those as they are.

I think the cause is one line missing from the Windows image I published, so it's our fault. To try it:
1. Copy anything you can't afford to lose from the SCSI disk.
2. Open C:\WINDOWS\IOS.INI in Notepad and find [SafeList]. If inbrdpc.sys is already under it, stop there and let me know.
3. Add this on a new line straight under [SafeList]:
inbrdpc.sys
4. Save and restart.
5. In Control Panel, System, Performance, see if C: is still listed as using MS-DOS compatibility mode. If it is, please send me C:\WINDOWS\IOS.LOG.

To undo it, delete that line and restart. If Windows won't start, press F8 at "Starting Windows 95", choose "Command prompt only", and delete it with EDIT.

On IMG_6140: please leave the Windows 3.11 driver out of Windows 95. It found the card, but it says the interrupt is not valid and that it won't load. Windows 95 has its own driver, and that one can work without an interrupt. If you added lines to SYSTEM.INI for the 3.11 driver, take them out before the test above.

Thanks again for all your help, and I look forward to the other screenshots,
Mike
```
