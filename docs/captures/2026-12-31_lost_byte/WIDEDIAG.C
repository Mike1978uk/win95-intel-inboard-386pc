/* WIDEDIAG id passes offset-of-wide(hex): tells wrong writes from wrong reads, 16 and 32 bits at a time. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <malloc.h>
#include <dos.h>
#include <i86.h>
typedef unsigned char BYTE; typedef unsigned short WORD; typedef unsigned long DWORD;
#define CHUNK 64u
#define BYTES 32768u
#pragma pack( 1 )
typedef struct { BYTE cmd, status, ha, flags; DWORD rsvd; BYTE id, lun; DWORD len; BYTE sense_len; BYTE far *buf;
    DWORD link; BYTE cdb_len, ha_stat, tgt_stat; DWORD post; BYTE ws[34]; BYTE cdb[32]; } SRB;
#pragma pack()
static void (__cdecl far *aspi)( SRB far * );
static SRB srb;
static BYTE far *a, *b, *keep, *c2, far *wide;
static int id;
static int run( int dir, DWORD len, BYTE far *buf, const BYTE *cdb, int n )
{
    memset( &srb, 0, sizeof( srb ) );
    srb.cmd = 2; srb.id = (BYTE)id; srb.flags = (BYTE)dir; srb.len = len; srb.buf = buf;
    srb.sense_len = 14; srb.cdb_len = (BYTE)n; memcpy( srb.cdb, cdb, n );
    aspi( &srb );
    while( *(volatile BYTE *)&srb.status == 0 );
    return( srb.status == 1 );
}
static int rw( int w, DWORD lba, BYTE far *buf, int mode )
{
    BYTE c[10]; int ok;
    memset( c, 0, 10 ); c[0] = w ? 0x2A : 0x28;
    c[2] = (BYTE)(lba >> 24); c[3] = (BYTE)(lba >> 16); c[4] = (BYTE)(lba >> 8); c[5] = (BYTE)lba; c[8] = CHUNK;
    *wide = (BYTE)mode;
    ok = run( w ? 0x10 : 0x08, BYTES, buf, c, 10 );
    if( !ok ) printf( "command %02X mode %d: status %02X %02X %02X sense %X/%02X\n", c[0], mode, srb.status, srb.ha_stat, srb.tgt_stat, srb.cdb[12] & 15, srb.cdb[22] );
    return( ok );
}
static void note( const char *t, WORD n )
{
    printf( "%s %u\n", t, n ); fflush( stdout ); _dos_commit( 1 );
}
static void show( const char *what, BYTE far *want, BYTE far *got )
{
    WORD k, n = 0, first = 0, last = 0, blocks = 0, lb = 0xFFFF, s;
    for( k = 0; k < BYTES; ++k ) if( want[k] != got[k] ) { if( !n ) first = k; last = k; ++n; if( k / 128 != lb ) { lb = k / 128; ++blocks; } }
    printf( "    %s: %u bytes differ, %u to %u, in %u pieces of 128\n", what, n, first, last, blocks );
    if( !n ) return;
    s = first & ~15u;
    printf( "      want" ); for( k = 0; k < 32; ++k ) printf( " %02X", want[s + k] );
    printf( "\n      got " ); for( k = 0; k < 32; ++k ) printf( " %02X", got[s + k] ); printf( "\n" );
}
int main( int argc, char **argv )
{
    static const BYTE cap[10] = { 0x25 }, inq[6] = { 0x12, 0, 0, 0, 36, 0 };
    static const int wm[4] = { 0, 3, 0, 3 }, rm[4] = { 0, 0, 3, 3 };
    static int bad[4], err[4];
    int h, m, pass, passes, i, stop = 0; WORD k, off, n = 0; DWORD blocks, lba; BYTE orig;
    union REGS r; struct SREGS s;
    if( argc < 4 ) return( 2 );
    note( "start", argc );
    id = argv[1][0] - '0'; passes = atoi( argv[2] ); off = (WORD)strtoul( argv[3], NULL, 16 );
    if( _dos_open( "SCSIMGR$", O_RDONLY, &h ) ) { printf( "No ASPI driver.\n" ); return( 2 ); }
    segread( &s ); r.x.ax = 0x4402; r.x.bx = h; r.x.cx = 4; r.x.dx = FP_OFF( &aspi ); s.ds = FP_SEG( &aspi );
    intdosx( &r, &r, &s ); _dos_close( h );
    wide = (BYTE far *)MK_FP( FP_SEG( aspi ), off );
    a = _fmalloc( BYTES ); b = _fmalloc( BYTES ); keep = _fmalloc( BYTES ); c2 = _fmalloc( BYTES );
    if( !a || !b || !keep || !c2 ) { printf( "Not enough memory.\n" ); return( 2 ); }
    note( "driver at", FP_SEG( aspi ) );
    if( !run( 8, 36, a, inq, 6 ) && !run( 8, 36, a, inq, 6 ) ) return( 2 );
    if( a[0] & 31 ) { printf( "not a disk\n" ); return( 2 ); }
    if( !run( 8, 8, a, cap, 10 ) && !run( 8, 8, a, cap, 10 ) ) { printf( "no size\n" ); return( 1 ); }
    blocks = ((DWORD)a[0] << 24 | (DWORD)a[1] << 16 | (WORD)(a[2] << 8) | a[3]) + 1;
    if( (a[6] << 8 | a[7]) != 512 || blocks < 8192 ) return( 2 );
    for( i = 0; i < 3; ++i ) {      /* lets the driver finish its own trial of the card */
        BYTE c[10]; memset( c, 0, 10 ); c[0] = 0x28; c[8] = CHUNK; run( 8, BYTES, a, c, 10 ); note( "read, mode now", *wide );
    }
    orig = *wide;
    printf( "disk %d, %lu blocks, mode byte at %04X is %u\n", id, blocks, off, orig );
    if( orig != 3 ) { printf( "not 3: wrong address, or the card refused. Nothing written.\n" ); return( 1 ); }
    for( pass = 0; pass < passes && !stop; ++pass ) for( m = 0; m < 4 && !stop; ++m, ++n ) {
        if( n % 40 == 0 ) fputc( '.', stderr );
        if( n < 4 || n % 40 == 0 ) note( "round", n );
        lba = blocks - 512UL + (DWORD)(n & 7) * CHUNK;
        if( !rw( 0, lba, keep, 0 ) || !rw( 0, lba, b, 0 ) || _fmemcmp( keep, b, BYTES ) ) { printf( "%u: two 16-bit reads of the old contents differ; not written\n", n ); show( "old", keep, b ); ++stop; break; }
        for( k = 0; k < BYTES; ++k ) a[k] = (BYTE)(k * 7 + (k >> 8) * 13 + n);
        if( !rw( 1, lba, a, wm[m] ) ) ++stop;
        if( !rw( 0, lba, b, rm[m] ) ) { ++err[m]; _fmemcpy( b, a, BYTES ); }   /* the driver said so: not a wrong read */
        if( _fmemcmp( a, b, BYTES ) ) {
            ++bad[m];
            printf( "%u: write %d bits, read %d bits, block %lu: differs\n", n, wm[m] ? 32 : 16, rm[m] ? 32 : 16, lba );
            show( "first read ", a, b );
            rw( 0, lba, c2, 0 ); show( "again, 16  ", a, c2 );
            rw( 0, lba, c2, 3 ); show( "again, 32  ", a, c2 );
        }
        for( i = 0; i < 3; ++i ) {
            if( rw( 1, lba, keep, 0 ) && rw( 0, lba, b, 0 ) && !_fmemcmp( keep, b, BYTES ) ) break;
            printf( "%u: 16-bit put-back try %d differs\n", n, i + 1 ); show( "put back   ", keep, b );
        }
        if( i == 3 ) { printf( "THE OLD CONTENTS DID NOT GO BACK\n" ); ++stop; }
    }
    *wide = orig;
    printf( "reads the driver sent again itself: %u\n", *(WORD far *)(wide + 6) );
    for( m = 0; m < 4; ++m ) printf( "write %d, read %d: %d wrong, %d reported as errors, of %d\n", wm[m] ? 32 : 16, rm[m] ? 32 : 16, bad[m], err[m], pass );
    printf( stop ? "STOPPED\n" : "FINISHED\n" );
    return( stop );
}
