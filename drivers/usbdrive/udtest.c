/* UDTEST: drives USBDRV.VXD from Win32. Not a console program: one that is ended from outside leaves its
 * console session behind, and that stops Windows shutting down. No C runtime: Windows 95 has no MSVCRT.DLL.
 *
 *   UDTEST slots           what is in each slot of the reader
 *   UDTEST attach U 0      give slot 0's card the letter U:
 *   UDTEST detach U [0-3]  take it away; 3 also closes open files
 *   UDTEST hold U: file seconds    open a file, wait, then read from it
 */

#include <windows.h>
#include <shlobj.h>
#include <stdarg.h>
#include "usbdrv.h"

static HANDLE dev;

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

static void show_slots( void )
{
    BYTE  slots[32 * UD_SLOTS], *b = slots;
    DWORD n, i;

    if( !DeviceIoControl( dev, UD_IOCTL_SLOTS, NULL, 0, slots, sizeof slots, &n, NULL ) ) {
        say( "slots: error %lu\r\n", GetLastError() );
        return;
    }
    for( i = 0; i < UD_SLOTS; i++, b += 32 )
        say( "slot %lu: state %u, FAT%u, \"%s\", %lu clusters of %lu bytes\r\n", i, b[0], b[4], (char *)b + 8, *(DWORD *)&b[24], *(DWORD *)&b[20] );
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
        say( "UDTEST slots | attach U slot | detach U [force] | hold path seconds\r\n" );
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
    if( !lstrcmpiA( argv[1], "trace" ) ) {
        static struct { DWORD n; struct ud_trace t[UD_TRACE]; } all;
        DWORD n, i;

        if( !DeviceIoControl( dev, UD_IOCTL_TRACE, NULL, 0, &all, sizeof all, &n, NULL ) ) ExitProcess( 1 );
        say( "%lu requests: from, ms, blue ms x100, calls, error, flags, length, name\r\n", all.n );
        for( i = all.n > UD_TRACE ? all.n - UD_TRACE : 0; i < all.n; i++ ) {
            const struct ud_trace *r = &all.t[i % UD_TRACE];
            say( "%lX %lu %lu %lu %lu %lX %lX %s\r\n", r->from, r->ended / 1193, r->blue * 25 / 298, r->calls, r->error, r->flags, r->length, r->name );
        }
    } else if( !lstrcmpiA( argv[1], "slots" ) )
        show_slots();
    else if( argc > 2 && ( !lstrcmpiA( argv[1], "attach" ) || !lstrcmpiA( argv[1], "detach" ) ) ) {
        BOOL add = !lstrcmpiA( argv[1], "attach" );

        root[0] = (char)( argv[2][0] & ~0x20 );
        drive = (DWORD)( root[0] - 'A' );
        e = add ? ask( UD_IOCTL_ATTACH, drive, argc > 3 ? num( argv[3] ) : 0 ) : ask( UD_IOCTL_DETACH, drive, argc > 3 ? num( argv[3] ) : 0 );
        say( "%s %s %lu\r\n", argv[1], root, e );
        if( !e ) SHChangeNotify( add ? SHCNE_DRIVEADD : SHCNE_DRIVEREMOVED, SHCNF_PATHA | SHCNF_FLUSH, root, NULL );
    } else
        e = 1;
    CloseHandle( dev );
    ExitProcess( e );
}
