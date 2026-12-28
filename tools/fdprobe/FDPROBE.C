/* FDPROBE.EXE - look at a Future Domain TMC-950 SCSI card (TMC-850 family) or a Seagate
 * ST01/ST02 from plain DOS. The two have the same registers at different addresses.
 *
 *   FDPROBE [report file]        default FDPROBE.TXT in the current directory
 *
 * Reports the BIOS, the address, the drives, which interrupt line the card pulls, and what a
 * byte costs when the data window is read by bytes, words and dwords, each checked against a
 * read that waits for every byte. Drives are only read: INQUIRY, REQUEST SENSE, READ CAPACITY
 * and READ. The SCSI bus is reset only if a drive stops answering.
 *
 * Interrupt lines 2 to 7 are masked while the card is in use, and the line is read from the
 * interrupt controller's request register, so no handler runs.
 *
 * Timer: the BIOS leaves counter 0 in mode 3, which counts down by two, so it is put in mode 2
 * for a timed pass and back in mode 3 after it.
 *
 * Build: wcl -q -bt=dos -ms -0 -ox -fe=FDPROBE.EXE FDPROBE.C
 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <conio.h>
#include <dos.h>
#include <i86.h>

typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;

#define C_RST   0x01
#define C_SEL   0x02
#define C_BSY   0x04
#define C_ATN   0x08
#define C_ARB   0x10
#define C_PAR   0x20
#define C_INT   0x40
#define C_DRV   0x80

#define S_BSY   0x01
#define S_REQ   0x10
#define S_SEL   0x20
#define S_ARB   0x80

/* Phases as the status register shows them, with REQ and BSY. */
#define P_MASK  0x3F
#define P_DOUT  0x11
#define P_DIN   0x15
#define P_CMD   0x19
#define P_MOUT  0x1B
#define P_STAT  0x1D
#define P_MIN   0x1F

#define HOST_ID 7
#define BLOCKS  8
#define EDGE    16              /* bytes at each end of a block that wait for REQ */

static volatile BYTE far *ctl, far *dat;
static WORD     reg_base;       /* control and status; the data window is 200h above */
static FILE     *rep;
static char     rep_buf[8192]; /* the floppy's interrupt is masked during the tests: nothing may reach the disk then */
static int      cpu386, may_disc;
static int      width;          /* 0 waits for every byte, else 1, 2 or 4 */
static BYTE     ref[512 * BLOCKS], buf[512 * BLOCKS];
static DWORD    ticks;          /* spent in the wide moves of the last command */
static WORD     moved;          /* bytes those moves carried */
static WORD     n_disc;
static BYTE     irr_quiet, irr_resel;
static BYTE     status_byte;

void rd8( WORD seg, WORD off, void far *dst, WORD n );
#pragma aux rd8 = "push ds" "mov ds,bx" "cld" "rep movsb" "pop ds" \
    parm [bx] [si] [es di] [cx] modify [si di cx];
void rd16( WORD seg, WORD off, void far *dst, WORD n );
#pragma aux rd16 = "push ds" "mov ds,bx" "cld" "rep movsw" "pop ds" \
    parm [bx] [si] [es di] [cx] modify [si di cx];
/* rep movsd, spelled out so the rest of the program runs on an 8088. */
void rd32( WORD seg, WORD off, void far *dst, WORD n );
#pragma aux rd32 = "push ds" "mov ds,bx" "cld" "db 66h,0F3h,0A5h" "pop ds" \
    parm [bx] [si] [es di] [cx] modify [si di cx];
WORD cpu_flags( WORD set );
#pragma aux cpu_flags = "pushf" "push ax" "popf" "pushf" "pop ax" "popf" parm [ax] value [ax];
WORD machine_status( void );
#pragma aux machine_status = "db 0Fh,01h,0E0h" value [ax];

static void say( const char *fmt, ... )
{
    va_list     ap;
    char        line[200];

    va_start( ap, fmt );
    vsprintf( line, fmt, ap );
    va_end( ap );
    fputs( line, stdout );
    if( rep != NULL ) fputs( line, rep );
}

static DWORD bios_ticks( void )
{
    return( *(volatile DWORD far *)MK_FP( 0x40, 0x6C ) );
}

/* TRUE once `mask` of the status register reads `want`; about `t` BIOS ticks at most. The
 * signals settle one after another, so a value counts when two reads agree. */
