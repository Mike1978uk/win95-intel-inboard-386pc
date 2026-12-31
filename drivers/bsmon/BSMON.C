/* BSMON: Windows 95 port monitor for two print ports on the BlueSCSI.
 *   BLUESCSI:  each job is collected in a temporary file and sent to the BlueSCSI's SD card as
 *              PRINT.PCL with the Toolbox SEND_FILE commands (D3h-D5h, as TBGET -put); the card's
 *              firmware (0032) converts it and prints it over IPP. The file it leaves behind,
 *              PRINTED.PWG or FAILED.*, says how that went.
 *   DOCK:      the job streams to the printer on the USB dock's parallel port: vendor command
 *              1Ch 46h to the DaynaPORT LUN queues it on the BlueSCSI (firmware 0041), which
 *              feeds the printer; 1Ch 40h reports the room left. Any printer driver.
 *
 * Win95 loads port monitors into SPOOL32.EXE and calls only InitializeMonitorEx by name;
 * every other entry point is reached through the MONITOR table (DDK WINSPLP.H). The
 * table's layout below must match WINSPLP.H exactly: Open Watcom has no WINSPLP.H.
 *
 * Settings, under the registry key the spooler passes to InitializeMonitorEx:
 *   Adapter (DWORD, default 1)  ASPI host adapter of the T130B
 *   Target  (DWORD, default 5)  SCSI ID of the BlueSCSI
 *   DockLun (DWORD, default 1)  LUN of its DaynaPORT, which carries the dock commands
 * Log: C:\BSMON.TXT.
 *
 * Build (Open Watcom, static C library: Windows 95 has no MSVCRT.DLL):
 *   wcc386 -bt=nt -bd -os -s BSMON.C
 *   wlink @BSMON.LNK */
#include <windows.h>
#include <winspool.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define PORT_NAME   "BLUESCSI:"
#define DOCK_NAME   "DOCK:"
#define DOCK_BLOCK  512         /* most print data in one 1Ch 46h */
#define DOCK_WAIT   20000       /* ms with no room before the user is asked about the printer */
#define MON_NAME    "BlueSCSI Port"
#define CARD_FILE   "PRINT.PCL"
#define RESULT_WAIT 300000      /* ms for the BlueSCSI to convert and send a job; about a page a minute */
#define RESULT_LOOK 3000        /* ms between looks: each lists the SD card */

typedef struct _MONITOR {
    BOOL (WINAPI *pfnEnumPorts)( LPSTR, DWORD, LPBYTE, DWORD, LPDWORD, LPDWORD );
    BOOL (WINAPI *pfnOpenPort)( LPSTR, PHANDLE );
    BOOL (WINAPI *pfnOpenPortEx)( LPSTR, LPSTR, PHANDLE, struct _MONITOR * );
    BOOL (WINAPI *pfnStartDocPort)( HANDLE, LPSTR, DWORD, DWORD, LPBYTE );
    BOOL (WINAPI *pfnWritePort)( HANDLE, LPBYTE, DWORD, LPDWORD );
    BOOL (WINAPI *pfnReadPort)( HANDLE, LPBYTE, DWORD, LPDWORD );
    BOOL (WINAPI *pfnEndDocPort)( HANDLE );
    BOOL (WINAPI *pfnClosePort)( HANDLE );
    BOOL (WINAPI *pfnAddPort)( LPSTR, HWND, LPSTR );
    BOOL (WINAPI *pfnConfigurePort)( LPSTR, HWND, LPSTR );
    BOOL (WINAPI *pfnDeletePort)( LPSTR, HWND, LPSTR );
    BOOL (WINAPI *pfnGetPrinterDataFromPort)( HANDLE, DWORD, LPSTR, LPSTR, DWORD, LPSTR, DWORD, LPDWORD );
    BOOL (WINAPI *pfnSetPortTimeOuts)( HANDLE, LPCOMMTIMEOUTS, DWORD );
} MONITOR, *LPMONITOR;

