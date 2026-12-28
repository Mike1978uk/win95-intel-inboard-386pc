/* GAPS seconds file - how long Windows was frozen.
 * Reads the clock without pause and notes every gap over 100 ms: time in which no program ran. A
 * driver that waits inside itself shows as gaps; a program that waits for a slow drive does not.
 * Build: gcc -Os -march=i386 -nostdlib -ffreestanding -mwindows -e _start -o GAPS.EXE gaps.c -lkernel32 -luser32 */
#include <windows.h>

void start( void ) __asm__( "_start" );
void start( void )
{
    char *c = GetCommandLineA(), out[1024];
    DWORD secs = 0, t0, t, last, g, n = 0, worst = 0, sum = 0, got;
    HANDLE f;

    if( *c == '"' ) { ++c; while( *c && *c != '"' ) ++c; if( *c ) ++c; }
    else while( *c && *c != ' ' ) ++c;
    while( *c == ' ' ) ++c;
    while( *c >= '0' && *c <= '9' ) secs = secs * 10 + (*c++ - '0');
    while( *c == ' ' ) ++c;
    t0 = last = GetTickCount();
    while( (t = GetTickCount()) - t0 < secs * 1000 ) {
        g = t - last;
        last = t;
        if( g > 100 ) { ++n; sum += g; if( g > worst ) worst = g; }
    }
    wsprintfA( out, "%lu s: %lu gaps over 100 ms, longest %lu ms, %lu ms in all\r\nEND\r\n", secs, n, worst, sum );
    f = CreateFileA( c, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    WriteFile( f, out, lstrlenA( out ), &got, NULL );
    CloseHandle( f );
    ExitProcess( 0 );
}
