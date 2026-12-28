/* Counts for the test build of PAINTDSK.DLL. Kept in memory until asked for: writing a file at each
 * event would itself make the desktop busy. */
#define CMD_COUNT  10       /* start again from nothing */
#define CMD_REPORT 11       /* append the counts to C:\PDCOUNT.TXT */
#define EV_ERASE   0
#define EV_CHANGED 1
#define EV_QUERY   2
#define EV_OURS    3
#define EV_KINDS   4
#define EV_KEPT    60

static const char *ev_name[EV_KINDS] = { "erase", "WM_PALETTECHANGED", "WM_QUERYNEWPALETTE", "our invalidate" };
static DWORD       ev_count[EV_KINDS], ev_start, ev_n;
static struct { int kind; DWORD t; WPARAM wp; RECT box; } ev[EV_KEPT];

static void count_event( int kind, WPARAM wp, HDC dc )
{
    if( kind < 0 ) return;
    ev_count[kind]++;
    if( ev_n == EV_KEPT ) return;
    ev[ev_n].kind = kind; ev[ev_n].t = GetTickCount() - ev_start; ev[ev_n].wp = wp;
    if( dc ) GetClipBox( dc, &ev[ev_n].box ); else SetRectEmpty( &ev[ev_n].box );
    ev_n++;
}
#define COUNT( kind, wp, dc ) count_event( kind, wp, dc )

static LRESULT count_command( WPARAM cmd )
{
    DWORD i, n;

    if( cmd == CMD_REPORT ) {
        HANDLE f = CreateFileA( "C:\\PDCOUNT.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );
        char   t[160];
        SetFilePointer( f, 0, NULL, FILE_END );
        for( i = 0; i < EV_KINDS; i++ ) {
            wsprintfA( t, "  %s: %lu\r\n", ev_name[i], ev_count[i] );
            WriteFile( f, t, lstrlenA( t ), &n, NULL );
        }
        for( i = 0; i < ev_n; i++ ) {
            wsprintfA( t, "    %5lu ms %s wp %lX  %ld,%ld-%ld,%ld\r\n", ev[i].t, ev_name[ev[i].kind], (DWORD)ev[i].wp,
                       ev[i].box.left, ev[i].box.top, ev[i].box.right, ev[i].box.bottom );
            WriteFile( f, t, lstrlenA( t ), &n, NULL );
        }
        CloseHandle( f );
    }
    for( i = 0; i < EV_KINDS; i++ ) ev_count[i] = 0;
    ev_n = 0;
    ev_start = GetTickCount();
    return( ANSWER );
}
