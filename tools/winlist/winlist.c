/* WINLIST: list the visible top-level windows and their controls on a Win95 machine, or click
 * one control, for dialogs the remote agent cannot screenshot (#50, New Hardware Found).
 *
 *   WINLIST                  list to C:\WINLIST.TXT
 *   WINLIST all            hidden top-level windows too
 *   WINLIST click <hwnd>     BM_CLICK the control (hex handle as listed)
 *   WINLIST close <hwnd>     post WM_CLOSE to a window, e.g. a tray program with no Exit item
 *   WINLIST close all        ask every window with a title to close, as its X does; one with unsaved
 *                            work still asks. The exit code is how many are left after 10 s
 *
 * No C runtime: retail Win95 has no MSVCRT.DLL. Imports KERNEL32 and USER32 only.
 * Build (MSYS2 mingw32):
 *   gcc -Os -march=i386 -mno-sse -ffreestanding -fno-builtin -fno-stack-protector -nostdlib \
 *       -o WINLIST.EXE winlist.c -Wl,--entry=_entry,--subsystem,windows:4.0 -lkernel32 -luser32 -lgcc
 * -march=i386: the 486BL3 has no CMOV. */
#include <windows.h>

static HANDLE out;
static int    all;      /* "WINLIST all": hidden top-level windows too */

static void put( const char *fmt, ... )
{
    char    b[400];
    DWORD   n;
    va_list a;

    va_start( a, fmt );
    n = wvsprintfA( b, fmt, a );
    va_end( a );
    WriteFile( out, b, n, &n, NULL );
}

static BOOL CALLBACK child( HWND w, LPARAM l )
{
    char cls[64], txt[128];

    GetClassNameA( w, cls, sizeof( cls ) );
    GetWindowTextA( w, txt, sizeof( txt ) );
    put( "    %08lX id %4d %s %s \"%s\"\r\n", (DWORD)w, GetDlgCtrlID( w ), cls,
         !IsWindowVisible( w ) ? "hid" : SendMessageA( w, BM_GETCHECK, 0, 0 ) == BST_CHECKED ? "vis checked" : "vis", txt );
    return( TRUE );
}

static BOOL CALLBACK top( HWND w, LPARAM l )
{
    char cls[64], txt[128];

    if( !IsWindowVisible( w ) && !all ) {
        return( TRUE );
    }
    GetClassNameA( w, cls, sizeof( cls ) );
    GetWindowTextA( w, txt, sizeof( txt ) );
    put( "%08lX %s \"%s\"%s\r\n", (DWORD)w, cls, txt, w == GetForegroundWindow() ? "  [foreground]" : "" );
    EnumChildWindows( w, child, 0 );
    return( TRUE );
}

static int left;

/* The windows a person would close. The desktop and taskbar have no caption, and closing the
 * desktop would open the Shut Down dialog. */
static BOOL CALLBACK close_one( HWND w, LPARAM ask )
{
    if( IsWindowVisible( w ) && (GetWindowLongA( w, GWL_STYLE ) & WS_CAPTION) == WS_CAPTION ) {
        ++left;
        if( ask ) PostMessageA( w, WM_CLOSE, 0, 0 );
    }
    return( TRUE );
}

static void close_all( void )
{
    int i;

    EnumWindows( close_one, 1 );
    for( i = 0; left && i < 20; ++i ) {
        Sleep( 500 );
        left = 0;
        EnumWindows( close_one, 0 );
    }
    if( left ) EnumWindows( top, 0 );
    CloseHandle( out );
    ExitProcess( left );
}

static DWORD hex( const char *s )
{
    DWORD v = 0;

    for( ; *s; ++s ) {
        if( *s >= '0' && *s <= '9' ) v = v * 16 + (DWORD)(*s - '0');
        else if( *s >= 'a' && *s <= 'f' ) v = v * 16 + (DWORD)(*s - 'a' + 10);
        else if( *s >= 'A' && *s <= 'F' ) v = v * 16 + (DWORD)(*s - 'A' + 10);
        else break;
    }
    return( v );
}

void entry( void )
{
    const char *c = GetCommandLineA();
    const char *k;

    out = CreateFileA( "C:\\WINLIST.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    for( k = c; *k; ++k ) {
        if( k[0] == 'c' && k[1] == 'l' && ((k[2] == 'i' && k[3] == 'c' && k[4] == 'k')
                                          || (k[2] == 'o' && k[3] == 's' && k[4] == 'e')) && k[5] == ' ' ) {
            break;
        }
    }
    for( all = 0; c[0] && !all; ++c ) {
        all = c[0] == ' ' && c[1] == 'a' && c[2] == 'l' && c[3] == 'l';
    }
    if( *k && k[2] == 'o' && all ) {
        close_all();
    } else if( *k && k[2] == 'o' ) {
        HWND w = (HWND)hex( k + 6 );

        PostMessageA( w, WM_CLOSE, 0, 0 );
        put( "closed %08lX\r\n", (DWORD)w );
    } else if( *k ) {
        HWND w = (HWND)hex( k + 6 );
        HWND dlg = GetParent( w );

        if( dlg != NULL ) {
            SetForegroundWindow( dlg );
        }
        SendMessageA( w, BM_CLICK, 0, 0 );
        put( "clicked %08lX\r\n", (DWORD)w );
    } else {
        EnumWindows( top, 0 );
    }
    CloseHandle( out );
    ExitProcess( 0 );
}
