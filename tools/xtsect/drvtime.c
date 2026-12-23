/* DRVTIME: how long each drive takes to answer what Explorer asks when it lists drives.
 *
 *   DRVTIME                 every drive letter: type, volume information, free space, twice
 *   DRVTIME <file> [KB]     read a file once, uncached, in 32 KB requests: KB/s, slowest, checksum
 *
 * Read only. Prints to the console. An empty drive answers with its error, never a prompt. */
#include <windows.h>

#define PIECE 32768

static HANDLE out;

static void say( const char *fmt, ... )
{
    char    line[256];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( out, line, n, &n, NULL );
}

static void drives( void )
{
    DWORD mask = GetLogicalDrives(), t, took[2], err, a, b, c, d, total = 0;
    char  root[4] = "A:\\", label[64], fs[32];
    UINT  type;
    int   i, pass;

    for( i = 2; i < 26; ++i ) {         /* A: and B: are floppies: no SCSI, and slow */
        if( !(mask & (1u << i)) ) continue;
        root[0] = (char)('A' + i);
        type = GetDriveTypeA( root );
        for( pass = 0; pass < 2; ++pass ) {
            t = GetTickCount();
            err = 0;
            label[0] = 0;
            if( !GetVolumeInformationA( root, label, sizeof( label ), NULL, NULL, NULL, fs, sizeof( fs ) ) ) err = GetLastError();
            else GetDiskFreeSpaceA( root, &a, &b, &c, &d );
            took[pass] = GetTickCount() - t;
        }
        total += took[0];
        say( "%s type %u  %6lu ms, again %6lu ms  error %lu  %s\r\n", root, type, took[0], took[1], err, label );
    }
    say( "first pass, all drives: %lu ms\r\n", total );
}

static int read_file( const char *name, DWORD kb )
{
    BYTE  *buf = VirtualAlloc( NULL, PIECE, MEM_COMMIT, PAGE_READWRITE );
    HANDLE f = CreateFileA( name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_NO_BUFFERING, NULL );
    DWORD  got, i, t0, t, worst = 0, sum = 0, total = 0;

    if( !buf || f == INVALID_HANDLE_VALUE ) { say( "%s: error %lu\r\n", name, GetLastError() ); return( 2 ); }
    t0 = GetTickCount();
    while( total < kb * 1024 ) {
        t = GetTickCount();
        if( !ReadFile( f, buf, PIECE, &got, NULL ) ) { say( "read at %lu: error %lu\r\n", total, GetLastError() ); return( 1 ); }
        t = GetTickCount() - t;
        if( t > worst ) worst = t;
        for( i = 0; i < got; ++i ) sum = (sum << 1 | sum >> 31) + buf[i];
        total += got;
        if( got < PIECE ) break;
    }
    t = GetTickCount() - t0;
    say( "%s: %lu bytes, %lu ms, %lu KB/s, worst %lu ms, sum %08lX\r\n", name, total, t, total / (t ? t : 1) * 1000 / 1024, worst, sum );
    CloseHandle( f );
    return( 0 );
}

void entry( void )
{
    char *p = GetCommandLineA(), *name;
    DWORD kb = 0;
    int   rc = 0;

    out = GetStdHandle( STD_OUTPUT_HANDLE );
    SetErrorMode( SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX );
    if( *p == '"' ) { ++p; while( *p && *p != '"' ) ++p; if( *p ) ++p; }
    else while( *p && *p != ' ' ) ++p;
    while( *p == ' ' ) ++p;
    if( !*p ) drives();
    else {
        name = p;
        while( *p && *p != ' ' ) ++p;
        if( *p ) { *p++ = 0; while( *p >= '0' && *p <= '9' ) kb = kb * 10 + (DWORD)(*p++ - '0'); }
        rc = read_file( name, kb ? kb : 4096 );
    }
    ExitProcess( (UINT)rc );
}
