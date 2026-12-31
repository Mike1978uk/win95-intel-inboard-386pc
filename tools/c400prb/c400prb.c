/* C400PRB: what the T130B's 53C400 buffer port yields after a short read (#61).
 * T130.MPD reads a whole 128-byte block from the buffer port even when the target
 * left DATA IN part-way through it; this shows what lands in the caller's memory
 * then, so the 86Box model can do the same. Reads only, through WNASPI32: a disk
 * on the given target/LUN is read, never written. Writes C:\C400PRB.TXT.
 *
 *   C400PRB ha target lun
 *
 * Each command's buffer is filled with A5h first, so untouched bytes show.
 * No C runtime (retail Windows 95 has no MSVCRT). */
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

#define SC_EXEC_SCSI_CMD    0x02
#define SRB_DIR_IN          0x08
#define SS_PENDING          0x00
#define MARK                0xA5

typedef DWORD (__cdecl *ASPI_INFO)( void );
typedef DWORD (__cdecl *ASPI_SEND)( void * );

static ASPI_SEND send_srb;
static HANDLE    out_file, out_con;
static BYTE      buf[1024];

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

static int exec( int ha, int t, int lun, const BYTE *cdb, int cdblen, DWORD len, SRB_EXEC *s )
{
    memset( buf, MARK, sizeof( buf ) );
    memset( s, 0, sizeof( *s ) );
    s->Cmd = SC_EXEC_SCSI_CMD;
    s->HaId = (BYTE)ha;
    s->Flags = SRB_DIR_IN;
    s->Target = (BYTE)t;
    s->Lun = (BYTE)lun;
    s->BufLen = len;
    s->BufPointer = buf;
    s->SenseLen = 14;
    s->CDBLen = (BYTE)cdblen;
    memcpy( s->CDB, cdb, cdblen );
    /* T130.MPD sends no IDENTIFY, so CDB byte 1 carries the LUN. */
    s->CDB[1] = (BYTE)((s->CDB[1] & 0x1F) | (lun << 5));
    send_srb( s );
    /* No time limit: APIX.VXD keeps a pointer in the SRB until it completes (tools/aspihold). */
    while( *(volatile BYTE *)&s->Status == SS_PENDING ) {
        Sleep( 0 );
    }
    return( s->Status );
}

/* Buffer in 16-byte rows; a row of all marker is folded into a count. */
static void dump( DWORD len )
{
    DWORD o, i, skip = 0;

    for( o = 0; o < len; o += 16 ) {
        for( i = 0; i < 16 && buf[o + i] == MARK; ++i );
        if( i == 16 ) { ++skip; continue; }
        if( skip ) { say( "      (%lu rows A5)\r\n", skip ); skip = 0; }
        say( "  %03lX:", o );
        for( i = 0; i < 16; ++i ) say( " %02X", buf[o + i] );
        say( "\r\n" );
    }
    if( skip ) say( "      (%lu rows A5)\r\n", skip );
}

static void step( const char *what, int ha, int t, int lun, const BYTE *cdb, int cdblen, DWORD len )
{
    SRB_EXEC s;
    int      st = exec( ha, t, lun, cdb, cdblen, len, &s );

    say( "%s: BufLen %lu, SRB status %02X ha %02X target %02X\r\n", what, len, st, s.HaStat, s.TargStat );
    dump( len );
}

static int num( const char *p )
{
    int v = 0;
    while( *p >= '0' && *p <= '9' ) v = v * 10 + (*p++ - '0');
    return( v );
}

static void run( int argc, char **argv )
{
    HINSTANCE dll = LoadLibraryA( "WNASPI32.DLL" );
    static const BYTE rd0[6]  = { 0x08, 0, 0, 0, 1, 0 };          /* READ(6) LBA 0, 1 block */
    static const BYTE rd1[6]  = { 0x08, 0, 0, 1, 1, 0 };          /* READ(6) LBA 1, 1 block */
    static const BYTE inq[6]  = { 0x12, 0, 0, 0, 36, 0 };         /* INQUIRY, 36 */
    static const BYTE ms255[10] = { 0x5A, 0, 0x3F, 0, 0, 0, 0, 0, 255, 0 };  /* MODE SENSE(10), all pages */
    static const BYTE ms256[10] = { 0x5A, 0, 0x3F, 0, 0, 0, 0, 1, 0, 0 };
    static const BYTE ms120[10] = { 0x5A, 0x08, 0x3F, 0, 0, 0, 0, 1, 0, 0 };  /* DBD: 8 bytes fewer */
    static const BYTE rcap[10]  = { 0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0 };       /* READ CAPACITY: 8 bytes */
    int ha, t, lun;

    if( argc < 4 ) { say( "usage: C400PRB ha target lun\r\n" ); return; }
    ha = num( argv[1] ); t = num( argv[2] ); lun = num( argv[3] );
    if( dll == NULL ) { say( "no WNASPI32.DLL\r\n" ); return; }
    send_srb = (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" );
    if( send_srb == NULL ) { say( "no SendASPI32Command\r\n" ); return; }
    say( "C400PRB %d:%d:%d\r\n", ha, t, lun );

    step( "INQUIRY 36 (reference)", ha, t, lun, inq, 6, 36 );
    /* The known data: two different sectors, read whole. */
    step( "READ LBA 0", ha, t, lun, rd0, 6, 512 );
    /* Whole blocks, then a block that never comes: what does the port give with nothing new? */
    step( "READ LBA 0 into 1024", ha, t, lun, rd0, 6, 1024 );
    step( "READ LBA 1 into 1024", ha, t, lun, rd1, 6, 1024 );
    /* A partial first block, after LBA 1 and after LBA 0: does the tail follow the last transfer? */
    step( "MODE SENSE 256 after LBA 1", ha, t, lun, ms256, 10, 256 );
    step( "READ LBA 0", ha, t, lun, rd0, 6, 512 );
    step( "MODE SENSE 256 after LBA 0", ha, t, lun, ms256, 10, 256 );
    step( "MODE SENSE 255 (odd length)", ha, t, lun, ms255, 10, 255 );
    /* Truly partial first blocks: 8 and 120 bytes, each after a sector with different contents. */
    step( "READ LBA 0", ha, t, lun, rd0, 6, 512 );
    step( "READ CAPACITY 256 after LBA 0", ha, t, lun, rcap, 10, 256 );
    step( "READ LBA 1", ha, t, lun, rd1, 6, 512 );
    step( "READ CAPACITY 256 after LBA 1", ha, t, lun, rcap, 10, 256 );
    step( "MODE SENSE DBD 256 after READ CAPACITY", ha, t, lun, ms120, 10, 256 );
    step( "READ LBA 0", ha, t, lun, rd0, 6, 512 );
    step( "MODE SENSE DBD 256 after LBA 0", ha, t, lun, ms120, 10, 256 );
    say( "done\r\n" );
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

void entry( void )
{
    char *argv[8];
    int   argc;

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( "C:\\C400PRB.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL );
    argc = split( GetCommandLineA(), argv, 8 );
    run( argc, argv );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
