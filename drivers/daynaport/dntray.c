/* DNTRAY: tray icon for the DaynaPORT (#50). Shows the Wi-Fi network and signal, pauses and
 * resumes the network, scans for networks and joins one. The icon also shows the BlueSCSI's USB
 * dock (a dot: green with every device it has up, amber if one failed to come up) and turns blue
 * while the Bluetooth headset plays. Every bus command costs the 5160, so the tray reads the state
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
 * No C runtime: Windows 95 has no MSVCRT.DLL. */

#define _WIN32_IE 0x0300
#include <windows.h>
#include <shellapi.h>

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
#define DOCK_STATUS     0x40    /* 1Ch 40h: the dock's devices (firmware usb_dock.cpp dock_status) */
#define DOCK_LEN        64

#define WM_TRAY         (WM_APP + 1)
#define WM_DONE         (WM_APP + 2)
#define ID_PAUSE        100
#define ID_SCAN         101
#define ID_NET          200
#define REFRESH_MS      30000

enum { JOB_NONE, JOB_INFO, JOB_SCAN, JOB_JOIN, JOB_PAUSE, JOB_RESUME };

typedef struct {
    char ssid[65];
    signed char rssi;
    BYTE channel, flags, state;
} NET;

/* Outcome of our last join, high nibble of the info reply's last byte (our firmware; 0 = older) */
enum { JOIN_NONE, JOIN_PENDING, JOIN_OK, JOIN_BADAUTH, JOIN_NONET, JOIN_FAIL };

static HANDLE   ios = INVALID_HANDLE_VALUE, net = INVALID_HANDLE_VALUE, job_event, state_event;
static DWORD    dcb;
static HWND     wnd;
static NOTIFYICONDATAA nid;
static HICON    icons[7][2][3];     /* network picture (0-4 bars by signal, 5 paused, 6 wired),
                                       headset playing, dock dot (none, green, amber); made when first shown */

/* Shared with the worker: the UI writes job and the join request only while busy is 0. */
static volatile LONG busy;
static volatile int  job;
static char     join_ssid[64], join_key[64];

/* Written by the worker, read by the UI after WM_DONE. */
static NET      cur;
static int      linked, wired, paused, found = 1, scanned;
/* From the dock status: devices up and attached (bit 0 serial, 1 printer, 2 sound), headset playing.
 * Attached is reported by firmware 0064 on; older firmware reports none, and up counts as attached. */
static int      dock_up, dock_att, headset, fw_events;
static NET      nets[MAX_NETS];
static int      nnets;
static char     last_error[96];

static BYTE     ibuf[HDR + 1024], obuf[HDR + 1024];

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

static void get_entry( NET *n, const BYTE *e )
{
    memcpy( n->ssid, e, 64 );
    n->ssid[64] = 0;
    n->rssi = (signed char)e[70];
    n->channel = e[71];
    n->flags = e[72];
    n->state = e[73];
}

static void do_info( void )
{
    DWORD st[17], got = 0;

    if( net != INVALID_HANDLE_VALUE
        && DeviceIoControl( net, NET_STATUS, NULL, 0, st, sizeof( st ), &got, NULL ) && got >= 68 )
        paused = st[16] != 0;
    linked = wifi( WIFI_INFO, 1, 2 + ENTRY, NULL ) >= 2 + ENTRY;
    cur.state = 0;
    cur.flags = 0;
    if( linked ) get_entry( &cur, &obuf[HDR + 2] );
    wired = linked && (cur.flags & FLAG_WIRED);
    if( !linked || wired || !cur.ssid[0] ) linked = 0;
    {
        BYTE cdb[6] = { WIFI_CMD, DOCK_STATUS, 0, 0, DOCK_LEN, 0 };
        const BYTE *b = &obuf[HDR];

        dock_up = dock_att = headset = 0;
        if( exec( cdb, 1, DOCK_LEN, NULL ) >= 55 ) {
            dock_up = (b[0] & 3) | ((b[54] & 1) << 2);
            dock_att = ((b[0] >> 2) & 3) | ((b[54] & 0x10) >> 2) | dock_up;
            headset = (b[54] & 8) != 0;
            fw_events = b[55] & 1;
        }
    }
}

