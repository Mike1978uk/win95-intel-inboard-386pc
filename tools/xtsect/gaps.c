/* GAPS seconds file - how long Windows was frozen, and a count of the stops by length.
 * Reads the clock without pause and notes every gap over 100 ms: time in which no program ran. A
 * driver that waits inside itself shows as gaps; a program that waits for a slow drive does not.
 * The counts by length use the performance counter: GetTickCount moves in steps of a timer tick.
 * Build: gcc -Os -march=i386 -nostdlib -ffreestanding -mwindows -e _start -o GAPS.EXE gaps.c -lkernel32 -luser32 */
#include <windows.h>

void start( void ) __asm__( "_start" );
void start( void )
{
    char *c = GetCommandLineA(), out[1024];
    DWORD secs = 0, t0, t, last, g, n = 0, worst = 0, sum = 0, got;
    static const DWORD top[9] = { 5, 10, 20, 35, 50, 70, 100, 200, 0xFFFFFFFF };
    static DWORD cnt[9], tot[9];
    LARGE_INTEGER qf, q0, q;
    char *p;
    int i;
    HANDLE f;

    if( *c == '"' ) { ++c; while( *c && *c != '"' ) ++c; if( *c ) ++c; }
    else while( *c && *c != ' ' ) ++c;
    while( *c == ' ' ) ++c;
    while( *c >= '0' && *c <= '9' ) secs = secs * 10 + (*c++ - '0');
    while( *c == ' ' ) ++c;
    QueryPerformanceFrequency( &qf );
    QueryPerformanceCounter( &q0 );
    t0 = last = GetTickCount();
    while( (t = GetTickCount()) - t0 < secs * 1000 ) {
        g = t - last;
        last = t;
        if( g > 100 ) { ++n; sum += g; if( g > worst ) worst = g; }
        QueryPerformanceCounter( &q );
        g = (q.LowPart - q0.LowPart) / (qf.LowPart / 1000);
        q0 = q;
        if( g >= 2 ) { for( i = 0; g >= top[i]; ++i ) ; ++cnt[i]; tot[i] += g; }
    }
    wsprintfA( out, "%lu s: %lu gaps over 100 ms, longest %lu ms, %lu ms in all\r\n", secs, n, worst, sum );
    p = out + lstrlenA( out );
    for( i = 0; i < 9; ++i ) {
        if( i < 8 ) wsprintfA( p, "  under %3lu ms: %5lu stops, %6lu ms\r\n", top[i], cnt[i], tot[i] );
        else wsprintfA( p, "  longer      : %5lu stops, %6lu ms\r\nEND\r\n", cnt[i], tot[i] );
        p += lstrlenA( p );
    }
    f = CreateFileA( c, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    WriteFile( f, out, lstrlenA( out ), &got, NULL );
    CloseHandle( f );
    ExitProcess( 0 );
}
