/* XTSTATS: read or zero the counters of an XTIDEMP.MPD built with -Stats, through Windows 95's
 * ASPI layer and the driver's vendor CDB C0h.
 *
 *   XTSTATS [ha]        print the counters (adapter ha, default 0, target 0)
 *   XTSTATS [ha] zero   zero them
 *
 * Output to the console and C:\WINDOWS\TEMP\XTSTATS.TXT (appended). */
#include <windows.h>

#pragma pack(1)
typedef struct {
    BYTE  Cmd, Status, HaId, Flags;
    DWORD HdrRsvd;
    BYTE  Target, Lun;
    WORD  Rsvd1;
    DWORD BufLen;
    BYTE  *BufPointer;
    BYTE  SenseLen, CDBLen, HaStat, TargStat;
    void  *PostProc;
    BYTE  Rsvd2[20];
    BYTE  CDB[16];
    BYTE  Sense[18];
} SRB_EXEC;
#pragma pack()

typedef DWORD (__cdecl *ASPI_SEND)( void * );

static HANDLE out, con;

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
}

static void say( const char *fmt, ... )
{
    char    line[512];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( con, line, n, &n, NULL );
    WriteFile( out, line, n, &n, NULL );
}

/* a / b in hundredths, printed as "%lu.%02lu" */
static DWORD per( DWORD a, DWORD b )
{
    return( b ? (DWORD)(((unsigned __int64)a * 100) / b) : 0 );
}
#define P(x) (x) / 100, (x) % 100

void entry( void )
{
    static const char *bucket[8] = { "1", "2-7", "8", "9-15", "16-31", "32-63", "64-127", "128+" };
    static const char *phase[4] = { "read 1st ", "read rest", "write 1st", "write rest" };
    ASPI_SEND send_srb;
    HINSTANCE dll;
    SRB_EXEC  s;
    DWORD     v[32];
    int       ha = 0, zero = 0, i;
    char      *p = GetCommandLineA();

    if( *p == '"' ) { ++p; while( *p && *p != '"' ) ++p; if( *p ) ++p; }
    else while( *p && *p != ' ' ) ++p;
    for( ;; ) {
        while( *p == ' ' ) ++p;
        if( *p == 0 ) break;
        if( *p == 'z' || *p == 'Z' ) zero = 1;
        else if( *p >= '0' && *p <= '9' ) ha = *p - '0';
        while( *p && *p != ' ' ) ++p;
    }
    con = GetStdHandle( STD_OUTPUT_HANDLE );
    out = CreateFileA( "C:\\WINDOWS\\TEMP\\XTSTATS.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
                       0, NULL );
    SetFilePointer( out, 0, NULL, FILE_END );
    dll = LoadLibrary( "WNASPI32.DLL" );
    send_srb = dll ? (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" ) : NULL;
    if( send_srb == NULL ) { say( "WNASPI32.DLL missing\n" ); ExitProcess( 1 ); }

    memset( &s, 0, sizeof( s ) );
    memset( v, 0, sizeof( v ) );
    s.Cmd = 2;
    s.HaId = (BYTE)ha;
    s.Flags = zero ? 0x18 : 0x08;           /* no transfer / data in */
    s.BufLen = zero ? 0 : sizeof( v );
    s.BufPointer = (BYTE *)v;
    s.SenseLen = 14;
    s.CDBLen = 6;
    s.CDB[0] = 0xC0;
    s.CDB[1] = (BYTE)zero;
    send_srb( &s );
    /* No time limit: APIX.VXD keeps a pointer in the SRB until it completes (tools/aspihold). */
    while( *(volatile BYTE *)&s.Status == 0 ) Sleep( 0 );
    if( s.Status != 1 ) {
        say( "C0h failed: status %02X ha %02X tg %02X (driver without -Stats?)\n", s.Status,
             s.HaStat, s.TargStat );
        ExitProcess( 1 );
    }
    if( zero ) { say( "zeroed\n" ); ExitProcess( 0 ); }
    if( v[31] != 'XSTA' ) { say( "bad signature %08lX\n", v[31] ); ExitProcess( 1 ); }

    say( "reads %lu, %lu sectors (%lu.%02lu per request); writes %lu, %lu sectors (%lu.%02lu)\n",
         v[0], v[1], P( per( v[1], v[0] ) ), v[10], v[11], P( per( v[11], v[10] ) ) );
    say( "read requests by size:" );
    for( i = 0; i < 8; ++i ) if( v[2 + i] ) say( " %s:%lu", bucket[i], v[2 + i] );
    say( "\n" );
    for( i = 0; i < 4; ++i ) {
        say( "  %s  waits %8lu  fast reads %9lu (%lu.%02lu each)  paced reads %8lu (%lu.%02lu each)\n",
             phase[i], v[12 + i], v[16 + i], P( per( v[16 + i], v[12 + i] ) ), v[20 + i],
             P( per( v[20 + i], v[12 + i] ) ) );
    }
    CloseHandle( out );
    ExitProcess( 0 );
}