static int wait( BYTE mask, BYTE want, WORD t )
{
    DWORD       t0 = bios_ticks();
    BYTE        a;

    for( ;; ) {
        a = *ctl;
        if( (a & mask) == want && *ctl == a ) return( 1 );
        if( bios_ticks() - t0 > t ) return( 0 );
    }
}

static void bus_reset( void )
{
    say( "    (SCSI bus reset)\n" );
    *ctl = C_RST;
    delay( 1 );
    *ctl = 0;
    delay( 2000 );
}

static WORD pit( void )
{
    WORD        v;

    outp( 0x43, 0x00 );
    v = inp( 0x40 );
    return( v | (inp( 0x40 ) << 8) );
}

static void pit_mode( BYTE c )
{
    outp( 0x43, c );
    outp( 0x40, 0 );
    outp( 0x40, 0 );
}

static BYTE irr( void )
{
    outp( 0x20, 0x0A );
    return( (BYTE)inp( 0x20 ) );
}

/* One move of n bytes from the data window, timed. */
static void wide( BYTE *p, WORD n )
{
    WORD        a, b;

    _disable();
    pit_mode( 0x34 );
    a = pit();
    if( width == 4 ) rd32( FP_SEG( dat ), FP_OFF( dat ), p, n / 4 );
    else if( width == 2 ) rd16( FP_SEG( dat ), FP_OFF( dat ), p, n / 2 );
    else rd8( FP_SEG( dat ), FP_OFF( dat ), p, n );
    b = pit();
    pit_mode( 0x36 );
    _enable();
    ticks += (WORD)(a - b);
    moved += n;
}

/* Data in: byte by byte, or a wide move in the middle of each 512-byte block once REQ is up. */
static WORD data_in( BYTE *p, WORD max )
{
    WORD        n = 0;
    BYTE        spare;

    for( ;; ) {
        if( !wait( S_REQ | S_BSY, S_REQ | S_BSY, 40 ) || (*ctl & P_MASK) != P_DIN ) return( n );
        if( width && n % 512 == EDGE && n + 512 - EDGE <= max ) {
            wide( p + n, 512 - 2 * EDGE );
            n += 512 - 2 * EDGE;
        } else if( n < max ) {
            p[n++] = *dat;
        } else {
            spare = *dat;
        }
    }
}

static int reselected( int id )
{
    DWORD       t0 = bios_ticks();
    BYTE        a;

    irr_quiet = irr();
    *ctl = C_PAR | C_INT;
    while( ((a = *ctl) & (S_SEL | 0x04)) != (S_SEL | 0x04) ) {
        if( bios_ticks() - t0 > 90 ) return( 0 );
    }
    irr_resel = irr();
    a = *dat;
    if( !(a & (1 << HOST_ID)) || !(a & (1 << id)) ) return( 0 );
    *ctl = C_PAR | C_BSY;
    if( !wait( P_MASK, P_MIN, 20 ) ) return( 0 );
    *ctl = C_PAR;
    return( 1 );
}

/* One command. Bytes read, or -1 no drive, -2 the drive stopped answering. */
static int scsi( int id, const BYTE *cdb, int len, BYTE *p, WORD max )
{
    int         i, sent = 0, got = 0;
    BYTE        a, m;

    ticks = 0;
    moved = 0;
    status_byte = 0xFF;
    *ctl = 0;
    if( !wait( S_BSY | S_SEL, 0, 20 ) ) return( -2 );
    *dat = 1 << HOST_ID;
    *ctl = C_PAR | C_ARB;
    if( !wait( S_ARB, S_ARB, 10 ) ) {
        *ctl = 0;
        return( -2 );
    }
    *ctl = C_DRV | C_PAR | C_ATN | C_BSY | C_SEL;
    *dat = (1 << HOST_ID) | (1 << id);
    *ctl = C_DRV | C_PAR | C_ATN | C_SEL;
    if( !wait( S_BSY, S_BSY, 6 ) ) {
        *ctl = 0;
        return( -1 );
    }
    *ctl = C_DRV | C_PAR | C_ATN;

    for( ;; ) {
        if( !wait( S_REQ | S_BSY, S_REQ | S_BSY, 180 ) ) return( -2 );
        a = *ctl & P_MASK;
        switch( a ) {
        case P_MOUT:
            *ctl = C_DRV | C_PAR;
            *dat = sent ? 0x08 : (BYTE)(may_disc ? 0xC0 : 0x80);
            break;
        case P_CMD:
            *ctl = C_DRV | C_PAR;
            for( i = 0; i < len; ++i ) {
                if( !wait( P_MASK, P_CMD, 20 ) ) break;
                *dat = cdb[i];
            }
            sent = 1;
            break;
        case P_DIN:
            *ctl = C_PAR;
            got += data_in( p + got, max - got );
            break;
        case P_STAT:
            *ctl = C_PAR;
            status_byte = *dat;
            break;
        case P_MIN:
            *ctl = C_PAR;
            m = *dat;
            if( m == 0x00 ) {
                wait( S_BSY, 0, 20 );
                *ctl = 0;
                return( got );
            }
            if( m == 0x04 ) {
                ++n_disc;
                if( !wait( S_BSY, 0, 20 ) || !reselected( id ) ) return( -2 );
            }
            break;
        default:
            return( -2 );       /* data out: nothing here sends any */
        }
    }
}

