/* TICKTEST.EXE - a DOS ASPI driver and its card's own BIOS at the same time.
 *
 *   TICKTEST id [drive]    drive 80 (default) or 81: the BIOS disk to read, in hex
 *
 * Reads the first 64 blocks of a BIOS disk for 20 seconds. Meanwhile the timer interrupt, as a packet
 * driver's would, reads block 20 of SCSI disk id through the ASPI driver. Each side's data is compared with
 * what it read before the two were mixed. Also says whether INT 13h comes back with interrupts on.
 * Writes nothing.
 *
 * Build: build.ps1 (Open Watcom, 8086 instructions).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <dos.h>
#include <i86.h>

typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;

#define BLOCKS  64u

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
static void (__interrupt __far *old1c)();
static SRB              srb;
static BYTE             mine[512], first[512], sect[512];
static BYTE             ref[BLOCKS * 512u];
static volatile int     id, on, inside;
static volatile DWORD   done, refused, wrong, failed;

static void ask( void )
{
    memset( &srb, 0, sizeof( srb ) );
    srb.cmd = 2;
    srb.id = (BYTE)id;
    srb.flags = 0x08;
    srb.len = 512;
    srb.buf = mine;
    srb.sense_len = 14;
    srb.cdb_len = 10;
    srb.cdb[0] = 0x28;
    srb.cdb[5] = 20;
    srb.cdb[8] = 1;
    memset( mine, 0x33, sizeof( mine ) );
    aspi( &srb );
}

static void __interrupt __far tick( void )
{
    if( on && !inside ) {
        inside = 1;
        ask();
        if( srb.status == 1 ) {
            ++done;
            if( memcmp( mine, first, 512 ) ) ++wrong;
        } else if( srb.status == 4 && srb.ha_stat == 0 && srb.tgt_stat == 0 ) ++refused;
        else ++failed;
        inside = 0;
    }
    _chain_intr( old1c );
}

static WORD flags( void );
#pragma aux flags = "pushf" "pop ax" value [ax];

static int bios( int drive, WORD block, BYTE *to, WORD *iflag )
{
    union REGPACK   r;

    memset( &r, 0, sizeof( r ) );
    r.w.ax = 0x0201;
    r.w.cx = (block % 16) + 1;
    r.w.dx = (WORD)((block / 16) << 8) | drive;
    r.w.es = FP_SEG( to );
    r.w.bx = FP_OFF( to );
    intr( 0x13, &r );
    *iflag = r.w.flags & 0x200;
    return( !(r.w.flags & 1) );
}

int main( int argc, char **argv )
{
    int             h, drive = 0x80;
    WORD            i, iflag, bad = 0;
    DWORD           t, n = 0;
    DWORD volatile far *clock = MK_FP( 0x40, 0x6C );
    union REGS      r;
    struct SREGS    s;

    if( argc < 2 ) { printf( "TICKTEST id [drive]\n" ); return( 2 ); }
    id = argv[1][0] - '0';
    if( argc > 2 ) drive = (int)strtol( argv[2], NULL, 16 );
    if( _dos_open( "SCSIMGR$", O_RDONLY, &h ) ) { printf( "No ASPI driver.\n" ); return( 2 ); }
    segread( &s );
    r.x.ax = 0x4402;
    r.x.bx = h;
    r.x.cx = 4;
    r.x.dx = FP_OFF( &aspi );
    s.ds = FP_SEG( &aspi );
    intdosx( &r, &r, &s );
    _dos_close( h );

    for( i = 0; i < 3; ++i ) ask();         /* the first may bring a unit attention */
    if( srb.status != 1 ) { printf( "ID %d does not read: status %02X, adapter %02X\nFAIL\n", id, srb.status, srb.ha_stat ); return( 1 ); }
    memcpy( first, mine, 512 );
    for( i = 0; i < BLOCKS; ++i ) {
        if( !bios( drive, i, ref + i * 512u, &iflag ) ) { printf( "BIOS disk %02X does not read.\nFAIL\n", drive ); return( 1 ); }
    }
    printf( "INT 13h comes back with interrupts %s\n", iflag ? "on" : "OFF" );
    _enable();

    old1c = _dos_getvect( 0x1C );
    _dos_setvect( 0x1C, tick );
    on = 1;
    t = *clock;
    while( *clock - t < 364 && bad < 20 ) {
        i = (WORD)(n % BLOCKS);
        memset( sect, 0x44, sizeof( sect ) );
        if( !bios( drive, i, sect, &iflag ) || memcmp( sect, ref + i * 512u, 512 ) ) ++bad;
        _enable();
        ++n;
    }
    on = 0;
    _dos_setvect( 0x1C, old1c );
    printf( "BIOS reads: %lu, wrong %u\n", n, bad );
    printf( "ASPI reads from the timer: %lu, wrong %lu, failed %lu, refused %lu\n", done, wrong, failed, refused );
    i = bad || wrong || failed;
    printf( i ? "FAIL\n" : "PASS\n" );
    return( i );
}