static void do_scan( void )
{
    int i, n;

    nnets = 0;
    scanned = 1;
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
 * (level 5); an Ethernet socket for the wired link (level 6). Blue while the headset plays; a 3x3
 * dock dot top-left, the one corner no network picture uses. */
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
    ink = blue ? RGB( 0, 0, 255 ) : RGB( 0, 0, 0 );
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
    int  blue = headset && !paused, dot = paused ? 0 : dock_dot(), i, n;
    char extra[40];

    if( !icons[level][blue][dot] ) icons[level][blue][dot] = make_icon( level, blue, dot );
    nid.hIcon = icons[level][blue][dot];
    if( !found ) wsprintfA( nid.szTip, "DaynaPORT not found" );
    else if( paused ) wsprintfA( nid.szTip, "DaynaPORT: paused" );
    else if( wired ) wsprintfA( nid.szTip, "DaynaPORT: wired Ethernet" );
    else if( linked ) wsprintfA( nid.szTip, "DaynaPORT: %.40s, %d dBm", cur.ssid, cur.rssi );
    else wsprintfA( nid.szTip, "DaynaPORT: no network" );
    /* The tip holds 63 characters: the dock's devices that are down, else just "dock" */
    extra[0] = 0;
    if( dot == 2 ) {
        lstrcpyA( extra, ", dock: no" );
        for( i = n = 0; i < 3; i++ )
            if( (dock_att & ~dock_up) & (1 << i) ) {
                lstrcatA( extra, n++ ? "/" : " " );
                lstrcatA( extra, dev[i] );
            }
    } else if( dot == 1 ) lstrcpyA( extra, ", dock" );
    if( blue ) lstrcatA( extra, ", headset" );
    if( lstrlenA( nid.szTip ) + lstrlenA( extra ) < (int)sizeof( nid.szTip ) ) lstrcatA( nid.szTip, extra );
    /* started before the taskbar existed, or Explorer restarted: the icon is not there to modify */
    if( !Shell_NotifyIconA( NIM_MODIFY, &nid ) ) Shell_NotifyIconA( NIM_ADD, &nid );
}

/* Keys of networks that connected, one value per SSID. Windows 95 has no protected store, so
 * they are as readable as the WiFiPassword line in bluescsi.ini. */
#define KEYS_PATH "Software\\DaynaPORT+\\Networks"

static void load_key( const char *ssid, char *key, DWORD size )
{
    HKEY k;

    key[0] = 0;
    if( RegOpenKeyExA( HKEY_CURRENT_USER, KEYS_PATH, 0, KEY_READ, &k ) != ERROR_SUCCESS ) return;
    if( RegQueryValueExA( k, ssid, NULL, NULL, (BYTE *)key, &size ) != ERROR_SUCCESS ) key[0] = 0;
    RegCloseKey( k );
}

static void save_key( const char *ssid, const char *key )
{
    HKEY  k;
    DWORD disp;

    if( RegCreateKeyExA( HKEY_CURRENT_USER, KEYS_PATH, 0, NULL, 0, KEY_WRITE, NULL, &k, &disp )
        != ERROR_SUCCESS ) return;
    RegSetValueExA( k, ssid, 0, REG_SZ, (const BYTE *)key, lstrlenA( key ) + 1 );
    RegCloseKey( k );
}

/* A join waiting to be confirmed: its key is saved only once that network is the one linked,
 * so a mistyped key is never remembered. */
static char pend_ssid[64], pend_key[64];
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

static int ask_key( const char *ssid )
{
    HWND  h, e;
    MSG   msg;
    char  title[96];
    HFONT f = (HFONT)GetStockObject( DEFAULT_GUI_FONT );

    wsprintfA( title, "Key for %.60s", ssid );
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
        else lstrcpyA( line, "Not connected" );
        AppendMenuA( m, MF_STRING | MF_GRAYED, 0, line );
        AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        AppendMenuA( m, MF_STRING, ID_PAUSE, paused ? "&Resume network" : "&Pause network" );
        AppendMenuA( m, MF_SEPARATOR, 0, NULL );
        for( i = 0; i < nnets; i++ ) {
            wsprintfA( line, "%.40s  %d dBm%s", nets[i].ssid, nets[i].rssi, nets[i].flags & FLAG_AUTH ? "  (secured)" : "" );
            AppendMenuA( m, MF_STRING | (linked && !lstrcmpA( nets[i].ssid, cur.ssid ) ? MF_CHECKED : 0)
                         | (paused ? MF_GRAYED : 0), ID_NET + i, line );
        }
        if( scanned && !nnets ) AppendMenuA( m, MF_STRING | MF_GRAYED, 0, "No networks found" );
        AppendMenuA( m, MF_STRING | (busy || paused ? MF_GRAYED : 0), ID_SCAN,
                     busy ? "Working..." : "&Scan for networks" );
    }
    if( last_error[0] ) AppendMenuA( m, MF_STRING | MF_GRAYED, 0, last_error );

    GetCursorPos( &p );
    SetForegroundWindow( wnd );
    cmd = TrackPopupMenu( m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, wnd, NULL );
    PostMessageA( wnd, WM_NULL, 0, 0 );
    DestroyMenu( m );

    if( cmd == ID_PAUSE ) {
        start( paused ? JOB_RESUME : JOB_PAUSE );
    } else if( cmd == ID_SCAN ) {
        start( JOB_SCAN );
    } else if( cmd >= ID_NET && cmd < ID_NET + nnets && !busy ) {
        NET *n = &nets[cmd - ID_NET];
        char note[96];

        if( linked && !lstrcmpA( n->ssid, cur.ssid ) ) {
            /* rejoining would drop a working link to ask for a key we may not hold */
            wsprintfA( note, "Already connected to %.40s", n->ssid );
            MessageBoxA( NULL, note, "DaynaPORT", MB_OK | MB_TOPMOST | MB_ICONINFORMATION );
            return;
        }
        key_buf[0] = 0;
        if( n->flags & FLAG_AUTH ) {
            load_key( n->ssid, key_buf, sizeof( key_buf ) );
            if( !ask_key( n->ssid ) ) {
                memset( key_buf, 0, sizeof( key_buf ) );
                return;
            }
        }
        memset( join_ssid, 0, sizeof( join_ssid ) );
        memset( join_key, 0, sizeof( join_key ) );
        lstrcpynA( join_ssid, n->ssid, sizeof( join_ssid ) );
        lstrcpynA( join_key, key_buf, sizeof( join_key ) );
        lstrcpynA( pend_ssid, n->ssid, sizeof( pend_ssid ) );
        lstrcpynA( pend_key, key_buf, sizeof( pend_key ) );
        pend_tick = GetTickCount();
        memset( key_buf, 0, sizeof( key_buf ) );
        start( JOB_JOIN );
    }
}

