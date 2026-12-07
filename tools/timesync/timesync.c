/* TIMESYNC: set a Windows 95 PC's clock from an internet time server (SNTP), then store it in the
 * battery clock (by default the SmartWatch, with SMWCLOCK C) so it survives power-off.
 * Windows 95 has no time sync of its own.
 *
 *   TIMESYNC [server [command]]
 *     server   default pool.ntp.org
 *     command  stores the new time in a battery clock, run through COMMAND.COM; default
 *              C:\CLOCK\SMWCLOCK.COM C when that file exists; - for none
 *   Result in TIMESYNC.TXT beside the program.
 *
 * Run from the Run key it starts before Wi-Fi has joined, so it keeps trying for two minutes.
 * No C runtime: Windows 95 has no MSVCRT.DLL. */

#include <windows.h>
#include <winsock.h>

#define NTP_PORT      123
#define TRY_FOR_MS    120000
#define REPLY_MS      3000
#define UNIX_TO_NTP   2208988800UL
#define SMWCLOCK      "C:\\CLOCK\\SMWCLOCK.COM"

void *memset( void *d, int c, unsigned n )
{
    unsigned char *p = d;
    while( n-- ) *p++ = (unsigned char)c;
    return( d );
}

static char logbuf[512];

static void log_line( const char *s )
{
    lstrcatA( logbuf, s );
    lstrcatA( logbuf, "\r\n" );
}

static void write_log( void )
{
    char path[MAX_PATH], *slash = NULL, *p;
    HANDLE h;
    DWORD n;

    GetModuleFileNameA( NULL, path, sizeof( path ) );
    for( p = path; *p; p++ ) if( *p == '\\' ) slash = p;
    if( slash ) lstrcpyA( slash + 1, "TIMESYNC.TXT" );
    h = CreateFileA( path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    if( h == INVALID_HANDLE_VALUE ) return;
    WriteFile( h, logbuf, lstrlenA( logbuf ), &n, NULL );
    CloseHandle( h );
}

/* One SNTP exchange. Fills *utc with the server's time at receipt, corrected by half the round trip */
static int ask( const char *server, FILETIME *utc, DWORD *rtt )
{
    struct hostent *he;
    struct sockaddr_in sa;
    unsigned char pkt[48];
    SOCKET s;
    fd_set fds;
    struct timeval tv;
    DWORD t0, secs, frac;
    ULONGLONG t;
    int n;

    he = gethostbyname( server );
    if( he == NULL ) return( 0 );
    memset( &sa, 0, sizeof( sa ) );
    sa.sin_family = AF_INET;
    sa.sin_port = htons( NTP_PORT );
    sa.sin_addr = *(struct in_addr *)he->h_addr_list[0];

    s = socket( AF_INET, SOCK_DGRAM, 0 );
    if( s == INVALID_SOCKET ) return( 0 );
    memset( pkt, 0, sizeof( pkt ) );
    pkt[0] = 0x1B;      /* no leap warning, version 3, client */
    t0 = GetTickCount();
    sendto( s, (char *)pkt, sizeof( pkt ), 0, (struct sockaddr *)&sa, sizeof( sa ) );
    FD_ZERO( &fds );
    FD_SET( s, &fds );
    tv.tv_sec = REPLY_MS / 1000;
    tv.tv_usec = 0;
    n = select( 0, &fds, NULL, NULL, &tv ) == 1 ? recv( s, (char *)pkt, sizeof( pkt ), 0 ) : 0;
    *rtt = GetTickCount() - t0;
    closesocket( s );
    if( n < 48 || ( pkt[0] & 7 ) != 4 || pkt[1] == 0 ) return( 0 );   /* not a server reply, or unsynchronised */

    secs = (DWORD)pkt[40] << 24 | (DWORD)pkt[41] << 16 | (DWORD)pkt[42] << 8 | pkt[43];
    frac = (DWORD)pkt[44] << 24 | (DWORD)pkt[45] << 16 | (DWORD)pkt[46] << 8 | pkt[47];
    /* 100 ns units since 1601, the FILETIME epoch */
    t = (ULONGLONG)( secs - UNIX_TO_NTP ) * 10000000 + 116444736000000000ULL;
    t += (ULONGLONG)( ( (ULONGLONG)frac * 10000000 ) >> 32 );
    t += (ULONGLONG)( *rtt / 2 ) * 10000;
    utc->dwLowDateTime = (DWORD)t;
    utc->dwHighDateTime = (DWORD)( t >> 32 );
    return( 1 );
}

static void store_in_clock( const char *store )
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char cmd[300], line[340];

    if( store == NULL ) {
        if( GetFileAttributesA( SMWCLOCK ) == 0xFFFFFFFF ) {
            log_line( "no battery clock command given and no " SMWCLOCK );
            return;
        }
        store = SMWCLOCK " C";
    }
    if( lstrcmpA( store, "-" ) == 0 )
        return;
    if( lstrlenA( store ) > 280 ) {
        log_line( "clock command too long" );
        return;
    }
    wsprintfA( cmd, "COMMAND.COM /C %s", store );
    memset( &si, 0, sizeof( si ) );
    si.cb = sizeof( si );
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    wsprintfA( line, "battery clock: %s", store );
    if( !CreateProcessA( NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ) ) {
        lstrcatA( line, " would not start" );
        log_line( line );
        return;
    }
    WaitForSingleObject( pi.hProcess, 30000 );
    CloseHandle( pi.hThread );
    CloseHandle( pi.hProcess );
    log_line( line );
}

void entry( void )
{
    WSADATA wsa;
    FILETIME now, was;
    SYSTEMTIME st;
    LONGLONG diff;
    DWORD start, rtt = 0;
    char *server = "pool.ntp.org", *store = NULL, *cl = GetCommandLineA(), line[160];
    int ok = 0;

    /* Argument after the program name, if any */
    if( *cl == '"' ) { cl++; while( *cl && *cl != '"' ) cl++; if( *cl ) cl++; }
    else while( *cl && *cl != ' ' ) cl++;
    while( *cl == ' ' ) cl++;
    if( *cl ) {
        server = cl;
        while( *cl && *cl != ' ' ) cl++;
        if( *cl ) {
            *cl++ = 0;
            while( *cl == ' ' ) cl++;
            if( *cl ) store = cl;
        }
    }

    if( WSAStartup( MAKEWORD( 1, 1 ), &wsa ) != 0 ) {
        log_line( "no Winsock" );
        write_log();
        ExitProcess( 1 );
    }
    start = GetTickCount();
    while( !( ok = ask( server, &now, &rtt ) ) && GetTickCount() - start < TRY_FOR_MS )
        Sleep( 5000 );
    WSACleanup();

    if( !ok ) {
        wsprintfA( line, "no answer from %s in %u s; clock unchanged", server, TRY_FOR_MS / 1000 );
        log_line( line );
        write_log();
        ExitProcess( 1 );
    }

    GetSystemTimeAsFileTime( &was );
    diff = (LONGLONG)( ( (ULONGLONG)now.dwHighDateTime << 32 | now.dwLowDateTime )
                     - ( (ULONGLONG)was.dwHighDateTime << 32 | was.dwLowDateTime ) ) / 10000;
    FileTimeToSystemTime( &now, &st );
    SetSystemTime( &st );
    wsprintfA( line, "%s: clock moved %d ms (round trip %u ms); UTC now %04u-%02u-%02u %02u:%02u:%02u",
        server, (int)diff, rtt, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond );
    log_line( line );
    store_in_clock( store );
    write_log();
    ExitProcess( 0 );
}
