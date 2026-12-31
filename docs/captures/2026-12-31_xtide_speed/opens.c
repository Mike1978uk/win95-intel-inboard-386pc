/* OPENS.EXE - does opening a file cost more the later it sits in its folder (#57)?
 * Opens the same file 20 times in a row, so the disk cache holds whatever it can. */
#include <windows.h>
static LARGE_INTEGER q; static HANDLE con; static char nm[4096][16]; static int count;
static WIN32_FIND_DATAA f;
void *memset( void *d, int c, unsigned n ) { BYTE *p = d; while( n-- ) *p++ = (BYTE)c; return d; }
static void say( const char *s, ... ){ char l[200]; DWORD n; va_list v; va_start(v,s); n=wvsprintfA(l,s,v); va_end(v); WriteFile(con,l,n,&n,NULL); }
static DWORD us( LARGE_INTEGER *t0 ){ LARGE_INTEGER t; QueryPerformanceCounter(&t); return (DWORD)((t.QuadPart-t0->QuadPart)*1000000/q.QuadPart); }
static void folder( const char *dir )
{
    char p[300]; HANDLE h; LARGE_INTEGER t; int k, i; DWORD first, u;
    wsprintfA( p, "%s\\*.*", dir ); count = 0; QueryPerformanceCounter( &t );
    h = FindFirstFileA( p, &f ); if( h == INVALID_HANDLE_VALUE ) return;
    do if( !(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && count < 4096 )
        lstrcpynA( nm[count++], f.cAlternateFileName[0] ? f.cAlternateFileName : f.cFileName, 16 );
    while( FindNextFileA( h, &f ) ); FindClose( h );
    say( "%s: %d files, listed in %lu ms\r\n", dir, count, us( &t ) / 1000 );
    for( k = 0; k <= 4 && count; k++ ) {
        i = (count - 1) * k / 4; wsprintfA( p, "%s\\%s", dir, nm[i] );
        QueryPerformanceCounter( &t ); h = CreateFileA( p, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL ); first = us( &t );
        if( h != INVALID_HANDLE_VALUE ) CloseHandle( h );
        QueryPerformanceCounter( &t );
        for( int j = 0; j < 20; j++ ) { h = CreateFileA( p, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL ); if( h != INVALID_HANDLE_VALUE ) CloseHandle( h ); }
        u = us( &t ) / 20; say( "  file %4d: first open %lu us, then %lu us (with close)\r\n", i + 1, first, u );
    }
    wsprintfA( p, "%s\\NOSUCH.XYZ", dir ); QueryPerformanceCounter( &t );
    for( k = 0; k < 20; k++ ) CreateFileA( p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    say( "  no such file: %lu us\r\n", us( &t ) / 20 );
}
void entry( void ){ con = GetStdHandle( STD_OUTPUT_HANDLE ); QueryPerformanceFrequency( &q ); folder( "C:\\WINDOWS\\SYSTEM" ); folder( "C:\\WINDOWS" ); folder( "C:\\WINDOWS\\COMMAND" ); ExitProcess( 0 ); }
