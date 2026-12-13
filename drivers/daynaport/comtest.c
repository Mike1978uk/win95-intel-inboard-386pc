/*
 * COMTEST.EXE - Win32 test client for a COM port (#50, DOCKCOM.VXD on COM2).
 *
 *   COMTEST [port] [seconds] [send] [baud]   default COM2, 20 s, 115200; send = bytes of pattern to
 *                                     write after the line, and report totals only
 *
 * Opens the port 8N1, writes one line, then reads for the given time
 * with ReadFile under COMMTIMEOUTS, and reports each call's result. Output goes
 * to C:\WINDOWS\TEMP\COMTEST.TXT as well as the console: the agent runs it detached.
 */
#include <windows.h>
#include <stdarg.h>

static HANDLE out_con, out_file;

static void say( const char *fmt, ... )
{
    char    line[512];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( out_con, line, n, &n, NULL );
    WriteFile( out_file, line, n, &n, NULL );
}

static int to_int( const char *s )
{
    int v = 0;
    while( *s >= '0' && *s <= '9' ) v = v * 10 + *s++ - '0';
    return( v );
}

void entry( void )
{
    char            port[16] = "COM2", *cl, *a[5];
    int             argc = 0, secs = 20, i, bulk = 0, baud = 115200;
    DWORD           first = 0, last = 0, sent = 0;
    HANDLE          h;
    DCB             dcb;
    COMMTIMEOUTS    to;
    COMSTAT         cs;
    DWORD           n, err, ms, t0, total = 0;
    BYTE            buf[256];
    static const char msg[] = "HELLO PC FROM WIN95 COM2 VIA THE DOCK\r\n";

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( "C:\\WINDOWS\\TEMP\\COMTEST.TXT", GENERIC_WRITE, FILE_SHARE_READ, NULL,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    cl = GetCommandLineA();
    while( *cl && argc < 5 ) {                  /* program name, then arguments */
        while( *cl == ' ' ) cl++;
        if( !*cl ) break;
        a[argc++] = cl;
        while( *cl && *cl != ' ' ) cl++;
        if( *cl ) *cl++ = 0;
    }
    if( argc > 1 ) lstrcpynA( port, a[1], sizeof( port ) );
    if( argc > 2 ) secs = to_int( a[2] );
    if( argc > 3 ) bulk = to_int( a[3] );
    if( argc > 4 ) baud = to_int( a[4] );

    t0 = GetTickCount();
    h = CreateFileA( port, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL );
    if( h == INVALID_HANDLE_VALUE ) {
        say( "open %s: error %lu\r\n", port, GetLastError() );
        goto done;
    }
    say( "open %s: ok, %lu ms\r\n", port, GetTickCount() - t0 );

    dcb.DCBlength = sizeof( dcb );
    if( !GetCommState( h, &dcb ) ) say( "GetCommState: error %lu\r\n", GetLastError() );
    say( "state was %lu baud, %u bits, parity %u, stop %u\r\n", dcb.BaudRate, dcb.ByteSize, dcb.Parity, dcb.StopBits );
    dcb.BaudRate = (DWORD)baud;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fOutX = dcb.fInX = FALSE;
    if( !SetCommState( h, &dcb ) ) say( "SetCommState: error %lu\r\n", GetLastError() );
    else say( "SetCommState %d 8N1: ok\r\n", baud );
    if( GetCommModemStatus( h, &n ) ) say( "modem status %08lX\r\n", n );

    to.ReadIntervalTimeout = 100;
    to.ReadTotalTimeoutMultiplier = 0;
    to.ReadTotalTimeoutConstant = 1000;
    to.WriteTotalTimeoutMultiplier = 0;
    to.WriteTotalTimeoutConstant = 3000;
    if( !SetCommTimeouts( h, &to ) ) say( "SetCommTimeouts: error %lu\r\n", GetLastError() );

    t0 = GetTickCount();
    if( WriteFile( h, msg, sizeof( msg ) - 1, &n, NULL ) )
        say( "write: %lu of %u bytes, %lu ms\r\n", n, sizeof( msg ) - 1, GetTickCount() - t0 );
    else
        say( "write: error %lu\r\n", GetLastError() );

    if( bulk ) {
        t0 = GetTickCount();
        for( i = 0; i < (int)sizeof( buf ); i++ ) buf[i] = (BYTE)( 'A' + i % 26 );
        while( sent < (DWORD)bulk ) {
            n = (DWORD)bulk - sent;
            if( n > sizeof( buf ) ) n = sizeof( buf );
            if( !WriteFile( h, buf, n, &n, NULL ) ) { say( "bulk write: error %lu\r\n", GetLastError() ); break; }
            if( !n ) { say( "bulk write: 0 bytes after %lu\r\n", sent ); break; }
            sent += n;
        }
        ms = GetTickCount() - t0;
        say( "bulk: %lu bytes queued in %lu ms\r\n", sent, ms );
        for( ;; ) {
            ClearCommError( h, &err, &cs );
            if( !cs.cbOutQue || GetTickCount() - t0 > 60000 ) break;
            Sleep( 50 );
        }
        ms = GetTickCount() - t0;
        say( "bulk: out queue empty after %lu ms (%lu B/s)\r\n", ms, ms ? sent * 1000 / ms : 0 );
    }

    t0 = GetTickCount();
    while( ( ms = GetTickCount() - t0 ) < (DWORD)secs * 1000 ) {
        if( !ReadFile( h, buf, sizeof( buf ) - 1, &n, NULL ) ) {
            say( "%lu ms read: error %lu\r\n", ms, GetLastError() );
            ClearCommError( h, &err, &cs );
            say( "  comm error %08lX, in %lu, out %lu\r\n", err, cs.cbInQue, cs.cbOutQue );
            continue;
        }
        if( !n ) continue;
        if( !total ) first = ms;
        last = ms;
        total += n;
        if( bulk ) continue;
        say( "%lu ms read %lu: ", ms, n );
        for( i = 0; i < (int)n; i++ ) if( buf[i] < 32 || buf[i] > 126 ) buf[i] = '.';
        buf[n] = 0;
        say( "%s\r\n", buf );
    }
    ClearCommError( h, &err, &cs );
    if( total ) say( "first byte at %lu ms, last at %lu ms\r\n", first, last );
    say( "read %lu bytes in %d s; comm error %08lX, in %lu, out %lu\r\n", total, secs, err, cs.cbInQue, cs.cbOutQue );
    t0 = GetTickCount();
    CloseHandle( h );
    say( "close: %lu ms\r\n", GetTickCount() - t0 );
done:
    say( "DONE\r\n" );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