static LRESULT CALLBACK wnd_proc( HWND h, UINT m, WPARAM w, LPARAM l )
{
    switch( m ) {
    case WM_TRAY:
        if( l == WM_RBUTTONUP || l == WM_LBUTTONUP ) show_menu();
        return( 0 );
    case WM_DONE:
    {
        static const char *const said[] = { "Connected to %.40s", "Key refused by %.40s",
                                            "%.40s not found", "Could not join %.40s" };
        char note[96];
        int  r = cur.state >> 4, bad = 1;

        note[0] = 0;
        if( pend_ssid[0] && r >= JOIN_OK && r <= JOIN_FAIL ) {
            if( r == JOIN_OK ) {
                bad = 0;
                if( pend_key[0] ) save_key( pend_ssid, pend_key );
            }
            wsprintfA( note, said[r - JOIN_OK], pend_ssid );
            memset( pend_ssid, 0, sizeof( pend_ssid ) );
            memset( pend_key, 0, sizeof( pend_key ) );
        } else if( w == JOB_PAUSE || w == JOB_RESUME ) {
            bad = (w == JOB_PAUSE) != paused;
            if( w == JOB_PAUSE ) lstrcpyA( note, paused ? "Network paused" : "The network did not pause" );
            else if( paused ) lstrcpyA( note, "The network did not resume" );
            else if( wired ) lstrcpyA( note, "Network resumed, on wired Ethernet" );
            else if( linked ) wsprintfA( note, "Network resumed, connected to %.40s", cur.ssid );
            else lstrcpyA( note, "Network resumed, no network yet" );
        }
        /* While a join is unsettled, look every 5 s so its outcome is reported promptly */
        if( pend_ssid[0] && GetTickCount() - pend_tick > 90000 ) {
            wsprintfA( note, "No answer about %.40s", pend_ssid );
            memset( pend_ssid, 0, sizeof( pend_ssid ) );
            memset( pend_key, 0, sizeof( pend_key ) );
        }
        if( pend_ssid[0] ) SetTimer( wnd, 2, 5000, NULL );
        update_tray();
        if( note[0] ) MessageBoxA( NULL, note, "DaynaPORT", MB_OK | MB_TOPMOST
                                   | (bad ? MB_ICONWARNING : MB_ICONINFORMATION) );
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
        /* only the tray can resume a paused network, so never leave it paused behind */
        if( paused && !busy ) do_pause( 0 );
        if( state_event ) {
            DWORD none = 0, got;
            DeviceIoControl( ios, IOCTL_STATE_EV, &none, 4, NULL, 0, &got, NULL );
        }
        Shell_NotifyIconA( NIM_DELETE, &nid );
        PostQuitMessage( 0 );
        return( 0 );
    }
    return( DefWindowProcA( h, m, w, l ) );
}

/* The first device whose INQUIRY vendor is "Dayna". */
static DWORD find_dayna( void )
{
    static BYTE list[HDR * 32];
    DWORD got = 0, i;

    if( !DeviceIoControl( ios, IOCTL_LIST, NULL, 0, list, sizeof( list ), &got, NULL ) ) return( 0 );
    for( i = 0; i + HDR <= got; i += HDR ) {
        if( list[i + 8] == 'D' && list[i + 9] == 'a' && list[i + 10] == 'y' && list[i + 11] == 'n'
            && list[i + 12] == 'a' ) return( *(DWORD *)&list[i] );
    }
    return( 0 );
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
