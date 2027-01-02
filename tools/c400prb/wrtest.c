/* WRTEST: write a pattern to a scratch disk through WNASPI32 and read it back (#61).
 * DESTRUCTIVE to the LBAs it names: only for a scratch disk, never one holding data.
 *
 *   WRTEST                                       lists the adapters and their disks, writes nothing
 *   WRTEST ha driver target lun first_lba [over]
 *
 * driver: the adapter's name as the list shows it. Nothing is written if adapter ha has another
 * name: the numbers move when a card is missing, and C: may be on the next one.
 *
 * over: a WRITE of two sectors with data for one. The drive asks for more than it is given; what
 * the driver sends then must not end on the disk.
 *
 * Writes 1, 3 and 8 sectors (512, 1536 and 4096 bytes: whole 128-byte blocks), then a
 * 12-byte MODE SELECT header (a short write by PIO), reading each write back and comparing.
 * The 12 sectors used are read first and written back at the end.
 * Writes C:\WRTEST.TXT. No C runtime. */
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

static ASPI_SEND send_srb;
static HANDLE    out_file, out_con;
static BYTE      wbuf[4096], rbuf[4096], keep[12 * 512];

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
}

void *memcpy( void *d, const void *s, unsigned n )
{
    BYTE *p = d;
    const BYTE *q = s;
    while( n-- ) *p++ = *q++;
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

static int exec( int ha, int t, int lun, BYTE *cdb, int cdblen, BYTE dir, BYTE *buf, DWORD len, SRB_EXEC *s )
{
    memset( s, 0, sizeof( *s ) );
    s->Cmd = 2;
    s->HaId = (BYTE)ha;
    s->Flags = dir;
    s->Target = (BYTE)t;
    s->Lun = (BYTE)lun;
    s->BufLen = len;
    s->BufPointer = buf;
    s->SenseLen = 14;
    s->CDBLen = (BYTE)cdblen;
    memcpy( s->CDB, cdb, cdblen );
    s->CDB[1] = (BYTE)((s->CDB[1] & 0x1F) | (lun << 5));
    send_srb( s );
    /* No time limit: APIX.VXD keeps a pointer in the SRB until it completes (tools/aspihold). */
    while( *(volatile BYTE *)&s->Status == 0 ) Sleep( 0 );
    return( s->Status );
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
        while( *p == ' ' ) ++p;
        if( *p == 0 ) break;
        if( *p == '"' ) {
            argv[argc++] = ++p;
            while( *p && *p != '"' ) ++p;
        } else {
            argv[argc++] = p;
            while( *p && *p != ' ' ) ++p;
        }
        if( *p ) *p++ = 0;
    }
    return( argc );
}

static int fails;

static int differ( const BYTE *a, const BYTE *b, DWORD n )
{
    while( n-- ) if( *a++ != *b++ ) return( 1 );
    return( 0 );
}

static void round_trip( int ha, int t, int lun, DWORD lba, int count, BYTE seed )
{
    BYTE     cdb[6];
    SRB_EXEC s;
    DWORD    i, len = (DWORD)count * 512, bad = 0, first = 0;
    int      ws, rs;

    for( i = 0; i < len; ++i ) wbuf[i] = (BYTE)(seed + i * 7 + (i >> 9));
    cdb[0] = 0x0A; cdb[1] = (BYTE)(lba >> 16); cdb[2] = (BYTE)(lba >> 8); cdb[3] = (BYTE)lba;
    cdb[4] = (BYTE)count; cdb[5] = 0;
    ws = exec( ha, t, lun, cdb, 6, 0x10, wbuf, len, &s );
    memset( rbuf, 0xA5, sizeof( rbuf ) );
    cdb[0] = 0x08;
    rs = exec( ha, t, lun, cdb, 6, 0x08, rbuf, len, &s );
    for( i = 0; i < len; ++i ) {
        if( rbuf[i] != wbuf[i] ) { if( !bad ) first = i; ++bad; }
    }
    say( "%d sector(s) at LBA %lu: write %02X read %02X, %lu bytes differ", count, lba, ws, rs, bad );
    if( bad ) say( " (first at %lu)", first );
    say( "\r\n" );
    if( bad || ws != 1 || rs != 1 ) ++fails;
}

static void over( int ha, int t, int lun, DWORD lba )
{
    BYTE     cdb[6];
    SRB_EXEC s;
    DWORD    i, tries, zero = 0, same = 0;
    int      st;

    round_trip( ha, t, lun, lba, 2, 0x66 );     /* wbuf: what both sectors hold now */
    cdb[0] = 0x0A; cdb[1] = (BYTE)(lba >> 16); cdb[2] = (BYTE)(lba >> 8); cdb[3] = (BYTE)lba; cdb[4] = 2; cdb[5] = 0;
    st = exec( ha, t, lun, cdb, 6, 0x10, wbuf, 512, &s );
    say( "WRITE 2 sectors with data for 1: status %02X host %02X target %02X\r\n", st, s.HaStat, s.TargStat );
    cdb[0] = 0x08;
    for( tries = 1; tries <= 4; ++tries ) {     /* unit attention after a bus reset */
        memset( rbuf, 0xA5, sizeof( rbuf ) );
        st = exec( ha, t, lun, cdb, 6, 0x08, rbuf, 1024, &s );
        if( st == 1 ) break;
    }
    for( i = 512; i < 1024; ++i ) { if( !rbuf[i] ) ++zero; if( rbuf[i] == wbuf[i] ) ++same; }
    say( "read back: status %02X after %lu tries; second sector: %lu bytes kept, %lu zero\r\n", st, tries, same, zero );
    if( st != 1 || same != 512 ) ++fails;
}

