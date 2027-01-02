/* DOSEND: ends DOS sessions that no longer answer, through DOSEND.VXD beside it.
 *
 *   DOSEND            lists them and offers to end them all (a window, for someone at the screen)
 *   DOSEND list       their ids, on standard output
 *   DOSEND fail <id>  types F: the answer to "Abort, Retry, Fail?"
 *   DOSEND exit <id>  types EXIT and Enter: leaves a command prompt
 *   DOSEND end <id>   F, then EXIT, until it has gone
 *   DOSEND spare      closes the hidden session Windows keeps ready for the next DOS program, and no
 *                     other. Last step before a shutdown: a DOS program started after it can crash Windows
 *   <id> may be "all".  Exit code: sessions left, 255 when the driver would not load.
 *
 * A Windows program, not a console one: a console program needs a DOS session of its own, which is
 * what may be stuck. */
#include <windows.h>

#define OP_LIST  1
#define OP_KEYS  2
#define MAX_VMS  16
#define PASSES   3
#define KEY_WAIT_MS   1000
#define KEY_TRIES     8

static HANDLE vxd = INVALID_HANDLE_VALUE;
static DWORD  vms[MAX_VMS * 2];

static void say( const char *s )
{
    HANDLE h = GetStdHandle( STD_OUTPUT_HANDLE );
    DWORD  n;
    if( h && h != INVALID_HANDLE_VALUE ) WriteFile( h, s, lstrlenA( s ), &n, NULL );
}

static int list( void )
{
    DWORD got = 0;
    if( !DeviceIoControl( vxd, OP_LIST, NULL, 0, vms, sizeof( vms ), &got, NULL ) ) return( 0 );
    return( (int)(got / 8) );
}

static BOOL there( DWORD id )
{
    int i, n = list();
    for( i = 0; i < n; i++ ) if( vms[i * 2] == id ) return( TRUE );
    return( FALSE );
}

static BOOL gone( DWORD id, DWORD ms )
{
    DWORD t0 = GetTickCount();
    do {
        if( !there( id ) ) return( TRUE );
        Sleep( 100 );
    } while( GetTickCount() - t0 < ms );
    return( FALSE );
}

static void keys( DWORD id, const DWORD *k, DWORD n )
{
    DWORD b[2 + 15], i, got;
    b[0] = id; b[1] = n;
    for( i = 0; i < n; i++ ) b[2 + i] = k[i];
    DeviceIoControl( vxd, OP_KEYS, b, 8 + n * 4, NULL, 0, &got, NULL );
}

static void type_fail( DWORD id ) { static const DWORD k[] = { 0x2146 }; keys( id, k, 1 ); }
static void type_exit( DWORD id )
{
    static const DWORD k[] = { 0x011B, 0x1245, 0x2D58, 0x1749, 0x1454, 0x1C0D };  /* Esc clears the line */
    keys( id, k, 6 );
}
/* what: f, x, or e for both */
static BOOL end_one( DWORD id, char what )
{
    int i;

    /* More than once: DOS drops keys typed before its question appears, and one command can ask again */
    if( what == 'f' || what == 'e' )
        for( i = 0; i < KEY_TRIES; i++ ) { type_fail( id ); if( gone( id, KEY_WAIT_MS ) ) return( TRUE ); }
    if( what == 'x' || what == 'e' ) { type_exit( id ); if( gone( id, 3 * KEY_WAIT_MS ) ) return( TRUE ); }
    return( FALSE );
}

/* Windows 95 keeps one DOS session ready for the next console program: a DOS window that is hidden and
 * has no title. It stops a shutdown, which asks for it to be quit. Ending its host process, or sending
 * it WM_QUIT, leaves it half closed and no DOS program can start: it must be closed and told Yes. */
#define SPARE_WAIT_MS 10000

static HWND spare;

static BOOL CALLBACK find_spare( HWND w, LPARAM unused )
{
    char cls[8], title[4];
    (void)unused;
    GetClassNameA( w, cls, sizeof( cls ) );
    if( lstrcmpiA( cls, "tty" ) || IsWindowVisible( w ) ) return( TRUE );
    title[0] = 0;
    GetWindowTextA( w, title, sizeof( title ) );
    if( title[0] ) return( TRUE );
    spare = w;
    return( FALSE );
}

static BOOL CALLBACK say_yes( HWND w, LPARAM pid )
{
    char  cls[8];
    DWORD owner = 0;
    GetWindowThreadProcessId( w, &owner );
    if( owner != (DWORD)pid ) return( TRUE );
    GetClassNameA( w, cls, sizeof( cls ) );
    if( !lstrcmpA( cls, "#32770" ) && GetDlgItem( w, IDYES ) ) PostMessageA( w, WM_COMMAND, IDYES, 0 );
    return( TRUE );
}

