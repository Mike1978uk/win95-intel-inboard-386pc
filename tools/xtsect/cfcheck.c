/* CFCHECK: do writes to the system disk ever stall?
 *
 *   CFCHECK <new file> [MB]     write a new file, then 512 scattered 4 KB pieces inside it,
 *                               timing every write past the cache; the file is deleted afterwards
 *
 * Appends to C:\WINDOWS\TEMP\CFCHECK.TXT. Built as XTSECT is. */
#include <windows.h>

#define PIECE  32768
#define SMALL  4096
#define NSMALL 512
#define NWORST 8

static HANDLE        con, out;
static LARGE_INTEGER qpf;

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
}

static void say( const char *fmt, ... )
{
    char    line[512];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( con, line, n, &n, NULL );
    WriteFile( out, line, n, &n, NULL );
}

static DWORD us_since( const LARGE_INTEGER *t0 )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return( (DWORD)((t.QuadPart - t0->QuadPart) * 1000000 / qpf.QuadPart) );
}

static DWORD worst[NWORST], worst_at[NWORST], hist[8], total_ms, count;

static void note( DWORD us )
{
    static const DWORD lim[7] = { 20000, 50000, 100000, 200000, 500000, 1000000, 2000000 };
    int i, k;

    for( i = 0; i < 7 && us >= lim[i]; ++i ) ;
    ++hist[i];
    for( i = 0; i < NWORST; ++i ) {
        if( us > worst[i] ) {
            for( k = NWORST - 1; k > i; --k ) { worst[k] = worst[k - 1]; worst_at[k] = worst_at[k - 1]; }
            worst[i] = us;
            worst_at[i] = count;
            break;
        }
    }
    total_ms += us / 1000;
    ++count;
}

static void report( const char *what, DWORD bytes )
{
    int i;

    say( "%s: %lu writes of %lu bytes, %lu ms, mean %lu ms\r\n", what, count, bytes, total_ms,
         count ? total_ms / count : 0 );
    say( "  under 20 ms %lu, 50 %lu, 100 %lu, 200 %lu, 500 %lu, 1 s %lu, 2 s %lu, longer %lu\r\n",
         hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], hist[6], hist[7] );
    say( "  longest (ms @ write number):" );
    for( i = 0; i < NWORST; ++i ) say( " %lu@%lu", worst[i] / 1000, worst_at[i] );
    say( "\r\n" );
    memset( worst, 0, sizeof( worst ) );
    memset( worst_at, 0, sizeof( worst_at ) );
    memset( hist, 0, sizeof( hist ) );
    total_ms = count = 0;
}

static DWORD num( const char *p )
{
    DWORD n = 0;

    while( *p >= '0' && *p <= '9' ) n = n * 10 + (DWORD)(*p++ - '0');
    return( n );
}

static int write_test( const char *name, DWORD mb )
{
    LARGE_INTEGER t0;
    HANDLE        h;
    BYTE          *buf;
    DWORD         i, n, pieces = mb * (1048576 / PIECE), seed = 12345;
    int           ok = 1;

    /* CREATE_NEW: never write over a file that was already there */
    h = CreateFileA( name, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                     FILE_FLAG_WRITE_THROUGH | FILE_FLAG_NO_BUFFERING, NULL );
    if( h == INVALID_HANDLE_VALUE ) { say( "cannot create %s (%lu)\r\n", name, GetLastError() ); return( 2 ); }
    buf = VirtualAlloc( NULL, PIECE, MEM_COMMIT, PAGE_READWRITE );
    for( i = 0; i < PIECE; ++i ) buf[i] = (BYTE)(i * 7 + 1);
    for( i = 0; i < pieces && ok; ++i ) {
        QueryPerformanceCounter( &t0 );
        ok = WriteFile( h, buf, PIECE, &n, NULL ) && n == PIECE;
        note( us_since( &t0 ) );
    }
    report( "new file", PIECE );
    for( i = 0; i < NSMALL && ok; ++i ) {
        seed = seed * 1103515245UL + 12345;
        SetFilePointer( h, (LONG)(((seed >> 8) % (mb * 256)) * SMALL), NULL, FILE_BEGIN );
        QueryPerformanceCounter( &t0 );
        ok = WriteFile( h, buf, SMALL, &n, NULL ) && n == SMALL;
        note( us_since( &t0 ) );
    }
    report( "scattered", SMALL );
    if( !ok ) say( "a write failed (%lu)\r\n", GetLastError() );
    CloseHandle( h );
    DeleteFileA( name );
    return( ok ? 0 : 1 );
}

void entry( void )
{
    char  *cmd = GetCommandLineA(), *argv[2];
    int   argc = 0, r = 3;
    DWORD mb = 0;

    if( *cmd == '"' ) { ++cmd; while( *cmd && *cmd != '"' ) ++cmd; if( *cmd ) ++cmd; }
    else while( *cmd && *cmd != ' ' ) ++cmd;
    while( argc < 2 ) {
        while( *cmd == ' ' ) ++cmd;
        if( !*cmd ) break;
        argv[argc++] = cmd;
        while( *cmd && *cmd != ' ' ) ++cmd;
        if( *cmd ) *cmd++ = 0;
    }
    con = GetStdHandle( STD_OUTPUT_HANDLE );
    out = CreateFileA( "C:\\WINDOWS\\TEMP\\CFCHECK.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );
    SetFilePointer( out, 0, NULL, FILE_END );
    QueryPerformanceFrequency( &qpf );
    if( argc > 1 ) mb = num( argv[1] );
    if( argc >= 1 ) r = write_test( argv[0], mb ? mb : 8 );
    else say( "CFCHECK <new file> [MB]\r\n" );
    CloseHandle( out );
    ExitProcess( (UINT)r );
}
