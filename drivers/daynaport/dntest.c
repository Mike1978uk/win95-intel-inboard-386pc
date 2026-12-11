/* DNTEST: drive DAYNAIOS.VXD from Win32 to prove its pass-through path (#50).
 * Lists the SCSI devices IOS knows, reads the DaynaPORT's MAC, then times
 * empty READs in the block mode the NDIS driver will use. Writes C:\DNTEST.TXT.
 *
 *   DNTEST [target lun] [-n reads] [-a async-reads]
 *
 * Without target/lun it takes the first device whose vendor is "Dayna".
 * No C runtime: Windows 95 has no MSVCRT.DLL. */

#include <windows.h>
#include <stdarg.h>

#define IOCTL_LIST  1
#define IOCTL_EXEC  2
#define IOCTL_SELF  3
#define HDR         32
#define READ_SIZE   4096
#define BLK_FLAG    0x20    /* READ CDB[5]: whole 128-byte blocks (bluescsi/firmware/0004) */

static HANDLE        out_file, out_con, dev;
static LARGE_INTEGER qpf;
static BYTE          ibuf[HDR + READ_SIZE], obuf[HDR + READ_SIZE];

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
    WriteFile( out_con, line, n, &n, NULL );
    WriteFile( out_file, line, n, &n, NULL );
}

static DWORD us_since( LARGE_INTEGER *t0 )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return( (DWORD)((t.QuadPart - t0->QuadPart) * 1000000 / qpf.QuadPart) );
}

static int num( const char *p )
{
    int v = 0;
    while( *p >= '0' && *p <= '9' ) v = v * 10 + (*p++ - '0');
    return( v );
}

static int split( char *p, char **argv, int max )
{
    int argc = 0;

    while( *p && argc < max ) {
        while( *p == ' ' || *p == '\t' ) ++p;
        if( *p == 0 ) break;
        if( *p == '"' ) {
            argv[argc++] = ++p;
            while( *p && *p != '"' ) ++p;
        } else {
            argv[argc++] = p;
            while( *p && *p != ' ' && *p != '\t' ) ++p;
        }
        if( *p ) *p++ = 0;
    }
    return( argc );
}

/* One command through the VxD; returns bytes of data that came back. */
static int exec( DWORD dcb, const BYTE *cdb, int cdblen, int dir, DWORD len, DWORD *us )
{
    LARGE_INTEGER t0;
    DWORD         got = 0;
    int           i;

    memset( ibuf, 0, HDR );
    *(DWORD *)&ibuf[0] = dcb;
    ibuf[4] = (BYTE)cdblen;
    ibuf[5] = (BYTE)dir;
    *(DWORD *)&ibuf[8] = len;
    *(DWORD *)&ibuf[12] = 5;
    for( i = 0; i < cdblen; i++ ) ibuf[16 + i] = cdb[i];
    QueryPerformanceCounter( &t0 );
    if( !DeviceIoControl( dev, IOCTL_EXEC, ibuf, HDR, obuf, HDR + len, &got, NULL ) ) {
        say( "  DeviceIoControl failed, error %lu\r\n", GetLastError() );
        return( -1 );
    }
    if( us ) *us = us_since( &t0 );
    return( (int)got - HDR );
}

static void status( const char *what, DWORD us )
{
    say( "%s: IOR %u SRB %02X SCSI %02X xfer %lu, %lu us, sense %02X/%02X/%02X\r\n", what,
         *(WORD *)&obuf[0], obuf[2], obuf[3], *(DWORD *)&obuf[4], us,
         obuf[8], obuf[8 + 2] & 0x0F, obuf[8 + 12] );
}