/* The test Windows' own driver uses: every byte of the data window is the same register. What
 * is there is put back when it turns out to be something else. */
static int is_card( WORD seg, WORD base )
{
    BYTE        a, b, c;
    WORD        i;

    ctl = MK_FP( seg, base );
    dat = MK_FP( seg, base + 0x200 );
    a = *dat;
    c = *ctl;
    for( i = 1; i < 512; ++i ) if( dat[i] != a ) return( 0 );
    if( ctl[1] != c || (c & (S_BSY | S_SEL)) ) return( 0 );
    b = (BYTE)(a + 0x5A);
    *ctl = C_DRV | C_PAR;
    *dat = b;
    for( i = 1; i < 512; ++i ) if( dat[i] != b ) break;
    if( i < 512 ) {
        *ctl = c;
        *dat = a;
        return( 0 );
    }
    *ctl = 0;
    reg_base = base;
    return( 1 );
}

/* A 16 KB ST01 or ST02 shows its registers a second time, 8 KB up. */
static int seen_twice( WORD seg )
{
    volatile BYTE far   *up = MK_FP( seg + 0x200, reg_base + 0x200 );
    int                 same;

    *ctl = C_DRV | C_PAR;
    *dat = 0x35;
    same = *up == 0x35;
    *dat = 0xCA;
    same = same && *up == 0xCA;
    *ctl = 0;
    return( same );
}

/* The RAM starts at 1800h on both cards: how much is there before it repeats. The byte changed
 * is the BIOS's own, so it goes back before anything else can run. */
static WORD ram_size( WORD seg )
{
    volatile BYTE far   *ram = MK_FP( seg, 0x1800 );
    WORD                size, room = reg_base - 0x1800;
    BYTE                old, other;

    _disable();
    old = ram[0];
    ram[0] = (BYTE)~old;
    if( ram[0] != (BYTE)~old ) {
        ram[0] = old;
        _enable();
        return( 0 );
    }
    for( size = 0x40; size < room; size <<= 1 ) {
        ram[0] = old;
        other = ram[size];
        ram[0] = (BYTE)~old;
        if( ram[size] != other ) break;
    }
    ram[0] = old;
    _enable();
    return( size );
}

static void layout( WORD seg )
{
    WORD i;

    say( "  registers at %04X and %04X: %s\n", reg_base, reg_base + 0x200,
         reg_base == 0x1C00 ? "TMC-950 (TMC-850 family)" : "Seagate ST01/ST02 or TMC-900" );
    say( "  RAM at 1800: %u bytes\n", ram_size( seg ) );
    if( reg_base != 0x1C00 ) {
        *ctl = C_DRV | C_PAR;
        *dat = 0x35;
        for( i = 0x200; i < 0x400; ++i ) if( dat[i] != 0x35 ) break;
        *ctl = 0;
        say( "  data window: %s\n", i == 0x400 ? "1024 bytes" : "ends before 1024 bytes" );
        say( "  seen again 8 KB up: %s\n", seen_twice( seg ) ? "yes" : "no" );
    }
}

