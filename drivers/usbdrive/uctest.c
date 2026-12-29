/* UCTEST: asks the BlueSCSI for the files on its USB cards, through DAYNAIOS.
 *
 *   UCTEST slots                     what is in each slot
 *   UCTEST ls 0 [\path]              list a folder
 *   UCTEST stat 0 \path              one entry
 *   UCTEST names 0 \path             the entry of each name on the way
 *   UCTEST get 0 \path C:\OUT.BIN    copy a file; NUL times the reading alone
 */

#include <windows.h>
#include <stdarg.h>

#define HDR     32
#define PIECE   16384

static HANDLE dev;
static DWORD  dcb;
static BYTE   ibuf[HDR + 512], obuf[HDR + PIECE];
static LARGE_INTEGER qpf;

static void say( const char *fmt, ... )
{
    char    line[1024];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), line, n, &n, NULL );
}

static DWORD ms_since( LARGE_INTEGER t0 )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return( (DWORD)((double)(t.QuadPart - t0.QuadPart) * 1000 / (double)qpf.QuadPart) );
}

/* dir 1 in, 2 out (the data is already behind ibuf's header) */
static int exec( BYTE what, BYTE arg, int dir, DWORD len )
{
    DWORD got = 0;
    int   i;

    for( i = 0; i < HDR; i++ ) ibuf[i] = 0;
    *(DWORD *)&ibuf[0] = dcb;
    ibuf[4] = 6;
    ibuf[5] = (BYTE)dir;
    *(DWORD *)&ibuf[8] = len;
    *(DWORD *)&ibuf[12] = 5;
    ibuf[16] = dir == 1 ? 0x08 : 0x1C;      /* a blocked read: T130X takes those in block mode */
    if( dir == 1 ) ibuf[21] = 0x20;
    ibuf[17] = what;
    ibuf[18] = arg;
    ibuf[19] = (BYTE)(len >> 8);
    ibuf[20] = (BYTE)len;
    if( !DeviceIoControl( dev, 2, ibuf, dir == 2 ? HDR + len : HDR, obuf, HDR + len, &got, NULL ) ) {
        say( "DAYNAIOS error %lu\r\n", GetLastError() );
        return( 0 );
    }
    if( obuf[3] ) {
        say( "command %02X: SRB %02X SCSI status %02X\r\n", what, obuf[2], obuf[3] );
        return( 0 );
    }
    return( 1 );
}

static WORD ask( BYTE what, BYTE slot, BYTE handle, DWORD arg, const char *path )
{
    BYTE *b = ibuf + HDR;
    int   n = lstrlenA( path );

    b[0] = what; b[1] = slot; b[2] = handle; b[3] = 0;
    *(DWORD *)&b[4] = arg;
    lstrcpyA( (char *)b + 8, path );
    if( !exec( 0x61, 0, 2, 9 + n ) || !exec( 0x12, 0, 1, 2048 ) ) return( 0xFFFF );
    return( *(WORD *)&obuf[HDR] );
}

/* Prints the answer's entries; returns the place after the last one. */
static DWORD show( void )
{
    BYTE *e = obuf + HDR + 8;
    DWORD next = 0;
    int   i, n = *(WORD *)&obuf[HDR + 6];

    for( i = 0; i < n; i++, e += *(WORD *)e ) {
        WORD d = *(WORD *)&e[14], t = *(WORD *)&e[12];
        next = *(DWORD *)&e[16];
        say( "%02X %4u-%02u-%02u %02u:%02u %10lu%s  %-12s  %s\r\n", e[2], 1980 + (d >> 9), d >> 5 & 15, d & 31, t >> 11, t >> 5 & 63,
             *(DWORD *)&e[8] ? *(DWORD *)&e[4] >> 20 | *(DWORD *)&e[8] << 12 : *(DWORD *)&e[4], *(DWORD *)&e[8] ? " MB" : "", (char *)e + 20, (char *)e + 33 );
    }
    return( next );
}