static void run( int argc, char **argv )
{
    static BYTE list[HDR * 32];
    BYTE  c_mac[6]  = { 0x09, 0, 0, 0, 18, 0 };
    BYTE  c_read[6] = { 0x08, 0, 0, READ_SIZE >> 8, READ_SIZE & 0xFF, 0xC0 | BLK_FLAG };
    DWORD got = 0, dcb = 0, us, total = 0, worst = 0;
    int   i, n, reads = 20, async = 50, want_t = -1, want_l = -1, t130x = 0, bell = 0, rxon = 0;
    LARGE_INTEGER t0;

    for( i = 1; i < argc; i++ ) {
        if( lstrcmpiA( argv[i], "t130x" ) == 0 ) t130x = 1;
        else if( lstrcmpiA( argv[i], "bell" ) == 0 ) bell = 1;
        else if( lstrcmpiA( argv[i], "rxon" ) == 0 ) rxon = 1;
        else if( lstrcmpiA( argv[i], "-n" ) == 0 && i + 1 < argc ) reads = num( argv[++i] );
        else if( lstrcmpiA( argv[i], "-a" ) == 0 && i + 1 < argc ) async = num( argv[++i] );
        else if( (argv[i][0] < '0' || argv[i][0] > '9') && !(i == 1 && !lstrcmpiA( argv[i], "net" )) ) {
            /* a word read as a number would be ID 0, the boot disk on this machine */
            say( "unknown argument: %s\r\n", argv[i] );
            return;
        }
        else if( want_t < 0 ) want_t = num( argv[i] );
        else want_l = num( argv[i] );
    }

    if( argc > 1 && lstrcmpiA( argv[1], "net" ) == 0 ) {
        HANDLE nd = CreateFileA( "\\\\.\\DAYNANET", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
        if( nd == INVALID_HANDLE_VALUE ) {
            say( "cannot open \\\\.\\DAYNANET, error %lu\r\n", GetLastError() );
            return;
        }
        if( !DeviceIoControl( nd, 1, NULL, 0, obuf, 64, &got, NULL ) )
            say( "DAYNANET status failed, error %lu\r\n", GetLastError() );
        else
            say( "DAYNANET stage %lu, NDIS status %08lX, SRB %02X, block %u, MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
                 *(DWORD *)&obuf[0], *(DWORD *)&obuf[4], obuf[8], obuf[9],
                 obuf[10], obuf[11], obuf[12], obuf[13], obuf[14], obuf[15] );
        if( got >= 24 )
            say( "DAYNANET loaded at %lu ms, now %lu ms\r\n", *(DWORD *)&obuf[16], *(DWORD *)&obuf[20] );
        if( got >= 64 ) {
            DWORD *w = (DWORD *)&obuf[24];
            say( "READs %lu: parked %lu, quick %lu, handed back for a send %lu\r\n", w[0], w[1], w[2], w[3] );
            say( "sent %lu (errors %lu), received %lu (errors %lu)\r\n", w[4], w[6], w[5], w[7] );
            say( "READ busy %u, send busy %u, poll %u, last send SRB %02X, delay %lu ms\r\n",
                 obuf[56], obuf[57], obuf[58], obuf[59], *(DWORD *)&obuf[60] );
        }
        CloseHandle( nd );
        return;
    }

    dev = CreateFileA( "\\\\.\\DAYNAIOS", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    if( dev == INVALID_HANDLE_VALUE ) {
        say( "cannot open \\\\.\\DAYNAIOS, error %lu (is DAYNAIOS.VXD in IOSUBSYS?)\r\n",
             GetLastError() );
        return;
    }
    if( !DeviceIoControl( dev, IOCTL_LIST, NULL, 0, list, sizeof list, &got, NULL ) ) {
        say( "list failed, error %lu\r\n", GetLastError() );
        return;
    }
    say( "%lu devices from IOS:\r\n", got / HDR );
    for( i = 0; i < (int)(got / HDR); i++ ) {
        BYTE *e = &list[i * HDR];
        char  name[25];
        int   k;

        for( k = 0; k < 24; k++ ) name[k] = (e[8 + k] >= ' ' && e[8 + k] < 127) ? e[8 + k] : '.';
        name[24] = 0;
        say( "  DCB %08lX bus %u ID %u LUN %u type %02X  %s\r\n",
             *(DWORD *)e, e[4], e[5], e[6], e[7], name );
        if( dcb ) continue;
        if( want_t >= 0 ? (e[5] == want_t && e[6] == (want_l < 0 ? 0 : want_l))
                        : (e[8] == 'D' && e[9] == 'a' && e[10] == 'y' && e[11] == 'n' && e[12] == 'a') )
            dcb = *(DWORD *)e;
    }
    if( !dcb ) {
        say( "no DaynaPORT found\r\n" );
        return;
    }
    say( "using DCB %08lX\r\n", dcb );

    if( t130x ) {
        BYTE c_stats[6] = { 0xC7, 'T', 0, 0, 128, 0 };
        DWORD *w = (DWORD *)&obuf[HDR];

        n = exec( dcb, c_stats, 6, 1, 128, &us );
        if( n < 0 ) return;
        status( "T130X counters", us );
        if( w[11] != 0x58303154 ) {
            say( "  not T130X\r\n" );
            return;
        }
        say( "  IRQ %lu: handler %lu, ours %lu, reselections %lu, doorbells %lu\r\n", w[0], w[1], w[2], w[8], w[3] );
        say( "  READs parked %lu, timer %lu, timed out %lu, gave way to a send %lu, parked now %lu, sends forwarded %lu\r\n",
             w[4], w[5], w[6], w[7], w[9], w[12] );
        say( "  BAS %02X bus %02X 53C400 %02X armed %u\r\n", obuf[HDR + 40], obuf[HDR + 41],
             obuf[HDR + 42], obuf[HDR + 43] );
        say( "  rings found latched by the timer %lu; last stray call: BAS %02X bus %02X 53C400 %02X armed %u\r\n",
             w[13], obuf[HDR + 56], obuf[HDR + 57], obuf[HDR + 58], obuf[HDR + 59] );
        if( *(DWORD *)&obuf[4] >= 92 ) {
            char ev[33];
            for( i = 0; i < 32; i++ ) ev[i] = obuf[HDR + 60 + i] ? obuf[HDR + 60 + i] : '.';
            ev[32] = 0;
            say( "  events, oldest first: %s\r\n", ev );
        }
        if( *(DWORD *)&obuf[4] >= 100 )
            say( "  at the last timeout: data %02X ICR %02X mode %02X TCR %02X; timeouts with the bus held %lu\r\n",
                 obuf[HDR + 92], obuf[HDR + 93], obuf[HDR + 94], obuf[HDR + 95], w[24] );
        if( *(DWORD *)&obuf[4] >= 116 )
            say( "  DaynaPORT bytes: out %lu block + %lu PIO, in %lu block + %lu PIO\r\n", w[25], w[26], w[27], w[28] );
        if( *(DWORD *)&obuf[4] >= 128 )
            say( "  commands %lu, blocks %lu, status reads waiting for a block %lu\r\n", w[29], w[30], w[31] );
        return;
    }

    if( rxon ) {
        /* After the target restarts its receiver stays off until DAYNANET next opens it. */
        BYTE c_rx[6] = { 0x0E, 0, 0, 0, 0, 0x80 };

        exec( dcb, c_rx, 6, 0, 0, &us );
        status( "receiver on", us );
        return;
    }
    if( bell ) {
        BYTE c_bell[6] = { 0x1C, 0x7F, 0, 0, 56, 0 };
        DWORD *w = (DWORD *)&obuf[HDR];

        n = exec( dcb, c_bell, 6, 1, 56, &us );
        if( n < 0 ) return;
        status( "doorbell counters", us );
        if( n < 54 ) return;
        say( "  armed %lu, rang %lu, refused %lu, skipped (SCSI busy) %lu\r\n", w[0], w[1], w[2], w[3] );
        say( "  longest wait %lu ms, waits over 1 s %lu; armed now %u, queued %u\r\n", w[4], w[5],
             obuf[HDR + 52], obuf[HDR + 53] );
        say( "  frames sent %lu, refused by the radio %lu; inbound dropped (ring full) %lu\r\n",
             w[6], w[7], w[8] );
        if( w[9] )
            say( "  answers %lu: frame in to reply out %lu ms mean, %lu longest; in to READ %lu ms mean\r\n",
                 w[9], w[10] / w[9], w[11], w[12] / w[9] );
        if( n >= 55 ) say( "  features %02X (01: WRITE takes its padding)\r\n", obuf[HDR + 54] );
        else say( "  features: none reported (54-byte reply)\r\n" );
        return;
    }

    n = exec( dcb, c_mac, 6, 1, 18, &us );
    if( n < 0 ) return;
    status( "MAC read", us );
    say( "  MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
         obuf[HDR], obuf[HDR + 1], obuf[HDR + 2], obuf[HDR + 3], obuf[HDR + 4], obuf[HDR + 5] );

    for( i = 0; i < reads; i++ ) {
        n = exec( dcb, c_read, 6, 1, READ_SIZE, &us );
        if( n < 0 ) return;
        if( i == 0 ) {
            status( "first READ", us );
            say( "  header %02X %02X %02X %02X %02X %02X\r\n", obuf[HDR], obuf[HDR + 1],
                 obuf[HDR + 2], obuf[HDR + 3], obuf[HDR + 4], obuf[HDR + 5] );
        }
        total += us;
        if( us > worst ) worst = us;
    }
    if( reads ) say( "%d READs, mean %lu us, worst %lu us\r\n", reads, total / reads, worst );

    /* The same READ through the ring-0 API, each submitted from the last one's
       callback inside DAYNAIOS: no DeviceIoControl round trip or copy per READ. */
    if( async ) {
        memset( ibuf, 0, HDR );
        *(DWORD *)&ibuf[0] = dcb;
        ibuf[4] = 6;
        ibuf[5] = 1;
        *(WORD *)&ibuf[6] = (WORD)async;
        *(DWORD *)&ibuf[8] = READ_SIZE;
        *(DWORD *)&ibuf[12] = 5;
        for( i = 0; i < 6; i++ ) ibuf[16 + i] = c_read[i];
        QueryPerformanceCounter( &t0 );
        if( !DeviceIoControl( dev, IOCTL_SELF, ibuf, HDR, obuf, 16, &got, NULL ) ) {
            say( "async self-test failed, error %lu\r\n", GetLastError() );
            return;
        }
        us = us_since( &t0 );
        say( "async: %lu of %d READs, %lu errors, %lu bytes, last IOR %u SRB %02X SCSI %02X, %lu us each\r\n",
             *(DWORD *)&obuf[0], async, *(DWORD *)&obuf[4], *(DWORD *)&obuf[8], *(WORD *)&obuf[12],
             obuf[14], obuf[15], us / async );
    }
}

void entry( void )
{
    char *argv[16];
    int   argc;

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( "C:\\DNTEST.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL );
    QueryPerformanceFrequency( &qpf );
    argc = split( GetCommandLineA(), argv, 16 );
    run( argc, argv );
    if( dev && dev != INVALID_HANDLE_VALUE ) CloseHandle( dev );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
