/* SGTEST.EXE - large and oddly placed disk requests, timed and checked byte for byte (#57).
 *
 *   SGTEST <file> [MB] [keep]      e.g. SGTEST G:\SGTEST.TMP 4
 *   SGTEST <file> [MB] pairs      a pattern with every pair of bytes 7 apart, FA 01 among them
 *   SGTEST <file> check            read a kept file back (after a restart, or by another driver)
 *
 * Writes a pattern in 64 KB pieces, then reads it back past the disk cache (NO_BUFFERING), so
 * each ReadFile reaches the miniport as it was asked for. The buffer is page-aligned, then off
 * by a sector, then by an odd count: scattered pages must be split at the right byte, and an odd
 * split falls inside a word transfer. Every byte is compared; the pattern never repeats, so a
 * wrong, stale or shifted sector shows. It seldom has FA 01, where a T130B can lose a byte: `pairs`
 * has it every 256 bytes. The last pass goes through the cache.
 * Exit code: 0 all bytes right, 1 wrong bytes, 2 could not run.
 * Appends to C:\WINDOWS\TEMP\SGTEST.TXT. The file is deleted unless `keep` is given. */
#include <windows.h>

#define BIG     65536
#define OUTFILE "C:\\WINDOWS\\TEMP\\SGTEST.TXT"

static BYTE room[BIG + 8192];
static LARGE_INTEGER qpf;
static HANDLE out_con, out_file;
static DWORD wrong;
static int pairs;

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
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

/* The dword that belongs at file offset `at`. */
static DWORD want( DWORD at )
{
    DWORD v = at * 2654435761u + 0x9E3779B9u;
    int   i;

    if( pairs ) {
        for( v = 0, i = 3; i >= 0; --i ) v = v << 8 | (BYTE)((at + i) * 7 + (at >> 8) * 13 + (at >> 16));
        return( v );
    }
    return( v ^ (v >> 15) );
}

static void check( const BYTE *p, DWORD at, DWORD n )
{
    DWORD i, w;

    for( i = 0; i < n; i += 4 ) {
        w = p[i] | (DWORD)p[i + 1] << 8 | (DWORD)p[i + 2] << 16 | (DWORD)p[i + 3] << 24;
        if( w == want( at + i ) ) continue;
        if( wrong++ < 8 ) say( "    WRONG at %lu: %08lX, want %08lX\r\n", at + i, w, want( at + i ) );
    }
}

static void read_pass( const char *file, BYTE *b, DWORD off, DWORD piece, DWORD total, DWORD flags )
{
    DWORD got, us, sum = 0, worst = 0, slow = 0, calls = 0, done = 0, before = wrong;
    LARGE_INTEGER t0;
    HANDLE h = CreateFileA( file, GENERIC_READ, 0, NULL, OPEN_EXISTING, flags, NULL );

    if( h == INVALID_HANDLE_VALUE ) { say( "  open failed, %lu\r\n", GetLastError() ); ++wrong; return; }
    while( done < total ) {
        QueryPerformanceCounter( &t0 );
        if( !ReadFile( h, b + off, piece, &got, NULL ) || got != piece ) {
            say( "    READ failed at %lu: %lu bytes, error %lu\r\n", done, got, GetLastError() );
            ++wrong;
            break;
        }
        us = us_since( &t0 );
        sum += us;
        if( us > worst ) worst = us;
        if( us > 500000 ) ++slow;
        ++calls;
        check( b + off, done, got );
        done += got;
    }
    CloseHandle( h );
    say( "  %s %5lu bytes, buffer +%4lu: %4lu reads, %4lu KB/s, worst %lu ms, over 0.5 s %lu, wrong %lu\r\n",
         flags & FILE_FLAG_NO_BUFFERING ? "direct" : "cached", piece, off, calls,
         sum >= 1000 ? (done / 1024) * 1000 / (sum / 1000) : 0, worst / 1000, slow, wrong - before );
}

static char *word( char **c )
{
    char *w;

    while( **c == ' ' ) ++*c;
    w = *c;
    while( **c && **c != ' ' ) ++*c;
    if( **c ) *(*c)++ = 0;
    return( w );
}

void entry( void )
{
    char *c = GetCommandLineA(), *file, *a;
    BYTE *b = (BYTE *)(((DWORD)room + 4095) & ~4095u);
    DWORD mb = 4, total, done, n, i, w;
    int   keep = 0, only = 0;
    LARGE_INTEGER t0;
    HANDLE h;

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( OUTFILE, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL );
    SetFilePointer( out_file, 0, NULL, FILE_END );
    QueryPerformanceFrequency( &qpf );
    if( *c == '"' ) { ++c; while( *c && *c != '"' ) ++c; if( *c ) ++c; } else word( &c );
    file = word( &c );
    while( *(a = word( &c )) ) {
        if( *a >= '1' && *a <= '9' ) for( mb = 0; *a >= '0' && *a <= '9'; ++a ) mb = mb * 10 + (*a - '0');
        else if( lstrcmpiA( a, "keep" ) == 0 ) keep = 1;
        else if( lstrcmpiA( a, "pairs" ) == 0 ) pairs = 1;
        else if( lstrcmpiA( a, "check" ) == 0 ) only = keep = 1;
    }
    if( !*file || mb > 64 ) { say( "SGTEST <file> [MB] [pairs] [keep|check]\r\n" ); ExitProcess( 2 ); }
    total = mb << 20;
    say( "SGTEST %s, %lu MB%s%s\r\n", file, mb, pairs ? ", pairs" : "", only ? ", kept file" : "" );
    if( only ) {
        h = CreateFileA( file, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL );
        if( h == INVALID_HANDLE_VALUE ) { say( "  no such file\r\n" ); ExitProcess( 2 ); }
        total = GetFileSize( h, NULL );
        CloseHandle( h );
    } else {
        h = CreateFileA( file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_WRITE_THROUGH, NULL );
        if( h == INVALID_HANDLE_VALUE ) { say( "  create failed, %lu\r\n", GetLastError() ); ExitProcess( 2 ); }
        for( done = i = 0; done < total; done += BIG ) {
            for( n = 0; n < BIG; n += 4 ) *(DWORD *)(b + n) = want( done + n );
            QueryPerformanceCounter( &t0 );
            if( !WriteFile( h, b, BIG, &w, NULL ) || w != BIG ) {
                say( "  write failed at %lu, %lu\r\n", done, GetLastError() );
                ExitProcess( 2 );
            }
            i += us_since( &t0 );
        }
        QueryPerformanceCounter( &t0 );
        FlushFileBuffers( h );
        i += us_since( &t0 );
        CloseHandle( h );
        say( "  written in 64 KB pieces: %lu KB/s\r\n", (total / 1024) * 1000 / (i / 1000 ? i / 1000 : 1) );
    }
    read_pass( file, b, 0, 4096, total, FILE_FLAG_NO_BUFFERING );
    read_pass( file, b, 0, BIG, total, FILE_FLAG_NO_BUFFERING );
    read_pass( file, b, 512, BIG, total, FILE_FLAG_NO_BUFFERING );
    read_pass( file, b, 1, BIG, total, FILE_FLAG_NO_BUFFERING );
    read_pass( file, b, 2047, 24576, total - total % 24576, FILE_FLAG_NO_BUFFERING );
    read_pass( file, b, 0, BIG, total, FILE_FLAG_SEQUENTIAL_SCAN );
    if( !keep ) DeleteFileA( file );
    say( wrong ? "  FAIL: %lu wrong\r\n" : "  PASS\r\n", wrong );
    CloseHandle( out_file );
    ExitProcess( wrong ? 1 : 0 );
}
