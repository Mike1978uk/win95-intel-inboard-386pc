/* WD33TEST.EXE - try a DOS ASPI driver on one SCSI disk.
 *
 *   WD33TEST id            lists the devices, reads the first 512 KB two ways and compares
 *   WD33TEST id /WRITE     also writes a pattern over the LAST 256 KB of the disk, reads it
 *                         back, and puts back what was there
 *
 *   /QUICK                leaves out the commands of odd kinds and lengths
 *
 * The two ways: 32 KB at a time, which is read in fast blocks where the card can, and 32 KB plus a
 * 100-byte allowance the drive does not fill, which makes the driver wait for every byte.
 *
 * Build: build.ps1 (Open Watcom, 8086 instructions).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <malloc.h>
#include <dos.h>
#include <i86.h>
#include <conio.h>

typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;

/* N53CTEST.EXE is this program with a smaller command in the odd cases: 86Box takes 1.7 ms for each
 * byte a 53C80 card moves by itself. */
#ifdef N53C
#define NAME    "N53CTEST"
#define ODD     2
#define ODDTEXT "1024"
#else
#define NAME    "WD33TEST"
#define ODD     16
#define ODDTEXT "8192"
#endif
#define ODDBYTES (ODD * 512)

#define CHUNK   64u                     /* blocks in one command: 32 KB */
#define BYTES   (CHUNK * 512u)
#define READS   16u                     /* 512 KB */
#define WRITES  8u                      /* 256 KB */

#pragma pack( 1 )
typedef struct {
    BYTE        cmd, status, ha, flags;
    DWORD       rsvd;
    BYTE        id, lun;
    DWORD       len;
    BYTE        sense_len;
    BYTE far    *buf;
    DWORD       link;
    BYTE        cdb_len, ha_stat, tgt_stat;
    DWORD       post;
    BYTE        ws[34];
    BYTE        cdb[32];
} SRB;
#pragma pack()

/* WD33ASPI.SYS keeps the chip's last words at offset 12h of its segment. */
typedef struct {
    char        mark[4];
    BYTE        layout, fail_stat, fail_phase, saved_stat, saved_phase, saved_count, no_atn;
} DIAG;

static DIAG far *diag;                  /* NULL: another driver */
static void (__cdecl far *aspi)( SRB far * );
static SRB      srb;
static BYTE far *a, *b, *keep;
static DWORD    ticks;

/* Timer 0 in the BIOS's mode 3 counts by twos and passes zero twice a tick, which leaves half a
 * tick unknown. Mode 2 counts once, by ones, and the tick keeps its rate. */
static void timer_mode( BYTE mode )
{
    _disable();
    outp( 0x43, 0x30 | mode << 1 );
    outp( 0x40, 0 );
    outp( 0x40, 0 );
    _enable();
}

static void timer_back( void )
{
    timer_mode( 3 );
}

/* Counts of 0.838 us: the BIOS tick and what the timer has counted of the next. */
static DWORD now( void )
{
    DWORD       t;
    WORD        c;

    do {
        t = *(volatile DWORD far *)MK_FP( 0x40, 0x6C );
        _disable();
        outp( 0x43, 0 );
        c = (WORD)inp( 0x40 );
        c |= (WORD)inp( 0x40 ) << 8;
        _enable();
    } while( t != *(volatile DWORD far *)MK_FP( 0x40, 0x6C ) );
    return( (t << 16) + (WORD)(0u - c) );
}

static void chip_said( void )
{
    if( diag && srb.ha_stat ) printf( "  chip %02X at %02X", diag->fail_stat, diag->fail_phase );
}

static int run( int id, int dir, DWORD len, BYTE far *buf, const BYTE *cdb, int n )
{
    DWORD       t;

    memset( &srb, 0, sizeof( srb ) );
    srb.cmd = 2;
    srb.id = (BYTE)id;
    srb.flags = (BYTE)dir;
    srb.len = len;
    srb.buf = buf;
    srb.sense_len = 14;
    srb.cdb_len = (BYTE)n;
    memcpy( srb.cdb, cdb, n );
    t = now();
    aspi( &srb );
    while( *(volatile BYTE *)&srb.status == 0 );
    ticks += now() - t;
    return( srb.status == 1 );
}

