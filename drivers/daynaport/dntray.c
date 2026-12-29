/* DNTRAY: tray icon for the DaynaPORT (#50). Shows the Wi-Fi network and signal, pauses and
 * resumes the network, scans for networks and joins one. The icon also shows the BlueSCSI's USB
 * dock (a dot: green with every device it has up, amber if one failed to come up), a blue mark
 * while the Bluetooth radio is on, and turns blue while a headset is connected. Every bus command costs the 5160, so the tray reads the state
 * only when the BlueSCSI says it changed: DAYNAIOS sets our event on its flag (DeviceIoControl 4).
 * Firmware that reports changes says so in dock status byte 55 bit 0; with older firmware, or an
 * older DAYNAIOS, the tray still looks every REFRESH_MS.
 *
 * Wi-Fi commands are the BlueSCSI's own (opcode 1C, sub-command in CDB[1]), sent through
 * DAYNAIOS. Pause stops DAYNANET's READs and sends (its DeviceIoControl 2 and 3) and turns the
 * target's receiver off, so a paused network costs no SCSI bus time at all.
 *
 * Every SCSI command runs on one worker thread: a command for the DaynaPORT's LU can wait up to
 * two seconds behind the READ parked for the doorbell, and the menu must not freeze meanwhile.
 * It also picks where Windows plays sound (a sound card, the dock, a Bluetooth headset) and
 * searches for, pairs and forgets headsets. The BlueSCSI is one wave device to Windows, so the dock
 * or the headset behind it is chosen by command. WINMM is loaded only while it is needed.
 *
 * "Update BlueSCSI" sends a firmware file to the SD card. The BlueSCSI checks what arrived and only
 * then gives it the name its bootloader flashes, so a transfer that breaks off changes nothing.
 *
 * No C runtime: Windows 95 has no MSVCRT.DLL. */

#define _WIN32_IE 0x0300
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shlobj.h>
#include "../usbdrive/usbdrv.h"

#define IOCTL_LIST      1
#define IOCTL_EXEC      2
#define IOCTL_STATE_EV  4
#define HDR             32
#define NET_STATUS      1
#define NET_PAUSE       2
#define NET_RESUME      3

#define WIFI_CMD        0x1C
#define WIFI_SCAN       0x01
#define WIFI_COMPLETE   0x02
#define WIFI_RESULTS    0x03
#define WIFI_INFO       0x04
#define WIFI_JOIN       0x05
#define ENTRY           74      /* ssid 64, bssid 6, rssi, channel, flags, pad */
#define MAX_NETS        10
#define FLAG_AUTH       0x01
#define FLAG_WIRED      0x80    /* info reply only: the BlueSCSI's wired adapter has the link (firmware 0037) */
#define FLAG_REFUSED    0x40    /* info reply only: the saved key was refused twice running (firmware 0067) */
#define STATE_UP        0x80    /* info reply state: the link is up, not just joining (firmware 0068) */
#define FLAG_WIFI_OFF   0x20    /* info reply only: Wi-Fi switched off, WiFi=0 (firmware 0075) */
#define FLAG_WIRED_OFF  0x10    /* info reply only: wired switched off, Wired=0 (firmware 0075) */
#define FLAG_WIRED_HERE 0x08    /* info reply only: a wired adapter is attached (firmware 0075) */
#define SETTING_SET     0x51    /* 1Ch 51h: one "Key=Value" into bluescsi.ini; Wired and WiFi apply at once */
#define DOCK_STATUS     0x40    /* 1Ch 40h: the dock's devices (firmware usb_dock.cpp dock_status) */
#define DOCK_LEN        64
#define BT_STATUS       0x52    /* 1Ch 52h: 8 bytes, then 40 a headset (firmware bt_radio.cpp bt_host_status) */
#define BT_DO           0x53    /* 1Ch 53h: what to do and an address, 7 bytes */
#define BT_SEARCH       1
#define BT_PAIR         2
#define BT_FORGET       3
#define BT_USE          4
#define SIGNAL_WEAK     -70     /* below this the headset's signal is called weak, */
#define SIGNAL_POOR     -80     /* and below this very weak */
#define BT_LET_GO       5       /* disconnect until the next sound */
#define BT_MAX          12
#define BT_LEN          (8 + 40 * BT_MAX)
#define BTF_BUILT_IN    0x01
#define BTF_ON          0x02
#define BTF_STARTING    0x04
#define BTF_SEARCHING   0x08
#define BTF_CONNECTED   0x10
#define BTF_AWAY        0x40    /* the headset in use did not answer its last call */

#define WM_TRAY         (WM_APP + 1)
#define WM_DONE         (WM_APP + 2)
#define ID_PAUSE        100
#define ID_SCAN         101
#define ID_WIRED        102
#define ID_WIFI         103
#define ID_UPDATE       104
#define ID_DOCKRESET    105
#define ID_EJECT        120     /* + slot; + UD_SLOTS + slot: every card in that one's reader */
#define ID_NET          200
#define ID_WAVE         300     /* + device number; from here up all are sound_choice()'s */
#define ID_DOCK         330
#define ID_USE          340     /* + index in bt[], as the next two */
#define ID_FORGET       360
#define ID_PAIR         380
#define ID_BT           400
#define ID_BTSEARCH     401
#define ID_TEST         420
#define ID_LETGO        421
#define UPD_CHUNK       8192    /* sent in one command, a multiple of 512, 16 KB at most for DAYNAIOS */
#define UPD_MIN         (128 * 1024)    /* the bootloader's part alone */
#define UPD_MAX         (1024 * 1024)
#define UPD_NAME        "update.tmp"    /* the name the firmware's "INST" command looks for */
#define REFRESH_MS      30000

enum { JOB_NONE, JOB_INFO, JOB_SCAN, JOB_JOIN, JOB_PAUSE, JOB_RESUME, JOB_SWITCH, JOB_BT, JOB_SOUND, JOB_TEST,
       JOB_VERSION, JOB_SEND, JOB_RESTART, JOB_EJECT };

typedef struct {
    char ssid[65];
    signed char rssi;
    BYTE channel, flags, state;
    BYTE mark;                      /* our last join to it: MARK_* */
} NET;

/* A dot before each network in the menu, the same colours as the dock dot */
enum { MARK_NONE, MARK_REFUSED, MARK_FAILED };

enum { BLUE_OFF, BLUE_ON, BLUE_HEADSET };

/* Outcome of our last join, high nibble of the info reply's last byte (our firmware; 0 = older) */
enum { JOIN_NONE, JOIN_PENDING, JOIN_OK, JOIN_BADAUTH, JOIN_NONET, JOIN_FAIL };

static HANDLE   ios = INVALID_HANDLE_VALUE, net = INVALID_HANDLE_VALUE, job_event, state_event;
static DWORD    dcb;
static DWORD    dcb_alt;            /* that other LU, 0: none */
static DWORD    dcb_file;           /* where files are sent: another LU of the BlueSCSI's ID if there is one,
                                     * as commands to the DaynaPORT's own LU wait behind its parked READ */
static HWND     wnd;
static NOTIFYICONDATAA nid;
static HICON    icons[7][3][3];     /* network picture (0-4 bars by signal, 5 paused, 6 wired),
                                       Bluetooth (BLUE_*), dock dot (none, green, amber); made when first shown */

/* Shared with the worker: the UI writes job and the join request only while busy is 0. */
static volatile LONG busy;
static volatile int  job;
static char     join_ssid[64], join_key[64];
static char     pend_ssid[64];     /* a join waiting for its outcome */

/* Written by the worker, read by the UI after WM_DONE. */
static NET      cur;
static int      linked, wired, paused, found = 1, scanned;
static int      link_off;          /* FLAG_WIRED_OFF | FLAG_WIFI_OFF from the info reply */
static int      radio_off;          /* for JOB_SOUND: the choice leaves the headset */
static char     switch_req[24];    /* "Wired=0" etc., written by the UI while busy is 0 */
/* From the dock status: devices up and attached (bit 0 serial, 1 printer, 2 sound), headset playing.
 * Attached is reported by firmware 0064 on; older firmware reports none, and up counts as attached. */
static int      dock_up, dock_att, headset, fw_events, dock_port;     /* dock_port: something is on the BlueSCSI's USB port, started or not */
/* Bluetooth: paired headsets first, then the ones a search found */
typedef struct { BYTE addr[6], in_use; char name[32]; } HEADSET;
static HEADSET  bt[BT_MAX];
static int      bt_flags, bt_pair, bt_out, bt_paired, bt_n, bt_signal, bt_shared, bt_held;
enum { PAIR_NONE, PAIR_PENDING, PAIR_OK, PAIR_FAILED, PAIR_NO_ANSWER };
enum { OUT_AUTO, OUT_DOCK, OUT_HEADSET };
static BYTE     bt_req[7];          /* for JOB_BT and JOB_SOUND; [0] = 0: none */
static char     play_req[MAXPNAMELEN];  /* for JOB_SOUND: the wave device Windows is to prefer */
static char     pend_pair[32], pend_use[32];    /* waiting for an outcome to report */
static BYTE     pend_addr[6];
static int      pend_search;
static NET      nets[MAX_NETS];
static int      nnets;
static DWORD    scan_tick;
static char     last_error[96];

/* Cards in a USB reader, written by the worker */
typedef struct {
    BYTE  state, ejected;           /* as the BlueSCSI gives it: 1 readable, 2 not, 3 being looked at */
    WORD  gen;                      /* cards the slot has held */
    char  letter, last;             /* now and before, 0 none */
    BYTE  reader;                   /* cards with the same number share a reader; 0 from older firmware */
    char  name[12];
    DWORD mb, error;
} CARD;
static CARD     cards[UD_SLOTS];
static HANDLE   usb = INVALID_HANDLE_VALUE;
static int      eject;
static DWORD    eject_error;

static BYTE     ibuf[HDR + 1024], obuf[HDR + 1024];

/* Updating the BlueSCSI */
static char     upd_file[MAX_PATH];
static char     upd_board[32], upd_now[64], upd_new[64];    /* its board, its version, the file's */
static DWORD    upd_size, upd_crc;
static int      upd_pct = -1;       /* sent so far, -1: no update going on */
static int      upd_ok;             /* the last update job's outcome */

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
}

void *memcpy( void *d, const void *s, unsigned n )
{
    BYTE *p = d;
    const BYTE *q = s;
    while( n-- ) *p++ = *q++;
    return( d );
}

/*------------------------------------------------------------------------------
 * Worker side */

/* One command to the DaynaPORT; returns data bytes back, or -1. */
static int exec( const BYTE *cdb, int dir, DWORD len, const BYTE *out )
{
    DWORD got = 0;
    int   i;

    memset( ibuf, 0, HDR );
    *(DWORD *)&ibuf[0] = dcb;
    ibuf[4] = 6;
    ibuf[5] = (BYTE)dir;
    *(DWORD *)&ibuf[8] = len;
    *(DWORD *)&ibuf[12] = 5;
    for( i = 0; i < 6; i++ ) ibuf[16 + i] = cdb[i];
    if( dir == 2 ) memcpy( &ibuf[HDR], out, len );
    if( !DeviceIoControl( ios, IOCTL_EXEC, ibuf, HDR + (dir == 2 ? len : 0), obuf,
                          HDR + (dir == 1 ? len : 0), &got, NULL ) ) return( -1 );
    if( obuf[2] != 0x01 && obuf[2] != 0x12 ) return( -1 );     /* SRB status */
    return( (int)got - HDR );
}

