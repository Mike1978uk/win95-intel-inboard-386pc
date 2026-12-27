/* M32DAY1.EXE - first look at an ATI Mach32 from plain DOS: which chip, how
 * wide it runs, how much memory, and what a pixel costs by each route.
 *
 *   M32DAY1 [report file]        default M32DAY1.TXT in the current directory
 *
 * Routes: the 64 KB VGA window at A0000h, and host data through PIX_TRANS
 * (E2E8h), each with bytes, words and dwords. Run it before Windows starts.
 * The pixel test through PIX_TRANS runs only on a Mach32: on a Mach8 the same
 * EXT_GE_CONFIG value means something else.
 *
 * Timer: the BIOS leaves counter 0 in mode 3, which counts down by two, so it
 * is put in mode 2 for the test and back in mode 3 after it. Interrupts are
 * off only inside one timed pass, and a pass must stay under 55 ms.
 *
 * Build: wcl -q -bt=dos -ms -3 -ox -fe=M32DAY1.EXE M32DAY1.C
 */
#include <stdio.h>
#include <stdarg.h>
#include <conio.h>
#include <dos.h>
#include <i86.h>

#define NBYTES  8000u
#define PASSES  5

typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;

static BYTE     buf[NBYTES];
static BYTE far *src = buf;
static FILE     *rep;

void outs8( WORD port, WORD seg, WORD off, WORD n );
#pragma aux outs8 = "push ds" "mov ds,bx" "cld" "rep outsb" "pop ds" \
    parm [dx] [bx] [si] [cx] modify [si cx];
void outs16( WORD port, WORD seg, WORD off, WORD n );
#pragma aux outs16 = "push ds" "mov ds,bx" "cld" "rep outsw" "pop ds" \
    parm [dx] [bx] [si] [cx] modify [si cx];
void outs32( WORD port, WORD seg, WORD off, WORD n );
#pragma aux outs32 = "push ds" "mov ds,bx" "cld" "movzx esi,si" "movzx ecx,cx" "rep outsd" "pop ds" \
    parm [dx] [bx] [si] [cx] modify [si cx];
void movs8( void far *dst, WORD seg, WORD off, WORD n );
#pragma aux movs8 = "push ds" "mov ds,bx" "cld" "rep movsb" "pop ds" \
    parm [es di] [bx] [si] [cx] modify [si di cx];
void movs16( void far *dst, WORD seg, WORD off, WORD n );
#pragma aux movs16 = "push ds" "mov ds,bx" "cld" "rep movsw" "pop ds" \
    parm [es di] [bx] [si] [cx] modify [si di cx];
void movs32( void far *dst, WORD seg, WORD off, WORD n );
#pragma aux movs32 = "push ds" "mov ds,bx" "cld" "movzx esi,si" "movzx edi,di" "movzx ecx,cx" \
    "rep movsd" "pop ds" parm [es di] [bx] [si] [cx] modify [si di cx];

static void say( const char *fmt, ... )
{
    va_list     ap;
    char        line[160];

    va_start( ap, fmt );
    vsprintf( line, fmt, ap );
    va_end( ap );
    fputs( line, stdout );
    if( rep != NULL ) {
        fputs( line, rep );
    }
}

static void video_mode( int mode )
{
    union REGS  r;

    r.w.ax = mode;
    int86( 0x10, &r, &r );
}

static WORD pit( void )
{
    WORD        v;

    outp( 0x43, 0x00 );
    v = inp( 0x40 );
    return( v | (inp( 0x40 ) << 8) );
}

static void pit_mode( BYTE ctl )
{
    outp( 0x43, ctl );
    outp( 0x40, 0 );
    outp( 0x40, 0 );
}

/* Tenths of a nanosecond would be false precision: one tick is 838 ns, and a
 * pass is about 10,000 ticks. Reported as thousandths of a us per byte. */