static void bios_info( WORD seg )
{
    const BYTE far *r = MK_FP( seg, 0 );
    char        s[80];
    WORD        i, n = 0, size = r[2] * 512u;
    BYTE        sum = 0;

    say( "  first bytes:" );
    for( i = 0; i < 16; ++i ) say( " %02X", r[i] );
    say( "\n" );
    if( r[0] != 0x55 || r[1] != 0xAA ) {
        say( "  no BIOS at this address (off, or not fitted)\n" );
        return;
    }
    if( size > 0x1800 ) size = 0x1800;
    for( i = 0; i < size; ++i ) sum += r[i];
    say( "  BIOS %u bytes, checksum %s\n", r[2] * 512u, sum ? "WRONG" : "right" );
    for( i = 0; i < size; ++i ) {
        if( r[i] >= 0x20 && r[i] < 0x7F && n < sizeof( s ) - 1 ) {
            s[n++] = r[i];
            continue;
        }
        s[n] = 0;
        if( n > 7 && (strstr( s, "BIOS" ) || strstr( s, "FUTURE" ) || strstr( s, "Future" ) || strstr( s, "SEAGATE" ) || strstr( s, "Seagate" ) || strstr( s, "950" )) )
            say( "    \"%s\"\n", s );
        n = 0;
    }
}

static void rate( const char *name )
{
    if( !moved ) return;
    say( "    %-7s %5lu.%03lu us/byte", name, ticks * 838UL / moved / 1000UL, ticks * 838UL / moved % 1000UL );
}

static void window_cost( void )
{
    static const char *name[5] = { "", "bytes", "words", "", "dwords" };

    say( "\nThe window itself, no drive involved:\n" );
    *ctl = C_DRV | C_PAR;
    *dat = 0x5A;
    for( width = 1; width <= 4; width *= 2 ) {
        if( width == 4 && !cpu386 ) break;
        ticks = 0;
        moved = 0;
        memset( buf, 0, 480 );
        wide( buf, 480 );
        rate( name[width] );
        say( "%s\n", buf[0] == 0x5A && buf[1] == 0x5A && buf[478] == 0x5A && buf[479] == 0x5A ? "" : "  WRONG BYTES" );
    }
    width = 0;
    *ctl = 0;
}

static void read_tests( int id )
{
    static const char *name[5] = { "", "bytes", "words", "", "dwords" };
    static const BYTE cap[10] = { 0x25 };
    static const BYTE rd[10] = { 0x28, 0, 0, 0, 0, 0, 0, 0, BLOCKS, 0 };
    static const BYTE sense[6] = { 0x03, 0, 0, 0, 18, 0 };
    WORD        i, bad, first;
    int         n, k;
    BYTE        lines;

    n = scsi( id, cap, 10, buf, 8 );
    for( k = 0; k < 3 && n >= 0 && status_byte == 0x02; ++k ) {
        n = scsi( id, sense, 6, buf, 18 );
        if( n > 12 ) say( "    sense %X/%02X/%02X\n", buf[2] & 15, buf[12], buf[13] );
        n = scsi( id, cap, 10, buf, 8 );
    }
    if( n != 8 ) {
        say( "    not ready: no read tests (result %d, status %02X)\n", n, status_byte );
        if( n == -2 ) bus_reset();
        return;
    }
    say( "    last block %02X%02X%02X%02X, %u bytes a block\n", buf[0], buf[1], buf[2], buf[3], buf[6] << 8 | buf[7] );
    if( (buf[6] << 8 | buf[7]) != 512 ) return;

    n = scsi( id, rd, 10, ref, sizeof( ref ) );
    if( n != sizeof( ref ) ) {
        say( "    read, waiting for every byte: FAILED (%d bytes, status %02X)\n", n, status_byte );
        if( n == -2 ) bus_reset();
        return;
    }
    say( "    read, waiting for every byte: right length\n" );
    for( width = 1; width <= 4; width *= 2 ) {
        if( width == 4 && !cpu386 ) break;
        memset( buf, 0xEE, sizeof( buf ) );
        n = scsi( id, rd, 10, buf, sizeof( buf ) );
        for( i = bad = first = 0; i < sizeof( buf ); ++i ) if( buf[i] != ref[i] && !bad++ ) first = i;
        rate( name[width] );
        if( n != sizeof( buf ) ) say( "  FAILED (%d bytes)", n );
        if( bad ) say( "  %u WRONG BYTES, first at %u\n", bad, first );
        else say( "  every byte right\n" );
        if( n == -2 ) bus_reset();
    }
    width = 0;

    n_disc = 0;
    may_disc = 1;
    n = scsi( id, rd, 10, buf, sizeof( buf ) );
    may_disc = 0;
    if( n != sizeof( buf ) ) {
        say( "    read with disconnect allowed: FAILED (%d)\n", n );
        bus_reset();
    } else if( !n_disc ) {
        say( "    this drive does not disconnect: interrupt not tested with it\n" );
    } else {
        lines = irr_resel & ~irr_quiet & 0xFC;
        say( "    disconnects: yes (%u), data %s. Interrupt lines raised:", n_disc,
             memcmp( buf, ref, sizeof( buf ) ) ? "WRONG" : "right" );
        for( i = 2; i < 8; ++i ) if( lines & (1 << i) ) say( " IRQ %u", i );
        say( "%s   (%02X -> %02X)\n", lines ? "" : " none", irr_quiet, irr_resel );
    }
}

