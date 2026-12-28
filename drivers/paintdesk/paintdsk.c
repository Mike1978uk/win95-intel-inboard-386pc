/* PAINTDSK          paints the desktop; run again after editing PAINTDSK.INI
 * PAINTDSK off      puts the plain desktop back and unloads PAINTDSK.DLL
 *
 * Exit code: 0 done, 1 no desktop window, 2 no PAINTDSK.DLL, 3 no answer from the desktop.
 * It ends at once: the DLL does the painting, inside Explorer. */
#include <windows.h>

#define CMD_ON   1
#define CMD_OFF  2
#define CMD_STATE 3
#define ANSWER   0x50444B31L

static HWND find( void )
{
    HWND w = FindWindowA( "Progman", NULL );
    if( w ) w = FindWindowExA( w, NULL, "SHELLDLL_DefView", NULL );
    if( w ) w = FindWindowExA( w, NULL, "SysListView32", NULL );
    return( w );
}

/* Is the desktop ours? */
static BOOL painted( HWND w, UINT m )
{
    DWORD got = 0;
    return( SendMessageTimeoutA( w, m, CMD_STATE, 0, SMTO_NORMAL, 5000, &got ) && got == ANSWER );
}

static int run( BOOL off )
{
    HWND      w = find();
    UINT      m = RegisterWindowMessageA( "PaintDeskCommand" );
    HINSTANCE dll;
    HOOKPROC  proc;
    HHOOK     hook;
    char      path[MAX_PATH];
    DWORD     t0;
    int       n;

    if( !w ) return( 1 );
    if( off && !painted( w, m ) ) return( 0 );
    /* The DLL beside this program, whatever the current folder is. */
    n = GetModuleFileNameA( NULL, path, sizeof( path ) );
    lstrcpyA( path + n - 3, "DLL" );
    dll = LoadLibraryA( path );
    if( !dll ) return( 2 );
    proc = (HOOKPROC)(void *)GetProcAddress( dll, "PaintDeskHook" );
    hook = proc ? SetWindowsHookExA( WH_GETMESSAGE, proc, dll, GetWindowThreadProcessId( w, NULL ) ) : NULL;
    if( !hook ) return( 2 );
    /* Posted, not sent: Windows 95 calls this kind of hook only for a message taken from the queue.
     * The hook stays until the desktop has changed hands, since it keeps the DLL loaded there. */
    PostMessageA( w, m, off ? CMD_OFF : CMD_ON, 0 );
    t0 = GetTickCount();
    while( (n = painted( w, m )) == off && GetTickCount() - t0 < 30000 ) Sleep( 50 );
    UnhookWindowsHookEx( hook );
    return( n == off ? 3 : 0 );
}

void entry( void )
{
    const char *p = GetCommandLineA();
    BOOL        off = FALSE;
    int         n;

    for( n = lstrlenA( p ); n > 0 && p[n - 1] == ' '; n-- ) {}
    if( n > 4 && p[n - 4] == ' ' && (p[n - 3] | 32) == 'o' && (p[n - 2] | 32) == 'f' && (p[n - 1] | 32) == 'f' ) off = TRUE;
    ExitProcess( run( off ) );
}