static BOOL find_blue( void )
{
    static BYTE list[32 * 32];
    DWORD got = 0, i;

    if( !DeviceIoControl( dev, 1, NULL, 0, list, sizeof list, &got, NULL ) ) return( FALSE );
    for( i = 0; i + 32 <= got; i += 32 )
        if( *(DWORD *)&list[i + 8] == 0x6E796144 ) { dcb = *(DWORD *)&list[i]; return( TRUE ); }   /* "Dayn" */
    return( FALSE );
}

void entry( void )
{
    static char line[300];
    char       *argv[5] = { 0 }, *p = line;
    const char *path;
    int         argc = 0, i;
    BYTE        slot;
    WORD        e = 0;
    LARGE_INTEGER t0;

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
    QueryPerformanceFrequency( &qpf );
    dev = CreateFileA( "\\\\.\\DAYNAIOS", 0, 0, NULL, 0, 0, NULL );
    if( argc < 2 || dev == INVALID_HANDLE_VALUE || !find_blue() ) { say( "UCTEST slots | ls | stat | names | get; needs DAYNAIOS and the BlueSCSI\r\n" ); ExitProcess( 1 ); }
    QueryPerformanceCounter( &t0 );
    if( !lstrcmpiA( argv[1], "slots" ) ) {
        if( !exec( 0x10, 0, 1, 128 ) ) ExitProcess( 1 );
        for( i = 0; i < 4; i++ ) {
            BYTE *b = obuf + HDR + 32 * i;
            say( "slot %d: state %u flags %u cards %u FAT%u \"%s\" cluster %lu, %lu MB, free %lX\r\n", i, b[0], b[1], *(WORD *)&b[2], b[4], (char *)b + 8,
                 *(DWORD *)&b[20], (DWORD)((unsigned __int64)*(DWORD *)&b[20] * *(DWORD *)&b[24] >> 20), *(DWORD *)&b[28] );
        }
        say( "%lu ms\r\n", ms_since( t0 ) );
        ExitProcess( 0 );
    }
    slot = argc > 2 ? (BYTE)(argv[2][0] - '0') : 0;
    path = argc > 3 ? argv[3] : "";
    if( !lstrcmpiA( argv[1], "ls" ) ) {
        DWORD at = 0, count = 0, trips = 0;
        do {
            e = ask( 5, slot, 0, at, path );
            if( e ) break;
            count += *(WORD *)&obuf[HDR + 6];
            trips++;
            at = show();
        } while( !(obuf[HDR + 5] & 1) );
        say( "%lu entries, %lu requests, %lu ms\r\n", count, trips, ms_since( t0 ) );
    }
    else if( !lstrcmpiA( argv[1], "stat" ) ) { e = ask( 1, slot, 0, 0, path ); if( !e ) show(); say( "%lu ms\r\n", ms_since( t0 ) ); }
    else if( !lstrcmpiA( argv[1], "names" ) ) { e = ask( 6, slot, 0, 0, path ); if( !e ) show(); say( "%lu ms\r\n", ms_since( t0 ) ); }
    else if( !lstrcmpiA( argv[1], "get" ) && argc > 4 ) {
        HANDLE out = lstrcmpiA( argv[4], "NUL" ) ? CreateFileA( argv[4], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL ) : NULL;
        if( out == INVALID_HANDLE_VALUE ) { say( "cannot write %s\r\n", argv[4] ); ExitProcess( 1 ); }
        e = ask( 2, slot, 0, 0, path );
        if( !e ) {
            BYTE  h = obuf[HDR + 4];
            DWORD size = *(DWORD *)&obuf[HDR + 8 + 4], at = 0, n, w, ms;
            QueryPerformanceCounter( &t0 );
            while( at < size ) {
                n = size - at < PIECE ? size - at : PIECE;
                if( !exec( 0x13, h, 1, (n + 511) & ~511UL ) ) { e = 0xFFFF; break; }
                if( out ) WriteFile( out, obuf + HDR, n, &w, NULL );
                at += n;
            }
            ms = ms_since( t0 );
            say( "%lu of %lu bytes, %lu ms, %lu KB/s\r\n", at, size, ms, ms ? (DWORD)((double)at / 1.024 / ms) : 0 );
            ask( 3, 0, h, 0, "" );
        }
        if( out ) CloseHandle( out );
    }
    if( e ) say( "error %u\r\n", e );
    ExitProcess( e );
}