static void drives( void )
{
    static const BYTE inq[6] = { 0x12, 0, 0, 0, 36, 0 };
    int         id, n;
    char        s[29];

    say( "\nDrives:\n" );
    for( id = 0; id < 8; ++id ) {
        if( id == HOST_ID ) continue;
        memset( buf, 0, 36 );
        n = scsi( id, inq, 6, buf, 36 );
        if( n == -1 ) continue;
        if( n < 0 ) {
            say( "  ID %d: stopped answering, status register %02X\n", id, *ctl );
            bus_reset();
            continue;
        }
        memcpy( s, buf + 8, 28 );
        s[28] = 0;
        say( "  ID %d: type %02X  \"%s\"\n", id, buf[0] & 0x1F, s );
        if( (buf[0] & 0xFF) == 0 || (buf[0] & 0xFF) == 7 ) read_tests( id );
    }
}

int main( int argc, char **argv )
{
    static const WORD   seg[9] = { 0xC800, 0xCA00, 0xCC00, 0xCE00, 0xDC00, 0xDE00, 0xE800, 0xEA00, 0xEC00 };
    const char          *name = argc > 1 ? argv[1] : "FDPROBE.TXT";
    WORD                i, f, found = 0, skip = 0;
    BYTE                imr;

    rep = fopen( name, "w" );
    if( rep != NULL ) setvbuf( rep, rep_buf, _IOFBF, sizeof( rep_buf ) );
    if( rep == NULL ) printf( "Cannot write %s: the results are on the screen only.\n", name );
    say( "FDPROBE 2, Future Domain TMC-950 and Seagate ST01 card test\n" );
    f = cpu_flags( 0x7000 );
    if( (cpu_flags( 0 ) & 0xF000) == 0xF000 ) say( "CPU: 8088 or 8086\n" );
    else if( !(f & 0x7000) ) say( "CPU: 286\n" );
    else {
        cpu386 = 1;
        say( "CPU: 386 or later%s\n", machine_status() & 1 ? ", WITH A MEMORY MANAGER OR WINDOWS RUNNING" : "" );
    }
    if( cpu386 && (machine_status() & 1) ) {
        say( "Please start DOS without EMM386 or Windows and run it again.\n" );
        if( rep != NULL ) fclose( rep );
        return( 2 );
    }

    imr = (BYTE)inp( 0x21 );
    for( i = 0; i < 9; ++i ) {
        if( seg[i] == skip ) continue;
        /* 1C00h first: tried the other way round, a TMC-950 has its control register written. */
        if( !is_card( seg[i], 0x1C00 ) && !is_card( seg[i], 0x1A00 ) ) continue;
        ++found;
        if( reg_base != 0x1C00 && seen_twice( seg[i] ) ) skip = seg[i] + 0x200;
        say( "\nCard at %04X:0000, status register %02X\n", seg[i], *ctl );
        layout( seg[i] );
        bios_info( seg[i] );
        outp( 0x21, imr | 0xFC );
        window_cost();
        drives();
        *ctl = 0;
        outp( 0x21, imr );
    }
    if( !found ) {
        say( "\nNo card found. What is at each address:\n" );
        for( i = 0; i < 9; ++i ) {
            const BYTE far *r = MK_FP( seg[i], 0 );
            say( "  %04X: %02X %02X %02X %02X  +1A00: %02X %02X  +1C00: %02X %02X  +1E00: %02X %02X\n", seg[i],
                 r[0], r[1], r[2], r[3], r[0x1A00], r[0x1A01], r[0x1C00], r[0x1C01], r[0x1E00], r[0x1E01] );
        }
    }
    say( "\nDone.\n" );
    if( rep != NULL ) {
        fclose( rep );
        printf( "Saved in %s\n", name );
    }
    return( found ? 0 : 1 );
}
