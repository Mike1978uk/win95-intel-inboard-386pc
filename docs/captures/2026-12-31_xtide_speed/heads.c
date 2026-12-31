/* HEADS.EXE - what read-ahead does to programs that read a little of many files (#57). */
#include <windows.h>
static BYTE b[65536]; static LARGE_INTEGER q; static HANDLE con;
static char names[180][64]; static int count;
void *memset( void *d, int c, unsigned n ) { BYTE *p = d; while( n-- ) *p++ = (BYTE)c; return d; }
static void say( const char *f, ... ){ char l[200]; DWORD n; va_list v; va_start(v,f); n=wvsprintfA(l,f,v); va_end(v); WriteFile(con,l,n,&n,NULL); }
static DWORD us( LARGE_INTEGER *t0 ){ LARGE_INTEGER t; QueryPerformanceCounter(&t); return (DWORD)((t.QuadPart-t0->QuadPart)*1000000/q.QuadPart); }
static HANDLE op( int i ){ return CreateFileA( names[i], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL ); }
static void find( const char *pat )
{
    WIN32_FIND_DATAA f; HANDLE h = FindFirstFileA( pat, &f );
    if( h == INVALID_HANDLE_VALUE ) return;
    do if( f.nFileSizeLow > 70000 && count < 180 && lstrlenA( f.cFileName ) < 40 )
        wsprintfA( names[count++], "C:\\WINDOWS\\SYSTEM\\%s", f.cFileName );
    while( FindNextFileA( h, &f ) );
    FindClose( h );
}
/* pieces of `piece` bytes from the start; hdr: DOS header, then the PE header it points at */
static void pass( const char *what, int from, int n, int hdr, DWORD piece, int pieces )
{
    LARGE_INTEGER t; DWORD g, u, open_us = 0, rd = 0; int i, k;
    for( i = from; i < from + n && i < count; i++ ) {
        HANDLE h;
        QueryPerformanceCounter( &t ); h = op( i ); open_us += us( &t );
        if( h == INVALID_HANDLE_VALUE ) continue;
        QueryPerformanceCounter( &t );
        if( hdr ) { ReadFile( h, b, 64, &g, NULL ); SetFilePointer( h, *(LONG*)(b+60), NULL, FILE_BEGIN ); ReadFile( h, b, 248, &g, NULL ); }
        else for( k = 0; k < pieces; k++ ) ReadFile( h, b, piece, &g, NULL );
        u = us( &t ); rd += u; CloseHandle( h );
    }
    n = i - from; if( n > 0 ) say( "  %s: %d files, open %lu us, read %lu us each\r\n", what, n, open_us / n, rd / n );
}
void entry( void )
{
    con = GetStdHandle( STD_OUTPUT_HANDLE ); QueryPerformanceFrequency( &q );
    find( "C:\\WINDOWS\\SYSTEM\\*.DLL" ); find( "C:\\WINDOWS\\SYSTEM\\*.OCX" );
    say( "%d files over 70 KB\r\n", count );
    pass( "header only", 0, 30, 1, 0, 0 );
    pass( "first 8 KB in 512s", 30, 30, 0, 512, 16 );
    pass( "first 16 KB in 4 KB", 60, 30, 0, 4096, 4 );
    pass( "first 64 KB in 4 KB", 90, 20, 0, 4096, 16 );
    ExitProcess( 0 );
}
