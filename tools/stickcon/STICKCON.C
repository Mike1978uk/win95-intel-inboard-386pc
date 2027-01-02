/* STICKCON: a Win32 console program to end from outside, to see whether Windows 95 removes the
 * DOS session it made for it.
 *
 *   STICKCON sleep|busy|print|disk [seconds]
 *
 * Exit code 0 if it was left to finish. */
#include <windows.h>

static void say( const char *s )
{
    DWORD n;
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), s, lstrlenA( s ), &n, NULL );
}

int main( int argc, char **argv )
{
    static char buf[16384];
    char        mode = argc > 1 ? argv[1][0] : 's';
    DWORD       ms = 1000, t0 = GetTickCount(), n;
    HANDLE      f;
    const char *p;

    if( argc > 2 ) { for( ms = 0, p = argv[2]; *p; p++ ) ms = ms * 10 + (*p - '0'); ms *= 1000; }
    say( "started\r\n" );
    while( GetTickCount() - t0 < ms ) {
        if( mode == 's' ) Sleep( 100 );
        else if( mode == 'p' ) say( "line\r\n" );
        else if( mode == 'd' ) {
            f = CreateFileA( "C:\\WINDOWS\\SYSTEM\\VMM32.VXD", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                             OPEN_EXISTING, FILE_FLAG_NO_BUFFERING, NULL );
            if( f == INVALID_HANDLE_VALUE ) { say( "cannot open\r\n" ); return( 2 ); }
            while( GetTickCount() - t0 < ms && ReadFile( f, buf, sizeof( buf ), &n, NULL ) && n ) ;
            CloseHandle( f );
        }
    }
    say( "finished\r\n" );
    return( 0 );
}