/* The adapter's own name (its miniport's file name), 16 characters. */
static int adapter( int ha, char *name )
{
    BYTE b[64];
    int  i;

    memset( b, 0, sizeof( b ) );
    b[2] = (BYTE)ha;
    send_srb( b );                              /* SC_HA_INQUIRY */
    if( b[1] != 1 ) return( 0 );
    for( i = 0; i < 16; ++i ) name[i] = (char)b[26 + i];
    for( name[16] = 0; i && (name[i - 1] == ' ' || !name[i - 1]); ) name[--i] = 0;
    return( b[8] );
}

static void list( void )
{
    BYTE     cdb[6] = { 0x12, 0, 0, 0, 36, 0 };
    char     name[17];
    SRB_EXEC s;
    int      ha, n, t;

    for( ha = 0, n = 1; ha < n; ++ha ) {
        n = adapter( ha, name );
        if( !n ) return;
        say( "%d: %s\r\n", ha, name );
        for( t = 0; t < 7; ++t ) {
            memset( rbuf, 0, 37 );
            if( exec( ha, t, 0, cdb, 6, 0x08, rbuf, 36, &s ) != 1 || rbuf[0] == 0x7F ) continue;
            rbuf[32] = 0;
            say( "   ID %d type %d %s\r\n", t, rbuf[0] & 0x1F, (char *)rbuf + 8 );
        }
    }
}

static void run( int argc, char **argv )
{
    char      name[17];
    HINSTANCE dll = LoadLibraryA( "WNASPI32.DLL" );
    BYTE      ms[12] = { 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 2, 0 };    /* header + block descriptor: 512-byte blocks */
    BYTE      sel[6] = { 0x15, 0x10, 0, 0, 12, 0 };               /* MODE SELECT(6), PF, 12 bytes */
    BYTE      cdb[6];
    SRB_EXEC  s;
    int       ha, t, lun;
    DWORD     lba;

    send_srb = dll ? (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" ) : NULL;
    if( send_srb == NULL ) { say( "no WNASPI32\r\n" ); return; }
    if( argc == 1 ) { list(); return; }
    if( argc < 6 ) { say( "usage: WRTEST ha driver target lun first_lba [over]\r\n" ); return; }
    ha = num( argv[1] ); t = num( argv[3] ); lun = num( argv[4] ); lba = (DWORD)num( argv[5] );
    name[0] = 0;
    adapter( ha, name );
    if( lstrcmpiA( name, argv[2] ) ) { say( "adapter %d is '%s', not '%s': stopping\r\n", ha, name, argv[2] ); return; }
    if( lba > 0x1FFFF0 ) { say( "a 6-byte command reaches block 2097151 at most\r\n" ); return; }
    say( "WRTEST %d (%s) ID %d LUN %d from LBA %lu\r\n", ha, name, t, lun, lba );
    cdb[0] = 0x08; cdb[1] = (BYTE)(lba >> 16); cdb[2] = (BYTE)(lba >> 8); cdb[3] = (BYTE)lba; cdb[4] = 12; cdb[5] = 0;
    if( exec( ha, t, lun, cdb, 6, 0x08, keep, sizeof( keep ), &s ) != 1 ) { say( "cannot save the sectors: stopping\r\n" ); return; }
    if( argc > 6 ) over( ha, t, lun, lba );
    round_trip( ha, t, lun, lba, 1, 0x11 );
    round_trip( ha, t, lun, lba + 1, 3, 0x22 );
    round_trip( ha, t, lun, lba + 4, 8, 0x33 );
    round_trip( ha, t, lun, lba, 1, 0x44 );
    say( "MODE SELECT 12 bytes: status %02X target %02X\r\n", exec( ha, t, lun, sel, 6, 0x10, ms, 12, &s ), s.TargStat );
    round_trip( ha, t, lun, lba + 2, 1, 0x55 );
    cdb[0] = 0x0A; cdb[1] = (BYTE)(lba >> 16); cdb[2] = (BYTE)(lba >> 8); cdb[3] = (BYTE)lba; cdb[4] = 12; cdb[5] = 0;
    say( "restore 12 sectors: status %02X\r\n", exec( ha, t, lun, cdb, 6, 0x10, keep, sizeof( keep ), &s ) );
    cdb[0] = 0x08;
    memset( wbuf, 0xA5, sizeof( wbuf ) );
    exec( ha, t, lun, cdb, 6, 0x08, wbuf, 4096, &s );
    say( "restored check (first 8 sectors): %s\r\n", differ( wbuf, keep, 4096 ) ? "DIFFERS" : "same" );
    say( "%s\r\n", fails ? "FAIL" : "PASS" );
}

void entry( void )
{
    char *argv[8];
    int   argc;

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( "C:\\WRTEST.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    argc = split( GetCommandLineA(), argv, 8 );
    run( argc, argv );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
