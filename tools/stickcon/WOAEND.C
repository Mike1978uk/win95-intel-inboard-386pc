/* WOAEND: shows the DOS session hosts (WINOA386.MOD) with their parents and windows, hidden ones too,
 * and ends one by a chosen method.
 *
 *   WOAEND list | show|close|yes|ok|quit|term <pid>      pid in hex, as PS shows it
 *
 * idle closes the spare session Windows keeps, and nothing else; safe to repeat.
 * run <ms in hex> starts STICKCON and ends it after that long.
 * yes and ok answer a question the host has on the screen.
 *
 * A window program: a console one would need a DOS session of its own. */
#include <windows.h>
#include <tlhelp32.h>

static char  line[400];
static DWORD want;
static UINT  message, button;

static void say( const char *s )
{
    DWORD n;
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), s, lstrlenA( s ), &n, NULL );
}

static BOOL CALLBACK child( HWND w, LPARAM unused )
{
    char cls[40], title[200];
    (void)unused;
    GetClassNameA( w, cls, sizeof( cls ) );
    title[0] = 0;
    GetWindowTextA( w, title, sizeof( title ) );
    wsprintfA( line, "    control %d class %s \"%s\"\r\n", GetDlgCtrlID( w ), cls, title );
    say( line );
    return( TRUE );
}

static BOOL CALLBACK window( HWND w, LPARAM list )
{
    char  cls[64], title[80];
    DWORD pid = 0, tid = GetWindowThreadProcessId( w, &pid );
    if( want && pid != want ) return( TRUE );
    GetClassNameA( w, cls, sizeof( cls ) );
    title[0] = 0;
    GetWindowTextA( w, title, sizeof( title ) );
    if( list && !want && lstrcmpiA( cls, "tty" ) ) return( TRUE );
    wsprintfA( line, "  window %04X pid %08lX thread %08lX class %s visible %d enabled %d \"%s\"\r\n",
               (UINT)w, pid, tid, cls, IsWindowVisible( w ), IsWindowEnabled( w ), title );
    say( line );
    if( !lstrcmpA( cls, "#32770" ) ) {
        EnumChildWindows( w, child, 0 );
        if( message == WM_COMMAND ) PostMessageA( w, WM_COMMAND, button, 0 );
    }
    if( message == WM_CLOSE && !lstrcmpiA( cls, "tty" ) ) PostMessageA( w, WM_CLOSE, 0, 0 );
    if( message == WM_QUIT ) PostThreadMessageA( tid, WM_QUIT, 0, 0 );
    return( TRUE );
}

/* Start STICKCON hidden and end it after ms, as the agent does at its time limit. */
static void run( DWORD ms )
{
    STARTUPINFOA        st;
    PROCESS_INFORMATION pi;
    char                cmd[] = "C:\\WINDOWS\\TEMP\\STICKCON.EXE sleep 60";
    DWORD               t0 = GetTickCount(), t1;

    ZeroMemory( &st, sizeof( st ) );
    st.cb = sizeof( st );
    st.dwFlags = STARTF_USESHOWWINDOW;
    st.wShowWindow = SW_HIDE;
    if( !CreateProcessA( NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &st, &pi ) ) { say( "no start\r\n" ); return; }
    t1 = GetTickCount();
    Sleep( ms );
    TerminateProcess( pi.hProcess, 1 );
    wsprintfA( line, "CreateProcess %lu ms, pid %08lX ended after %lu\r\n", t1 - t0, pi.dwProcessId, GetTickCount() - t1 );
    say( line );
    WaitForSingleObject( pi.hProcess, 3000 );
    CloseHandle( pi.hProcess );
    CloseHandle( pi.hThread );
}

/* The spare session Windows 95 keeps for the next console program: a DOS window that is hidden and has no
 * title. Left open it stops a shutdown with a question nobody can see is coming. */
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

/* Exit code: 0 none left, 1 one would not close. */
static int tidy( void )
{
    DWORD pid, t0;
    int   closed = 0;

    for( ;; ) {
        spare = NULL;
        EnumWindows( find_spare, 0 );
        if( !spare ) break;
        GetWindowThreadProcessId( spare, &pid );
        PostMessageA( spare, WM_CLOSE, 0, 0 );
        for( t0 = GetTickCount(); IsWindow( spare ) && GetTickCount() - t0 < 10000; Sleep( 100 ) )
            EnumWindows( say_yes, (LPARAM)pid );
        if( IsWindow( spare ) ) { say( "a spare session would not close\r\n" ); return( 1 ); }
        closed++;
    }
    wsprintfA( line, "%d spare session(s) closed\r\n", closed );
    say( line );
    return( 0 );
}

int WINAPI WinMain( HINSTANCE i, HINSTANCE p, LPSTR cmd, int show )
{
    PROCESSENTRY32 e;
    HANDLE         s, h;
    char           what = cmd[0];

    while( *cmd && *cmd != ' ' ) cmd++;
    while( *cmd == ' ' ) cmd++;
    for( ; *cmd; cmd++ ) {
        char c = *cmd | 0x20;
        if( c >= '0' && c <= '9' ) want = want * 16 + (c - '0');
        else if( c >= 'a' && c <= 'f' ) want = want * 16 + (c - 'a' + 10);
    }
    if( what == 'i' ) return( tidy() );
    if( what == 'r' ) { run( want ); return( 0 ); }
    if( what != 'l' && !want ) { say( "no pid\r\n" ); return( 2 ); }
    s = CreateToolhelp32Snapshot( TH32CS_SNAPPROCESS, 0 );
    e.dwSize = sizeof( e );
    if( Process32First( s, &e ) ) do {
        wsprintfA( line, "%08lX parent %08lX threads %lu %s\r\n", e.th32ProcessID, e.th32ParentProcessID,
                   e.cntThreads, e.szExeFile );
        say( line );
    } while( Process32Next( s, &e ) );
    CloseHandle( s );
    if( what == 'c' ) message = WM_CLOSE;
    if( what == 'y' ) { message = WM_COMMAND; button = IDYES; }
    if( what == 'o' ) { message = WM_COMMAND; button = IDOK; }
    if( what == 'q' ) message = WM_QUIT;
    EnumWindows( window, what == 'l' );
    if( what == 't' ) {
        h = OpenProcess( PROCESS_TERMINATE | SYNCHRONIZE, FALSE, want );
        wsprintfA( line, "open %lX ", (DWORD)h ); say( line );
        wsprintfA( line, "terminate %d error %lu\r\n", h ? TerminateProcess( h, 1 ) : 0, GetLastError() ); say( line );
        if( h ) CloseHandle( h );
    }
    return( 0 );
}