#pragma pack(1)
typedef struct {
    BYTE  Cmd, Status, HaId, Flags;
    DWORD HdrRsvd;
    BYTE  Target, Lun;
    WORD  Rsvd1;
    DWORD BufLen;
    BYTE  *BufPointer;
    BYTE  SenseLen, CDBLen, HaStat, TargStat;
    void  *PostProc;
    BYTE  Rsvd2[20];
    BYTE  CDB[16];
    BYTE  Sense[18];
} SRB_EXEC;
#pragma pack()

typedef DWORD (__cdecl *ASPI_SEND)( void * );

typedef struct {
    BOOL    dock;       /* DOCK: rather than BLUESCSI: */
    BOOL    active;     /* DOCK: between StartDocPort and EndDocPort */
    BOOL    dropped;    /* DOCK: the user has been told, the rest of the job is thrown away */
    HANDLE  file;       /* the job being collected, INVALID_HANDLE_VALUE between jobs */
    char    path[MAX_PATH];
    DWORD   job;
    DWORD   bytes;
} PORT;

static CRITICAL_SECTION lock;      /* one ASPI conversation and one log writer at a time */
static ASPI_SEND        send_srb;
static int              adapter = 1;
static int              target = 5;
static int              dock_lun = 1;

static void say( const char *fmt, ... )
{
    char        line[256];
    va_list     ap;
    HANDLE      h;
    DWORD       n;
    SYSTEMTIME  t;

    GetLocalTime( &t );
    n = sprintf( line, "%02u:%02u:%02u ", t.wHour, t.wMinute, t.wSecond );
    va_start( ap, fmt );
    n += _vsnprintf( line + n, sizeof( line ) - n - 2, fmt, ap );
    va_end( ap );
    strcpy( line + n, "\r\n" );
    h = CreateFile( "C:\\BSMON.TXT", GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, NULL );
    if( h != INVALID_HANDLE_VALUE ) {
        SetFilePointer( h, 0, NULL, FILE_END );
        WriteFile( h, line, n + 2, &n, NULL );
        CloseHandle( h );
    }
}

/* What Windows works on. Its ASPI layer (APIX.VXD) keeps a pointer inside the SRB until the
 * command completes and blue-screens if the SRB is gone or reused by then, so neither the SRB nor
 * the data may be a caller's: both stay here, untouched, until Status changes. */
static SRB_EXEC live;
static BYTE     live_data[4096];
static int      live_sent;

/* Callers hold `lock`. A target that does not answer becomes a failed command after 5 s instead
 * of a hung spooler thread; every later command fails until the late one has completed. */
static int cmd( BYTE *cdb, BYTE cdblen, BYTE lun, BYTE flags, BYTE *buf, DWORD len, SRB_EXEC *s )
{
    DWORD   t0;

    memset( s, 0, sizeof( *s ) );
    if( len > sizeof( live_data ) || (live_sent && *(volatile BYTE *)&live.Status == 0) )
        return( 0 );
    memset( &live, 0, sizeof( live ) );
    live.Cmd = 2;
    live.HaId = (BYTE)adapter;
    live.Flags = flags;
    live.Target = (BYTE)target;
    live.Lun = lun;
    live.BufLen = len;
    live.BufPointer = live_data;
    live.SenseLen = 14;
    live.CDBLen = cdblen;
    memcpy( live.CDB, cdb, cdblen );
    if( flags & 0x10 )
        memcpy( live_data, buf, len );
    live_sent = 1;
    send_srb( &live );
    for( t0 = GetTickCount(); *(volatile BYTE *)&live.Status == 0; Sleep( 10 ) ) {
        if( GetTickCount() - t0 >= 5000 ) {
            say( "no answer after 5 s, command %02X", cdb[0] );
            return( 0 );
        }
    }
    *s = live;
    if( !(flags & 0x10) )
        memcpy( buf, live_data, len );
    return( s->Status == 1 );
}

