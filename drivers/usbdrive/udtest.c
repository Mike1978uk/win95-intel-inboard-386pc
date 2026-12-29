/* UDTEST: drives USBDRV.VXD from Win32. No C runtime: Windows 95 has no MSVCRT.DLL.
 *
 *   UDTEST attach U        give the card letter U:
 *   UDTEST detach U [0-3]  take it away; 3 also closes open files
 *   UDTEST log             list what Windows asked since the last look, and empty the list
 *   UDTEST ready 0|1       0 = every request answers "not ready"
 *   UDTEST space total free    in 32 KB clusters
 *   UDTEST hold U: file seconds    open a file, wait, then read from it
 */

#include <windows.h>
#include <shlobj.h>
#include <stdarg.h>
#include "usbdrv.h"

static HANDLE dev;
static struct ud_log record;

static void say( const char *fmt, ... )
{
    char    line[512];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), line, n, &n, NULL );
}

static DWORD num( const char *p )
{
    DWORD v = 0;
    while( *p >= '0' && *p <= '9' ) v = v * 10 + (DWORD)(*p++ - '0');
    return( v );
}

static DWORD ask( DWORD code, DWORD a, DWORD b )
{
    DWORD in[2], n;

    in[0] = a;
    in[1] = b;
    return( DeviceIoControl( dev, code, in, sizeof in, NULL, 0, &n, NULL ) ? 0 : GetLastError() );
}

static void show_log( void )
{
    DWORD n, i, first;

    if( !DeviceIoControl( dev, UD_IOCTL_LOG, NULL, 0, &record, sizeof record, &n, NULL ) ) {
        say( "log: error %lu\r\n", GetLastError() );
        return;
    }
    say( "network id %08lX, %lu requests\r\n", record.net_id, record.count );
    first = record.count > UD_RECORDS ? record.count - UD_RECORDS : 0;
    for( i = first; i < record.count; ++i ) {
        const struct ud_rec *r = &record.rec[i % UD_RECORDS];
        say( "%c flags %02X options %04X length %08lX pos %08lX -> %u %s\r\n",
             r->op, r->flags, r->options, r->length, r->pos, r->error, r->path );
    }
}

void entry( void )
{
    char  line[260], *argv[5] = { 0 }, *p = line, root[4] = "A:\\";
    int   argc = 0;
    DWORD e = 0, drive;

    lstrcpynA( line, GetCommandLineA(), sizeof line );
    while( *p && argc < 5 ) {
        char end = ' ';
        while( *p == ' ' ) ++p;
        if( !*p ) break;
        if( *p == '"' ) { end = '"'; ++p; }
        argv[argc++] = p;
        while( *p && *p != end ) ++p;
        if( *p ) *p++ = 0;
    }
    if( argc < 2 ) {
        say( "UDTEST attach U | detach U [force] | log | ready 0/1 | space total free | hold path seconds\r\n" );
        ExitProcess( 1 );
    }
    if( argc > 3 && !lstrcmpiA( argv[1], "hold" ) ) {
        HANDLE h = CreateFileA( argv[2], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
        DWORD  n = 0;
        BOOL   ok;

        say( "open: %lu\r\n", h == INVALID_HANDLE_VALUE ? GetLastError() : 0 );
        if( h == INVALID_HANDLE_VALUE ) ExitProcess( 1 );
        Sleep( num( argv[3] ) * 1000 );
        ok = ReadFile( h, line, 16, &n, NULL );
        say( "read after the wait: %lu, %lu bytes\r\n", ok ? 0 : GetLastError(), n );
        CloseHandle( h );
        ExitProcess( 0 );
    }

    dev = CreateFileA( "\\\\.\\USBDRV", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    if( dev == INVALID_HANDLE_VALUE )      /* not there yet: load it from the system folder */
        dev = CreateFileA( "\\\\.\\USBDRV.VXD", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    if( dev == INVALID_HANDLE_VALUE ) {
        say( "USBDRV.VXD is not loaded: error %lu\r\n", GetLastError() );
        ExitProcess( 2 );
    }
    if( !lstrcmpiA( argv[1], "log" ) )
        show_log();
    else if( argc > 2 && !lstrcmpiA( argv[1], "ready" ) )
        say( "ready: %lu\r\n", e = ask( UD_IOCTL_READY, num( argv[2] ), 0 ) );
    else if( argc > 3 && !lstrcmpiA( argv[1], "space" ) )
        say( "space: %lu\r\n", e = ask( UD_IOCTL_SPACE, num( argv[2] ), num( argv[3] ) ) );
    else if( argc > 2 && ( !lstrcmpiA( argv[1], "attach" ) || !lstrcmpiA( argv[1], "detach" ) ) ) {
        BOOL add = !lstrcmpiA( argv[1], "attach" );

        root[0] = (char)( argv[2][0] & ~0x20 );
        drive = (DWORD)( root[0] - 'A' );
        e = add ? ask( UD_IOCTL_ATTACH, drive, 0 ) : ask( UD_IOCTL_DETACH, drive, argc > 3 ? num( argv[3] ) : 0 );
        say( "%s %s %lu\r\n", argv[1], root, e );
        if( !e ) SHChangeNotify( add ? SHCNE_DRIVEADD : SHCNE_DRIVEREMOVED, SHCNF_PATHA | SHCNF_FLUSH, root, NULL );
    } else
        e = 1;
    CloseHandle( dev );
    ExitProcess( e );
}