static int rw( int op, int id, DWORD lba, BYTE far *buf, WORD extra )
{
    BYTE        c[10];
    int         tries, ok;

    memset( c, 0, sizeof( c ) );
    c[0] = (BYTE)op;
    c[2] = (BYTE)(lba >> 24);
    c[3] = (BYTE)(lba >> 16);
    c[4] = (BYTE)(lba >> 8);
    c[5] = (BYTE)lba;
    c[8] = CHUNK;
    for( tries = 0; tries < 2; ++tries ) {
        ok = run( id, op == 0x2A ? 0x10 : 0x08, (DWORD)BYTES + extra, buf, c, 10 );
        if( ok || srb.tgt_stat != 2 || (srb.cdb[10 + 2] & 15) != 6 ) break;  /* once more after a unit attention */
    }
    if( !ok ) {
        printf( "  command %02X at block %lu: status %02X, adapter %02X, drive %02X, sense %X/%02X",
                op, lba, srb.status, srb.ha_stat, srb.tgt_stat, srb.cdb[12] & 15, srb.cdb[22] );
        chip_said();
        printf( "\n" );
    }
    return( ok );
}

static void speed( const char *what, DWORD bytes )
{
    ticks = (ticks + 128) >> 8;         /* 4661 a second */
    if( ticks == 0 ) ticks = 1;
    printf( "  %-28s %5lu KB/s\n", what, bytes / 1024UL * 4661UL / ticks );
}

/* The commands that go wrong first: every start and length around a page, more or less data than
 * asked for, no direction given, a command longer than its kind, a device reset, and the BIOS's own
 * reads in between. a holds blocks 0 to 63. */
static int odd_cases( int id )
{
    static const WORD   lens[] = { 1, 2, 3, 11, 12, 13, 255, 256, 257, 511, 513, ODDBYTES / 2 - 1, ODDBYTES - 1 };
    static BYTE         bios1[512], bios2[512];
    BYTE                c[10];
    BYTE far            *p;
    union REGS          r;
    struct SREGS        s;
    DWORD               edge;
    WORD                i, k, n, bad = 0;

    memset( c, 0, sizeof( c ) );
    c[0] = 0x28;
    c[8] = ODD;
    /* one of the 64 KB lines of the bus lies in b or not; go round it in small steps if it does */
    edge = (((DWORD)FP_SEG( b ) << 4) + FP_OFF( b ) + 0xFFFFUL) & 0xFFFF0000UL;
    edge -= ((DWORD)FP_SEG( b ) << 4) + FP_OFF( b );
    if( edge < 600 || edge > BYTES - 9000 ) edge = 4096;
    for( i = 0; i < 24; ++i ) {
        p = b + (WORD)edge - 520 + i * 43;
        _fmemset( b, 0x33, BYTES );
        if( !run( id, 0x08, ODDBYTES, p, c, 10 ) || _fmemcmp( p, a, ODDBYTES ) || p[-1] != 0x33 || p[ODDBYTES] != 0x33 ) {
            printf( "  start %u: wrong\n", i );
            ++bad;
        }
    }
    for( i = 0; i < sizeof( lens ) / sizeof( lens[0] ); ++i ) {
        n = lens[i];                    /* the drive sends 8 KB: more than there is room for */
        _fmemset( b, 0x33, BYTES );
        run( id, 0x08, n, b + 1, c, 10 );
        if( srb.status == 1 || _fmemcmp( b + 1, a, n ) || b[0] != 0x33 || b[n + 1] != 0x33 ) {
            printf( "  %u of " ODDTEXT " bytes: wrong (%02X %02X)\n", n, srb.status, srb.ha_stat );
            ++bad;
        }
    }
    _fmemset( b, 0x33, BYTES );
    if( !run( id, 0x00, ODDBYTES, b, c, 10 ) || _fmemcmp( b, a, ODDBYTES ) ) { printf( "  no direction given: wrong\n" ); ++bad; }
    memset( c, 0, sizeof( c ) );
    c[0] = 0x12;
    c[4] = 36;
    _fmemset( b, 0x33, 64 );
    if( !run( id, 0x08, 36, b, c, 10 ) || _fmemcmp( b + 8, "86Box", 5 ) && (b[0] & 31) || b[36] != 0x33 ) {
        printf( "  long command: wrong (%02X %02X)\n", srb.status, srb.ha_stat );
        ++bad;
    }
    memset( &srb, 0, sizeof( srb ) );
    srb.cmd = 4;
    srb.id = (BYTE)id;
    aspi( &srb );
    /* 86Box's drives do not know the message; the driver then resets the bus and says so */
    if( srb.status != 1 ) printf( "  (the drive does not take a device reset)\n" );
    memset( c, 0, sizeof( c ) );
    run( id, 0, 0, b, c, 6 );           /* takes the unit attention */
    /* BIOS disk 80h: its block 0 and 1 again and again, with ours in between */
    segread( &s );
    for( i = 0; i < 6; ++i ) {
        r.x.ax = 0x0201;
        r.x.cx = 1 + (i & 1);
        r.x.dx = 0x80;
        r.x.bx = FP_OFF( bios1 );
        s.es = FP_SEG( bios1 );
        int86x( 0x13, &r, &r, &s );
        if( r.x.cflag ) { printf( "  (no BIOS disk)\n" ); break; }
        c[0] = 0x28;
        c[5] = 20;
        c[8] = 1;
        run( id, 0x08, 512, b, c, 10 );
        r.x.ax = 0x0201;
        r.x.cx = 1 + (i & 1);
        r.x.dx = 0x80;
        r.x.bx = FP_OFF( bios2 );
        s.es = FP_SEG( bios2 );
        int86x( 0x13, &r, &r, &s );
        for( k = 0; k < 512 && bios1[k] == bios2[k]; ++k ) ;
        if( r.x.cflag || k < 512 || _fmemcmp( b, a + 20 * 512, 512 ) ) { printf( "  BIOS reads mixed with ours: wrong\n" ); ++bad; break; }
    }
    if( !bad ) printf( "  odd starts, lengths and commands  right\n" );
    return( bad );
}

