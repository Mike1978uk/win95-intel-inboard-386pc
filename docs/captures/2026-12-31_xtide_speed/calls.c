/* CALLS.EXE - what one cached file call costs, by size, against a plain copy (#57). */
#include <windows.h>
static BYTE a[65536], b[65536];
static LARGE_INTEGER q; static HANDLE con;
void *memset( void *d, int c, unsigned n ) { BYTE *p = d; while( n-- ) *p++ = (BYTE)c; return d; }
static void say( const char *f, ... ){ char l[200]; DWORD n; va_list v; va_start(v,f); n=wvsprintfA(l,f,v); va_end(v); WriteFile(con,l,n,&n,NULL); }
static DWORD us( LARGE_INTEGER *t0 ){ LARGE_INTEGER t; QueryPerformanceCounter(&t); return (DWORD)((t.QuadPart-t0->QuadPart)*1000000/q.QuadPart); }
#define N 512
#define T(name,...) { LARGE_INTEGER t; DWORD i,u; QueryPerformanceCounter(&t); for(i=0;i<N;i++){ __VA_ARGS__; } u=us(&t); say("  %s: %lu us each\r\n",name,u/N); }
void entry( void )
{
    static const DWORD sz[] = { 1, 512, 2048, 4096, 16384, 65536 };
    HANDLE h; DWORD g; int k; char nm[40];
    con = GetStdHandle( STD_OUTPUT_HANDLE ); QueryPerformanceFrequency( &q );
    h = CreateFileA( "C:\\WINDOWS\\TEMP\\CALLS.TMP", GENERIC_READ|GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL );
    if( h == INVALID_HANDLE_VALUE ) ExitProcess( 1 );
    WriteFile( h, a, 65536, &g, NULL ); FlushFileBuffers( h );
    T( "clock read", { LARGE_INTEGER x; QueryPerformanceCounter( &x ); } )
    T( "GetFileType", GetFileType( h ) )
    T( "seek", SetFilePointer( h, 0, NULL, FILE_BEGIN ) )
    T( "GetFileSize", GetFileSize( h, NULL ) )
    for( k = 0; k < 6; k++ ) {
        SetFilePointer( h, 0, NULL, FILE_BEGIN ); ReadFile( h, b, sz[k], &g, NULL );
        wsprintfA( nm, "seek + read %lu", sz[k] );
        T( nm, { SetFilePointer( h, 0, NULL, FILE_BEGIN ); ReadFile( h, b, sz[k], &g, NULL ); } )
    }
    T( "plain copy 4096", { DWORD c = 1024, *s = (DWORD*)a, *d = (DWORD*)b; __asm__ volatile( "cld; rep movsl" : "+c"(c), "+S"(s), "+D"(d) :: "memory" ); } )
    T( "plain copy 65536", { DWORD c = 16384, *s = (DWORD*)a, *d = (DWORD*)b; __asm__ volatile( "cld; rep movsl" : "+c"(c), "+S"(s), "+D"(d) :: "memory" ); } )
    CloseHandle( h ); ExitProcess( 0 );
}
