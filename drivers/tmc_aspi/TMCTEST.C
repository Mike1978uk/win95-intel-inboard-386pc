/* TMCTEST.EXE - try a DOS ASPI driver on one SCSI disk.
 *
 *   TMCTEST id            lists the devices, reads the first 512 KB two ways and compares
 *   TMCTEST id /WRITE     also writes a pattern over the LAST 256 KB of the disk, reads it
 *                         back, and puts back what was there
 *
 * The two ways: 32 KB at a time, which TMCASPI.SYS reads in fast blocks, and 32 KB plus a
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

typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;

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

static void (__cdecl far *aspi)( SRB far * );
static SRB      srb;
static BYTE far *a, *b, *keep;

static DWORD now( void )
{
    return( *(volatile DWORD far *)MK_FP( 0x40, 0x6C ) );
}

static int run( int id, int dir, DWORD len, BYTE far *buf, const BYTE *cdb, int n )
{
    memset( &srb, 0, sizeof( srb ) );
    srb.cmd = 2;
    srb.id = (BYTE)id;
    srb.flags = (BYTE)dir;
    srb.len = len;
    srb.buf = buf;
    srb.sense_len = 14;
    srb.cdb_len = (BYTE)n;
    memcpy( srb.cdb, cdb, n );
    aspi( &srb );
    while( *(volatile BYTE *)&srb.status == 0 );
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
    if( !ok ) printf( "  command %02X at block %lu: status %02X, adapter %02X, drive %02X, sense %X/%02X\n",
                      op, lba, srb.status, srb.ha_stat, srb.tgt_stat, srb.cdb[12] & 15, srb.cdb[22] );
    return( ok );
}

/* One command takes a fraction of a 55 ms clock tick, so many are timed as one run of 3 seconds. */
static int timed( const char *what, int op, int id, DWORD lba, WORD spread, BYTE far *buf, WORD extra )
{
    DWORD       t = now(), took;
    WORD        n = 0;

    while( now() == t );
    t = now();
    do {
        if( !rw( op, id, lba + (DWORD)(n % spread) * CHUNK, buf, extra ) ) return( 0 );
        ++n;
        took = now() - t;
    } while( took < 55 );
    printf( "  %-28s %5lu KB/s\n", what, (DWORD)n * (BYTES / 1024u) * 182UL / 10UL / took );
    return( 1 );
}

int main( int argc, char **argv )
{
    static const BYTE   inq[6] = { 0x12, 0, 0, 0, 36, 0 }, cap[10] = { 0x25 };
    int                 h, i, id, bad = 0;
    WORD                k, n;
    DWORD               blocks, lba;

    if( argc < 2 || argv[1][0] < '0' || argv[1][0] > '6' ) {
        printf( "TMCTEST id [/WRITE]\n" );
        return( 2 );
    }
    id = argv[1][0] - '0';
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
    }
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
        else printf( "ID %d: nothing (%02X)\n", i, srb.ha_stat );
    }
    if( !run( id, 0x08, 8, a, cap, 10 ) && !run( id, 0x08, 8, a, cap, 10 ) ) {
        printf( "ID %d does not give its size.\nFAIL\n", id );
        return( 1 );
    }
    blocks = ((DWORD)a[0] << 24 | (DWORD)a[1] << 16 | (WORD)(a[2] << 8) | a[3]) + 1;
    printf( "ID %d: %lu blocks of %u\n", id, blocks, (WORD)(a[6] << 8) | a[7] );
    if( ((WORD)(a[6] << 8) | a[7]) != 512 || blocks < 8192 ) {
        printf( "Not a disk this program can use.\n" );
        return( 2 );
    }

    for( n = 0; n < READS; ++n ) {
        fputc( '.', stderr );            /* a sign of life when the report goes to a file */
        lba = (DWORD)n * CHUNK;
        _fmemset( a, 0x11, BYTES );
        _fmemset( b, 0x22, BYTES + 100 );
        if( !rw( 0x28, id, lba, a, 0 ) ) { ++bad; break; }
        if( !rw( 0x28, id, lba, b, 100 ) ) { ++bad; break; }
        if( _fmemcmp( a, b, BYTES ) ) { printf( "  block %lu: the two reads differ\n", lba ); ++bad; }
        for( k = 0; k < 100; ++k ) if( b[BYTES + k] != 0x22 ) { printf( "  written past the data\n" ); ++bad; break; }
    }
    if( !bad && (!timed( "read, normal", 0x28, id, 0, READS, a, 0 ) || !timed( "read, waiting for every byte", 0x28, id, 0, READS, b, 100 )) ) ++bad;

    if( argc > 2 && !stricmp( argv[2], "/WRITE" ) ) {
        for( n = 0; n < WRITES && !bad; ++n ) {
            fputc( '.', stderr );
            lba = blocks - (DWORD)WRITES * CHUNK + (DWORD)n * CHUNK;
            if( !rw( 0x28, id, lba, keep, 0 ) ) { ++bad; break; }
            for( k = 0; k < BYTES; ++k ) a[k] = (BYTE)(k * 7 + (k >> 8) * 13 + n);
            if( n == 0 ) {
                if( !timed( "write", 0x2A, id, lba, 1, a, 0 ) ) ++bad;
            } else if( !rw( 0x2A, id, lba, a, 0 ) ) ++bad;
            if( !rw( 0x28, id, lba, b, 100 ) || _fmemcmp( a, b, BYTES ) ) { printf( "  block %lu: not what was written\n", lba ); ++bad; }
            if( !rw( 0x2A, id, lba, keep, 0 ) || !rw( 0x28, id, lba, b, 100 ) || _fmemcmp( keep, b, BYTES ) ) {
                printf( "  block %lu: the old contents did not go back\n", lba );
                ++bad;
            }
        }
    }
    fputc( '\n', stderr );
    printf( bad ? "FAIL\n" : "PASS\n" );
    return( bad != 0 );
}
