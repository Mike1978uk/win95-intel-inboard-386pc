/* BSMON: Windows 95 port monitor for a "BLUESCSI:" print port. Each job is collected in a
 * temporary file and sent to the BlueSCSI's SD card as PRINT.PCL with the Toolbox
 * SEND_FILE commands (D3h-D5h, as TBGET -put); the card's firmware (0032) converts it and
 * prints it over IPP.
 *
 * Win95 loads port monitors into SPOOL32.EXE and calls only InitializeMonitorEx by name;
 * every other entry point is reached through the MONITOR table (DDK WINSPLP.H). The
 * table's layout below must match WINSPLP.H exactly: Open Watcom has no WINSPLP.H.
 *
 * Settings, under the registry key the spooler passes to InitializeMonitorEx:
 *   Adapter (DWORD, default 1)  ASPI host adapter of the T130B
 *   Target  (DWORD, default 5)  SCSI ID of the BlueSCSI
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
#define MON_NAME    "BlueSCSI Port"
#define CARD_FILE   "PRINT.PCL"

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
    HANDLE  file;       /* the job being collected, INVALID_HANDLE_VALUE between jobs */
    char    path[MAX_PATH];
    DWORD   job;
    DWORD   bytes;
} PORT;

static CRITICAL_SECTION lock;      /* one ASPI conversation and one log writer at a time */
static ASPI_SEND        send_srb;
static int              adapter = 1;
static int              target = 5;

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

/* Callers hold `lock`. The SRB completes asynchronously; a target that never answers
 * becomes a failed command after 5 s instead of a hung spooler thread. */
static int cmd10( BYTE *cdb, BYTE flags, BYTE *buf, DWORD len, SRB_EXEC *s )
{
    DWORD   t0;

    memset( s, 0, sizeof( *s ) );
    s->Cmd = 2;
    s->HaId = (BYTE)adapter;
    s->Flags = flags;
    s->Target = (BYTE)target;
    s->BufLen = len;
    s->BufPointer = buf;
    s->SenseLen = 14;
    s->CDBLen = 10;
    memcpy( s->CDB, cdb, 10 );
    send_srb( s );
    for( t0 = GetTickCount(); *(volatile BYTE *)&s->Status == 0 && GetTickCount() - t0 < 5000; )
        Sleep( 10 );
    return( s->Status == 1 );
}

#define DIR_IN  0x08
#define DIR_OUT 0x10

static BYTE buf[4096];

/* True while the card still holds an earlier job: PRINT.PCL is being converted or
 * PRINT.PWG is being sent. A new SEND_FILE would truncate it. */
static int card_busy( void )
{
    SRB_EXEC    s;
    BYTE        cdb[10];
    int         cnt;
    int         i;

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
            return( 1 );
    }
    return( 0 );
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

static BOOL WINAPI BsEnumPorts( LPSTR name, DWORD level, LPBYTE ports, DWORD cb, LPDWORD need,
                              LPDWORD count )
{
    DWORD   size;
    char    *end;

    *count = 0;
    if( level == 1 ) {
        size = sizeof( PORT_INFO_1A ) + sizeof( PORT_NAME );
    } else if( level == 2 ) {
        size = sizeof( PORT_INFO_2A ) + sizeof( PORT_NAME ) + 2 * sizeof( MON_NAME );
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
    end = (char *)ports + cb - sizeof( PORT_NAME );
    strcpy( end, PORT_NAME );
    if( level == 1 ) {
        ((PORT_INFO_1A *)ports)->pName = end;
    } else {
        PORT_INFO_2A *pi = (PORT_INFO_2A *)ports;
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
    *count = 1;
    return( TRUE );
}

static BOOL WINAPI BsOpenPort( LPSTR name, PHANDLE h )
{
    PORT    *p;

    if( lstrcmpi( name, PORT_NAME ) != 0 ) {
        SetLastError( ERROR_INVALID_NAME );
        return( FALSE );
    }
    p = (PORT *)LocalAlloc( LPTR, sizeof( PORT ) );
    if( p == NULL )
        return( FALSE );
    p->file = INVALID_HANDLE_VALUE;
    *h = (HANDLE)p;
    return( TRUE );
}

static BOOL WINAPI BsStartDocPort( HANDLE h, LPSTR printer, DWORD job, DWORD level, LPBYTE info )
{
    PORT    *p = (PORT *)h;
    char    dir[MAX_PATH];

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

    if( p->file == INVALID_HANDLE_VALUE )
        return( TRUE );
    CloseHandle( p->file );
    p->file = INVALID_HANDLE_VALUE;
    ok = p->bytes == 0 || send_job( p );
    DeleteFile( p->path );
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

/* One fixed port: nothing to add, delete or set from the Details tab. */
static BOOL WINAPI BsAddPort( LPSTR name, HWND wnd, LPSTR monitor )
{
    SetLastError( ERROR_NOT_SUPPORTED );
    return( FALSE );
}

static BOOL WINAPI BsConfigurePort( LPSTR name, HWND wnd, LPSTR port )
{
    MessageBox( wnd, "The BlueSCSI is at the ASPI adapter and SCSI ID set by Adapter and Target "
                "under the monitor's registry key. Log: C:\\BSMON.TXT.", MON_NAME, MB_OK );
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
