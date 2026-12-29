/* What USBDRV.VXD and the programs that use it share. */

#define UD_IOCTL_SLOTS   1      /* out: 128 bytes, 32 a slot, as the BlueSCSI sends them (usb_storage.cpp) */
#define UD_IOCTL_ATTACH  2      /* in: drive number (0 = A:), slot; returns the IFSMgr error */
#define UD_IOCTL_DETACH  3      /* in: drive number, force level 0-3 */
#define UD_IOCTL_TRACE   4      /* the -Trace and -Fake builds only: out: a count, then UD_TRACE records */
#define UD_TRACE         512
struct ud_trace {
    unsigned long from, error, ended, blue, calls, flags, length;   /* from: bytes before ud_init in the map; times 1193 a ms */
    char name[28];
};
#define UD_SLOTS         4