/* A write of two blocks with data for one: the drive asks for more than there is, and what the
 * driver does then must not change the second block. keep holds the CHUNK blocks at lba. */
static int short_write( int id, DWORD lba )
{
    BYTE        c[10];
    WORD        k, same = 0;

    for( k = 0; k < BYTES; ++k ) a[k] = (BYTE)(k * 5 + 0x41);
    if( !rw( 0x2A, id, lba, a, 0 ) ) return( 1 );
    memset( c, 0, sizeof( c ) );
    c[0] = 0x2A;
    c[2] = (BYTE)(lba >> 24);
    c[3] = (BYTE)(lba >> 16);
    c[4] = (BYTE)(lba >> 8);
    c[5] = (BYTE)lba;
    c[8] = 2;
    run( id, 0x10, 512, a, c, 10 );
    printf( "  short write: status %02X, adapter %02X; ", srb.status, srb.ha_stat );
    memset( c, 0, sizeof( c ) );
    run( id, 0, 0, b, c, 6 );           /* takes the unit attention a bus reset leaves */
    if( rw( 0x28, id, lba, b, 0 ) )
        for( k = 512; k < 1024; ++k ) if( b[k] == a[k] ) ++same;
    printf( "next block: %u of 512 bytes kept\n", same );
    if( !rw( 0x2A, id, lba, keep, 0 ) || !rw( 0x28, id, lba, b, 100 ) || _fmemcmp( keep, b, BYTES ) ) {
        printf( "  block %lu: the old contents did not go back\n", lba );
        return( 1 );
    }
    return( same != 512 );
}

