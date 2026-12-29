/* What USBDRV.VXD and UDTEST.EXE share. */

#define UD_IOCTL_LOG     1      /* out: struct ud_log, then empties it */
#define UD_IOCTL_ATTACH  2      /* in: drive number (0 = A:); returns the IFSMgr error */
#define UD_IOCTL_DETACH  3      /* in: drive number, force level 0-3 */
#define UD_IOCTL_READY   4      /* in: 0 = every request answers "not ready" */
#define UD_IOCTL_SPACE   5      /* in: total and free clusters of 32 KB */

#define UD_RECORDS       256

struct ud_rec {
    unsigned char   op;         /* a letter, see the calls to note() */
    unsigned char   flags;
    unsigned short  options;
    unsigned short  error;
    unsigned short  spare;
    unsigned long   length;     /* length or attributes, as the request came in */
    unsigned long   pos;
    char            path[48];
};

struct ud_log {
    unsigned long   count;      /* requests since the last read, may exceed UD_RECORDS */
    unsigned long   net_id;
    struct ud_rec   rec[UD_RECORDS];
};
