/* RAWGET.EXE - send one HTTP request line to a proxy and save the reply, for testing the
 * BlueSCSI proxy's request forms from the 5160 (a browser that does no TLS of its own asks
 * the proxy for "GET https://host/path").
 *
 *   RAWGET <ip> <port> <request-target> <outfile> [1.1 [user-agent]]
 *
 * Prints the status line and the byte count. Winsock 1.1, so it runs on Windows 95 as shipped. */

#include <windows.h>
#include <winsock.h>

static char buf[4096];

static int num( const char *s )
{
    int n = 0;
    while( *s >= '0' && *s <= '9' ) n = n * 10 + (*s++ - '0');
    return( n );
}

static void out( const char *s )
{
    DWORD w;
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), s, lstrlenA( s ), &w, NULL );
}

void entry( void )
{
    char               *cmd = GetCommandLineA(), *argv[7], line[600];
    int                 argc = 0, n, total = 0, i;
    WSADATA             wsa;
    SOCKET              s;
    struct sockaddr_in  a;
    HANDLE              f;
    DWORD               w;

    /* Program name may be quoted; split the rest on spaces. */
    while( *cmd && argc < 7 )
    {
        while( *cmd == ' ' ) cmd++;
        if( !*cmd ) break;
        argv[argc++] = cmd;
        if( *cmd == '"' ) { cmd++; while( *cmd && *cmd != '"' ) cmd++; if( *cmd ) cmd++; }
        else while( *cmd && *cmd != ' ' ) cmd++;
        if( *cmd ) *cmd++ = 0;
    }
    if( argc < 5 ) { out( "usage: RAWGET <ip> <port> <request-target> <outfile> [1.1 [user-agent]]\r\n" ); ExitProcess( 2 ); }
    if( WSAStartup( MAKEWORD( 1, 1 ), &wsa ) != 0 ) { out( "no winsock\r\n" ); ExitProcess( 3 ); }

    s = socket( AF_INET, SOCK_STREAM, 0 );
    a.sin_family = AF_INET;
    a.sin_port = htons( (u_short)num( argv[2] ) );
    a.sin_addr.s_addr = inet_addr( argv[1] );
    if( connect( s, (struct sockaddr *)&a, sizeof( a ) ) != 0 ) { out( "connect failed\r\n" ); ExitProcess( 4 ); }

    /* 1.1 asks as MicroWeb does: the proxy must then mark the reply's end itself */
    n = wsprintfA( line, "GET %s HTTP/%s\r\nUser-Agent: %s\r\nConnection: close\r\n\r\n", argv[3],
                   argc > 5 ? argv[5] : "1.0", argc > 6 ? argv[6] : "RAWGET" );
    send( s, line, n, 0 );

    f = CreateFileA( argv[4], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    while( (n = recv( s, buf, sizeof( buf ), 0 )) > 0 )
    {
        if( total == 0 )
        {
            for( i = 0; i < n && buf[i] != '\r' && i < 200; i++ ) line[i] = buf[i];
            line[i] = 0;
            out( line ); out( "\r\n" );
        }
        WriteFile( f, buf, n, &w, NULL );
        total += n;
    }
    CloseHandle( f );
    closesocket( s );
    wsprintfA( line, "%d bytes\r\n", total );
    out( line );
    WSACleanup();
    ExitProcess( total > 0 ? 0 : 1 );
}