static int cmd10( BYTE *cdb, BYTE flags, BYTE *buf, DWORD len, SRB_EXEC *s )
{
    return( cmd( cdb, 10, 0, flags, buf, len, s ) );
}

#define DIR_IN  0x08
#define DIR_OUT 0x10

static BYTE buf[4096];

#define ON_CARD_JOB     1       /* PRINT.PCL being converted or PRINT.PWG being sent */
#define ON_CARD_PRINTED 2
#define ON_CARD_FAILED  4

/* Which print files the SD card holds, or -1. */
static int card_files( void )
{
    SRB_EXEC    s;
    BYTE        cdb[10];
    int         cnt;
    int         i, found = 0;

    memset( cdb, 0, 10 );
    cdb[0] = 0xD2;
    if( !cmd10( cdb, DIR_IN, buf, 1, &s ) )
        return( -1 );
    cnt = buf[0];
    if( cnt > sizeof( buf ) / 40 )
        cnt = sizeof( buf ) / 40;
    memset( cdb, 0, 10 );
    cdb[0] = 0xD0;
    memset( buf, 0, sizeof( buf ) );
    if( !cmd10( cdb, DIR_IN, buf, (DWORD)cnt * 40, &s ) )
        return( -1 );
    for( i = 0; i < cnt; i++ ) {
        char *name = (char *)buf + i * 40 + 2;
        if( stricmp( name, "PRINT.PCL" ) == 0 || stricmp( name, "PRINT.PWG" ) == 0 )
            found |= ON_CARD_JOB;
        else if( stricmp( name, "PRINTED.PWG" ) == 0 )
            found |= ON_CARD_PRINTED;
        else if( stricmp( name, "FAILED.PWG" ) == 0 || stricmp( name, "FAILED.PCL" ) == 0 )
            found |= ON_CARD_FAILED;
    }
    return( found );
}

/* True while the card still holds an earlier job: a new SEND_FILE would truncate it. */
static int card_busy( void )
{
    int f = card_files();
    return( f < 0 ? -1 : (f & ON_CARD_JOB) != 0 );
}

/* Holds the job in the queue until the BlueSCSI has printed it or given up, and says so if it gave up.
 * Firmware from before the printer lookup leaves old results on the card: with both there, no verdict.
 * Never called with `lock` held. */
static void job_result( PORT *p )
{
    DWORD   t0 = GetTickCount();
    int     f, misses = 0;

    for( ;; ) {
        Sleep( RESULT_LOOK );
        EnterCriticalSection( &lock );
        f = card_files();
        LeaveCriticalSection( &lock );
        if( f < 0 ) {
            if( ++misses < 5 )
                continue;
            say( "job %lu: no result, the BlueSCSI stopped answering", p->job );
            return;
        }
        misses = 0;
        if( !(f & ON_CARD_JOB) )
            break;
        if( GetTickCount() - t0 > RESULT_WAIT ) {
            say( "job %lu: no result after %u s", p->job, RESULT_WAIT / 1000 );
            return;
        }
    }
    say( "job %lu: %s after %lu s", p->job, f == ON_CARD_PRINTED ? "the printer took it" : f == ON_CARD_FAILED ? "FAILED"
         : "ended, result not known", (GetTickCount() - t0) / 1000 );
    if( f == ON_CARD_FAILED )
        MessageBox( NULL, "The BlueSCSI could not print the document.\n\nCheck that the printer is switched on and on the "
                    "network, then print it again. The BlueSCSI's log.txt says what went wrong.",
                    "Printer on the network", MB_OK | MB_ICONEXCLAMATION | MB_SETFOREGROUND | MB_TOPMOST );
}