static int wifi( BYTE sub, int dir, DWORD len, const BYTE *out )
{
    BYTE cdb[6] = { WIFI_CMD, sub, 0, (BYTE)(len >> 8), (BYTE)len, 0 };
    return( exec( cdb, dir, len, out ) );
}

/* One BlueSCSI Toolbox command with `buf` = header + data; data bytes or -1. The firmware takes
 * 10-byte CDBs up to DAh, 6 above. */
static int toolbox( const BYTE *cdb, int dir, DWORD len, BYTE *buf, DWORD secs )
{
    DWORD got = 0;

    memset( buf, 0, HDR );
    *(DWORD *)&buf[0] = dcb_file;
    buf[4] = cdb[0] > 0xDA ? 6 : 10;
    buf[5] = (BYTE)dir;
    *(DWORD *)&buf[8] = len;
    *(DWORD *)&buf[12] = secs;
    memcpy( &buf[16], cdb, 10 );
    if( !DeviceIoControl( ios, IOCTL_EXEC, buf, HDR + (dir == 2 ? len : 0), obuf,
                          HDR + (dir == 1 ? len : 0), &got, NULL ) ) return( -1 );
    if( obuf[2] != 0x01 && obuf[2] != 0x12 ) return( -1 );     /* SRB status */
    return( (int)got - HDR );
}

/* The board name and the running version; 0 from firmware that cannot be updated from here */
static int get_version( char *now )
{
    static const BYTE cdb[10] = { 0xDB, 'V', 'E', 'R', 'S' };

    dcb_file = dcb_alt;
    if( !dcb_file || toolbox( cdb, 1, 96, ibuf, 5 ) < 96 ) {
        dcb_file = dcb;
        if( toolbox( cdb, 1, 96, ibuf, 5 ) < 96 ) return( 0 );
    }
    memcpy( upd_board, &obuf[HDR], 31 );
    memcpy( now, &obuf[HDR + 32], 63 );
    upd_board[31] = now[63] = 0;
    return( upd_board[0] != 0 );
}

static DWORD crc32( DWORD crc, const BYTE *p, DWORD n )
{
    int i;

    while( n-- ) {
        crc ^= *p++;
        for( i = 0; i < 8; i++ ) crc = crc & 1 ? crc >> 1 ^ 0xEDB88320 : crc >> 1;
    }
    return( crc );
}

