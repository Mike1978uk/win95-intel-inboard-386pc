/* What USBDRV.VXD and the programs that use it share. */

#define UD_IOCTL_SLOTS   1      /* out: 128 bytes, 32 a slot, as the BlueSCSI sends them (usb_storage.cpp) */
#define UD_IOCTL_ATTACH  2      /* in: drive number (0 = A:), slot; returns the IFSMgr error */
#define UD_IOCTL_DETACH  3      /* in: drive number, force level 0-3 */
#define UD_IOCTL_TRACE   4      /* the -Fake build only: out: a count, then UD_TRACE records of 16 bytes */
#define UD_TRACE         64
#define UD_SLOTS         4
