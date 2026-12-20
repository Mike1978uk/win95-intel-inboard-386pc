/* SPIN.EXE [seconds [file]] - counts passes of a fixed loop in 10 s windows and appends one
 * line per window (seconds since start, passes) to file (default
 * C:\WINDOWS\TEMP\SPIN.TXT). Anything else taking the CPU or the bus - drivers, interrupts,
 * polling - lowers the count, so windows taken in different states of the machine compare
 * what each state costs. Runs at normal priority: idle-priority helpers do not run during it.
 * Windows API only, no C runtime: mingw's runtime is built for the 686 and uses CMOV, which
 * the 486 does not have.
 * Build: gcc -O1 -s -march=i486 -mwindows -nostdlib -e _start@0 -o SPIN.EXE spin.c -lkernel32 -luser32
 */
#include <windows.h>

static void append( const char *name, const char *line, int len )
{
    HANDLE h = CreateFileA( name, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL );
    DWORD wr;

    if( h != INVALID_HANDLE_VALUE ) {
        SetFilePointer( h, 0, NULL, FILE_END );
        WriteFile( h, line, (DWORD)len, &wr, NULL );
        CloseHandle( h );
    }
}

void WINAPI start( void )
{
    char *cmd = GetCommandLineA();
    static char name[MAX_PATH];
    char line[64];
    DWORD secs = 0;
    int k;

    lstrcpyA( name, "C:\\WINDOWS\\TEMP\\SPIN.TXT" );

    /* skip the program name (quoted or not), then: seconds [file] */
    if( *cmd == '"' ) {
        for( ++cmd; *cmd && *cmd != '"'; ++cmd ) {}
        if( *cmd ) ++cmd;
    } else {
        while( *cmd && *cmd != ' ' ) ++cmd;
    }
    while( *cmd == ' ' ) ++cmd;
    while( *cmd >= '0' && *cmd <= '9' ) secs = secs * 10 + (DWORD)( *cmd++ - '0' );
    if( secs == 0 ) secs = 300;
    while( *cmd == ' ' ) ++cmd;
    if( *cmd ) {
        for( k = 0; cmd[k] && cmd[k] != ' ' && k < MAX_PATH - 1; ++k ) {}
        lstrcpynA( name, cmd, k + 1 );
    }

    DWORD t0 = GetTickCount(), end = t0 + secs * 1000, next = t0 + 10000;
    volatile DWORD sink = 0;
    DWORD n = 0, i;

    for( ;; ) {
        for( i = 0; i < 4096; ++i ) {
            sink += i;
        }
        ++n;
        DWORD now = GetTickCount();
        if( (LONG)( now - next ) >= 0 ) {
            append( name, line, wsprintfA( line, "%5lu %8lu\r\n", ( now - t0 ) / 1000, n ) );
            n = 0;
            next += 10000;
            if( (LONG)( now - end ) >= 0 ) {
                break;
            }
        }
    }
    ExitProcess( 0 );
}