static void close_spares( void )
{
    DWORD pid, t0;
    int   i;

    for( i = 0; i < MAX_VMS; i++ ) {
        spare = NULL;
        EnumWindows( find_spare, 0 );
        if( !spare ) return;
        GetWindowThreadProcessId( spare, &pid );
        PostMessageA( spare, WM_CLOSE, 0, 0 );
        for( t0 = GetTickCount(); IsWindow( spare ) && GetTickCount() - t0 < SPARE_WAIT_MS; Sleep( 100 ) )
            EnumWindows( say_yes, (LPARAM)pid );
        if( IsWindow( spare ) ) { say( "the spare session would not close\r\n" ); return; }
        say( "spare session closed\r\n" );
    }
}

static const char *word( const char *p, char *out, int max )
{
    int i = 0;
    while( *p == ' ' ) p++;
    while( *p && *p != ' ' ) { if( i < max - 1 ) out[i++] = *p; p++; }
    out[i] = 0;
    return( p );
}

static DWORD number( const char *s )
{
    DWORD v = 0;
    while( *s >= '0' && *s <= '9' ) v = v * 10 + (DWORD)(*s++ - '0');
    return( v );
}

static int run( void )
{
    char  path[MAX_PATH + 8], verb[16], who[16], line[160];
    const char *p = GetCommandLineA();
    DWORD ids[MAX_VMS];
    int   i, n, pass, left, before = 0;
    BOOL  done;
    char  what;

    if( *p == '"' ) { p++; while( *p && *p != '"' ) p++; if( *p ) p++; }
    else while( *p && *p != ' ' ) p++;
    p = word( p, verb, sizeof( verb ) );
    word( p, who, sizeof( who ) );

    lstrcpyA( path, "\\\\.\\" );
    n = (int)GetModuleFileNameA( NULL, path + 4, MAX_PATH );
    if( n < 4 ) return( 255 );
    lstrcpyA( path + 4 + n - 3, "VXD" );
    vxd = CreateFileA( path, 0, 0, NULL, 0, FILE_FLAG_DELETE_ON_CLOSE, NULL );
    if( vxd == INVALID_HANDLE_VALUE ) {
        wsprintfA( line, "DOSEND.VXD did not load, error %lu\r\n", GetLastError() );
        say( line );
        if( !verb[0] ) MessageBoxA( NULL, line, "End DOS sessions", MB_OK | MB_ICONSTOP );
        return( 255 );
    }
    if( verb[0] == 's' ) {
        close_spares();
        Sleep( 500 );                   /* the session ends a little after its window */
        verb[0] = 'l';
    }
    n = list();
    if( !verb[0] ) {
        wsprintfA( line, n ? "%d DOS session(s) open. End them all?\n\nAnything unsaved in them is lost."
                           : "No DOS sessions are open.", n );
        if( MessageBoxA( NULL, line, "End DOS sessions", n ? MB_OKCANCEL | MB_ICONWARNING : MB_OK ) != IDOK || !n )
            return( n );
        verb[0] = 'e'; who[0] = 'a';
    }
    what = verb[0] == 'e' && verb[1] == 'x' ? 'x' : verb[0];
    if( what != 'l' && what != 'f' && what != 'x' && what != 'e' ) {
        say( "DOSEND list | fail <id> | exit <id> | end <id> | spare   (id or \"all\")\r\n" );
        return( n );
    }
    for( i = 0; i < n; i++ ) {
        ids[i] = vms[i * 2];
        if( what == 'l' ) { wsprintfA( line, "session %lu  status %08lX\r\n", ids[i], vms[i * 2 + 1] ); say( line ); }
    }
    /* One session waiting inside DOS holds up the others, so go round again while that frees some */
    for( pass = 0; what != 'l' && pass < PASSES; pass++ ) {
        left = 0;
        for( i = 0; i < n; i++ ) {
            if( !ids[i] || (who[0] != 'a' && number( who ) != ids[i]) ) continue;
            done = end_one( ids[i], what );
            wsprintfA( line, "session %lu: %s\r\n", ids[i], done ? "ended" : "still there" );
            say( line );
            if( done ) ids[i] = 0; else left++;
        }
        if( !left || left == before ) break;
        before = left;
    }
    n = list();
    wsprintfA( line, "%d open\r\n", n );
    say( line );
    return( n );
}

void entry( void )
{
    int r = run();
    if( vxd != INVALID_HANDLE_VALUE ) CloseHandle( vxd );
    ExitProcess( (UINT)r );
}
