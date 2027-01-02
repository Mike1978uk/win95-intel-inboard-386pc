/* DRVNULL driver.drv: does a display driver survive the calls GDI makes after the screen has closed?
   Loads a copy that is never enabled, so its screen pointer is NULL as after Disable, and calls the entries that
   hand that pointer on. Each line of C:\WINDOWS\TEMP\DRVNULL.TXT is written before the call it names, so after a
   fault the last line names it. Make the copy with copydrv.py: Windows loads a module name only once. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef DWORD (FAR PASCAL *RO)( LPVOID, WORD, LPVOID, LPVOID, LPVOID );
typedef WORD (FAR PASCAL *GP)( WORD, WORD, LPVOID );
typedef WORD (FAR PASCAL *PT)( LPVOID );
typedef WORD (FAR PASCAL *EO)( LPVOID, WORD, FARPROC, LPVOID );
static char buf[2048], out[2048]; static BYTE dev[512];
static unsigned getsp( void );
#pragma aux getsp = "mov ax,sp" value [ax];
int PASCAL WinMain( HINSTANCE h, HINSTANCE p, LPSTR cmd, int show )
{
    HINSTANCE m; RO ro; GP gp; PT st, gt; EO eo; FILE *f; int i; unsigned s0, s1; DWORD r;
    static int styles[] = { 1, 2, 5 };
    f = fopen( "C:\\WINDOWS\\TEMP\\DRVNULL.TXT", "wt" ); SetErrorMode( SEM_NOOPENFILEERRORBOX );
    m = LoadLibrary( cmd ); fprintf( f, "%s handle %04X\n", (char *)_fstrcpy( out, cmd ), m ); fflush( f );
    if( (UINT)m < 32 ) { fclose( f ); return 1; }
    ro = (RO)GetProcAddress( m, MAKEINTRESOURCE( 10 ) ); eo = (EO)GetProcAddress( m, MAKEINTRESOURCE( 7 ) );
    gp = (GP)GetProcAddress( m, MAKEINTRESOURCE( 23 ) ); st = (PT)GetProcAddress( m, MAKEINTRESOURCE( 24 ) ); gt = (PT)GetProcAddress( m, MAKEINTRESOURCE( 25 ) );
    fprintf( f, "entries %lp %lp %lp %lp %lp\n", ro, eo, gp, st, gt ); fflush( f );
    for( i = 0; i < 3; i++ ) {
        memset( buf, 0, sizeof buf );
        if( styles[i] == 5 ) { int *w = (int *)buf; w[1] = 64; w[2] = 64; w[3] = 64; buf[8] = 1; buf[9] = 8; }
        fprintf( f, "realize style %d: ", styles[i] ); fflush( f );
        s0 = getsp(); r = ro( dev, styles[i], buf, out, NULL ); s1 = getsp();
        fprintf( f, "answer %u stack %s\n", (WORD)r, s0 == s1 ? "ok" : "WRONG" ); fflush( f );
    }
    fprintf( f, "get palette: " ); fflush( f ); s0 = getsp(); gp( 0, 16, out ); s1 = getsp(); fprintf( f, "stack %s\n", s0 == s1 ? "ok" : "WRONG" ); fflush( f );
    fprintf( f, "get translate: " ); fflush( f ); s0 = getsp(); gt( out ); s1 = getsp(); fprintf( f, "stack %s\n", s0 == s1 ? "ok" : "WRONG" ); fflush( f );
    fprintf( f, "set translate: " ); fflush( f ); s0 = getsp(); st( out ); s1 = getsp(); fprintf( f, "stack %s\n", s0 == s1 ? "ok" : "WRONG" ); fflush( f );
    fprintf( f, "enum: " ); fflush( f ); s0 = getsp(); eo( dev, 1, NULL, out ); s1 = getsp(); fprintf( f, "stack %s\n", s0 == s1 ? "ok" : "WRONG" );
    fprintf( f, "DONE\n" ); fclose( f ); FreeLibrary( m ); return 0;
}