static void result( const char *name, WORD best, WORD worst )
{
    say( "  %-22s %5u ticks  %lu.%03lu us/byte  (slowest pass %u)\n", name, best,
         (DWORD)best * 838UL / NBYTES / 1000UL, (DWORD)best * 838UL / NBYTES % 1000UL, worst );
}

static int wait_idle( void )
{
    WORD        n;

    for( n = 0; n < 60000u; ++n ) {
        if( inpw( 0x9AEE ) == 0 && !(inpw( 0x9AE8 ) & 0x0200) ) {
            return( 1 );
        }
    }
    say( "  engine not idle: GP_STAT %04x EXT_FIFO %04x\n", inpw( 0x9AE8 ), inpw( 0x9AEE ) );
    return( 0 );
}

/* A 200 x 40 rectangle of host data: 8000 bytes at 8 bits a pixel. */
static int host_rect( void )
{
    if( !wait_idle() ) {
        return( 0 );
    }
    outpw( 0xAAE8, 0x00FF );            /* WRT_MASK */
    outpw( 0xAEE8, 0x00FF );            /* RD_MASK */
    outpw( 0xBEE8, 0xA000 );            /* PIX_CNTL */
    outpw( 0xDAEE, 0 );                 /* EXT_SCISSOR_L, T, R, B */
    outpw( 0xDEEE, 0 );
    outpw( 0xE2EE, 639 );
    outpw( 0xE6EE, 479 );
    outpw( 0xEEEE, 0 );                 /* DEST_CMP_FN: write every pixel */
    outpw( 0xCEEE, 0x2211 );            /* DP_CONFIG: 8514 path */
    outpw( 0xBAE8, 0x0047 );            /* FRGD_MIX: host data, replace */
    outpw( 0x86E8, 0 );
    outpw( 0x82E8, 0 );
    outpw( 0x96E8, 199 );
    outpw( 0xBEE8, 39 );
    outpw( 0x9AE8, 0x53B1 );            /* CMD: host write, two pixels a word */
    return( 1 );
}

static void window_test( const char *name, int width )
{
    BYTE far    *win = (BYTE far *)MK_FP( 0xA000, 0 );
    WORD        t, best = 0xFFFF, worst = 0;
    int         i;

    for( i = 0; i < PASSES; ++i ) {
        _disable();
        t = pit();
        switch( width ) {
        case 1: movs8( win, FP_SEG( src ), FP_OFF( src ), NBYTES ); break;
        case 2: movs16( win, FP_SEG( src ), FP_OFF( src ), NBYTES / 2 ); break;
        case 4: movs32( win, FP_SEG( src ), FP_OFF( src ), NBYTES / 4 ); break;
        }
        t -= pit();
        _enable();
        if( t < best ) best = t;
        if( t > worst ) worst = t;
    }
    result( name, best, worst );
}

static void port_test( const char *name, int width )
{
    WORD        t, best = 0xFFFF, worst = 0;
    int         i;

    for( i = 0; i < PASSES; ++i ) {
        if( !host_rect() ) {
            return;
        }
        _disable();
        t = pit();
        switch( width ) {
        case 1: outs8( 0xE2E8, FP_SEG( src ), FP_OFF( src ), NBYTES ); break;
        case 2: outs16( 0xE2E8, FP_SEG( src ), FP_OFF( src ), NBYTES / 2 ); break;
        case 4: outs32( 0xE2E8, FP_SEG( src ), FP_OFF( src ), NBYTES / 4 ); break;
        }
        t -= pit();
        _enable();
        if( !wait_idle() ) {
            /* The engine still wants data: this width does not feed it. */
            outpw( 0x42E8, 0x900F );
            outpw( 0x42E8, 0x500F );
            say( "  %-22s does not feed the engine\n", name );
            return;
        }
        if( t < best ) best = t;
        if( t > worst ) worst = t;
    }
    result( name, best, worst );
}

