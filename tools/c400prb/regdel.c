/* REGDEL: delete one value under HKEY_LOCAL_MACHINE (#61). Windows 95's REGEDIT cannot.
 *
 *   REGDEL <key under HKLM> <value>
 *
 * Exit 0 deleted, 1 not there, 2 error. No C runtime: MinGW's startup code carries i686
 * instructions (CMOV) that fault on the Inboard's 386.
 *
 *   gcc -Os -s -march=i386 -nostdlib -ffreestanding -e _entry -o REGDEL.EXE regdel.c -lkernel32 -ladvapi32 */
#include <windows.h>

static void say( const char *s )
{
    DWORD n, len = 0;

    while( s[len] ) ++len;
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), s, len, &n, NULL );
}

/* Next argument of a command line: spaces separate, double quotes group. */
static char *arg( char **p )
{
    char *s = *p, *start;

    while( *s == ' ' || *s == '\t' ) ++s;
    if( !*s ) return( NULL );
    if( *s == '"' ) {
        start = ++s;
        while( *s && *s != '"' ) ++s;
    } else {
        start = s;
        while( *s && *s != ' ' && *s != '\t' ) ++s;
    }
    if( *s ) *s++ = 0;
    *p = s;
    return( start );
}

void entry( void )
{
    char *line = GetCommandLineA(), *key, *val;
    HKEY  k;
    LONG  r;

    arg( &line );                       /* the program name */
    key = arg( &line );
    val = arg( &line );
    if( !key || !val ) {
        say( "REGDEL key value\r\n" );
        ExitProcess( 2 );
    }
    if( RegOpenKeyExA( HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &k ) != ERROR_SUCCESS ) {
        say( "cannot open key\r\n" );
        ExitProcess( 2 );
    }
    r = RegDeleteValueA( k, val );
    RegCloseKey( k );
    if( r == ERROR_FILE_NOT_FOUND ) {
        say( "not there\r\n" );
        ExitProcess( 1 );
    }
    if( r != ERROR_SUCCESS ) {
        say( "delete failed\r\n" );
        ExitProcess( 2 );
    }
    say( "deleted\r\n" );
    ExitProcess( 0 );
}
