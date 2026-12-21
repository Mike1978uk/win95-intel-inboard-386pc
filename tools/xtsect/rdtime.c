/* RDTIME.EXE - per-call latency of ReadFile through the file system (#57).
 *
 *   RDTIME <label> [MB] [T]
 *
 * Writes a scratch file in C:\WINDOWS\TEMP (write-through), then reads it back in 4 KB and in
 * 64 KB pieces and sorts each ReadFile's time into 1 ms bins. A cluster at ~10 ms steps means
 * file I/O pays the same per-request wait XTSECT shows through INT 25h. With T, the run holds
 * timeBeginPeriod(1), so the same command shows what a faster VMM tick changes.
 * Appends to C:\WINDOWS\TEMP\RDTIME.TXT and deletes the scratch file. */

#include <windows.h>

#define BIG     65536
#define NBINS   40
#define OUTFILE "C:\\WINDOWS\\TEMP\\RDTIME.TXT"
#define SCRATCH "C:\\WINDOWS\\TEMP\\RDT.TMP"

static BYTE buf[BIG];
static LARGE_INTEGER qpf;
static HANDLE out_con, out_file;

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
}

static int num( const char *s )
{
    int n = 0;
    while( *s >= '0' && *s <= '9' ) n = n * 10 + (*s++ - '0');
    return( n );
}

static void say( const char *fmt, ... )
{
    char line[256];
    DWORD n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( out_con, line, n, &n, NULL );
    WriteFile( out_file, line, n, &n, NULL );
}

static DWORD us_since( LARGE_INTEGER *t0 )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return( (DWORD)((t.QuadPart - t0->QuadPart) * 1000000 / qpf.QuadPart) );
}

/* One sequential pass over the scratch file in pieces of `piece` bytes. */
static void read_pass( DWORD piece, DWORD total )
{
    DWORD bins[NBINS], done = 0, got, us, all, calls = 0, maxus = 0;
    LARGE_INTEGER t0, t1;
    HANDLE h;
    int i;

    for( i = 0; i < NBINS; i++ ) bins[i] = 0;
    h = CreateFileA( SCRATCH, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                     FILE_FLAG_SEQUENTIAL_SCAN, NULL );
    if( h == INVALID_HANDLE_VALUE ) { say( "  open failed\r\n" ); return; }
    QueryPerformanceCounter( &t1 );
    while( done < total ) {
        QueryPerformanceCounter( &t0 );
        if( !ReadFile( h, buf, piece, &got, NULL ) || got == 0 ) break;
        us = us_since( &t0 );
        if( us > maxus ) maxus = us;
        i = (int)(us / 1000);
        bins[i < NBINS - 1 ? i : NBINS - 1]++;
        done += got;
        calls++;
    }
    all = us_since( &t1 );
    CloseHandle( h );
    say( "  %5lu-byte reads: %lu calls, %lu KB in %lu ms = %lu KB/s, max %lu us\r\n",
         piece, calls, done / 1024, all / 1000,
         all ? (DWORD)((done / 1024) * 1000 / (all / 1000 ? all / 1000 : 1)) : 0, maxus );
    say( "    ms bin:count" );
    for( i = 0; i < NBINS; i++ )
        if( bins[i] ) say( " %d%s:%lu", i, i == NBINS - 1 ? "+" : "", bins[i] );
    say( "\r\n" );
}

void entry( void )
{
    char *cmd = GetCommandLineA(), *label, *arg;
    DWORD mb = 4, total, done, n;
    int tick = 0;
    HANDLE h;

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( OUTFILE, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );
    SetFilePointer( out_file, 0, NULL, FILE_END );
    QueryPerformanceFrequency( &qpf );

    /* argv: skip the program name, then label, MB, T */
    if( *cmd == '"' ) { cmd++; while( *cmd && *cmd != '"' ) cmd++; if( *cmd ) cmd++; }
    else while( *cmd && *cmd != ' ' ) cmd++;
    while( *cmd == ' ' ) cmd++;
    label = cmd;
    while( *cmd && *cmd != ' ' ) cmd++;
    if( *cmd ) *cmd++ = 0;
    while( *cmd == ' ' ) cmd++;
    arg = cmd;
    if( *arg >= '0' && *arg <= '9' ) {
        mb = (DWORD)num( arg );
        while( *cmd && *cmd != ' ' ) cmd++;
        while( *cmd == ' ' ) cmd++;
    }
    if( *cmd == 'T' || *cmd == 't' ) tick = 1;
    if( mb == 0 || mb > 32 ) mb = 4;
    total = mb * 1048576;

    say( "RDTIME %s, %lu MB, tick %s, QPC %lu Hz\r\n", *label ? label : "-", mb,
         tick ? "1 ms (timeBeginPeriod)" : "default", qpf.LowPart );
    if( tick ) timeBeginPeriod( 1 );

    for( n = 0; n < BIG; n++ ) buf[n] = (BYTE)n;
    h = CreateFileA( SCRATCH, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                     FILE_FLAG_WRITE_THROUGH, NULL );
    if( h == INVALID_HANDLE_VALUE ) { say( "  create failed\r\n" ); goto out; }
    for( done = 0; done < total; done += n )
        if( !WriteFile( h, buf, BIG, &n, NULL ) || n == 0 ) break;
    FlushFileBuffers( h );
    CloseHandle( h );

    read_pass( 4096, total );
    read_pass( BIG, total );
    read_pass( 4096, total );
    DeleteFileA( SCRATCH );
out:
    if( tick ) timeEndPeriod( 1 );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