static void rom_text( void )
{
    const char far      *rom = (const char far *)MK_FP( 0xC000, 0 );
    char                line[72];
    WORD                i;
    int                 n = 0, shown = 0;

    for( i = 0; i < 0x400 && shown < 5; ++i ) {
        if( rom[i] >= ' ' && rom[i] < 0x7F && n < 70 ) {
            line[n++] = rom[i];
        } else {
            if( n >= 10 ) {
                line[n] = 0;
                say( "  %s\n", line );
                ++shown;
            }
            n = 0;
        }
    }
}

static int identify( void )
{
    WORD        e, sx, c1, c2, misc, ge, id;

    outpw( 0x92E8, 0x5A5A );
    e = inpw( 0x92E8 );
    if( e != 0x5A5A ) {
        say( "No 8514/A engine: ERR_TERM wrote 5a5a, read %04x\n", e );
        return( 0 );
    }
    outpw( 0x8EE8, 0xAAAA );
    wait_idle();
    sx = inpw( 0xDAEE );
    c1 = inpw( 0x12EE );
    c2 = inpw( 0x16EE );
    say( "R_SRC_X (DAEE) after 0AAAA: %04x   CONFIG_STATUS_1 %04x   _2 %04x\n", sx, c1, c2 );
    if( sx != 0x02AA ) {
        say( "Not a Mach32: R_SRC_X does not read back\n" );
        return( 0 );
    }
    misc = inpw( 0x36EE );
    ge = inpw( 0x8EEE );
    id = inpw( 0xFAEE );
    say( "Mach32. CHIP_ID %04x  MISC_OPTIONS %04x  EXT_GE_CONFIG %04x  EXT_GE_STATUS %04x\n",
         id, misc, ge, inpw( 0x62EE ) );
    say( "  bus: ISA_16_ENA %d (0 = running as an 8-bit card)\n", (c2 >> 2) & 1 );
    say( "  host data: %s   8514 16-bit I/O cycles: %s\n",
         misc & 0x02 ? "8-bit" : "16-bit", misc & 0x20 ? "on" : "off" );
    say( "  memory: %u KB   MAX_WAITSTATES %04x\n", 512u << ((misc >> 2) & 3), inpw( 0x6AEE ) );
    return( 1 );
}

int main( int argc, char **argv )
{
    WORD        i, cfg = 0;
    int         m32;

    rep = fopen( argc > 1 ? argv[1] : "M32DAY1.TXT", "w" );
    for( i = 0; i < NBYTES; ++i ) {
        buf[i] = (BYTE)i;
    }
    say( "M32DAY1 - ATI Mach32 first look\nVideo BIOS:\n" );
    rom_text();
    m32 = identify();

    if( rep != NULL ) {
        fflush( rep );
    }
    video_mode( 0x13 );
    pit_mode( 0x34 );                   /* counter 0, mode 2 */
    /* Printed text would land in the picture; the report is shown at the end. */
    say( "VGA window A0000h, %u bytes a pass, best of %d:\n", NBYTES, PASSES );
    window_test( "bytes", 1 );
    window_test( "words", 2 );
    window_test( "dwords", 4 );
    if( m32 ) {
        cfg = inpw( 0x8EEE );
        outpw( 0x7AEE, (cfg & ~0x0030) | 0x0010 );      /* 8 bits a pixel */
        outpw( 0x76EE, 640 / 8 );                       /* GE_PITCH */
        outpw( 0x6EEE, 0 );
        outpw( 0x72EE, 0 );
        say( "Drawing engine PIX_TRANS E2E8h:\n" );
        port_test( "words", 2 );
        port_test( "dwords", 4 );
        outpw( 0x7AEE, cfg );
    }
    pit_mode( 0x36 );
    video_mode( 0x03 );
    if( rep != NULL ) {
        fclose( rep );
    }
    printf( "Done. Report in %s\n", argc > 1 ? argv[1] : "M32DAY1.TXT" );
    return( 0 );
}