static BOOL send_job( PORT *p )
{
    SRB_EXEC    s;
    BYTE        cdb[10];
    HANDLE      f;
    DWORD       blk;
    DWORD       n;
    int         busy;
    int         tries;
    BOOL        ok = FALSE;

    if( send_srb == NULL ) {
        say( "job %lu: WNASPI32.DLL not loaded", p->job );
        SetLastError( ERROR_NOT_READY );
        return( FALSE );
    }
    f = CreateFile( p->path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
    if( f == INVALID_HANDLE_VALUE ) {
        say( "job %lu: cannot reopen %s", p->job, p->path );
        SetLastError( ERROR_IO_DEVICE );
        return( FALSE );
    }
    EnterCriticalSection( &lock );
    /* The card converts about a page a minute; wait up to 10 minutes for the last job. */
    for( tries = 0; (busy = card_busy()) == 1 && tries < 120; tries++ ) {
        LeaveCriticalSection( &lock );
        Sleep( 5000 );
        EnterCriticalSection( &lock );
    }
    if( busy != 0 ) {
        say( "job %lu: BlueSCSI at %d:%d %s", p->job, adapter, target,
             busy < 0 ? "does not answer the Toolbox" : "still busy with the last job" );
        SetLastError( busy < 0 ? ERROR_NOT_READY : ERROR_BUSY );
        goto out;
    }
    memset( cdb, 0, 10 );
    cdb[0] = 0xD3;
    memset( buf, 0, 33 );
    strcpy( (char *)buf, CARD_FILE );
    if( !cmd10( cdb, DIR_OUT, buf, 33, &s ) ) {
        say( "job %lu: SEND_FILE_PREP st %02X ha %02X tg %02X", p->job, s.Status, s.HaStat, s.TargStat );
        SetLastError( ERROR_IO_DEVICE );
        goto out;
    }
    for( blk = 0; ReadFile( f, buf, 512, &n, NULL ) && n > 0; blk++ ) {
        memset( cdb, 0, 10 );
        cdb[0] = 0xD4;
        cdb[1] = (BYTE)(n >> 8);
        cdb[2] = (BYTE)n;
        cdb[3] = (BYTE)(blk >> 16);
        cdb[4] = (BYTE)(blk >> 8);
        cdb[5] = (BYTE)blk;
        if( !cmd10( cdb, DIR_OUT, buf, n, &s ) ) {
            say( "job %lu: SEND_FILE_10 block %lu st %02X ha %02X tg %02X", p->job, blk, s.Status,
                 s.HaStat, s.TargStat );
            SetLastError( ERROR_IO_DEVICE );
            break;
        }
    }
    ok = (n == 0);
    memset( cdb, 0, 10 );
    cdb[0] = 0xD5;
    memset( buf, 0, 4 );
    cmd10( cdb, DIR_OUT, buf, 4, &s );
    say( "job %lu: %lu bytes, %lu blocks to %s, end st %02X%s", p->job, p->bytes, blk, CARD_FILE,
         s.Status, ok ? "" : ", INCOMPLETE" );
out:
    LeaveCriticalSection( &lock );
    CloseHandle( f );
    return( ok );
}

/* Room left in the BlueSCSI's print queue, or -1 if the dock's printer port is not there */
static int dock_room( void )
{
    BYTE        cdb[6] = { 0x1C, 0x40, 0, 0, 52, 0 };
    SRB_EXEC    s;
    int         room = -1;

    EnterCriticalSection( &lock );
    if( cmd( cdb, 6, (BYTE)dock_lun, DIR_IN, buf, 52, &s ) && (buf[0] & 2) )
        room = buf[42] | (buf[43] << 8);
    LeaveCriticalSection( &lock );
    return( room );
}

static BOOL dock_put( LPBYTE data, DWORD n )
{
    BYTE        cdb[6] = { 0x1C, 0x46, 0, 0, 0, 0 };
    SRB_EXEC    s;
    BOOL        ok;

    cdb[3] = (BYTE)(n >> 8);
    cdb[4] = (BYTE)n;
    EnterCriticalSection( &lock );
    memcpy( buf, data, n );
    ok = cmd( cdb, 6, (BYTE)dock_lun, DIR_OUT, buf, n, &s );
    LeaveCriticalSection( &lock );
    return( ok );
}

/* The spooler repeats a failed write every 5 s for ever, over the slow bus and without a word. So
 * a fault is shown here, with nothing sent while the message is up, and a job given up on is
 * accepted and thrown away. Never called with `lock` held. */
static void dock_drop( PORT *p, const char *why )
{
    char    text[300];

    p->dropped = TRUE;
    say( "job %lu dropped after %lu bytes: %s", p->job, p->bytes, why );
    sprintf( text, "%s\n\nThe document was not printed. Check the dock and the printer, then print it again.", why );
    MessageBox( NULL, text, "Printer on the BlueSCSI dock", MB_OK | MB_ICONEXCLAMATION | MB_SETFOREGROUND | MB_TOPMOST );
}

static BOOL dock_ask_retry( PORT *p )
{
    say( "job %lu: printer took nothing for %u s after %lu bytes", p->job, DOCK_WAIT / 1000, p->bytes );
    if( MessageBox( NULL, "The printer is not taking data. Check that it has paper and is on line.\n\n"
                    "Retry carries on from where it stopped. Cancel drops the rest of the document.",
                    "Printer on the BlueSCSI dock",
                    MB_RETRYCANCEL | MB_ICONEXCLAMATION | MB_SETFOREGROUND | MB_TOPMOST ) == IDRETRY )
        return( TRUE );
    p->dropped = TRUE;
    say( "job %lu: rest dropped by the user after %lu bytes", p->job, p->bytes );
    return( FALSE );
}

/* A block at a time, each once the queue has room for it. Only this fills the queue, so the room it
 * last reported is spent before it is asked again: each question is a SCSI command. */
static BOOL dock_write( PORT *p, LPBYTE data, DWORD cb, LPDWORD done )
{
    DWORD   n, t0;
    int     room = 0;

    while( *done < cb ) {
        if( p->dropped ) {
            *done = cb;
            break;
        }
        n = cb - *done;
        if( n > DOCK_BLOCK )
            n = DOCK_BLOCK;
        for( t0 = GetTickCount(); (DWORD)room < n; ) {
            room = dock_room();
            if( room < 0 ) {        /* one failed command is not a missing dock */
                Sleep( 500 );
                room = dock_room();
            }
            if( room < 0 ) {
                dock_drop( p, "The dock's printer port is not connected." );
                break;
            }
            if( (DWORD)room >= n )
                break;
            if( GetTickCount() - t0 > DOCK_WAIT ) {
                if( !dock_ask_retry( p ) )
                    break;
                t0 = GetTickCount();
            }
            Sleep( 250 );           /* a dot matrix printer takes longer than this over a block */
        }
        if( p->dropped )
            continue;
        if( !dock_put( data + *done, n ) ) {
            dock_drop( p, "The BlueSCSI refused the print data." );
            continue;
        }
        *done += n;
        p->bytes += n;
        room -= n;
    }
    return( TRUE );
}

static BOOL WINAPI BsEnumPorts( LPSTR name, DWORD level, LPBYTE ports, DWORD cb, LPDWORD need,
                              LPDWORD count )
{
    DWORD   size;
    char    *end;

    static const char *names[2] = { PORT_NAME, DOCK_NAME };
    int     i;

    *count = 0;
    if( level == 1 ) {
        size = 2 * sizeof( PORT_INFO_1A ) + sizeof( PORT_NAME ) + sizeof( DOCK_NAME );
    } else if( level == 2 ) {
        size = 2 * sizeof( PORT_INFO_2A ) + sizeof( PORT_NAME ) + sizeof( DOCK_NAME ) + 4 * sizeof( MON_NAME );
    } else {
        SetLastError( ERROR_INVALID_LEVEL );
        return( FALSE );
    }
    *need = size;
    if( cb < size ) {
        SetLastError( ERROR_INSUFFICIENT_BUFFER );
        return( FALSE );
    }
    /* Strings packed from the end of the buffer, as the spooler expects */
    end = (char *)ports + cb;
    for( i = 0; i < 2; i++ ) {
        end -= strlen( names[i] ) + 1;
        strcpy( end, names[i] );
        if( level == 1 ) {
            ((PORT_INFO_1A *)ports)[i].pName = end;
        } else {
            PORT_INFO_2A *pi = &((PORT_INFO_2A *)ports)[i];
            pi->pPortName = end;
            end -= sizeof( MON_NAME );
            strcpy( end, MON_NAME );
            pi->pMonitorName = end;
            end -= sizeof( MON_NAME );
            strcpy( end, MON_NAME );
            pi->pDescription = end;
            pi->fPortType = PORT_TYPE_WRITE;
            pi->Reserved = 0;
        }
    }
    *count = 2;
    return( TRUE );
}

static BOOL WINAPI BsOpenPort( LPSTR name, PHANDLE h )
{
    PORT    *p;

    if( lstrcmpi( name, PORT_NAME ) != 0 && lstrcmpi( name, DOCK_NAME ) != 0 ) {
        SetLastError( ERROR_INVALID_NAME );
        return( FALSE );
    }
    p = (PORT *)LocalAlloc( LPTR, sizeof( PORT ) );
    if( p == NULL )
        return( FALSE );
    p->dock = lstrcmpi( name, DOCK_NAME ) == 0;
    p->file = INVALID_HANDLE_VALUE;
    *h = (HANDLE)p;
    return( TRUE );
}

static BOOL WINAPI BsStartDocPort( HANDLE h, LPSTR printer, DWORD job, DWORD level, LPBYTE info )
{
    PORT    *p = (PORT *)h;
    char    dir[MAX_PATH];

    if( p->dock ) {
        p->active = TRUE;
        p->dropped = FALSE;
        p->job = job;
        p->bytes = 0;
        say( "job %lu for \"%s\" started on " DOCK_NAME, job, printer ? printer : "" );
        return( TRUE );
    }
    if( p->file != INVALID_HANDLE_VALUE ) {
        SetLastError( ERROR_BUSY );
        return( FALSE );
    }
    GetTempPath( sizeof( dir ), dir );
    if( !GetTempFileName( dir, "BSM", 0, p->path ) ) {
        say( "job %lu: no temporary file in %s", job, dir );
        return( FALSE );
    }
    p->file = CreateFile( p->path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    if( p->file == INVALID_HANDLE_VALUE ) {
        say( "job %lu: cannot create %s", job, p->path );
        return( FALSE );
    }
    p->job = job;
    p->bytes = 0;
    say( "job %lu for \"%s\" started", job, printer ? printer : "" );
    return( TRUE );
}

static BOOL WINAPI BsWritePort( HANDLE h, LPBYTE data, DWORD cb, LPDWORD done )
{
    PORT    *p = (PORT *)h;

    *done = 0;
    if( p->dock ) {
        if( !p->active ) {
            SetLastError( ERROR_INVALID_HANDLE );
            return( FALSE );
        }
        return( dock_write( p, data, cb, done ) );
    }
    if( p->file == INVALID_HANDLE_VALUE ) {
        SetLastError( ERROR_INVALID_HANDLE );
        return( FALSE );
    }
    if( cb == 0 )
        return( TRUE );
    if( !WriteFile( p->file, data, cb, done, NULL ) ) {
        SetLastError( ERROR_IO_DEVICE );
        return( FALSE );
    }
    p->bytes += *done;
    return( TRUE );
}

static BOOL WINAPI BsReadPort( HANDLE h, LPBYTE data, DWORD cb, LPDWORD done )
{
    *done = 0;
    SetLastError( ERROR_NOT_SUPPORTED );
    return( FALSE );
}

static BOOL WINAPI BsEndDocPort( HANDLE h )
{
    PORT    *p = (PORT *)h;
    BOOL    ok;

    if( p->dock ) {
        if( p->active && !p->dropped )
            say( "job %lu: %lu bytes queued for the dock's printer", p->job, p->bytes );
        p->active = FALSE;
        return( TRUE );
    }
    if( p->file == INVALID_HANDLE_VALUE )
        return( TRUE );
    CloseHandle( p->file );
    p->file = INVALID_HANDLE_VALUE;
    ok = p->bytes == 0 || send_job( p );
    DeleteFile( p->path );
    if( ok && p->bytes )
        job_result( p );
    return( ok );
}

static BOOL WINAPI BsClosePort( HANDLE h )
{
    PORT    *p = (PORT *)h;

    if( p->file != INVALID_HANDLE_VALUE ) {
        CloseHandle( p->file );
        DeleteFile( p->path );
    }
    LocalFree( p );
    return( TRUE );
}

/* Two fixed ports: nothing to add, delete or set from the Details tab. */
static BOOL WINAPI BsAddPort( LPSTR name, HWND wnd, LPSTR monitor )
{
    SetLastError( ERROR_NOT_SUPPORTED );
    return( FALSE );
}

static BOOL WINAPI BsConfigurePort( LPSTR name, HWND wnd, LPSTR port )
{
    MessageBox( wnd, "The BlueSCSI is at the ASPI adapter and SCSI ID set by Adapter and Target "
                "under the monitor's registry key; DOCK: uses its DaynaPORT LUN (DockLun). "
                "Log: C:\\BSMON.TXT.", MON_NAME, MB_OK );
    return( TRUE );
}

static BOOL WINAPI BsDeletePort( LPSTR name, HWND wnd, LPSTR port )
{
    SetLastError( ERROR_NOT_SUPPORTED );
    return( FALSE );
}

static BOOL WINAPI BsGetPrinterDataFromPort( HANDLE h, DWORD id, LPSTR value, LPSTR in, DWORD cbin,
                                           LPSTR outb, DWORD cbout, LPDWORD ret )
{
    SetLastError( ERROR_NOT_SUPPORTED );
    return( FALSE );
}

static BOOL WINAPI BsSetPortTimeOuts( HANDLE h, LPCOMMTIMEOUTS cto, DWORD reserved )
{
    return( TRUE );
}

static int reg_dword( HKEY key, const char *name, int def )
{
    DWORD   v;
    DWORD   type;
    DWORD   len = sizeof( v );

    if( RegQueryValueEx( key, name, NULL, &type, (LPBYTE)&v, &len ) == ERROR_SUCCESS && type == REG_DWORD )
        return( (int)v );
    return( def );
}

BOOL WINAPI InitializeMonitorEx( LPSTR root, LPMONITOR m )
{
    HINSTANCE   dll;
    HKEY        key;

    InitializeCriticalSection( &lock );
    if( root != NULL && RegOpenKeyEx( HKEY_LOCAL_MACHINE, root, 0, KEY_READ, &key ) == ERROR_SUCCESS ) {
        adapter = reg_dword( key, "Adapter", adapter );
        target = reg_dword( key, "Target", target );
        dock_lun = reg_dword( key, "DockLun", dock_lun );
        RegCloseKey( key );
    }
    dll = LoadLibrary( "WNASPI32.DLL" );
    send_srb = dll ? (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" ) : NULL;
    say( "loaded in process %08lX, key %s, BlueSCSI at %d:%d, ASPI %s", GetCurrentProcessId(),
         root ? root : "(none)", adapter, target, send_srb ? "found" : "MISSING" );

    memset( m, 0, sizeof( *m ) );
    m->pfnEnumPorts = BsEnumPorts;
    m->pfnOpenPort = BsOpenPort;
    m->pfnStartDocPort = BsStartDocPort;
    m->pfnWritePort = BsWritePort;
    m->pfnReadPort = BsReadPort;
    m->pfnEndDocPort = BsEndDocPort;
    m->pfnClosePort = BsClosePort;
    m->pfnAddPort = BsAddPort;
    m->pfnConfigurePort = BsConfigurePort;
    m->pfnDeletePort = BsDeletePort;
    m->pfnGetPrinterDataFromPort = BsGetPrinterDataFromPort;
    m->pfnSetPortTimeOuts = BsSetPortTimeOuts;
    return( TRUE );
}
