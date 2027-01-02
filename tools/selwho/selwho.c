/* Reads what a 16-bit selector points at: base, limit, type, then the whole segment to a file. Changes nothing. */
#include <windows.h>
static HANDLE o;
static void say( const char *f, DWORD a, DWORD b, DWORD c ) { char s[160]; DWORD n; wsprintfA( s, f, a, b, c ); WriteFile( o, s, lstrlenA( s ), &n, NULL ); }
static DWORD hex( const char *p ) { DWORD v = 0; for( ; *p; p++ ) { char c = *p | 32; if( c >= '0' && c <= '9' ) v = v * 16 + c - '0'; else if( c >= 'a' && c <= 'f' ) v = v * 16 + c - 'a' + 10; else break; } return v; }
void entry( void )
{
    char *a = GetCommandLineA(); LDT_ENTRY e; DWORD sel, base, lim, n, i; HANDLE f; static BYTE b[65536];
    o = GetStdHandle( STD_OUTPUT_HANDLE );
    while( *a && *a != ' ' ) a++; while( *a == ' ' ) a++;
    sel = hex( a );
    if( !sel || !GetThreadSelectorEntry( GetCurrentThread(), sel, &e ) ) { say( "no entry for %lX, error %lu\r\n", sel, GetLastError(), 0 ); ExitProcess( 1 ); }
    base = e.BaseLow | (DWORD)e.HighWord.Bytes.BaseMid << 16 | (DWORD)e.HighWord.Bytes.BaseHi << 24;
    lim = e.LimitLow | (DWORD)e.HighWord.Bits.LimitHi << 16;
    say( "selector %lX base %08lX limit %lX\r\n", sel, base, lim );
    say( "type %lX present %lu\r\n", e.HighWord.Bits.Type, e.HighWord.Bits.Pres, 0 );
    if( lim > 65535 ) lim = 65535;
    for( i = 0; i <= lim; i += 4096 ) { n = lim + 1 - i; if( n > 4096 ) n = 4096; if( IsBadReadPtr( (void *)(base + i), n ) ) { say( "not readable at +%lX\r\n", i, 0, 0 ); break; } { BYTE *d = b + i; const BYTE *q = (const BYTE *)(base + i); DWORD k = n; __asm__ __volatile__( "cld; rep movsb" : "+D"(d), "+S"(q), "+c"(k) : : "memory" ); } }
    f = CreateFileA( "C:\\WINDOWS\\TEMP\\SEL.BIN", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    WriteFile( f, b, lim + 1, &n, NULL ); CloseHandle( f );
    say( "wrote %lu bytes\r\n", n, 0, 0 ); ExitProcess( 0 );
}
