/* PDCOUNT <seconds> <label>: leaves the machine alone for that long, then appends to C:\PDCOUNT.TXT
 * the CPU use over the time (System Monitor's figure, read once a second) and, when the counting
 * PAINTDSK.DLL is painting, what reached the desktop. Without the DLL only the CPU line appears. */
#include <windows.h>

static DWORD cpu( const char *key )
{
    HKEY  h;
    DWORD v = 0, n = sizeof( v ), type;
    if( RegOpenKeyExA( HKEY_DYN_DATA, key, 0, KEY_READ, &h ) != ERROR_SUCCESS ) return( 0 );
    RegQueryValueExA( h, "KERNEL\\CPUUsage", NULL, &type, (BYTE *)&v, &n );
    RegCloseKey( h );
    return( v );
}

void entry( void )
{
    const char *p = GetCommandLineA();
    UINT        m = RegisterWindowMessageA( "PaintDeskCommand" );
    HWND        w = FindWindowA( "Progman", NULL );
    HANDLE      f;
    DWORD       n, v, sum = 0, most = 0;
    int         s = 0, i;
    char        t[160];

    while( *p && *p != ' ' ) p++;
    while( *p == ' ' ) p++;
    while( *p >= '0' && *p <= '9' ) s = s * 10 + *p++ - '0';
    if( s < 1 ) s = 10;
    if( w ) w = FindWindowExA( w, NULL, "SHELLDLL_DefView", NULL );
    if( w ) w = FindWindowExA( w, NULL, "SysListView32", NULL );
    /* The figure only runs once StartStat has been read, and its first value covers our own start. */
    cpu( "PerfStats\\StartStat" );
    Sleep( 2000 );
    cpu( "PerfStats\\StatData" );
    SendMessageA( w, m, 10, 0 );
    for( i = 0; i < s; i++ ) {
        Sleep( 1000 );
        v = cpu( "PerfStats\\StatData" );
        sum += v;
        if( v > most ) most = v;
    }
    f = CreateFileA( "C:\\PDCOUNT.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );
    SetFilePointer( f, 0, NULL, FILE_END );
    wsprintfA( t, "==%.60s: %d s, CPU mean %lu%% most %lu%%\r\n", p, s, sum / s, most );
    WriteFile( f, t, lstrlenA( t ), &n, NULL );
    CloseHandle( f );
    SendMessageA( w, m, 11, 0 );
    cpu( "PerfStats\\StopStat" );
    ExitProcess( 0 );
}
