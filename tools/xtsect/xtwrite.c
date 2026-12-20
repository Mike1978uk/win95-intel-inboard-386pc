/* XTWRITE.EXE - write rate of the disk driver, through the file system (#57).
 *
 *   XTWRITE <label> [KB] [rounds]
 *
 * Writes a scratch file in C:\WINDOWS\TEMP with write-through and a flush at the end, so the
 * time includes the disk and not just VCACHE, then deletes it. Each round writes the same file
 * size in 32 KB pieces. Appends one line per round to C:\WINDOWS\TEMP\XTWRITE.TXT. Two driver
 * builds are compared by the same command on an idle machine. */

#include <windows.h>

#define PIECE   32768
#define OUTFILE "C:\\WINDOWS\\TEMP\\XTWRITE.TXT"
#define SCRATCH "C:\\WINDOWS\\TEMP\\XTW.TMP"

static BYTE buf[PIECE];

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

static void out( const char *s )
{
    DWORD  w;
    HANDLE h = CreateFileA( OUTFILE, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );

    if( h == INVALID_HANDLE_VALUE ) return;
    SetFilePointer( h, 0, NULL, FILE_END );
    WriteFile( h, s, lstrlenA( s ), &w, NULL );
    CloseHandle( h );
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), s, lstrlenA( s ), &w, NULL );
}

void entry( void )
{
    char          *cmd = GetCommandLineA(), *argv[4], line[160];
    int           argc = 0, kb, rounds, r, i, q = 0;
    LARGE_INTEGER f, t0, t1;
    DWORD         w, us;

    /* split the command line on spaces, the program name first */
    while( *cmd && argc < 4 ) {
        while( *cmd == ' ' ) cmd++;
        if( !*cmd ) break;
        if( *cmd == '"' ) { q = 1; cmd++; }
        argv[argc++] = cmd;
        while( *cmd && (q ? *cmd != '"' : *cmd != ' ') ) cmd++;
        if( *cmd ) *cmd++ = 0;
        q = 0;
    }
    if( argc < 2 ) {
        out( "usage: XTWRITE <label> [KB] [rounds]\r\n" );
        ExitProcess( 1 );
    }
    kb = argc > 2 ? num( argv[2] ) : 2048;
    rounds = argc > 3 ? num( argv[3] ) : 3;
    if( kb < 32 ) kb = 32;
    for( i = 0; i < PIECE; i++ ) buf[i] = (BYTE)(i * 7 + 1);
    QueryPerformanceFrequency( &f );

    for( r = 1; r <= rounds; r++ ) {
        HANDLE h = CreateFileA( SCRATCH, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL );
        if( h == INVALID_HANDLE_VALUE ) {
            out( "cannot create the scratch file\r\n" );
            ExitProcess( 2 );
        }
        QueryPerformanceCounter( &t0 );
        for( i = 0; i < kb / 32; i++ ) {
            if( !WriteFile( h, buf, PIECE, &w, NULL ) || w != PIECE ) {
                out( "write failed\r\n" );
                CloseHandle( h );
                DeleteFileA( SCRATCH );
                ExitProcess( 3 );
            }
        }
        FlushFileBuffers( h );
        QueryPerformanceCounter( &t1 );
        CloseHandle( h );
        DeleteFileA( SCRATCH );
        us = (DWORD)(((t1.QuadPart - t0.QuadPart) * 1000000) / f.QuadPart);
        wsprintfA( line, "%s round %d: %d KB in %lu ms = %lu KB/s\r\n", argv[1], r, kb,
                   us / 1000, us ? (DWORD)(((DWORD)kb * 1000000UL) / us) : 0 );
        out( line );
        Sleep( 2000 );
    }
    ExitProcess( 0 );
}