int main( int argc, char **argv )
{
    static const BYTE   inq[6] = { 0x12, 0, 0, 0, 36, 0 }, cap[10] = { 0x25 };
    int                 h, i, id, bad = 0, write = 0, quick = 0;
    WORD                k, n;
    DWORD               blocks, lba, tf = 0, ts = 0;

    if( argc < 2 || argv[1][0] < '0' || argv[1][0] > '6' ) {
        printf( NAME " id [/WRITE] [/QUICK]\n" );
        return( 2 );
    }
    id = argv[1][0] - '0';
    for( i = 2; i < argc; ++i ) {
        if( !stricmp( argv[i], "/WRITE" ) ) write = 1;
        if( !stricmp( argv[i], "/QUICK" ) ) quick = 1;
    }
    if( _dos_open( "SCSIMGR$", O_RDONLY, &h ) ) {
        printf( "No ASPI driver.\n" );
        return( 2 );
    }
    {
        union REGS      r;
        struct SREGS    s;

        segread( &s );
        r.x.ax = 0x4402;
        r.x.bx = h;
        r.x.cx = 4;
        r.x.dx = FP_OFF( &aspi );
        s.ds = FP_SEG( &aspi );
        intdosx( &r, &r, &s );
        _dos_close( h );
        if( r.x.cflag || aspi == NULL ) {
            printf( "The ASPI driver is not active.\n" );
            return( 2 );
        }
    }
    diag = (DIAG far *)MK_FP( FP_SEG( aspi ), 0x12 );
    if( _fmemcmp( diag->mark, "WD33", 4 ) || diag->layout != 2 ) diag = NULL;
    timer_mode( 2 );
    atexit( timer_back );
    a = _fmalloc( BYTES + 100 );
    b = _fmalloc( BYTES + 100 );
    keep = _fmalloc( BYTES );
    if( a == NULL || b == NULL || keep == NULL ) {
        printf( "Not enough memory.\n" );
        return( 2 );
    }
    for( i = 0; i < 7; ++i ) {
        _fmemset( a, 0, 36 );
        if( run( i, 0x08, 36, a, inq, 6 ) || (srb.tgt_stat == 2 && run( i, 0x08, 36, a, inq, 6 )) )
            printf( "ID %d: type %d  %.28Fs\n", i, a[0] & 31, a + 8 );
        else {
            printf( "ID %d: nothing (%02X)", i, srb.ha_stat );
            if( srb.ha_stat != 0x11 ) chip_said();
            printf( "\n" );
        }
    }
    if( diag && diag->saved_count )
        printf( "  rescued %u, last: chip %02X at %02X\n", diag->saved_count, diag->saved_stat, diag->saved_phase );
    if( diag && diag->no_atn ) printf( "  selected without ATN, one bit per ID: %02X\n", diag->no_atn );
    if( !run( id, 0x08, 8, a, cap, 10 ) && !run( id, 0x08, 8, a, cap, 10 ) ) {
        printf( "ID %d does not give its size.\nFAIL\n", id );
        return( 1 );
    }
    blocks = ((DWORD)a[0] << 24 | (DWORD)a[1] << 16 | (WORD)(a[2] << 8) | a[3]) + 1;
    printf( "ID %d: %lu blocks of %u\n", id, blocks, (WORD)(a[6] << 8) | a[7] );
    if( ((WORD)(a[6] << 8) | a[7]) != 512 || blocks < 2048 ) {
        printf( "Not a disk this program can use.\n" );
        return( 2 );
    }

    for( n = 0; n < READS; ++n ) {
        fputc( '.', stderr );            /* a sign of life when the report goes to a file */
        lba = (DWORD)n * CHUNK;
        _fmemset( a, 0x11, BYTES );
        _fmemset( b, 0x22, BYTES + 100 );
        ticks = 0;
        if( !rw( 0x28, id, lba, a, 0 ) ) { ++bad; break; }
        tf += ticks;
        ticks = 0;
        if( !rw( 0x28, id, lba, b, 100 ) ) { ++bad; break; }
        ts += ticks;
        if( _fmemcmp( a, b, BYTES ) ) { printf( "  block %lu: the two reads differ\n", lba ); ++bad; }
        for( k = 0; k < 100; ++k ) if( b[BYTES + k] != 0x22 ) { printf( "  written past the data\n" ); ++bad; break; }
    }
    ticks = tf;
    speed( "read, normal", (DWORD)n * BYTES );
    ticks = ts;
    speed( "read, waiting for every byte", (DWORD)n * BYTES );

    if( !quick && !bad && rw( 0x28, id, 0, a, 0 ) ) bad += odd_cases( id );

    if( write ) {
        tf = 0;
        for( n = 0; n < WRITES && !bad; ++n ) {
            fputc( '.', stderr );
            lba = blocks - (DWORD)WRITES * CHUNK + (DWORD)n * CHUNK;
            if( !rw( 0x28, id, lba, keep, 0 ) ) { ++bad; break; }
            for( k = 0; k < BYTES; ++k ) a[k] = (BYTE)(k * 7 + (k >> 8) * 13 + n);
            ticks = 0;
            if( !rw( 0x2A, id, lba, a, 0 ) ) ++bad;
            tf += ticks;
            if( !rw( 0x28, id, lba, b, 100 ) || _fmemcmp( a, b, BYTES ) ) { printf( "  block %lu: not what was written\n", lba ); ++bad; }
            if( !rw( 0x2A, id, lba, keep, 0 ) || !rw( 0x28, id, lba, b, 100 ) || _fmemcmp( keep, b, BYTES ) ) {
                printf( "  block %lu: the old contents did not go back\n", lba );
                ++bad;
            }
        }
        if( !bad && !quick ) bad += short_write( id, lba );
        ticks = tf;
        speed( "write", (DWORD)n * BYTES );
    }
    fputc( '\n', stderr );
    printf( bad ? "FAIL\n" : "PASS\n" );
    return( bad != 0 );
}