/* Sends upd_file and has the BlueSCSI check it. The menu keeps working meanwhile. */
static void do_send( void )
{
    static const BYTE prep[10] = { 0xD3 }, end[10] = { 0xD5 };
    BYTE  *b = (BYTE *)GlobalAlloc( GMEM_FIXED, HDR + UPD_CHUNK );
    HANDLE f = CreateFileA( upd_file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    DWORD  at = 0, n, crc = 0xFFFFFFFF;
    const char *why = NULL;

    upd_ok = 0;
    if( !b || f == INVALID_HANDLE_VALUE ) why = "The file could not be opened again.";
    if( !why ) {
        memset( &b[HDR], 0, 33 );
        lstrcpyA( (char *)&b[HDR], UPD_NAME );
        if( toolbox( prep, 2, 33, b, 10 ) < 0 ) why = "The BlueSCSI's SD card cannot be written.";
    }
    while( !why && at < upd_size ) {
        BYTE cdb[10] = { 0xD4, 0, 0, (BYTE)(at >> 25), (BYTE)(at >> 17), (BYTE)(at >> 9), 0, 0, 0, 0 };

        if( !ReadFile( f, &b[HDR], UPD_CHUNK, &n, NULL ) || !n ) {
            why = "The file could not be read to its end.";
            break;
        }
        crc = crc32( crc, &b[HDR], n );
        cdb[1] = (BYTE)(n >> 8);
        cdb[2] = (BYTE)n;
        if( toolbox( cdb, 2, n, b, 10 ) < 0 ) why = "The transfer to the BlueSCSI broke off.";
        at += n;
        if( upd_pct != (int)(at / (upd_size / 100)) && at < upd_size ) {
            upd_pct = at / (upd_size / 100);
            if( upd_pct % 5 == 0 ) PostMessageA( wnd, WM_DONE, JOB_NONE, 0 );   /* shows it in the tip */
        }
    }
    if( b ) toolbox( end, 0, 0, b, 10 );
    if( !why && ~crc != upd_crc ) why = "The file changed while it was sent.";
    if( !why ) {
        static const BYTE inst[10] = { 0xDB, 'I', 'N', 'S', 'T' };
        for( n = 0; n < 4; n++ ) b[HDR + n] = (BYTE)(upd_crc >> (24 - 8 * n));
        if( toolbox( inst, 2, 4, b, 30 ) < 0 ) why = "The BlueSCSI refused the file: damaged on the way, or not for this board.";
    }
    if( f != INVALID_HANDLE_VALUE ) CloseHandle( f );
    if( b ) GlobalFree( b );
    upd_pct = -1;
    upd_ok = !why;
    if( why ) lstrcpyA( last_error, why );
}

static void do_info( void );
static void do_cards( int reader );

/* Restarts the BlueSCSI, which flashes the file, and waits until it answers again */
static void do_restart( void )
{
    static const BYTE cdb[10] = { 0xDB, 'B', 'O', 'O', 'T' };
    int i;

    upd_ok = 0;
    if( toolbox( cdb, 0, 0, ibuf, 5 ) < 0 ) return;
    Sleep( 20000 );
    for( i = 0; i < 25 && !upd_ok; i++ ) {
        Sleep( 4000 );
        upd_ok = get_version( upd_now );
    }
    do_info();
}

static void get_entry( NET *n, const BYTE *e )
{
    memcpy( n->ssid, e, 64 );
    n->ssid[64] = 0;
    n->rssi = (signed char)e[70];
    n->channel = e[71];
    n->flags = e[72];
    n->state = e[73];
}

/* NULL: not known. Sound that is being held up counts for more than the figure. */
static const char *signal_name( void )
{
    if( !(bt_flags & BTF_CONNECTED) || bt_signal == 127 ) return( NULL );
    if( bt_signal < SIGNAL_POOR ) return( "very weak" );
    return( bt_held || bt_signal < SIGNAL_WEAK ? "weak" : "good" );
}

static void bt_info( void )
{
    BYTE cdb[6] = { WIFI_CMD, BT_STATUS, 0, BT_LEN >> 8, BT_LEN & 0xFF, 0 };
    const BYTE *b = &obuf[HDR];
    int  i, n;

    bt_flags = bt_n = bt_paired = 0;
    n = exec( cdb, 1, BT_LEN, NULL );
    if( n < 8 || !(b[0] & BTF_BUILT_IN) || b[3] + b[4] > BT_MAX || n < 8 + 40 * (b[3] + b[4]) ) return;
    bt_pair = b[1];
    bt_out = b[2];
    bt_signal = (signed char)b[6];      /* as the radio reports it; 127: not known */
    bt_shared = b[7] & 1;
    bt_held = b[7] & 2;                 /* sound was held up in the last 30 s */
    for( i = 0; i < b[3] + b[4]; i++ ) {
        const BYTE *e = &b[8 + 40 * i];
        memcpy( bt[i].addr, e, 6 );
        bt[i].in_use = e[6];
        memcpy( bt[i].name, e + 8, 31 );
        bt[i].name[31] = 0;
        if( !bt[i].name[0] ) wsprintfA( bt[i].name, "%02X:%02X:%02X:%02X:%02X:%02X", e[0], e[1], e[2], e[3], e[4], e[5] );
    }
    bt_paired = b[3];
    bt_n = b[3] + b[4];
    bt_flags = b[0];
}

static void do_info( void )
{
    DWORD st[17], got = 0;
    int   reader = 0;

    if( net != INVALID_HANDLE_VALUE
        && DeviceIoControl( net, NET_STATUS, NULL, 0, st, sizeof( st ), &got, NULL ) && got >= 68 )
        paused = st[16] != 0;
    linked = wifi( WIFI_INFO, 1, 2 + ENTRY, NULL ) >= 2 + ENTRY;
    cur.state = 0;
    cur.flags = 0;
    if( linked ) get_entry( &cur, &obuf[HDR + 2] );
    link_off = cur.flags & (FLAG_WIRED_OFF | FLAG_WIFI_OFF | FLAG_WIRED_HERE);
    wired = linked && (cur.flags & FLAG_WIRED);
    /* The driver says "joined" from the moment a join starts, with a signal of 0: connected is bit 7
       of the state (firmware 0068), else joined with a real signal. */
    if( linked && !(cur.state & STATE_UP) && ((cur.state & 0x0F) != 9 || cur.rssi >= 0) ) linked = 0;
    if( !linked || wired || !cur.ssid[0] ) linked = 0;
    {
        BYTE cdb[6] = { WIFI_CMD, DOCK_STATUS, 0, 0, DOCK_LEN, 0 };
        const BYTE *b = &obuf[HDR];

        reader = dock_up = dock_att = headset = dock_port = 0;
        if( exec( cdb, 1, DOCK_LEN, NULL ) >= 55 ) {
            dock_up = (b[0] & 3) | ((b[54] & 1) << 2);
            dock_att = ((b[0] >> 2) & 3) | ((b[54] & 0x10) >> 2) | dock_up;
            headset = (b[54] & 8) != 0;
            fw_events = b[55] & 1;
            dock_port = b[55] & 4;
            reader = b[55] & 8;
        }
    }
    do_cards( reader );
    bt_info();
}

static void do_scan( void )
{
    int i, n;

    NET old[MAX_NETS];
    int nold = nnets, k;

    memcpy( old, nets, sizeof( old ) );     /* a refused key stays marked across scans */
    nnets = 0;
    scanned = 1;
    scan_tick = GetTickCount();
    if( wifi( WIFI_SCAN, 1, 1, NULL ) < 1 || (signed char)obuf[HDR] < 0 ) {
        lstrcpyA( last_error, "The scan did not start." );
        return;
    }
    for( i = 0; i < 40; i++ ) {         /* up to 20 s */
        Sleep( 500 );
        if( wifi( WIFI_COMPLETE, 1, 1, NULL ) >= 1 && obuf[HDR] ) break;
    }
    n = wifi( WIFI_RESULTS, 1, 2 + ENTRY * MAX_NETS, NULL );
    if( n < 2 ) {
        lstrcpyA( last_error, "No scan results." );
        return;
    }
    n = ((obuf[HDR] << 8) | obuf[HDR + 1]) / ENTRY;
    for( i = 0; i < n && i < MAX_NETS; i++ ) {
        get_entry( &nets[nnets], &obuf[HDR + 2 + i * ENTRY] );
        nets[nnets].mark = MARK_NONE;
        for( k = 0; k < nold; k++ )
            if( !lstrcmpA( old[k].ssid, nets[nnets].ssid ) && old[k].mark == MARK_REFUSED ) nets[nnets].mark = MARK_REFUSED;
        if( nets[nnets].ssid[0] ) nnets++;
    }
}

static void do_join( void )
{
    BYTE req[130];

    memset( req, 0, sizeof( req ) );
    memcpy( req, join_ssid, 64 );
    memcpy( req + 64, join_key, 64 );
    memset( join_key, 0, sizeof( join_key ) );
    if( wifi( WIFI_JOIN, 2, sizeof( req ), req ) < 0 ) lstrcpyA( last_error, "The join request failed." );
    memset( req, 0, sizeof( req ) );
    Sleep( 5000 );                      /* association takes seconds */
    do_info();
}

/* Wired or Wi-Fi on or off: the BlueSCSI saves it and applies it at once. */
static void do_switch( void )
{
    if( wifi( SETTING_SET, 2, lstrlenA( switch_req ), (const BYTE *)switch_req ) < 0 )
        lstrcpyA( last_error, switch_req[0] == 'D' ? "The dock was not reset: nothing is on the BlueSCSI's USB port."
                              : "The BlueSCSI refused the switch (older firmware?)." );
    if( switch_req[0] == 'W' ) Sleep( 2000 );   /* a leave or join takes a moment to show */
    do_info();
}

static void do_bt( void )
{
    if( bt_req[0] && wifi( BT_DO, 2, sizeof( bt_req ), bt_req ) < 0 ) {
        lstrcpyA( last_error, "The BlueSCSI refused the request." );
        pend_pair[0] = pend_use[0] = 0;
        pend_search = 0;
    }
    bt_req[0] = 0;
}

/* "Play test sound": two soft notes on the device Windows prefers, the way most programs play */
#define TEST_RATE 11025
#define TEST_LEN  6600
static void do_test( void )
{
    typedef BOOL (WINAPI *PLAY)( LPCSTR, HMODULE, DWORD );
    BYTE   *w = (BYTE *)GlobalAlloc( GMEM_FIXED, 44 + TEST_LEN );
    HMODULE mm = LoadLibraryA( "WINMM" );
    PLAY    play = mm ? (PLAY)GetProcAddress( mm, "PlaySoundA" ) : NULL;
    int     i, ok = 0;

    if( play && w ) {
        memcpy( w, "RIFF    WAVEfmt ", 16 );
        *(DWORD *)&w[4] = 36 + TEST_LEN;
        *(DWORD *)&w[16] = 16;
        *(DWORD *)&w[20] = 0x00010001;          /* PCM, one channel */
        *(DWORD *)&w[24] = *(DWORD *)&w[28] = TEST_RATE;
        *(DWORD *)&w[32] = 0x00080001;          /* 1 byte a sample, 8-bit */
        memcpy( &w[36], "data", 4 );
        *(DWORD *)&w[40] = TEST_LEN;
        for( i = 0; i < TEST_LEN; i++ ) {      /* triangles at 525 and 689 Hz, each dying away */
            int n = i % (TEST_LEN / 2), per = i < TEST_LEN / 2 ? 21 : 16;
            int ph = i % per, amp = 40 * (TEST_LEN / 2 - n) / (TEST_LEN / 2);
            int t = (ph * 2 < per ? ph * 4 - per : per * 3 - ph * 4);
            w[44 + i] = (BYTE)(128 + t * amp / per);
        }
        ok = play( (LPCSTR)w, NULL, SND_MEMORY | SND_SYNC | SND_NODEFAULT );
    }
    if( !ok ) lstrcpyA( last_error, "The test sound did not play: no device, or sound is in use." );
    if( w ) GlobalFree( w );
    if( mm ) FreeLibrary( mm );
}

#define MAPPER_KEY "Software\\Microsoft\\Multimedia\\Sound Mapper"

/* Makes play_req the device the Sound Mapper prefers, as the Multimedia control panel does it: the
 * registry value, then the mapper is opened and told to read it again. Programs that name a device
 * themselves are not affected. */
static void do_sound( void )
{
    typedef MMRESULT (WINAPI *OPEN)( LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD, DWORD, DWORD );
    typedef MMRESULT (WINAPI *MSG)( HWAVEOUT, UINT, DWORD, DWORD );
    typedef MMRESULT (WINAPI *CLOSE)( HWAVEOUT );
    WAVEFORMATEX f = { WAVE_FORMAT_PCM, 1, 11025, 11025, 1, 8, 0 };
    HWAVEOUT w;
    HKEY     k;
    DWORD    d;
    HMODULE  mm;

    if( RegCreateKeyExA( HKEY_CURRENT_USER, MAPPER_KEY, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &k, &d ) == ERROR_SUCCESS ) {
        RegSetValueExA( k, "Playback", 0, REG_SZ, (const BYTE *)play_req, lstrlenA( play_req ) + 1 );
        RegCloseKey( k );
    }
    if( (mm = LoadLibraryA( "WINMM" )) != NULL ) {
        OPEN  open = (OPEN)GetProcAddress( mm, "waveOutOpen" );
        MSG   msg = (MSG)GetProcAddress( mm, "waveOutMessage" );
        CLOSE close = (CLOSE)GetProcAddress( mm, "waveOutClose" );
        if( open && msg && close ) {
            if( open( &w, WAVE_MAPPER, &f, 0, 0, 0 ) == MMSYSERR_NOERROR ) {
                msg( w, 0x2001, 0, 8 );         /* DRVM_MAPPER_RECONFIGURE (MMDDK.H) */
                close( w );
            } else lstrcpyA( last_error, "Sound is in use: the new device applies once it stops." );
        }
        FreeLibrary( mm );
    }
    if( switch_req[0] ) wifi( SETTING_SET, 2, lstrlenA( switch_req ), (const BYTE *)switch_req );
    if( radio_off && wifi( SETTING_SET, 2, 11, (const BYTE *)"Bluetooth=0" ) < 0 )
        lstrcpyA( last_error, "Bluetooth could not be switched off." );
    do_bt();
    do_info();
}

/* Receiver on or off (DaynaPORT command 0E, CDB[5] bit 7). */
static void receiver( int on )
{
    BYTE cdb[6] = { 0x0E, 0, 0, 0, 0, (BYTE)(on ? 0x80 : 0) };
    exec( cdb, 0, 0, NULL );
}

static void do_pause( int on )
{
    DWORD got;

    if( net == INVALID_HANDLE_VALUE ) {
        lstrcpyA( last_error, "DAYNANET is not loaded." );
        return;
    }
    if( on ) {
        DeviceIoControl( net, NET_PAUSE, NULL, 0, NULL, 0, &got, NULL );
        receiver( 0 );
    } else {
        receiver( 1 );
        DeviceIoControl( net, NET_RESUME, NULL, 0, NULL, 0, &got, NULL );
    }
    do_info();
}

/*------------------------------------------------------------------------------
 * Cards in a USB reader: each gets a letter from USBDRV.VXD while it is in. The driver is loaded by
 * the first card, and without a reader the BlueSCSI is not asked. */

static void name_size( const CARD *c, char *line )
{
    DWORD mb = c->mb;
    char  name[14];

    if( c->name[0] ) wsprintfA( name, "%s, ", c->name ); else name[0] = 0;
    if( mb >= 1024 ) wsprintfA( line, "%s%lu.%lu GB", name, mb / 1024, mb % 1024 * 10 / 1024 );
    else wsprintfA( line, "%s%lu MB", name, mb );
}

static DWORD drive_call( DWORD code, DWORD a, DWORD b )
{
    DWORD in[2], got;

    if( usb == INVALID_HANDLE_VALUE )
        usb = CreateFileA( "\\\\.\\USBDRV.VXD", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    if( usb == INVALID_HANDLE_VALUE ) return( GetLastError() );
    in[0] = a;
    in[1] = b;
    return( DeviceIoControl( usb, code, in, sizeof( in ), NULL, 0, &got, NULL ) ? 0 : GetLastError() );
}

static DWORD letter_off( CARD *c, DWORD force )
{
    char  root[4] = "?:\\";
    DWORD e = drive_call( UD_IOCTL_DETACH, c->letter - 'A', force );

    if( e ) return( e );
    root[0] = c->letter;
    c->letter = 0;
    SHChangeNotify( SHCNE_DRIVEREMOVED, SHCNF_PATHA, root, NULL );
    return( 0 );
}

/* The letter it had before if that is free, else the first free one from D: on */
static void letter_on( CARD *c, int slot )
{
    char  root[4] = "?:\\";
    DWORD used = GetLogicalDrives(), e = 0;
    int   i;

    for( i = c->last ? 2 : 3; i < 26; i++ ) {
        int d = i == 2 ? c->last - 'A' : i;
        if( used & (1UL << d) ) continue;
        e = drive_call( UD_IOCTL_ATTACH, d, slot );
        if( e == ERROR_INVALID_DRIVE ) break;       /* past LASTDRIVE: so are the rest */
        if( e == ERROR_ALREADY_ASSIGNED ) continue;
        if( e ) break;
        c->letter = c->last = root[0] = (char)('A' + d);
        SHChangeNotify( SHCNE_DRIVEADD, SHCNF_PATHA, root, NULL );
        return;
    }
    c->error = e ? e : ERROR_INVALID_DRIVE;
}

/* One card, or each in its reader that has a letter. Stops at one in use: `eject` is then its slot. */
static void do_eject( void )
{
    int i, all = eject >= UD_SLOTS, one = all ? eject - UD_SLOTS : eject, reader = cards[one].reader;

    eject_error = 0;
    for( i = 0; i < UD_SLOTS && !eject_error; i++ ) {
        CARD *c = &cards[i];
        if( !c->letter || (all ? c->reader != reader : i != one) ) continue;
        eject = i;
        eject_error = letter_off( c, 0 );
        if( !eject_error ) c->ejected = 1;
    }
}

static void do_cards( int reader )
{
    static const BYTE cdb[6] = { 0x08, 0x10, 0, 0, 32 * UD_SLOTS, 0x20 };
    const BYTE *b = &obuf[HDR];
    int   i, ok = reader && exec( cdb, 1, 32 * UD_SLOTS, NULL ) >= 32 * UD_SLOTS && obuf[3] == 0;
    BYTE  slots[32 * UD_SLOTS];

    if( reader && !ok ) return;
    memset( slots, 0, sizeof( slots ) );
    if( ok ) memcpy( slots, b, sizeof( slots ) );
    for( i = 0, b = slots; i < UD_SLOTS; i++, b += 32 ) {
        CARD *c = &cards[i];
        WORD  gen = *(const WORD *)&b[2];

        if( c->letter && (b[0] != 1 || gen != c->gen) ) letter_off( c, 3 );     /* pulled: nothing to keep */
        if( gen != c->gen || b[0] == 0 ) { c->ejected = 0; c->error = 0; }
        c->state = b[0];
        c->gen = gen;
        c->reader = b[5];
        if( b[0] != 1 ) continue;
        memcpy( c->name, &b[8], 12 );
        c->name[11] = 0;
        c->mb = (*(const DWORD *)&b[20] >> 9) * (*(const DWORD *)&b[24] >> 11)
              + ((*(const DWORD *)&b[20] >> 9) * (*(const DWORD *)&b[24] & 2047) >> 11);
        if( !c->letter && !c->ejected && !c->error ) letter_on( c, i );
    }
}

static DWORD WINAPI worker( LPVOID unused )
{
    HANDLE waits[2];

    waits[0] = job_event;
    waits[1] = state_event;
    for( ;; ) {
        /* A change the BlueSCSI reported: read it, without touching the UI's job */
        if( WaitForMultipleObjects( state_event ? 2 : 1, waits, FALSE, INFINITE ) == WAIT_OBJECT_0 + 1 ) {
            if( !paused ) do_info();
            PostMessageA( wnd, WM_DONE, JOB_NONE, 0 );
            continue;
        }
        last_error[0] = 0;
        switch( job ) {
        case JOB_INFO:   do_info(); break;
        case JOB_SCAN:   do_scan(); break;
        case JOB_JOIN:   do_join(); break;
        case JOB_PAUSE:  do_pause( 1 ); break;
        case JOB_RESUME: do_pause( 0 ); break;
        case JOB_SWITCH: do_switch(); break;
        case JOB_BT:     do_bt(); do_info(); break;
        case JOB_SOUND:  do_sound(); break;
        case JOB_TEST:  do_test(); do_info(); break;
        case JOB_VERSION: upd_ok = get_version( upd_now ); break;
        case JOB_SEND:  do_send(); break;
        case JOB_RESTART: do_restart(); break;
        case JOB_EJECT:
            do_eject();
            break;
        }
        InterlockedExchange( (LONG *)&busy, 0 );
        PostMessageA( wnd, WM_DONE, job, 0 );
    }
    return( 0 );
}

static int start( int j )
{
    if( InterlockedExchange( (LONG *)&busy, 1 ) ) return( 0 );
    job = j;
    SetEvent( job_event );
    return( 1 );
}

/*------------------------------------------------------------------------------
 * UI side */

static int bars( signed char rssi )
{
    return( rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -75 ? 2 : 1 );
}

static HDC      ic_dc;
static BYTE     and_m[32];
static COLORREF ink;

/* A pixel of the icon being made: opaque in the mask, `ink` in the colour bitmap */
static void PX( int x, int y )
{
    and_m[y * 2 + x / 8] &= (BYTE)~(0x80 >> (x % 8));
    SetPixel( ic_dc, x, y, ink );
}

/* 16x16 in the display's colours: four signal bars, filled up to `level`; hollow when paused
 * (level 5); an Ethernet socket for the wired link (level 6). Blue while a headset is
 * connected; a 3x3 dock dot top-left and a 3x2 blue mark for the radio top-right, where no network
 * picture draws. */
static HICON make_icon( int level, int blue, int dot )
{
    static const COLORREF dots[3] = { 0, RGB( 0, 160, 0 ), RGB( 255, 160, 0 ) };
    HDC      screen = GetDC( NULL );
    HBITMAP  colour, mask, old;
    ICONINFO ii;
    HICON    icon;
    int      b, x, y, h, x0, fill;

    ic_dc = CreateCompatibleDC( screen );
    colour = CreateCompatibleBitmap( screen, 16, 16 );
    ReleaseDC( NULL, screen );
    old = SelectObject( ic_dc, colour );
    PatBlt( ic_dc, 0, 0, 16, 16, BLACKNESS );          /* transparent where the mask is set */
    memset( and_m, 0xFF, sizeof( and_m ) );
    ink = blue == BLUE_HEADSET ? RGB( 0, 0, 255 ) : RGB( 0, 0, 0 );
    if( level == 6 ) {
        for( x = 2; x <= 13; x++ ) { PX( x, 13 ); if( x <= 5 || x >= 10 ) PX( x, 5 ); }
        for( x = 5; x <= 10; x++ ) PX( x, 3 );
        for( y = 3; y <= 5; y++ ) { PX( 5, y ); PX( 10, y ); }
        for( y = 5; y <= 13; y++ ) { PX( 2, y ); PX( 13, y ); }
        for( y = 7; y <= 9; y++ ) { PX( 4, y ); PX( 6, y ); PX( 9, y ); PX( 11, y ); }
    } else for( b = 0; b < 4; b++ ) {
        x0 = 1 + b * 4;
        h = 4 + b * 3;
        fill = level < 5 && b < level;
        for( y = 15 - h; y <= 15; y++ ) for( x = x0; x < x0 + 3; x++ ) {
            int edge = y == 15 - h || y == 15 || x == x0 || x == x0 + 2;
            if( !fill && !edge ) continue;
            if( level == 0 && y != 15 ) continue;       /* no link: baseline only */
            PX( x, y );
        }
    }
    if( dot ) {
        ink = dots[dot];
        for( y = 0; y < 3; y++ ) for( x = 0; x < 3; x++ ) PX( x, y );
    }
    if( blue == BLUE_ON ) {
        ink = RGB( 0, 0, 255 );
        for( y = 0; y < 2; y++ ) for( x = 13; x < 16; x++ ) PX( x, y );
    }
    SelectObject( ic_dc, old );
    DeleteDC( ic_dc );
    mask = CreateBitmap( 16, 16, 1, 1, and_m );
    ii.fIcon = TRUE;
    ii.xHotspot = ii.yHotspot = 0;
    ii.hbmMask = mask;
    ii.hbmColor = colour;
    icon = CreateIconIndirect( &ii );
    DeleteObject( mask );
    DeleteObject( colour );
    return( icon );
}

/* Dock dot: none with no dock device attached, amber if one attached is not up, else green */
static int dock_dot( void )
{
    return( !dock_att ? 0 : (dock_att & ~dock_up) ? 2 : 1 );
}

static void update_tray( void )
{
    static const char *const dev[3] = { "serial", "printer", "sound" };
    int  level = paused ? 5 : wired ? 6 : linked ? bars( cur.rssi ) : 0;
    int  blue = paused ? BLUE_OFF : headset || (bt_flags & BTF_CONNECTED) ? BLUE_HEADSET : bt_flags & BTF_ON ? BLUE_ON : BLUE_OFF, dot = paused ? 0 : dock_dot(), i, n;
    char extra[56];

    if( !icons[level][blue][dot] ) icons[level][blue][dot] = make_icon( level, blue, dot );
    nid.hIcon = icons[level][blue][dot];
    if( !found ) wsprintfA( nid.szTip, "DaynaPORT not found" );
    else if( paused ) wsprintfA( nid.szTip, "DaynaPORT: paused" );
    else if( wired ) wsprintfA( nid.szTip, "DaynaPORT: wired Ethernet" );
    else if( linked ) wsprintfA( nid.szTip, "DaynaPORT: %.40s, %d dBm", cur.ssid, cur.rssi );
    else if( pend_ssid[0] ) wsprintfA( nid.szTip, "DaynaPORT: joining %.40s", pend_ssid );
    else if( cur.flags & FLAG_REFUSED ) wsprintfA( nid.szTip, "DaynaPORT: key refused by %.30s", cur.ssid );
    else wsprintfA( nid.szTip, "DaynaPORT: no network" );
    /* The tip holds 63 characters: the dock's devices that are down, else just "dock" */
    extra[0] = 0;
    if( upd_pct >= 0 ) {
        wsprintfA( nid.szTip, "Updating BlueSCSI: %d%% sent", upd_pct );
    } else if( dot == 2 ) {
        lstrcpyA( extra, ", dock: no" );
        for( i = n = 0; i < 3; i++ )
            if( (dock_att & ~dock_up) & (1 << i) ) {
                lstrcatA( extra, n++ ? "/" : " " );
                lstrcatA( extra, dev[i] );
            }
    } else if( dot == 1 ) lstrcpyA( extra, ", dock" );
    if( blue && upd_pct < 0 ) lstrcatA( extra, blue == BLUE_HEADSET ? ", headset" : ", Bluetooth" );
    if( blue == BLUE_HEADSET && signal_name() && upd_pct < 0 ) wsprintfA( extra + lstrlenA( extra ), " %s", signal_name() );
    if( lstrlenA( nid.szTip ) + lstrlenA( extra ) < (int)sizeof( nid.szTip ) ) lstrcatA( nid.szTip, extra );
    /* started before the taskbar existed, or Explorer restarted: the icon is not there to modify */
    if( !Shell_NotifyIconA( NIM_MODIFY, &nid ) ) Shell_NotifyIconA( NIM_ADD, &nid );
}

/* Earlier trays kept joined networks' keys here, readable by any program on the PC. The BlueSCSI
 * now saves a key once it connects and never gives it back, so these copies are deleted. */
#define KEYS_PATH "Software\\DaynaPORT+\\Networks"

static void card_menu( HMENU m )
{
    char line[96], what[32];
    int  i, j, any = 0;

    for( i = 0; i < UD_SLOTS; i++ ) {
        int n = 0;
        line[0] = 0;
        for( j = 0; j < UD_SLOTS; j++ ) {
            if( !cards[i].reader || cards[j].reader != cards[i].reader || !cards[j].letter ) continue;
            if( j < i ) break;                      /* this reader has its line already */
            wsprintfA( line + lstrlenA( line ), "%s%c:", n++ ? ", " : "Eject all cards in the reader (", cards[j].letter );
        }
        if( j < UD_SLOTS || n < 2 || !cards[i].letter ) continue;
        lstrcatA( line, ")" );
        if( !any++ ) AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        AppendMenuA( m, MF_STRING | (busy ? MF_GRAYED : 0), ID_EJECT + UD_SLOTS + i, line );
    }
    for( i = 0; i < UD_SLOTS; i++ ) {
        const CARD *c = &cards[i];
        if( !c->state ) continue;
        if( !any++ ) AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        name_size( c, what );
        if( c->letter ) wsprintfA( line, "&Eject %c: (%s)", c->letter, what );
        else if( c->state == 3 ) lstrcpyA( line, "Card: being read" );
        else if( c->state != 1 ) lstrcpyA( line, "Card: not a format it can read" );
        else if( c->ejected ) wsprintfA( line, "Card: %s, ejected", what );
        else if( c->error == ERROR_INVALID_DRIVE ) wsprintfA( line, "Card: %s, no drive letter free", what );
        else if( c->error == ERROR_FILE_NOT_FOUND ) wsprintfA( line, "Card: %s, USBDRV.VXD is not installed", what );
        else wsprintfA( line, "Card: %s, error %lu", what, c->error );
        AppendMenuA( m, MF_STRING | (c->letter && !busy ? 0 : MF_GRAYED), ID_EJECT + i, line );
    }
}

static int  refused_asked;      /* the "no longer accepted" question is asked once per refusal */
static DWORD pend_tick;

/* The key for a secured network: a small window, since a dialog would need a resource. */
static char key_buf[64];
static int  key_done;

static LRESULT CALLBACK key_proc( HWND h, UINT m, WPARAM w, LPARAM l )
{
    switch( m ) {
    case WM_COMMAND:
        if( LOWORD( w ) == 11 ) {
            int show = SendDlgItemMessageA( h, 11, BM_GETCHECK, 0, 0 ) == BST_CHECKED;
            SendDlgItemMessageA( h, 10, EM_SETPASSWORDCHAR, show ? 0 : '*', 0 );
            InvalidateRect( GetDlgItem( h, 10 ), NULL, TRUE );
        } else if( LOWORD( w ) == IDOK ) {
            GetDlgItemTextA( h, 10, key_buf, sizeof( key_buf ) );
            key_done = 1;
            DestroyWindow( h );
        } else if( LOWORD( w ) == IDCANCEL ) {
            key_done = -1;
            DestroyWindow( h );
        }
        return( 0 );
    case WM_CLOSE:
        key_done = -1;
        DestroyWindow( h );
        return( 0 );
    }
    return( DefWindowProcA( h, m, w, l ) );
}

static int ask_key( const char *ssid, int again )
{
    HWND  h, e;
    MSG   msg;
    char  title[96];
    HFONT f = (HFONT)GetStockObject( DEFAULT_GUI_FONT );

    wsprintfA( title, again ? "New key for %.50s" : "Key for %.60s", ssid );
    h = CreateWindowExA( WS_EX_TOPMOST | WS_EX_DLGMODALFRAME, "DNTRAYKEY", title,
                         WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                         CW_USEDEFAULT, CW_USEDEFAULT, 280, 110, NULL, NULL, GetModuleHandleA( NULL ), NULL );
    e = CreateWindowExA( WS_EX_CLIENTEDGE, "EDIT", key_buf, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD
                         | ES_AUTOHSCROLL, 10, 10, 250, 22, h, (HMENU)10, NULL, NULL );
    SendMessageA( e, EM_LIMITTEXT, 63, 0 );
    SendMessageA( e, WM_SETFONT, (WPARAM)f, 0 );
    SendMessageA( e, EM_SETSEL, 0, -1 );
    SendMessageA( CreateWindowExA( 0, "BUTTON", "Show", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                   10, 44, 80, 20, h, (HMENU)11, NULL, NULL ), WM_SETFONT, (WPARAM)f, 0 );
    SendMessageA( CreateWindowExA( 0, "BUTTON", "Join", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                   100, 42, 75, 24, h, (HMENU)IDOK, NULL, NULL ), WM_SETFONT, (WPARAM)f, 0 );
    SendMessageA( CreateWindowExA( 0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                   185, 42, 75, 24, h, (HMENU)IDCANCEL, NULL, NULL ), WM_SETFONT, (WPARAM)f, 0 );
    SetForegroundWindow( h );
    SetFocus( e );
    key_done = 0;
    while( !key_done && GetMessageA( &msg, NULL, 0, 0 ) ) {
        if( !IsDialogMessageA( h, &msg ) ) {
            TranslateMessage( &msg );
            DispatchMessageA( &msg );
        }
    }
    return( key_done > 0 );
}

/* Joins with key_buf, then clears it; the BlueSCSI keeps the key only if the join connects */
static void start_join( const char *ssid )
{
    memset( join_ssid, 0, sizeof( join_ssid ) );
    memset( join_key, 0, sizeof( join_key ) );
    lstrcpynA( join_ssid, ssid, sizeof( join_ssid ) );
    lstrcpynA( join_key, key_buf, sizeof( join_key ) );
    lstrcpynA( pend_ssid, ssid, sizeof( pend_ssid ) );
    pend_tick = GetTickCount();
    memset( key_buf, 0, sizeof( key_buf ) );
    start( JOB_JOIN );
}

#define OUR_WAVE "BlueSCSI dock sound"  /* DOCKSND.DRV's name to Windows, for the dock and the headset */
#define MAX_WAVE 8
static char waves[MAX_WAVE][MAXPNAMELEN];
static int  nwaves;

/* The wave devices, and the one Windows prefers */
static void get_waves( char *now )
{
    typedef UINT (WINAPI *NUM)( void );
    typedef MMRESULT (WINAPI *CAPS)( UINT, LPWAVEOUTCAPSA, UINT );
    HMODULE mm = LoadLibraryA( "WINMM" );
    WAVEOUTCAPSA c;
    HKEY    k;
    DWORD   len = MAXPNAMELEN, type;
    UINT    i, n;

    nwaves = 0;
    if( mm ) {
        NUM  num = (NUM)GetProcAddress( mm, "waveOutGetNumDevs" );
        CAPS caps = (CAPS)GetProcAddress( mm, "waveOutGetDevCapsA" );
        n = num && caps ? num() : 0;
        for( i = 0; i < n && nwaves < MAX_WAVE; i++ )
            if( caps( i, &c, sizeof( c ) ) == MMSYSERR_NOERROR ) lstrcpynA( waves[nwaves++], c.szPname, MAXPNAMELEN );
        FreeLibrary( mm );
    }
    now[0] = 0;
    if( RegOpenKeyExA( HKEY_CURRENT_USER, MAPPER_KEY, 0, KEY_READ, &k ) == ERROR_SUCCESS ) {
        if( RegQueryValueExA( k, "Playback", NULL, &type, (BYTE *)now, &len ) != ERROR_SUCCESS ) now[0] = 0;
        RegCloseKey( k );
    }
    if( !now[0] && nwaves ) lstrcpyA( now, waves[0] );
}

/* "Select sound device": the sound cards, the dock, each paired headset; only what is there. The tick
 * is where sound goes now: while the chosen headset is away that is the first sound card, or the dock
 * on a PC without one, as DOCKSND.DRV decides it. */
static void sound_menu( HMENU m )
{
    HMENU s = CreatePopupMenu();
    char  now[MAXPNAMELEN], line[96];
    int   i, items = 0, ours = 0, mine, away, gray = busy ? MF_GRAYED : 0;

    get_waves( now );
    mine = !lstrcmpA( now, OUR_WAVE );
    away = mine && bt_out == OUT_HEADSET && ((bt_flags & BTF_AWAY) || !(bt_flags & (BTF_ON | BTF_STARTING)));
    for( i = 0; away && i < nwaves; i++ )
        if( lstrcmpA( waves[i], OUR_WAVE ) ) { lstrcpyA( now, waves[i] ); mine = 0; break; }
    for( i = 0; i < nwaves; i++ ) {
        if( !lstrcmpA( waves[i], OUR_WAVE ) ) { ours = 1; continue; }
        AppendMenuA( s, MF_STRING | gray | (lstrcmpA( waves[i], now ) ? 0 : MF_CHECKED), ID_WAVE + i, waves[i] );
        items++;
    }
    if( ours && (dock_att & 4) ) {
        AppendMenuA( s, MF_STRING | gray | (mine && (bt_out != OUT_HEADSET || away) ? MF_CHECKED : 0), ID_DOCK, "USB dock" );
        items++;
    }
    for( i = 0; ours && i < bt_paired; i++ ) {
        int on = mine && !away && bt[i].in_use && (bt_out == OUT_HEADSET || (bt_out == OUT_AUTO && !(dock_att & 4)));
        wsprintfA( line, "Headset: %.31s%s", bt[i].name, !bt[i].in_use || !(bt_flags & BTF_ON) ? ""
                   : bt_flags & BTF_CONNECTED ? " (connected)" : bt_flags & BTF_AWAY ? " (not answering)" : "" );
        AppendMenuA( s, MF_STRING | gray | (on ? MF_CHECKED : 0), ID_USE + i, line );
        items++;
    }
    if( items ) {
        AppendMenuA( s, MF_SEPARATOR, 0, NULL );
        AppendMenuA( s, MF_STRING | gray, ID_TEST, "Play &test sound" );
        AppendMenuA( m, MF_POPUP, (UINT_PTR)s, "Se&lect sound device" );
    }
    else DestroyMenu( s );
}

static void bt_menu( HMENU m )
{
    HMENU s;
    char  line[96];
    int   i, on = bt_flags & (BTF_ON | BTF_STARTING), gray = busy || paused ? MF_GRAYED : 0;

    if( !(bt_flags & BTF_BUILT_IN) ) return;
    s = CreatePopupMenu();
    AppendMenuA( s, MF_STRING | gray | (on ? MF_CHECKED : 0), ID_BT,
                 bt_flags & BTF_STARTING ? "Bluetooth (starting)" : "&Bluetooth" );
    AppendMenuA( s, MF_STRING | gray | (bt_flags & BTF_SEARCHING ? MF_GRAYED : 0), ID_BTSEARCH,
                 bt_flags & BTF_SEARCHING ? "Searching..." : "&Search for headsets (20 s)" );
    if( bt_flags & BTF_CONNECTED ) {
        AppendMenuA( s, MF_STRING | gray, ID_LETGO, "&Disconnect until the next sound" );
        AppendMenuA( s, MF_SEPARATOR, 0, NULL );
        if( signal_name() ) {
            wsprintfA( line, "Headset signal: %s (%d)", signal_name(), bt_signal );
            AppendMenuA( s, MF_STRING | MF_GRAYED, 0, line );
        }
        if( bt_shared )
            AppendMenuA( s, MF_STRING | MF_GRAYED, 0, "Sharing the radio with Wi-Fi: sound may skip during downloads" );
    }
    if( bt_n > bt_paired ) AppendMenuA( s, MF_SEPARATOR, 0, NULL );
    for( i = bt_paired; i < bt_n; i++ ) {
        wsprintfA( line, "Pair with %.31s", bt[i].name );
        AppendMenuA( s, MF_STRING | gray | (pend_pair[0] || (bt_flags & BTF_SEARCHING) ? MF_GRAYED : 0), ID_PAIR + i, line );
    }
    if( bt_paired ) AppendMenuA( s, MF_SEPARATOR, 0, NULL );
    for( i = 0; i < bt_paired; i++ ) {
        wsprintfA( line, "Forget %.31s", bt[i].name );
        AppendMenuA( s, MF_STRING | gray, ID_FORGET + i, line );
    }
    AppendMenuA( m, MF_POPUP, (UINT_PTR)s, "&Bluetooth headset" );
}

static void ask_bt( BYTE what, const BYTE *addr )
{
    memset( bt_req, 0, sizeof( bt_req ) );
    bt_req[0] = what;
    if( addr ) memcpy( bt_req + 1, addr, 6 );
}

static void play_on_headset( const BYTE *addr, const char *name )
{
    if( busy ) return;
    ask_bt( BT_USE, addr );
    lstrcpyA( play_req, OUR_WAVE );
    switch_req[0] = 0;
    radio_off = 0;
    lstrcpynA( pend_use, name, sizeof( pend_use ) );
    start( JOB_SOUND );
}

/* Sound goes elsewhere: the radio is switched off, as Wi-Fi shares it. Not in the middle of a search or
 * a pairing, which need it. */
static void leave_headset( void )
{
    pend_use[0] = 0;
    radio_off = (bt_flags & (BTF_ON | BTF_STARTING)) && !(bt_flags & BTF_SEARCHING) && !pend_search && !pend_pair[0];
}

/* A choice from the two menus above; 0 if it was not one of theirs */
static int sound_choice( int cmd )
{
    if( cmd < ID_WAVE ) return( 0 );
    if( busy ) return( 1 );
    if( cmd < ID_WAVE + nwaves ) {
        lstrcpyA( play_req, waves[cmd - ID_WAVE] );
        switch_req[0] = bt_req[0] = 0;
        leave_headset();
        start( JOB_SOUND );
    } else if( cmd == ID_DOCK ) {
        lstrcpyA( play_req, OUR_WAVE );
        lstrcpyA( switch_req, "SoundOut=1" );
        bt_req[0] = 0;
        leave_headset();
        start( JOB_SOUND );
    } else if( cmd >= ID_USE && cmd < ID_USE + bt_paired ) {
        play_on_headset( bt[cmd - ID_USE].addr, bt[cmd - ID_USE].name );
    } else if( cmd >= ID_FORGET && cmd < ID_FORGET + bt_paired ) {
        char note[96];
        HEADSET h = bt[cmd - ID_FORGET];
        wsprintfA( note, "Forget %.31s? It has to be paired again to be used.", h.name );
        if( MessageBoxA( NULL, note, "BlueSCSI", MB_YESNO | MB_TOPMOST | MB_ICONQUESTION ) != IDYES || busy ) return( 1 );
        ask_bt( BT_FORGET, h.addr );
        start( JOB_BT );
    } else if( cmd >= ID_PAIR && cmd < ID_PAIR + bt_n ) {
        ask_bt( BT_PAIR, bt[cmd - ID_PAIR].addr );
        memcpy( pend_addr, bt[cmd - ID_PAIR].addr, 6 );
        lstrcpynA( pend_pair, bt[cmd - ID_PAIR].name, sizeof( pend_pair ) );
        start( JOB_BT );
    } else if( cmd == ID_BT ) {
        lstrcpyA( switch_req, bt_flags & (BTF_ON | BTF_STARTING) ? "Bluetooth=0" : "Bluetooth=3" );
        start( JOB_SWITCH );
    } else if( cmd == ID_LETGO ) {
        ask_bt( BT_LET_GO, NULL );
        start( JOB_BT );
    } else if( cmd == ID_TEST ) {
        start( JOB_TEST );
    } else if( cmd == ID_BTSEARCH ) {
        ask_bt( BT_SEARCH, NULL );
        pend_search = 1;
        start( JOB_BT );
    }
    return( 1 );
}

/* What a search, a pairing or a choice of headset came to, once each */
static void bt_outcome( void )
{
    char note[160], name[32];
    int  n = bt_n - bt_paired;

    if( pend_search && (bt_flags & BTF_SEARCHING) ) pend_search = 2;        /* it has started */
    if( pend_search == 2 && !(bt_flags & BTF_SEARCHING) && (bt_flags & BTF_BUILT_IN) ) {
        pend_search = 0;
        if( n ) wsprintfA( note, "Found: %d. Pair from the icon's Bluetooth headset menu.", n );
        else lstrcpyA( note, "No headset found. Put it in pairing mode and search again." );
        MessageBoxA( NULL, note, "BlueSCSI", MB_OK | MB_TOPMOST | (n ? MB_ICONINFORMATION : MB_ICONWARNING) );
    }
    if( pend_pair[0] && bt_pair >= PAIR_OK ) {
        lstrcpyA( name, pend_pair );
        pend_pair[0] = 0;
        if( bt_pair == PAIR_OK ) {
            wsprintfA( note, "Paired with %.31s. Play sound on it?", name );
            if( MessageBoxA( NULL, note, "BlueSCSI", MB_YESNO | MB_TOPMOST | MB_ICONQUESTION ) == IDYES )
                play_on_headset( pend_addr, name );
        } else {
            wsprintfA( note, bt_pair == PAIR_NO_ANSWER ? "%.31s did not answer. Put it in pairing mode and try again."
                       : "Could not pair with %.31s.", name );
            MessageBoxA( NULL, note, "BlueSCSI", MB_OK | MB_TOPMOST | MB_ICONWARNING );
        }
    }
    if( pend_use[0] && (bt_flags & (BTF_CONNECTED | BTF_AWAY)) && !(bt_flags & BTF_STARTING) ) {
        lstrcpyA( name, pend_use );
        pend_use[0] = 0;
        if( bt_flags & BTF_CONNECTED ) return;
        wsprintfA( note, "%.31s did not answer. Until it is switched on, sound plays on the sound card, or on the dock if there is no card.", name );
        MessageBoxA( NULL, note, "BlueSCSI", MB_OK | MB_TOPMOST | MB_ICONWARNING );
    }
}

/*------------------------------------------------------------------------------
 * Updating the BlueSCSI: version, file, question, send, question, restart, result */

/* "2026.08.18-dev Dec 23 2026 14:01:56 build x" as numbers that sort; 0 if it is something else */
static void version_key( const char *v, DWORD *key )
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *p = v;
    int  n[8], i, k;

    key[0] = key[1] = key[2] = 0;
    for( i = 0; i < 3; i++, p++ ) {
        for( n[i] = 0; *p >= '0' && *p <= '9'; p++ ) n[i] = n[i] * 10 + *p - '0';
        if( *p != (i < 2 ? '.' : '-') ) return;
    }
    key[0] = n[0] * 10000 + n[1] * 100 + n[2];
    while( *p && *p != ' ' ) p++;
    if( !*p ) return;
    for( k = 0, p++; k < 12; k++ )
        if( p[0] == months[k * 3] && p[1] == months[k * 3 + 1] && p[2] == months[k * 3 + 2] ) break;
    if( k == 12 ) return;
    for( p += 3, i = 0; i < 5; i++ ) {      /* day, year, hour, minute, second */
        while( *p == ' ' || *p == ':' ) p++;
        for( n[i] = 0; *p >= '0' && *p <= '9'; p++ ) n[i] = n[i] * 10 + *p - '0';
    }
    key[1] = n[1] * 10000 + (k + 1) * 100 + n[0];
    key[2] = n[2] * 10000 + n[3] * 100 + n[4];
}

static int ours( const char *v )            /* this project's builds carry a build name */
{
    for( ; *v; v++ )
        if( v[0] == ' ' && v[1] == 'b' && v[2] == 'u' && v[3] == 'i' && v[4] == 'l' && v[5] == 'd' ) return( 1 );
    return( 0 );
}

/* Size, board and version of upd_file, and its checksum. NULL, or what is wrong with it. */
static const char *check_file( void )
{
    HANDLE f = CreateFileA( upd_file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    DWORD  n = 0, i, end = 0;
    int    match = 0, board = 0, len = lstrlenA( upd_board ), k;
    BYTE  *b;

    upd_new[0] = 0;
    if( f == INVALID_HANDLE_VALUE ) return( "The file cannot be opened." );
    upd_size = GetFileSize( f, NULL );
    b = upd_size > UPD_MIN && upd_size <= UPD_MAX ? (BYTE *)GlobalAlloc( GMEM_FIXED, upd_size ) : NULL;
    if( b && (!ReadFile( f, b, upd_size, &n, NULL ) || n != upd_size) ) {
        GlobalFree( b );
        CloseHandle( f );
        return( "The file cannot be read." );
    }
    CloseHandle( f );
    if( !b ) return( upd_size > UPD_MIN && upd_size <= UPD_MAX ? "Not enough memory to check the file."
                                                              : "This is not BlueSCSI firmware: its size is wrong." );
    upd_crc = ~crc32( 0xFFFFFFFF, b, upd_size );
    for( i = 0; i < upd_size; i++ ) {
        if( !board ) {      /* the name with its ending 0: "..._2" also begins "..._2_DaynaPORT" */
            match = b[i] == (BYTE)upd_board[match] ? match + 1 : b[i] == (BYTE)upd_board[0];
            board = match == len + 1;
        }
        /* the Pico tools record where the program ends, once for the bootloader and once for the rest */
        if( i + 12 <= upd_size && b[i] == 5 && *(DWORD *)&b[i] == 0x50520005 && *(DWORD *)&b[i + 4] == 0x68F465DE )
            end = *(DWORD *)&b[i + 8] - 0x10000000;
        /* the last one counts: the first is the bootloader's, compiled a moment apart */
        if( i + 80 < upd_size && b[i] == '2' && b[i + 1] == '0' && b[i + 4] == '.'
            && b[i + 7] == '.' && b[i + 10] == '-' ) {
            for( k = 0; k < 63 && b[i + k] >= ' ' && b[i + k] < 127; k++ ) upd_new[k] = b[i + k];
            upd_new[k] = 0;
        }
    }
    GlobalFree( b );
    if( !board ) return( "This file is not firmware for this BlueSCSI board." );
    return( end == upd_size ? NULL : "This file is not complete. Copy or download it again." );
}

static int pick_file( void )
{
    typedef BOOL (WINAPI *PICK)( LPOPENFILENAMEA );
    HMODULE cd = LoadLibraryA( "COMDLG32" );
    PICK    pick = cd ? (PICK)GetProcAddress( cd, "GetOpenFileNameA" ) : NULL;
    OPENFILENAMEA o;
    int     ok;

    memset( &o, 0, sizeof( o ) );
    o.lStructSize = 76;                     /* the size Windows 95 knows */
    o.hwndOwner = wnd;
    o.lpstrFilter = "BlueSCSI firmware (*.bin)\0*.bin\0All files\0*.*\0";
    o.lpstrFile = upd_file;
    o.nMaxFile = sizeof( upd_file );
    o.lpstrTitle = "Update BlueSCSI: pick the firmware file";
    o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER;
    upd_file[0] = 0;
    ok = pick && pick( &o );
    if( !ok ) {
        typedef DWORD (WINAPI *WHY)( void );
        WHY   why = cd ? (WHY)GetProcAddress( cd, "CommDlgExtendedError" ) : NULL;
        DWORD e = why ? why() : 0xFFFF;     /* 0: the user pressed Cancel */
        char  text[64];

        wsprintfA( text, "The file window did not open (error %lX).", e );
        if( e ) MessageBoxA( NULL, text, "Update BlueSCSI", MB_OK | MB_TOPMOST | MB_ICONWARNING );
    }
    if( cd ) FreeLibrary( cd );
    return( ok );
}

static int  upd_asking;             /* a question of ours is on the screen */

/* What follows each finished step */
static void update_step( int done )
{
    char  text[640];
    DWORD a[3], b[3];
    int   i, older, icon;
    const char *bad;

    if( done == JOB_VERSION ) {
        if( !upd_ok ) {
            MessageBoxA( NULL, "This BlueSCSI's firmware cannot be updated from here yet.\n\n"
                         "Copy the firmware file onto its SD card once; later updates work from this menu.",
                         "Update BlueSCSI", MB_OK | MB_TOPMOST | MB_ICONINFORMATION );
            return;
        }
        if( !pick_file() ) return;
        bad = check_file();
        if( bad ) {
            MessageBoxA( NULL, bad, "Update BlueSCSI", MB_OK | MB_TOPMOST | MB_ICONWARNING );
            return;
        }
        version_key( upd_now, a );
        version_key( upd_new, b );
        for( i = 0; i < 2 && a[i] == b[i]; i++ ) ;
        older = b[i] < a[i];
        wsprintfA( text, "On the BlueSCSI now:\n    %s\nIn the file:\n    %s\n\n%s%s"
                   "Send it to the BlueSCSI? Nothing changes until you confirm once more.",
                   upd_now, upd_new[0] ? upd_new : "(no version found)",
                   b[i] == a[i] ? "This is the version it has now.\n\n"
                       : older ? "The file is OLDER than what it has now.\n\n" : "",
                   ours( upd_new ) ? "" : "It is not one of the DaynaPORT+ builds: the USB dock, Bluetooth and "
                       "this menu's features may stop working.\n\n" );
        icon = older || !ours( upd_new ) ? MB_ICONWARNING | MB_DEFBUTTON2 : MB_ICONQUESTION;
        if( MessageBoxA( NULL, text, "Update BlueSCSI", MB_YESNO | MB_TOPMOST | icon ) == IDYES ) {
            upd_pct = 0;
            if( !start( JOB_SEND ) ) upd_pct = -1;
        }
    } else if( done == JOB_SEND ) {
        if( !upd_ok ) {
            wsprintfA( text, "%s\n\nNothing was changed.", last_error );
            MessageBoxA( NULL, text, "Update BlueSCSI", MB_OK | MB_TOPMOST | MB_ICONWARNING );
            return;
        }
        if( MessageBoxA( NULL, "The BlueSCSI has the file and checked it. It is installed when the BlueSCSI "
                         "next starts.\n\nRestart the BlueSCSI now? Its drives and network go away for about "
                         "half a minute.\n\nChoose No if Windows runs from a BlueSCSI drive or a file on one is "
                         "open: shut down, switch the PC off and on, and it is installed then.",
                         "Update BlueSCSI", MB_YESNO | MB_TOPMOST | MB_ICONQUESTION | MB_DEFBUTTON2 ) == IDYES )
            start( JOB_RESTART );
    } else if( done == JOB_RESTART ) {
        i = upd_ok && !lstrcmpA( upd_now, upd_new );
        wsprintfA( text, i ? "Updated. The BlueSCSI now runs\n    %s"
                   : upd_ok ? "The BlueSCSI is back but still runs\n    %s"
                   : "The BlueSCSI has not answered yet. If it stays away, switch the PC off and on.", upd_now );
        MessageBoxA( NULL, text, "Update BlueSCSI", MB_OK | MB_TOPMOST | (i ? MB_ICONINFORMATION : MB_ICONWARNING) );
    }
}

static void show_menu( void )
{
    HMENU m = CreatePopupMenu();
    POINT p;
    char  line[96];
    int   i, cmd;

    if( !found ) {
        AppendMenuA( m, MF_STRING | MF_GRAYED, 0, "DaynaPORT not found" );
    } else {
        if( paused ) lstrcpyA( line, "Network paused" );
        else if( wired ) lstrcpyA( line, "Connected: wired Ethernet" );
        else if( linked ) wsprintfA( line, "Connected: %.40s (%d dBm, ch %u)", cur.ssid, cur.rssi, cur.channel );
        else if( link_off & FLAG_WIFI_OFF ) lstrcpyA( line, "Not connected: Wi-Fi off" );
        else if( cur.flags & FLAG_REFUSED ) wsprintfA( line, "Not connected: key for %.40s refused", cur.ssid );
        else lstrcpyA( line, "Not connected" );
        AppendMenuA( m, MF_STRING | MF_GRAYED, 0, line );
        if( pend_ssid[0] ) {
            wsprintfA( line, "Joining %.40s: checking the key...", pend_ssid );
            AppendMenuA( m, MF_STRING | MF_GRAYED, 0, line );
        }
        AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        AppendMenuA( m, MF_STRING, ID_PAUSE, paused ? "&Resume network" : "&Pause network" );
        /* only what is there: the wired switch needs an adapter, on the dock or alone */
        if( link_off & FLAG_WIRED_HERE )
            AppendMenuA( m, MF_STRING | (link_off & FLAG_WIRED_OFF ? 0 : MF_CHECKED) | (busy ? MF_GRAYED : 0),
                         ID_WIRED, "&Wired network" );
        AppendMenuA( m, MF_STRING | (link_off & FLAG_WIFI_OFF ? 0 : MF_CHECKED) | (busy ? MF_GRAYED : 0),
                     ID_WIFI, "Wi-&Fi" );
        AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        if( !(link_off & FLAG_WIFI_OFF) ) {     /* nothing to scan or join with the radio off */
            if( nnets ) {
                DWORD age = (GetTickCount() - scan_tick) / 60000;
                if( age ) wsprintfA( line, "Seen %lu min ago:", age ); else lstrcpyA( line, "Seen just now:" );
                AppendMenuA( m, MF_STRING | MF_GRAYED, 0, line );
            }
            for( i = 0; i < nnets; i++ )        /* drawn by WM_DRAWITEM, with the dot */
                AppendMenuA( m, MF_OWNERDRAW | (paused ? MF_GRAYED : 0), ID_NET + i, (LPCSTR)(INT_PTR)i );
            if( scanned && !nnets ) AppendMenuA( m, MF_STRING | MF_GRAYED, 0, "No networks found" );
            AppendMenuA( m, MF_STRING | (busy || paused ? MF_GRAYED : 0), ID_SCAN,
                         busy ? "Working..." : "&Scan for networks" );
        }
    }
    if( found ) {
        AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        sound_menu( m );
        bt_menu( m );
        card_menu( m );
    }
    if( found ) {
        if( upd_pct >= 0 ) wsprintfA( line, "Updating BlueSCSI: %d%% sent", upd_pct );
        AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        if( dock_port ) AppendMenuA( m, MF_STRING | (busy || upd_asking ? MF_GRAYED : 0), ID_DOCKRESET, "Reset USB &dock" );
        AppendMenuA( m, MF_STRING | (busy || upd_asking ? MF_GRAYED : 0), ID_UPDATE, upd_pct >= 0 ? line : "&Update BlueSCSI..." );
    }
    if( last_error[0] ) AppendMenuA( m, MF_STRING | MF_GRAYED, 0, last_error );

    GetCursorPos( &p );
    SetForegroundWindow( wnd );
    cmd = TrackPopupMenu( m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, wnd, NULL );
    PostMessageA( wnd, WM_NULL, 0, 0 );
    DestroyMenu( m );

    if( sound_choice( cmd ) ) {
        return;
    } else if( cmd == ID_PAUSE ) {
        start( paused ? JOB_RESUME : JOB_PAUSE );
    } else if( (cmd == ID_WIRED || cmd == ID_WIFI) && !busy ) {
        int now_off = link_off & (cmd == ID_WIRED ? FLAG_WIRED_OFF : FLAG_WIFI_OFF);
        wsprintfA( switch_req, "%s=%d", cmd == ID_WIRED ? "Wired" : "WiFi", now_off ? 1 : 0 );
        start( JOB_SWITCH );
    } else if( cmd >= ID_EJECT && cmd < ID_EJECT + 2 * UD_SLOTS && !busy ) {
        eject = cmd - ID_EJECT;
        start( JOB_EJECT );
    } else if( cmd == ID_DOCKRESET && !busy ) {
        lstrcpyA( switch_req, "DockReset=1" );
        start( JOB_SWITCH );
    } else if( cmd == ID_UPDATE ) {
        start( JOB_VERSION );       /* the rest follows in update_step() */
    } else if( cmd == ID_SCAN ) {
        start( JOB_SCAN );
    } else if( cmd >= ID_NET && cmd < ID_NET + nnets && !busy ) {
        NET *n = &nets[cmd - ID_NET];
        char note[96];

        int again = linked && !lstrcmpA( n->ssid, cur.ssid );

        /* a new key for the network in use: a wrong one is refused and the working one kept */
        wsprintfA( note, "Connected to %.40s. Enter a new key for it?", n->ssid );
        if( again && (!(n->flags & FLAG_AUTH)
                      || MessageBoxA( NULL, note, "DaynaPORT", MB_YESNO | MB_TOPMOST | MB_ICONQUESTION ) != IDYES) )
            return;
        key_buf[0] = 0;
        if( (n->flags & FLAG_AUTH) && !ask_key( n->ssid, again ) ) {
            memset( key_buf, 0, sizeof( key_buf ) );
            return;
        }
        start_join( n->ssid );
    }
}

/* A network's menu line: name, signal, secured, and what our last join to it found */
static void net_line( const NET *n, char *line )
{
    int on = linked && !lstrcmpA( n->ssid, cur.ssid );
    wsprintfA( line, "%.40s  %d dBm%s%s", n->ssid, n->rssi, n->flags & FLAG_AUTH ? "  (secured)" : "",
               on ? "  - connected" : n->mark == MARK_REFUSED || (!linked && (cur.flags & FLAG_REFUSED)
               && !lstrcmpA( n->ssid, cur.ssid )) ? "  - key refused" : n->mark == MARK_FAILED ? "  - could not join" : "" );
}

static COLORREF net_dot( const NET *n )
{
    if( linked && !lstrcmpA( n->ssid, cur.ssid ) ) return( RGB( 0, 160, 0 ) );
    if( n->mark == MARK_REFUSED || (!linked && (cur.flags & FLAG_REFUSED) && !lstrcmpA( n->ssid, cur.ssid )) )
        return( RGB( 255, 160, 0 ) );
    if( n->mark == MARK_FAILED ) return( RGB( 200, 0, 0 ) );
    return( CLR_INVALID );
}

static HFONT menu_font( void )
{
    static HFONT f;
    if( !f ) {
        NONCLIENTMETRICSA nc;
        memset( &nc, 0, sizeof( nc ) );
        nc.cbSize = sizeof( nc );
        f = SystemParametersInfoA( SPI_GETNONCLIENTMETRICS, sizeof( nc ), &nc, 0 )
            ? CreateFontIndirectA( &nc.lfMenuFont ) : (HFONT)GetStockObject( DEFAULT_GUI_FONT );
    }
    return( f );
}

static LRESULT CALLBACK wnd_proc( HWND h, UINT m, WPARAM w, LPARAM l )
{
    switch( m ) {
    case WM_MEASUREITEM:
    {
        MEASUREITEMSTRUCT *mi = (MEASUREITEMSTRUCT *)l;
        char  line[128];
        SIZE  sz;
        HDC   dc = GetDC( h );
        HFONT old = SelectObject( dc, menu_font() );

        if( mi->CtlType != ODT_MENU || mi->itemData >= (DWORD)nnets ) break;
        net_line( &nets[mi->itemData], line );
        GetTextExtentPoint32A( dc, line, lstrlenA( line ), &sz );
        SelectObject( dc, old );
        ReleaseDC( h, dc );
        mi->itemWidth = sz.cx + 24;
        mi->itemHeight = sz.cy + 4 > GetSystemMetrics( SM_CYMENU ) ? sz.cy + 4 : GetSystemMetrics( SM_CYMENU );
        return( TRUE );
    }
    case WM_DRAWITEM:
    {
        DRAWITEMSTRUCT *di = (DRAWITEMSTRUCT *)l;
        const NET *n;
        char  line[128];
        RECT  r;
        int   sel, gray, cy;
        COLORREF dot;
        HFONT old;

        if( di->CtlType != ODT_MENU || di->itemData >= (DWORD)nnets ) break;
        n = &nets[di->itemData];
        sel = (di->itemState & ODS_SELECTED) != 0;
        gray = (di->itemState & ODS_GRAYED) != 0;
        FillRect( di->hDC, &di->rcItem, GetSysColorBrush( sel ? COLOR_HIGHLIGHT : COLOR_MENU ) );
        dot = net_dot( n );
        cy = (di->rcItem.top + di->rcItem.bottom) / 2;
        if( dot != CLR_INVALID ) {
            HBRUSH b = CreateSolidBrush( dot ), ob = SelectObject( di->hDC, b );
            HPEN   op = SelectObject( di->hDC, GetStockObject( BLACK_PEN ) );
            Ellipse( di->hDC, di->rcItem.left + 5, cy - 4, di->rcItem.left + 14, cy + 5 );
            SelectObject( di->hDC, op );
            SelectObject( di->hDC, ob );
            DeleteObject( b );
        }
        net_line( n, line );
        old = SelectObject( di->hDC, menu_font() );
        SetBkMode( di->hDC, TRANSPARENT );
        SetTextColor( di->hDC, GetSysColor( gray ? COLOR_GRAYTEXT : sel ? COLOR_HIGHLIGHTTEXT : COLOR_MENUTEXT ) );
        r = di->rcItem;
        r.left += 20;
        DrawTextA( di->hDC, line, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX );
        SelectObject( di->hDC, old );
        return( TRUE );
    }
    case WM_TRAY:
        if( l == WM_RBUTTONUP || l == WM_LBUTTONUP ) show_menu();
        return( 0 );
    case WM_DONE:
    {
        static const char *const said[] = { "Connected to %.40s. Its key is saved on the BlueSCSI.",
                                            "Key refused by %.40s. The saved network is kept.",
                                            "%.40s not found, taken off the list. The saved network is kept.",
                                            "Could not join %.40s. The saved network is kept." };
        char note[128];
        int  r = cur.state >> 4, bad = 1, i, k;

        note[0] = 0;
        if( pend_ssid[0] && r >= JOIN_OK && r <= JOIN_FAIL ) {
            if( r == JOIN_OK ) bad = 0;
            wsprintfA( note, said[r - JOIN_OK], pend_ssid );
            for( i = 0; i < nnets; i++ ) {
                if( lstrcmpA( nets[i].ssid, pend_ssid ) ) continue;
                if( r == JOIN_NONET ) {             /* gone: off the list */
                    for( k = i + 1; k < nnets; k++ ) nets[k - 1] = nets[k];
                    nnets--;
                } else nets[i].mark = r == JOIN_BADAUTH ? MARK_REFUSED : r == JOIN_FAIL ? MARK_FAILED : MARK_NONE;
                break;
            }
            memset( pend_ssid, 0, sizeof( pend_ssid ) );
        } else if( w == JOB_PAUSE || w == JOB_RESUME ) {
            bad = (w == JOB_PAUSE) != paused;
            if( w == JOB_PAUSE ) lstrcpyA( note, paused ? "Network paused" : "The network did not pause" );
            else if( paused ) lstrcpyA( note, "The network did not resume" );
            else if( wired ) lstrcpyA( note, "Network resumed, on wired Ethernet" );
            else if( linked ) wsprintfA( note, "Network resumed, connected to %.40s", cur.ssid );
            else lstrcpyA( note, "Network resumed, no network yet" );
        }
        if( w == JOB_EJECT ) {
            if( eject_error ) wsprintfA( note, "%c: is in use. Close its files and windows, then try again.", cards[eject].letter );
        }
        if( pend_ssid[0] && GetTickCount() - pend_tick > 90000 ) {
            wsprintfA( note, "No answer about %.40s", pend_ssid );
            memset( pend_ssid, 0, sizeof( pend_ssid ) );
        }
        /* A join's outcome arrives as a state change; firmware that does not report changes is
         * asked every 5 s. Either way one timer ends a join that never answers. */
        if( pend_ssid[0] )
            SetTimer( wnd, 2, state_event && fw_events ? 90500 - (GetTickCount() - pend_tick) : 5000, NULL );
        update_tray();
        if( note[0] ) MessageBoxA( NULL, note, "DaynaPORT", MB_OK | MB_TOPMOST
                                   | (bad ? MB_ICONWARNING : MB_ICONINFORMATION) );
        /* The saved key stopped working (changed at the access point): ask once for the new one */
        if( !(cur.flags & FLAG_REFUSED) ) refused_asked = 0;
        else if( !refused_asked && !pend_ssid[0] && !busy && cur.ssid[0] ) {
            refused_asked = 1;
            wsprintfA( note, "The key for %.40s is no longer accepted. Enter the new one?", cur.ssid );
            key_buf[0] = 0;
            if( MessageBoxA( NULL, note, "DaynaPORT", MB_YESNO | MB_TOPMOST | MB_ICONWARNING ) == IDYES
                && ask_key( cur.ssid, 1 ) )
                start_join( cur.ssid );
            memset( key_buf, 0, sizeof( key_buf ) );
        }
        bt_outcome();
        if( w == JOB_VERSION || w == JOB_SEND || w == JOB_RESTART ) {
            upd_asking = 1;
            update_step( w );
            upd_asking = 0;
        }
        return( 0 );
    }
    case WM_TIMER:
        if( w == 1 && state_event && fw_events ) {
            KillTimer( wnd, 1 );            /* changes arrive as events: no polling */
            return( 0 );
        }
        if( w == 2 ) KillTimer( wnd, 2 );
        if( !paused ) start( JOB_INFO );    /* no bus traffic of ours while paused */
        return( 0 );
    case WM_DESTROY:
    {
        int i;

        /* only the tray can resume a paused network, so never leave it paused behind */
        if( paused && !busy ) do_pause( 0 );
        for( i = 0; i < UD_SLOTS; i++ ) if( cards[i].letter ) letter_off( &cards[i], 0 );
        if( state_event ) {
            DWORD none = 0, got;
            DeviceIoControl( ios, IOCTL_STATE_EV, &none, 4, NULL, 0, &got, NULL );
        }
        Shell_NotifyIconA( NIM_DELETE, &nid );
        PostQuitMessage( 0 );
        return( 0 );
    }
    }
    return( DefWindowProcA( h, m, w, l ) );
}

/* The first device whose INQUIRY vendor is "Dayna"; notes another LU of its ID in dcb_alt. */
static DWORD find_dayna( void )
{
    static BYTE list[HDR * 32];
    DWORD got = 0, i, d = 0;

    if( !DeviceIoControl( ios, IOCTL_LIST, NULL, 0, list, sizeof( list ), &got, NULL ) ) return( 0 );
    for( i = 0; i + HDR <= got; i += HDR ) {
        if( list[i + 8] == 'D' && list[i + 9] == 'a' && list[i + 10] == 'y' && list[i + 11] == 'n'
            && list[i + 12] == 'a' ) break;
    }
    if( i + HDR > got ) return( 0 );
    for( ; d + HDR <= got && !dcb_alt; d += HDR )
        if( list[d + 5] == list[i + 5] && list[d + 6] != list[i + 6] ) dcb_alt = *(DWORD *)&list[d];
    return( *(DWORD *)&list[i] );
}

void entry( void )
{
    WNDCLASSA c;
    MSG       msg;
    DWORD     tid;

    /* No Exit item, so starting it again (Start menu, Run) opens the running copy's menu */
    CreateMutexA( NULL, TRUE, "DNTRAY" );
    if( GetLastError() == ERROR_ALREADY_EXISTS ) {
        HWND other = FindWindowA( "DNTRAY", NULL );
        if( other ) PostMessageA( other, WM_TRAY, 0, WM_LBUTTONUP );
        ExitProcess( 0 );
    }

    memset( &c, 0, sizeof( c ) );
    c.lpfnWndProc = wnd_proc;
    c.hInstance = GetModuleHandleA( NULL );
    c.lpszClassName = "DNTRAY";
    RegisterClassA( &c );
    c.lpfnWndProc = key_proc;
    c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    c.lpszClassName = "DNTRAYKEY";
    RegisterClassA( &c );
    wnd = CreateWindowExA( 0, "DNTRAY", "DNTRAY", 0, 0, 0, 0, 0, NULL, NULL, c.hInstance, NULL );
    RegDeleteKeyA( HKEY_CURRENT_USER, KEYS_PATH );

    memset( &nid, 0, sizeof( nid ) );
    nid.cbSize = sizeof( nid );
    nid.hWnd = wnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAY;
    nid.hIcon = icons[0][0][0] = make_icon( 0, 0, 0 );
    lstrcpyA( nid.szTip, "DaynaPORT" );
    Shell_NotifyIconA( NIM_ADD, &nid );

    ios = CreateFileA( "\\\\.\\DAYNAIOS", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    net = CreateFileA( "\\\\.\\DAYNANET", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    dcb = ios == INVALID_HANDLE_VALUE ? 0 : find_dayna();
    found = dcb != 0;

    job_event = CreateEventA( NULL, FALSE, FALSE, NULL );
    if( found ) {
        /* KERNEL32 exports OpenVxDHandle by name only on Windows 95 */
        typedef DWORD (WINAPI *OPENVXD)( HANDLE );
        OPENVXD open_vxd = (OPENVXD)GetProcAddress( GetModuleHandleA( "KERNEL32" ), "OpenVxDHandle" );
        DWORD r0 = 0, got;

        state_event = CreateEventA( NULL, FALSE, FALSE, NULL );
        if( state_event && open_vxd ) r0 = open_vxd( state_event );
        if( !r0 || !DeviceIoControl( ios, IOCTL_STATE_EV, &r0, 4, NULL, 0, &got, NULL ) ) {
            if( state_event ) CloseHandle( state_event );
            state_event = NULL;
        }
    }
    CreateThread( NULL, 0, worker, NULL, 0, &tid );
    if( found ) {
        start( JOB_INFO );
        SetTimer( wnd, 1, REFRESH_MS, NULL );
    } else {
        update_tray();
    }

    while( GetMessageA( &msg, NULL, 0, 0 ) ) {
        TranslateMessage( &msg );
        DispatchMessageA( &msg );
    }
    ExitProcess( 0 );
}
