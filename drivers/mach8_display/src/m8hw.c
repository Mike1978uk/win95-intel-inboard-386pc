/* Mach8 hardware access: mode set, palette, and the engine primitives the
 * driver builds on.
 *
 * Copyright (c) 2026 the win95-intel-inboard-386pc project. GPL-3.0-or-later.
 */

#include "m8ddi.h"
#include <dos.h>
#include <conio.h>
#include <string.h>
#include "m8.h"

/* Set while a DOS session has the screen (INT 2Fh 4001h-4002h): every primitive
 * returns without touching the card. A read-back then leaves its buffer as it
 * was; nothing it leads to reaches the screen. */
M8_HOT m8_hot;

#define M8_WAIT_LIMIT       60000u      /* polls; ~0.23 s of GP_STAT reads on the 5160 */

/* Pixel data by string I/O, as ATIM8 moves it: the C loop costs more per word
 * than the port does. ISA wait states pace the card's FIFO. */
extern void m8_outsw( const WORD FAR *src, WORD words );
#pragma aux m8_outsw = \
    "push ds" "push es" "pop ds" "mov dx, 0E2E8h" "rep outsw" "pop ds" \
    parm [es si] [cx] modify [si cx dx];

extern void m8_outsb_dac( const BYTE FAR *src, WORD n );
#pragma aux m8_outsb_dac =     "push ds" "push es" "pop ds" "mov dx, 02EDh" "rep outsb" "pop ds"     parm [es si] [cx] modify [si cx dx];
extern void m8_outsb_vdac( const BYTE FAR *src, WORD n );
#pragma aux m8_outsb_vdac =    "push ds" "push es" "pop ds" "mov dx, 03C9h" "rep outsb" "pop ds"     parm [es si] [cx] modify [si cx dx];

/* Rows translated a band at a time, then sent in one rep outsw: no port
 * access between rows keeps the table and the loop in the L1. Also a
 * packed palette for one rep outsb. */
static BYTE m8_xrow[4096];

extern void m8_insw( WORD FAR *dst, WORD words );
#pragma aux m8_insw = \
    "mov dx, 0E2E8h" "rep insw" \
    parm [es di] [cx] modify [di cx dx];

/* One register write: port, value, and whether the port takes a byte. */
typedef struct {
    WORD    port;
    WORD    value;
    WORD    is_byte;
} M8_REG;

/* The modes, with ATIM8's values for this card: which shadow set it loads, the
 * ADVFUNC_CNTL that selects it, the CRTC registers H_TOTAL .. V_SYNC_WID (the
 * horizontal four and V_SYNC_WID take a byte) and CLOCK_SEL. 800x600 from its
 * 800x600 mode set; 640x480 and 1024x768 from the two sets it loads at start.
 * Source: docs/captures/2026-10-16_atim8_tap/ (atim8_tap_1016.log.gz). The
 * EEPROM has a Mach8 record for none of these (docs/mach8_levers.md). */
typedef struct {
    int     x;
    int     y;
    WORD    set;
    WORD    advfunc;
    WORD    crtc[8];
    WORD    clock;
} M8_MODE;

static const M8_MODE m8_modes[M8_MODE_COUNT] = {
    {  640, 480, 1, 0x0003,
       { 0x69, 0x4F, 0x53, 0x05, 0x0412, 0x03BF, 0x03D4, 0x03 }, 0x1824 },
    {  800, 600, 2, 0x0007,
       { 0x82, 0x63, 0x66, 0x2E, 0x0535, 0x04AB, 0x04C9, 0x02 }, 0x1E10 },
    { 1024, 768, 2, 0x0007,
       { 0xA1, 0x7F, 0x81, 0x12, 0x0649, 0x05FF, 0x0602, 0x06 }, 0x1E38 },
};

static const WORD m8_crtc_port[8] = {
    0x02E8, 0x06E8, 0x0AE8, 0x0EE8, 0x12E8, 0x16E8, 0x1AE8, 0x1EE8
};

/* After the timings: the drawing engine as ATIM8 leaves it. */
static const M8_REG m8_engine_init[] = {
    { 0x76EE, 0x0080, 0 },      /* GE_PITCH: 1024 / 8 */
    { 0x6EEE, 0x0000, 0 },      /* GE_OFFSET */
    { 0x72EE, 0x0000, 0 },
    { 0xB2E8, 0x0000, 0 },      /* COLOR_CMP */
    { 0xAAE8, 0x00FF, 0 },      /* WRT_MASK */
    { 0xAEE8, 0x00FF, 0 },      /* RD_MASK */
    { 0xB6EE, 0x0002, 0 },
    { 0xDAEE, 0x0800, 0 },      /* EXT_SCISSOR_L */
    { 0xDEEE, 0x0800, 0 },      /* EXT_SCISSOR_T */
    { 0xE2EE, 0x07FF, 0 },      /* EXT_SCISSOR_R */
    { 0xE6EE, 0x07FF, 0 },      /* EXT_SCISSOR_B */
    { 0xCEEE, 0x2211, 0 },      /* DP_CONFIG */
    { M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL, 0 },
    { M8_SRC_CMP_FN, 0x0000, 0 },  /* a reset keeps it; no routine here expects it on */
};

int m8_scr_x = 800;
int m8_scr_y = 600;

static void m8_write_regs( const M8_REG *regs, int count )
{
    int i;

    for( i = 0; i < count; ++i ) {
        if( regs[i].is_byte ) {
            outp( regs[i].port, (BYTE)regs[i].value );
        } else {
            outpw( regs[i].port, regs[i].value );
        }
    }
}

/* Free FIFO entries since the last wait, less the setup writes m8_put sent. */
#define m8_room             m8_hot.room

/* m8_room counts every write since the last wait: only m8_q_send keeps it
 * exact, so it may carry into the next call. Routines that write without
 * counting start with m8_wait_fifo_empty, which clears this. */
#define m8_room_ok          m8_hot.room_ok

/* DP_CONFIG, PIX_CNTL and FRGD_MIX as m8_dp_q last sent them, valid while
 * nothing else has written the data path. The group is one state seen from two
 * views (guide 7-1), so it is cached only as a whole and only in m8_dp_q's
 * order, never one register alone. Every other writer of the group starts with
 * m8_wait_fifo_empty or empties the shadow cache, and both drop this. */
#define m8_dp_ok            m8_hot.dp_ok
#define m8_dp_mix           m8_hot.dp_mix
#define m8_dp_plain         m8_hot.dp_plain     /* and the scissors are m8_plain's */
#define m8_rd_ok            m8_hot.rd_ok

static void m8_engine_reset( void );

/* Room for n more writes (1..15), waiting only until that many entries are
 * free, so the engine keeps drawing what is queued while the CPU goes on.
 * EXT_FIFO_STATUS has one bit per entry, entry 1 in bit 0, filled from entry
 * 1 (guide 9-16): room n is bit 15 - n clear. A write with all 16 entries
 * full overruns the FIFO and locks it (INVALID_IO, guide 8-14), so one is
 * held back. m8_room is then the room the status word showed. 0 = the engine
 * was wedged and has been reset. */
static int m8_fifo_need( int n )
{
    WORD    st;
    WORD    mask;
    WORD    i;
    int     k;
    DWORD   pf = M8_PF_START();

    for( i = 0; i < M8_WAIT_LIMIT; ++i ) {
        st = inpw( M8_EXT_FIFO_STATUS );
        if( !(st & (0x8000 >> n)) ) {
            for( k = 0, mask = 0x8000; k < M8_FIFO_DEPTH && !(st & mask); ++k ) {
                mask >>= 1;
            }
            m8_room = k - 1;
            if( i > 0 ) {
                M8_PF_SLOT( 50, pf );      /* waited for the engine */
            }
            return( 1 );
        }
    }
    m8_engine_reset();
    return( 0 );
}

/* The FIFO empty: room for a full burst. */
static int m8_fifo_drain( void )
{
    return( m8_fifo_need( M8_FIFO_DEPTH - 1 ) );
}

/* Routines that do not count their writes start here, from an empty FIFO, so
 * a burst of writes follows without another check. */
static int m8_wait_fifo_empty( void )
{
    M8_MM_FORGET();
    m8_room_ok = 0;
    m8_dp_ok = 0;
    m8_rd_ok = 0;
    return( m8_fifo_drain() );
}

/* Room for n more writes: with the cache cold the setup alone can fill the FIFO. */
static void m8_room_for( int n )
{
    if( m8_room < n ) {
        m8_wait_fifo_empty();
    }
}

/* The setup registers hold their value until written, so each is written only
 * when it changes; every routine states the ones it depends on and leaves them
 * set. Coordinates, MIN_AXIS and CMD go every time, and so does the data path:
 * DP_CONFIG, FRGD_MIX, BKGD_MIX and PIX_CNTL program one set of sources and ALU
 * functions from two views (guide 7-1, 9-13), so a write to any of them changes
 * what the others hold - do not cache them one at a time; a stale one hangs the
 * engine (card). m8_dp_q caches the group as a whole (m8_dp_ok).
 * The cache is emptied when anything but these routines may have set the card:
 * mode set, VGA through, engine reset. */
/* The registers are enumerated in m8.h (M8_SH_*). */
static const WORD m8_sh_port[M8_SH_COUNT] = {
    M8_FRGD_MIX, M8_BKGD_MIX, M8_FRGD_COLOR, M8_BKGD_COLOR,
    M8_WRT_MASK, M8_RD_MASK, M8_DP_CONFIG, M8_MULTIFUNC_CNTL,
    M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_B
};

#define m8_sh_val           m8_hot.sh_val
#define m8_sh_ok            m8_hot.sh_ok

static void m8_sh_clear( void )
{
    int i;

    for( i = 0; i < M8_SH_COUNT; ++i ) {
        m8_sh_ok[i] = 0;
    }
    m8_room_ok = 0;
    m8_dp_ok = 0;
    m8_rd_ok = 0;
    M8_MM_FORGET();
}

/* The register shadows say nothing true until each is written again. From
 * an idle engine: the next call then rewrites DP_CONFIG, which halts a
 * command still running (guide 9-41). */
void m8_hw_forget( void )
{
    m8_hw_wait_idle();
    m8_sh_clear();
}

/* A wait that runs out means the engine is wedged: a transfer left unfinished,
 * or a locked FIFO (INVALID_IO), which ignores every write until the engine is
 * reset (guide 8-14). ATIM8 resets the same way; the set-up is then rewritten. */
static void m8_engine_reset( void )
{
    outpw( M8_SUBSYS_CNTL, M8_SUBSYS_RESET );
    outpw( M8_SUBSYS_CNTL, M8_SUBSYS_RUN );
    m8_write_regs( m8_engine_init, sizeof( m8_engine_init ) / sizeof( m8_engine_init[0] ) );
    m8_sh_clear();
    m8_room = 0;
}

static void m8_put( int r, WORD v )
{
    m8_room_for( 1 );
    outpw( m8_sh_port[r], v );
    --m8_room;
    m8_sh_val[r] = v;
    m8_sh_ok[r] = 1;
}

/* The unchanged case is inline: it runs a dozen times per operation. */
#define M8_SET( r, v ) \
    do { \
        WORD m8_v_ = (v); \
        if( !m8_sh_ok[r] || m8_sh_val[r] != m8_v_ ) { \
            m8_put( r, m8_v_ ); \
        } \
    } while( 0 )

/* Clip rectangle for every engine path, inclusive edges; the scissors clip the
 * 8514/A commands as well as the extended ones. */
static void m8_scissors( int l, int t, int r, int b )
{
    M8_SET( M8_SH_SC_L, l );
    M8_SET( M8_SH_SC_T, t );
    M8_SET( M8_SH_SC_R, r );
    M8_SET( M8_SH_SC_B, b );
}

/* What the 8514/A commands expect: all planes, the 8514 data path, the mixes
 * chosen by FRGD_MIX alone, no clip. */
static void m8_plain( void )
{
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    M8_SET( M8_SH_RD_MASK, 0x00FF );
    m8_put( M8_SH_DP_CONFIG, M8_DP_8514 );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
}

int m8_hw_wait_idle( void )
{
    WORD n;

    /* Idle is an empty FIFO as well as GE_BUSY clear, as ATIM8 tests it: a
     * command still queued has not made the engine busy yet. */
    for( n = 0; n < M8_WAIT_LIMIT; ++n ) {
        if( inpw( M8_EXT_FIFO_STATUS ) == 0 && !(inpw( M8_GP_STAT ) & M8_GP_BUSY) ) {
            return( 1 );
        }
    }
    m8_engine_reset();
    return( 0 );
}

/* About 84 us at 83.5 MHz (LOOP is 7 clocks on a 486), in registers only:
 * the 486's cache is write-through, so a loop that stores would use the bus. */
extern void m8_spin( void );
#pragma aux m8_spin = "mov cx, 1000" 0xE2 0xFE modify [cx];

/* Until the start of a vertical blank, or about a frame at most. SUBSYS_STATUS
 * bit 0 sets again for as long as the blank lasts (~1.2 ms at 800x600), so the
 * flag is acknowledged first and the wait ends as it next sets. The latch
 * holds, so it is read every ~90 us, not back to back: a tight loop would
 * hold the bus for up to a frame, from the Sound Blaster's DMA and the XT-CF.
 * DISP_STATUS is not used: under Windows a read of 02E8 costs ~100 us. */
void m8_hw_wait_vblank( void )
{
    WORD n;

    outpw( M8_SUBSYS_CNTL, 0x0001 );
    for( n = 0; n < 420; ++n ) {            /* ~37 ms */
        if( inpw( M8_SUBSYS_STAT ) & 1 ) {
            return;
        }
        m8_spin();
    }
}

int __far m8_hw_mode_size( int mode, int *x, int *y )
{
    if( mode == M8_MODE_VGA ) {
        *x = 320;
        *y = 200;
        return( 1 );
    }
    if( mode == M8_MODE_400 ) {
        *x = 640;
        *y = 400;
        return( 1 );
    }
    if( mode < 0 || mode >= M8_MODE_COUNT ) {
        return( 0 );
    }
    *x = m8_modes[mode].x;
    *y = m8_modes[mode].y;
    return( 1 );
}

/* ATIM8's order: display off and VGA through while the shadow set loads,
 * timings, CLOCK_SEL, lock; then the set selected and the display on. */
/* The feed had the engine: its last command may still run, and a DP_CONFIG write would halt it
 * (guide 9-41); its compare may be on, and would key this driver's copies. */
void m8_hw_feed_cut( void )
{
    m8_hw_wait_idle();
    outpw( M8_SRC_CMP_FN, 0 );
}

int __far m8_hw_set_mode( int mode )
{
    const M8_MODE   *m;
    int             i;
    int             short400 = mode == M8_MODE_400;

    if( short400 ) {
        mode = M8_MODE_640;
    }
    if( mode < 0 || mode >= M8_MODE_COUNT ) {
        return( 0 );
    }
    m = &m8_modes[mode];
    /* Another writer's commands may still be queued (the feed's, a DOS program's). The set-up
     * below is not counted against the FIFO, and an overrun locks it (guide 8-14). */
    m8_hw_wait_idle();
    m8_sh_clear();
    outpw( M8_DISP_CNTL, 0x0060 );                      /* display off */
    outpw( M8_ADVFUNC_CNTL, 0x0002 );                   /* VGA through */
    outp( 0x7AEE, 0x0A );                               /* EXT_GE_CONFIG */
    outpw( M8_DISP_CNTL, 0x0020 );
    outpw( 0x5AEE, m->set );                            /* SHADOW_SET */
    outpw( 0x46EE, 0x0000 );                            /* SHADOW_CTL: unlocked */
    for( i = 0; i < 8; ++i ) {
        if( i < 4 || i == 7 ) {
            outp( m8_crtc_port[i], (BYTE)m->crtc[i] );
        } else if( i == 5 && short400 ) {
            /* V_DISP, 2n-1 half-lines: 400 shown; the off-screen rows stay blanked. */
            outpw( m8_crtc_port[i], 0x031F );
        } else if( i == 6 && short400 ) {
            /* V_SYNC_STRT 40 lines early (490 -> 450): the picture starts 40 lines lower,
             * black above and below. V_TOTAL and sync width as 640x480, so the monitor
             * sees the same line count and frequencies. */
            outpw( m8_crtc_port[i], 0x0384 );
        } else {
            outpw( m8_crtc_port[i], m->crtc[i] );
        }
    }
    outp( M8_DISP_CNTL, 0x23 );
    outpw( 0x4AEE, m->clock );                          /* CLOCK_SEL */
    outpw( 0x46EE, 0x003F );                            /* SHADOW_CTL: locked */
    outpw( 0x5AEE, 0x0000 );
    outpw( 0x46EE, 0x0000 );
    outpw( M8_DISP_CNTL, 0x0060 );
    outpw( M8_ADVFUNC_CNTL, m->advfunc );               /* 8514 output, this set */
    outp( 0x7AEE, 0x0A );
    outpw( M8_DISP_CNTL, 0x0020 );                      /* display on */
    m8_write_regs( m8_engine_init, sizeof( m8_engine_init ) / sizeof( m8_engine_init[0] ) );
    m8_scr_x = m->x;
    m8_scr_y = m->y;
    outpw( M8_CRT_OFFSET_LO, 0 );
    outpw( M8_CRT_OFFSET_HI, 0 );
    m8_hw_fill( 0, 0, M8_SCREEN_X, M8_SCREEN_Y, 0 );
    if( short400 ) {
        m8_scr_y = 400;
    }
    return( m8_hw_wait_idle() );
}

/* Hand the monitor back to the VGA half (DOS, Disable). */
void __far m8_hw_passthrough( void )
{
    m8_hw_wait_idle();
    outpw( M8_ADVFUNC_CNTL, 0x0002 );
    m8_sh_clear();
}

/* The 8514 DAC ports; the RAMDAC is an IMSG176, 6 bits per gun. */
void __far m8_hw_set_palette( UINT start, UINT count, RGBQUAD FAR *pal )
{
    UINT i;
    BYTE *q = m8_xrow;

    if( m8_hw_off || count > 256 ) {
        return;
    }
    for( i = 0; i < count; ++i ) {
        *q++ = pal[i].rgbRed >> 2;
        *q++ = pal[i].rgbGreen >> 2;
        *q++ = pal[i].rgbBlue >> 2;
    }
    /* The VGA half's own DAC ports while it is shown: on the card both port
     * sets reach the one DAC, but a VGA-compatible model of the card (86Box)
     * may keep two palettes, and 3C8h/3C9h are right on either. */
    if( m8_vga ) {
        outp( 0x03C6, 0xFF );
        outp( 0x03C8, (BYTE)start );
        m8_outsb_vdac( (const BYTE FAR *)m8_xrow, (WORD)(count * 3) );
        return;
    }
    outp( 0x02EA, 0xFF );
    outp( 0x02EC, (BYTE)start );
    m8_outsb_dac( (const BYTE FAR *)m8_xrow, (WORD)(count * 3) );
}

/* Every port access flushes the L1 (docs/captures/io_cache_flush_2026_09_21.md):
 * code, stack and data touched between two writes are fetched again over the
 * bus. So a call decides every write first, into this queue, and m8_q_send then
 * writes them from one short loop. */
#define M8_Q_MAX    32

static WORD m8_q[2 * M8_Q_MAX];
static int  m8_qn;

#define M8_Q( port, v ) \
    do { \
        m8_q[m8_qn++] = (port); \
        m8_q[m8_qn++] = (v); \
    } while( 0 )

/* Writes of MAJ/MIN and operations that change them: see M8_MM_FORGET. */
#define M8_OUT_MM( port, v )    ( M8_MM_FORGET(), outpw( (port), (v) ) )
#define M8_QMM( port, v )       do { M8_MM_FORGET(); M8_Q( port, v ); } while( 0 )

/* A rectangle's size for a fill, blit or host transfer, which leave MAJ/MIN
 * as they found them: written only when the engine holds another size. */
#define M8_OUT_SIZE( w, h ) \
    do { \
        if( m8_hot.mm_w != (w) || m8_hot.mm_h != (h) ) { \
            outpw( M8_MAJ_AXIS_PCNT, (w) - 1 ); \
            outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | ((h) - 1) ); \
            m8_hot.mm_w = (w); \
            m8_hot.mm_h = (h); \
        } \
    } while( 0 )
#define M8_Q_SIZE( w, h ) \
    do { \
        if( m8_hot.mm_w != (w) || m8_hot.mm_h != (h) ) { \
            M8_Q( M8_MAJ_AXIS_PCNT, (w) - 1 ); \
            M8_Q( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | ((h) - 1) ); \
            m8_hot.mm_w = (w); \
            m8_hot.mm_h = (h); \
        } \
    } while( 0 )

#define M8_QSET( r, v ) \
    do { \
        WORD m8_v_ = (v); \
        if( !m8_sh_ok[r] || m8_sh_val[r] != m8_v_ ) { \
            M8_Q( m8_sh_port[r], m8_v_ ); \
            m8_sh_val[r] = m8_v_; \
            m8_sh_ok[r] = 1; \
        } \
    } while( 0 )

/* Reads the FIFO status only when the counted room runs out. 0 = the engine
 * was reset on the way, nothing or only part was sent, and the shadow cache is
 * empty: the caller queues its writes again. */
static int m8_q_send( void )
{
    const WORD  *q = m8_q;
    int         n = m8_qn >> 1;
    int         k;

    m8_qn = 0;
    while( n > 0 ) {
        k = n < M8_FIFO_DEPTH - 1 ? n : M8_FIFO_DEPTH - 1;
        if( !m8_room_ok || m8_room < k ) {
            if( !m8_fifo_need( k ) ) {
                return( 0 );
            }
            m8_room_ok = 1;
        }
        m8_room -= k;
        n -= k;
        for( ; k > 0; --k, q += 2 ) {
            outpw( q[0], q[1] );
        }
    }
    return( 1 );
}

/* Room for n more writes that the caller counts in m8_room: the data path
 * cache stays. */
static void m8_room_counted( int n )
{
    if( !m8_room_ok || m8_room < n ) {
        if( m8_fifo_need( n ) ) {
            m8_room_ok = 1;
        }
    }
}

/* The masks, the 8514 data path, these scissors and FRGD_MIX, in m8_plain's
 * order: DP_CONFIG before FRGD_MIX. The caller sets m8_dp_ok once it is sent. */
static void m8_dp_q( WORD mix, int l, int t, int r, int b )
{
    int dp = !m8_dp_ok || m8_dp_mix != mix;

    M8_QSET( M8_SH_WRT_MASK, 0x00FF );
    M8_QSET( M8_SH_RD_MASK, 0x00FF );
    if( dp ) {
        M8_Q( M8_DP_CONFIG, M8_DP_8514 );
        M8_Q( M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL );
    }
    M8_QSET( M8_SH_SC_L, l );
    M8_QSET( M8_SH_SC_T, t );
    M8_QSET( M8_SH_SC_R, r );
    M8_QSET( M8_SH_SC_B, b );
    if( dp ) {
        M8_Q( M8_FRGD_MIX, mix );
    }
}

static void m8_plain_q( WORD mix )
{
    m8_dp_q( mix, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX,
             M8_EXT_SCISSOR_MAX );
}

static void m8_dp_sent( WORD mix, int plain )
{
    m8_dp_ok = 1;
    m8_dp_mix = mix;
    m8_dp_plain = plain;
    m8_rd_ok = 0;
}

static void m8_fill_q( int x, int y, int w, int h, BYTE color, WORD mix )
{
    m8_plain_q( mix );
    M8_QSET( M8_SH_FRGD_COLOR, color );
    M8_Q( M8_CUR_X, x );
    M8_Q( M8_CUR_Y, y );
    M8_Q_SIZE( w, h );
    M8_Q( M8_CMD, M8_CMD_FILL );
}

/* A fill when the engine already holds all of it but the rectangle and the
 * colour. Each call starts with the L1 empty (the last call's port writes
 * flushed it), so what a call costs is mostly the lines it touches: this path
 * touches few. 0 = not set up; m8_hw_fill_mix does it. */
int m8_hw_fill_fast( int x, int y, int w, int h, BYTE color, WORD mix )
{
    if( m8_hw_off || !m8_dp_ok || !m8_dp_plain || m8_dp_mix != mix || !m8_room_ok ||
        !m8_sh_ok[M8_SH_FRGD_COLOR] ) {
        return( 0 );
    }
    if( m8_room < 6 && !m8_fifo_need( 6 ) ) {
        return( 0 );
    }
    if( m8_sh_val[M8_SH_FRGD_COLOR] != color ) {
        m8_sh_val[M8_SH_FRGD_COLOR] = color;
        --m8_room;
        outpw( M8_FRGD_COLOR, color );
    }
    m8_room -= 3;
    outpw( M8_CUR_X, x );
    outpw( M8_CUR_Y, y );
    if( m8_hot.mm_w != w || m8_hot.mm_h != h ) {
        m8_room -= 2;
        outpw( M8_MAJ_AXIS_PCNT, w - 1 );
        outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | (h - 1) );
        m8_hot.mm_w = w;
        m8_hot.mm_h = h;
    }
    outpw( M8_CMD, M8_CMD_FILL );
    return( 1 );
}

/* A solid polyline of up to six points when the engine holds m8_plain's data
 * path for this mix; as m8_hw_fill_fast. */
/* Short stroke vectors for a polyline whose segments are all horizontal, vertical or
 * 45-degree: one vector per 15 pixels, two a write, from CUR_X/CUR_Y. With LAST_PEL_OFF a
 * vector of length L draws the L pixels LINEDRAW draws and leaves the pen on the next point
 * (card, M8SSV5). The vectors go in v; returns how many, or 0 if a segment does not fit. */
/* Off: on the card these strokes draw pixels LINEDRAW does not (M8BENCH lines) and are no
 * faster; the model draws them the same, so the difference is unmeasured. */
#define M8_GDI_STROKES  0

static WORD m8_strokes_of( const POINT FAR *pts, WORD count, BYTE *v )
{
    static const BYTE   dir[3][3] = { { 3, 2, 1 }, { 4, 0xFF, 0 }, { 5, 6, 7 } };  /* [sy+1][sx+1] */
    WORD                i;
    WORD                nv = 0;

    for( i = 1; i < count; ++i ) {
        int     dx = pts[i].xcoord - pts[i - 1].xcoord;
        int     dy = pts[i].ycoord - pts[i - 1].ycoord;
        int     ax = dx < 0 ? -dx : dx;
        int     ay = dy < 0 ? -dy : dy;
        int     len = ax > ay ? ax : ay;
        BYTE    d;

        if( len == 0 ) {
            continue;
        }
        if( ax != 0 && ay != 0 && ax != ay ) {
            return( 0 );
        }
        d = dir[(dy > 0) - (dy < 0) + 1][(dx > 0) - (dx < 0) + 1];
        while( len > 0 ) {
            int l = len > 15 ? 15 : len;

            if( nv == 2 * 5 ) {
                return( 0 );            /* v holds five writes; longer runs go by LINEDRAW */
            }
            v[nv++] = (BYTE)( d << 5 | 0x10 | l );
            len -= l;
        }
    }
    return( nv );
}

int m8_hw_line_fast( const POINT FAR *pts, WORD count, BYTE color, WORD mix )
{
    WORD    i;
    int     n = 3 + 2 * count;
    BYTE    v[2 * 5];
    WORD    nv;

    mix |= M8_MIX_SRC_FRGD;
    if( m8_hw_off || !m8_dp_ok || !m8_dp_plain || m8_dp_mix != mix || !m8_room_ok ||
        !m8_sh_ok[M8_SH_FRGD_COLOR] || count > 6 ) {
        return( 0 );
    }
    nv = M8_GDI_STROKES ? m8_strokes_of( pts, count, v ) : 0;
    if( nv != 0 && 4 + ( nv + 1 ) / 2 < n ) {
        n = 4 + ( nv + 1 ) / 2;
    } else {
        nv = 0;
    }
    if( m8_room < n && !m8_fifo_need( n ) ) {
        return( 0 );
    }
    m8_room -= n;
    if( m8_sh_val[M8_SH_FRGD_COLOR] != color ) {
        m8_sh_val[M8_SH_FRGD_COLOR] = color;
        outpw( M8_FRGD_COLOR, color );
    }
    if( nv != 0 ) {
        /* Not cached, and not restored: every LINEDRAW_OPT user writes it first. */
        outpw( M8_LINEDRAW_OPT, M8_LINEDRAW_DEGREE | M8_LINEDRAW_LAST_OFF );
        outpw( M8_CUR_X, pts[0].xcoord );
        outpw( M8_CUR_Y, pts[0].ycoord );
        for( i = 0; i < nv; i += 2 ) {
            outpw( M8_EXT_SHORT_STROKE, (WORD)v[i] << 8 | ( i + 1 < nv ? v[i + 1] : 0 ) );
        }
        return( 1 );
    }
    /* Not cached: a CMD write sets LINEDRAW_OPT's line bits from its own. */
    outpw( M8_LINEDRAW_OPT, M8_LINEDRAW_LAST_OFF );
    outpw( M8_LINEDRAW_INDEX, 0 );
    for( i = 0; i < count; ++i ) {
        outpw( M8_LINEDRAW, pts[i].xcoord );
        outpw( M8_LINEDRAW, pts[i].ycoord );
    }
    return( 1 );
}

/* m8_hw_copy_mix when the engine already holds its data path; as
 * m8_hw_fill_fast. */
int m8_hw_copy_fast( int sx, int sy, int dx, int dy, int w, int h, WORD mix )
{
    WORD cmd = M8_CMD_BLIT | M8_CMD_INC_X | M8_CMD_INC_Y;

    if( m8_hw_off || !m8_dp_ok || !m8_dp_plain || m8_dp_mix != mix || !m8_room_ok ) {
        return( 0 );
    }
    if( m8_room < 7 && !m8_fifo_need( 7 ) ) {
        return( 0 );
    }
    if( dy > sy ) {
        cmd &= ~M8_CMD_INC_Y;
        sy += h - 1;
        dy += h - 1;
    } else if( dy == sy && dx > sx ) {
        cmd &= ~M8_CMD_INC_X;
        sx += w - 1;
        dx += w - 1;
    }
    m8_room -= 5;
    outpw( M8_CUR_X, sx );
    outpw( M8_CUR_Y, sy );
    outpw( M8_DESTX_DIASTP, dx );
    outpw( M8_DESTY_AXSTP, dy );
    if( m8_hot.mm_w != w || m8_hot.mm_h != h ) {
        m8_room -= 2;
        outpw( M8_MAJ_AXIS_PCNT, w - 1 );
        outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | (h - 1) );
        m8_hot.mm_w = w;
        m8_hot.mm_h = h;
    }
    outpw( M8_CMD, cmd );
    return( 1 );
}

/* A rectangle through the foreground mix (a full mix-register value) with
 * FRGD_COLOR as its source. */
void m8_hw_fill_mix( int x, int y, int w, int h, BYTE color, WORD mix )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    ++m8_stats[M8_STAT_FILL_HW];
    m8_fill_q( x, y, w, h, color, mix );
    if( !m8_q_send() ) {
        m8_fill_q( x, y, w, h, color, mix );
        if( !m8_q_send() ) {
            return;
        }
    }
    m8_dp_sent( mix, 1 );
}

void m8_hw_fill( int x, int y, int w, int h, BYTE color )
{
    m8_hw_fill_mix( x, y, w, h, color, M8_MIX_SRC_FRGD | M8_MIX_REPLACE );
}

/* An 8x8 two-colour pattern, a row at a time through the linear mono pattern,
 * as ATIM8 fills hatches (seg16:3fe9): the X range and phase once, then per row
 * its pattern byte and DEST_Y_END, which draws the row and leaves the engine on
 * the next. Index 0 is bit 7 of the low byte, so pat[] goes in as it is with the
 * phase x & 7. The pattern repeats along a row only: PATT_LENGTH bits 8, 13 and
 * 14 do not step it from row to row on this card (tools/m8probe/M8PATT.C). */
/* A span one row tall goes through SCAN_TO_X (guide 9-61), as ATIM8's scanline
 * routine draws them (seg08:0dcd): CUR_X and one write draw it, on the row and
 * pattern already loaded. The row, its pattern byte and the engine's place are
 * remembered so only what changed is written; anything else that draws resets
 * them. CUR_X is written every time (guide 9-61, caution). */
static int  m8_scan_y = -1;
static WORD m8_scan_byte = 0xFFFF;

/* The data path m8_hw_pattern_begin leaves, as m8_dp_mix records it: the mono
 * pattern DP_CONFIG, PIX_CNTL, both ALU functions and PATT_LENGTH 7. Bit 14
 * is in no real mix and not in M8_DP_DASH, so no other path takes it for its
 * own. Recorded only for functions below 20h, which the shifts keep apart. */
#define M8_DP_PATT( fg_fn, bg_fn )  (0x4000 | ((bg_fn) << 7) | (fg_fn))

void m8_hw_pattern_begin( BYTE fg, BYTE bg, WORD fg_fn, WORD bg_fn )
{
    if( m8_hw_off ) {
        return;
    }
    /* Only the colours can differ: the rest is the engine's already, and the
     * pattern byte cache stays, as nothing else writes PATT_DATA without
     * changing m8_dp_mix. CUR_Y does not: commands move it. */
    if( m8_dp_ok && m8_dp_plain && m8_dp_mix == M8_DP_PATT( fg_fn, bg_fn ) && m8_room_ok ) {
        m8_room_counted( 2 );
        M8_SET( M8_SH_FRGD_COLOR, fg );
        M8_SET( M8_SH_BKGD_COLOR, bg );
        m8_scan_y = -1;
        return;
    }
    m8_wait_fifo_empty();
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    M8_SET( M8_SH_RD_MASK, 0x00FF );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_DP_CONFIG, M8_DP_MONO_PATT );
    M8_SET( M8_SH_FRGD_COLOR, fg );
    M8_SET( M8_SH_BKGD_COLOR, bg );
    /* The ALU registers are the mixes' function half: the data path. */
    m8_sh_ok[M8_SH_FRGD_MIX] = 0;
    m8_sh_ok[M8_SH_BKGD_MIX] = 0;
    m8_room_for( 3 );
    outpw( M8_ALU_FG_FN, fg_fn );
    outpw( M8_ALU_BG_FN, bg_fn );
    outpw( M8_PATT_LENGTH, 7 );
    m8_room -= 3;
    m8_scan_y = -1;
    m8_scan_byte = 0xFFFF;
    /* Every write since the drain is counted. */
    m8_room_ok = 1;
    if( (fg_fn | bg_fn) < 0x20 ) {
        m8_dp_sent( M8_DP_PATT( fg_fn, bg_fn ), 1 );
    }
}

/* A rectangle of the pattern set up by m8_hw_pattern_begin; nothing else may
 * touch the engine in between. */
void m8_hw_pattern_span( int x, int y, int w, int h, const BYTE *pat )
{
    int     row;

    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    /* A column one pixel wide is a vertical line whose 8-bit pattern is that
     * column of the brush, row j in index j: the line pattern steps once a
     * pixel (as for dashes), so any height is nine writes, not three a row. */
    if( w == 1 && h > 1 ) {
        BYTE    bit = (BYTE)(0x80 >> (x & 7));
        WORD    col = 0;

        for( row = 0; row < 8; ++row ) {
            if( pat[row] & bit ) {
                col |= 0x80 >> row;
            }
        }
        m8_room_counted( 9 );
        outpw( M8_PATT_DATA_INDEX, 0x10 );
        outpw( M8_PATT_DATA, col );
        /* Not cached: a CMD write sets LINEDRAW_OPT's line bits from its own. */
        outpw( M8_LINEDRAW_OPT, M8_LINEDRAW_LAST_OFF );
        outpw( M8_LINEDRAW_INDEX, 0 );
        outpw( M8_LINEDRAW, x );
        outpw( M8_LINEDRAW, y );
        /* The phase between the move and the end, as m8_hw_polyline writes it. */
        outpw( M8_PATT_INDEX, y & 7 );
        outpw( M8_LINEDRAW, x );
        outpw( M8_LINEDRAW, y + h );
        m8_room -= 9;
        m8_scan_y = -1;
        m8_scan_byte = 0xFFFF;
        ++m8_stats[M8_STAT_FILL_HW];
        return;
    }
    if( h == 1 ) {
        m8_room_counted( 6 );
        if( y != m8_scan_y ) {
            outpw( M8_CUR_Y, y );
            --m8_room;
            m8_scan_y = y;
        }
        if( pat[y & 7] != m8_scan_byte ) {
            outpw( M8_PATT_DATA_INDEX, 0x10 );
            outpw( M8_PATT_DATA, pat[y & 7] );
            m8_room -= 2;
            m8_scan_byte = pat[y & 7];
        }
        outpw( M8_CUR_X, x );
        outpw( M8_PATT_INDEX, x & 7 );
        M8_OUT_MM( M8_SCAN_TO_X, x + w );
        m8_room -= 3;
        ++m8_stats[M8_STAT_FILL_HW];
        return;
    }
    m8_scan_y = -1;
    m8_scan_byte = 0xFFFF;
    m8_room_counted( 5 );
    outpw( M8_PATT_INDEX, x & 7 );
    outpw( M8_CUR_X, x );
    outpw( M8_DEST_X_START, x );
    outpw( M8_DEST_X_END, x + w );
    outpw( M8_CUR_Y, y );
    m8_room -= 5;
    for( row = 0; row < h; ++row ) {
        m8_room_counted( 3 );
        outpw( M8_PATT_DATA_INDEX, 0x10 );
        outpw( M8_PATT_DATA, pat[(y + row) & 7] );
        M8_OUT_MM( M8_DEST_Y_END, y + row + 1 );
        m8_room -= 3;
    }
    ++m8_stats[M8_STAT_FILL_HW];
}

void m8_hw_pattern_rows( int x, int y, int w, int h, const BYTE *pat,
                         BYTE fg, BYTE bg, WORD fg_fn, WORD bg_fn )
{
    m8_hw_pattern_begin( fg, bg, fg_fn, bg_fn );
    m8_hw_pattern_span( x, y, w, h, pat );
}

/* Parameters and state for spans.asm, which reads them by offset (SP_*). */
struct {
    const short FAR *w;
    WORD            recs;
    WORD            poly;
    WORD            count;
    int             l;
    int             t;
    int             r;
    int             b;
    int             y;
    int             room;
    WORD            spans;
    BYTE            rot[8];
} m8_sp = { NULL, 1 };

extern void M8_SPANS_SOLID( void );
#pragma aux M8_SPANS_SOLID "*" parm [] modify exact [];
extern void M8_SPANS_PAT( void );
#pragma aux M8_SPANS_PAT "*" parm [] modify exact [];

/* spans.asm's FIFO wait: the room after it. */
#ifdef M8_PROF
WORD m8_pf_drains;                      /* spans.asm's waits, read by the profile */
#endif

int __cdecl m8_hw_drain( void )
{
#ifdef M8_PROF
    ++m8_pf_drains;
#endif
    m8_fifo_drain();
    return( m8_room );
}

/* Every span of one GDI scanline call, clipped to l,t,r,b (right and bottom
 * exclusive), after m8_hw_fill_begin (pat NULL) or m8_hw_pattern_begin: one
 * loop over GDI's own list, as ATIM8 walks it (seg08:0b96), so a span costs its
 * port writes and little else. poly 0 is OS_SCANLINES: the first point is
 * (count, y), the rest x pairs. poly 1 is OS_POLYSCANLINE: records of x count,
 * top, bottom, the x pairs and the count again. A one-row span goes through
 * SCAN_TO_X; y and byte are the row and pattern byte the engine holds. */
/* rot[r] such that pattern row r is row 0 rotated left by rot[r], for every
 * row: 1. A pixel at x takes bit 7 - ((x + PATT_INDEX) & 7) (index 0 is bit
 * 7, M8PATT), so with row 0 left in PATT_DATA, PATT_INDEX = (x + rot) & 7
 * draws row r: dithers and hatches need no pattern write per row. */
static int m8_pat_rotations( const BYTE *pat, BYTE *rot )
{
    int     r;
    BYTE    d;
    BYTE    v;

    for( r = 0; r < 8; ++r ) {
        for( d = 0; d < 8; ++d ) {
            v = (BYTE)((pat[0] << d) | (pat[0] >> ((8 - d) & 7)));
            if( v == pat[r] ) {
                break;
            }
        }
        if( d == 8 ) {
            return( 0 );
        }
        rot[r] = d;
    }
    return( 1 );
}

void m8_hw_scan_spans( int poly, WORD count, const short FAR *w,
                       int l, int t, int r, int b, const BYTE *pat )
{
    BYTE                rot[8];
    int                 rotok;
    int                 y = m8_scan_y;
    WORD                byte = m8_scan_byte;
    int                 room = m8_room;
    WORD                recs = poly ? count : 1;
    const short FAR     *xs;
    WORD                n;
    WORD                i;
    int                 y0;
    int                 y1;
    int                 x0;
    int                 x1;
    WORD                spans = 0;

    if( m8_hw_off ) {
        return;
    }
    if( pat == NULL ) {
        if( !poly && count < 2 ) {
            return;
        }
        m8_sp.w = w;
        m8_sp.recs = recs;
        m8_sp.poly = poly;
        m8_sp.count = count;
        m8_sp.l = l;
        m8_sp.t = t;
        m8_sp.r = r;
        m8_sp.b = b;
        m8_sp.y = y;
        m8_sp.room = room;
        M8_SPANS_SOLID();
        m8_scan_y = m8_sp.y;
        m8_room = m8_sp.room;
        m8_stats[M8_STAT_FILL_HW] += m8_sp.spans;
        return;
    }
    rotok = m8_pat_rotations( pat, rot );
    if( rotok ) {
        if( pat[0] != byte ) {
            if( room < 2 ) {
                m8_fifo_drain();
                room = m8_room;
            }
            outpw( M8_PATT_DATA_INDEX, 0x10 );
            outpw( M8_PATT_DATA, pat[0] );
            room -= 2;
        }
        m8_sp.w = w;
        m8_sp.recs = recs;
        m8_sp.poly = poly;
        m8_sp.count = count;
        m8_sp.l = l;
        m8_sp.t = t;
        m8_sp.r = r;
        m8_sp.b = b;
        m8_sp.y = y;
        m8_sp.room = room;
        _fmemcpy( m8_sp.rot, rot, 8 );
        M8_SPANS_PAT();
        m8_scan_y = m8_sp.y;
        m8_room = m8_sp.room;
        m8_scan_byte = pat[0];
        m8_stats[M8_STAT_FILL_HW] += m8_sp.spans;
        return;
    }
    for( ; recs > 0; --recs ) {
        if( poly ) {
            n = (WORD)w[0];
            y0 = w[1];
            y1 = w[2];
            xs = w + 3;
        } else {
            n = (WORD)((count - 1) * 2);
            y0 = w[1];
            y1 = y0 + 1;
            xs = w + 2;
        }
        if( y0 < t ) {
            y0 = t;
        }
        if( y1 > b ) {
            y1 = b;
        }
        for( i = 0; y0 < y1 && i + 1 < n; i += 2 ) {
            x0 = xs[i] < l ? l : xs[i];
            x1 = xs[i + 1] > r ? r : xs[i + 1];
            if( x0 >= x1 ) {
                continue;
            }
            ++spans;
            if( y1 - y0 != 1 ) {
                m8_room = room;
                if( pat != NULL ) {
                    m8_hw_pattern_span( x0, y0, x1 - x0, y1 - y0, pat );
                } else {
                    m8_hw_fill_span( x0, y0, x1 - x0, y1 - y0 );
                }
                room = m8_room;
                y = -1;
                byte = 0xFFFF;
                continue;
            }
            /* Counted writes: a drain keeps the cached set-up, as a wait
             * for an empty FIFO from the top of a routine would not. */
            if( room < 6 ) {
                m8_fifo_drain();
                room = m8_room;
            }
            if( y0 != y ) {
                y = y0;
                outpw( M8_CUR_Y, y );
                --room;
            }
            outpw( M8_CUR_X, x0 );
            if( rotok ) {
                if( pat[0] != byte ) {
                    byte = pat[0];
                    outpw( M8_PATT_DATA_INDEX, 0x10 );
                    outpw( M8_PATT_DATA, byte );
                    room -= 2;
                }
                outpw( M8_PATT_INDEX, (x0 + rot[y & 7]) & 7 );
                --room;
            } else if( pat != NULL ) {
                if( pat[y & 7] != byte ) {
                    byte = pat[y & 7];
                    outpw( M8_PATT_DATA_INDEX, 0x10 );
                    outpw( M8_PATT_DATA, byte );
                    room -= 2;
                }
                outpw( M8_PATT_INDEX, x0 & 7 );
                --room;
            }
            M8_OUT_MM( M8_SCAN_TO_X, x1 );
            room -= 2;
        }
        w += n + 4;
    }
    m8_room = room;
    m8_scan_y = y;
    m8_scan_byte = byte;
    m8_stats[M8_STAT_FILL_HW] += spans;
}

/* ScanLR on the card, as ATIM8 does it (seg09:0109): a SCAN_TO_X read from x
 * towards the row's end, compared as it arrives, so a scan reads only up to
 * the pixel that stops it. DP_CONFIG 5210h reads two pixels a word, the first
 * in scan order in the low byte (tools/m8probe/M8SCANR.C). Style bit 1 scans
 * left: CUR_X is x + 1 and the first pixel read is x. Bit 0 clear stops at the
 * first pixel that is not colour, set at the first that is. The answer is that
 * pixel's x (seg07:01ad counts from x either way); FFFFh if nothing stops it.
 * A transfer left unread is aborted as ATIM8 aborts it (m8_scan_abort). */
static int m8_read_scan( int from, int y, int to )
{
    WORD n;

    if( m8_rd_ok && m8_room_ok && (m8_room >= 3 || m8_fifo_drain()) ) {
        outpw( M8_CUR_Y, y );
        outpw( M8_CUR_X, from );
        M8_OUT_MM( M8_SCAN_TO_X, to );
        goto wait;
    }
    /* No drain and no idle wait: the data-ready wait below follows every
     * command queued before the read, so the drawing before it overlaps these
     * writes. Room for all twelve, counted. */
    M8_MM_FORGET();
    m8_dp_ok = 0;
    m8_room_counted( 12 );
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    M8_SET( M8_SH_RD_MASK, 0x00FF );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_DP_CONFIG, M8_DP_READ_SCAN );
    m8_sh_ok[M8_SH_FRGD_MIX] = 0;
    m8_sh_ok[M8_SH_BKGD_MIX] = 0;
    m8_room_for( 4 );
    outpw( M8_ALU_FG_FN, M8_MIX_REPLACE );
    outpw( M8_CUR_Y, y );
    outpw( M8_CUR_X, from );
    M8_OUT_MM( M8_SCAN_TO_X, to );
    m8_room -= 4;
    m8_rd_ok = 1;
wait:
    for( n = 0; n < M8_WAIT_LIMIT; ++n ) {
        if( inpw( M8_GP_STAT ) & M8_GP_DATA_READY ) {
            /* Data from the last command sent: everything before it has
             * run, so the FIFO is empty. */
            m8_room = M8_FIFO_DEPTH - 1;
            m8_room_ok = 1;
            return( 1 );
        }
    }
    m8_engine_reset();
    return( 0 );
}

/* Ends a read left unfinished, as ATIM8 does (seg09:0194). The masks, the
 * scissors, FRGD_COLOR, GE_PITCH and the read's DP_CONFIG and ALU_FG_FN all
 * survive it (card, tools/m8probe/M8ABORT.C), so the read set-up stays valid.
 * The read's data was ready, so nothing was queued behind it. */
static void m8_scan_abort( void )
{
    outpw( M8_SUBSYS_CNTL, M8_SUBSYS_RESET );
    outpw( M8_SUBSYS_CNTL, M8_SUBSYS_RUN );
    m8_room = M8_FIFO_DEPTH - 1;
    m8_room_ok = 1;
}

/* One pixel read as ATIM8's Pixel reads it (seg07:00aa): a one-pixel
 * SCAN_TO_X read, the pixel in the low byte of the word. */
/* For pixel.asm: a read that never became ready. */
void m8_hw_engine_reset( void )
{
    m8_engine_reset();
}

BYTE m8_hw_getpixel( int x, int y )
{
    if( m8_hw_off || !m8_read_scan( x, y, x + 1 ) ) {
        return( 0 );
    }
    ++m8_stats[M8_STAT_READBACK];
    return( (BYTE)inpw( M8_PIX_TRANS ) );
}

/* m8_hw_getpixel while the engine holds the read set-up: three writes and the
 * read (ATIM8 seg07:00aa sends six). No idle wait, as ATIM8 has none: the read
 * runs after the drawing queued before it, and its data is ready only then.
 * -1 = not set up, or the engine was reset; m8_hw_getpixel does it. */
int m8_hw_getpixel_fast( int x, int y )
{
    WORD n;

    if( m8_hw_off || !m8_rd_ok || !m8_room_ok ) {
        return( -1 );
    }
    if( m8_room < 3 && !m8_fifo_drain() ) {
        return( -1 );
    }
    outpw( M8_CUR_Y, y );
    outpw( M8_CUR_X, x );
    M8_OUT_MM( M8_SCAN_TO_X, x + 1 );
    for( n = 0; n < M8_WAIT_LIMIT; ++n ) {
        if( inpw( M8_GP_STAT ) & M8_GP_DATA_READY ) {
            m8_room = M8_FIFO_DEPTH - 1;
            return( (BYTE)inpw( M8_PIX_TRANS ) );
        }
    }
    m8_engine_reset();
    return( -1 );
}

WORD m8_hw_scanlr( int x, int y, BYTE colour, WORD style, int width )
{
    int     left = (style & 2) != 0;
    int     want = (style & 1) != 0;
    int     step = left ? -1 : 1;
    int     pos = x;
    int     count = left ? x + 1 : width - x;
    WORD    v;
    BYTE    p;
    int     half;
    WORD    buf[4];
    int     words = (count + 1) / 2;
    int     k;
    int     j;

    if( m8_hw_off || count <= 0 || !m8_read_scan( left ? x + 1 : x, y, left ? 0 : width ) ) {
        return( 0xFFFF );
    }
    /* Four words a rep insw, never past the transfer's end: one instruction
     * where a loop of single reads refetches its code after every one. */
    while( count > 0 ) {
        k = words < 4 ? words : 4;
        m8_insw( (WORD FAR *)buf, k );
        words -= k;
        for( j = 0; j < k; ++j ) {
            v = buf[j];
            for( half = 0; half < 2 && count > 0; ++half ) {
                p = (BYTE)(half ? v >> 8 : v);
                if( (p == colour) == want ) {
                    if( words > 0 ) {
                        m8_scan_abort();
                    }
                    ++m8_stats[M8_STAT_READBACK];
                    return( (WORD)pos );
                }
                pos += step;
                --count;
            }
        }
    }
    ++m8_stats[M8_STAT_READBACK];
    return( 0xFFFF );
}

/* m8_hw_fill_begin when the engine already holds the plain data path for
 * `mix` (a full mix-register value): at most the colour is written. 0 = not
 * set up; m8_hw_fill_begin does it. */
int m8_hw_fill_begin_fast( BYTE color, WORD mix )
{
    if( m8_hw_off || !m8_dp_ok || !m8_dp_plain || m8_dp_mix != mix || !m8_room_ok ||
        !m8_sh_ok[M8_SH_FRGD_COLOR] ) {
        return( 0 );
    }
    if( m8_sh_val[M8_SH_FRGD_COLOR] != color ) {
        if( m8_room < 1 && !m8_fifo_need( 1 ) ) {
            return( 0 );
        }
        m8_sh_val[M8_SH_FRGD_COLOR] = color;
        --m8_room;
        outpw( M8_FRGD_COLOR, color );
    }
    /* CUR_Y is not known: other commands move it. */
    m8_scan_y = -1;
    return( 1 );
}

/* Solid rectangles one after another: the set-up once, then five writes each.
 * Nothing else may touch the engine in between. */
void m8_hw_fill_begin( BYTE color, WORD mix )
{
    if( m8_hw_off ) {
        return;
    }
    m8_plain_q( mix );
    M8_QSET( M8_SH_FRGD_COLOR, color );
    if( !m8_q_send() ) {
        m8_plain_q( mix );
        M8_QSET( M8_SH_FRGD_COLOR, color );
        if( !m8_q_send() ) {
            return;
        }
    }
    m8_dp_sent( mix, 1 );
    m8_scan_y = -1;
}

void m8_hw_fill_span( int x, int y, int w, int h )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    if( h == 1 ) {
        m8_room_counted( 3 );
        if( y != m8_scan_y ) {
            outpw( M8_CUR_Y, y );
            --m8_room;
            m8_scan_y = y;
        }
        outpw( M8_CUR_X, x );
        M8_OUT_MM( M8_SCAN_TO_X, x + w );
        m8_room -= 2;
        ++m8_stats[M8_STAT_FILL_HW];
        return;
    }
    m8_scan_y = -1;
    m8_room_counted( 5 );
    outpw( M8_CUR_X, x );
    outpw( M8_CUR_Y, y );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_FILL );
    m8_room -= 5;
    ++m8_stats[M8_STAT_FILL_HW];
}

/* Screen-to-screen copy. Overlapping areas copy from the far end: bottom-up
 * when moving down, right-to-left when moving right on the same rows. */
void m8_hw_copy( int sx, int sy, int dx, int dy, int w, int h )
{
    m8_hw_copy_mix( sx, sy, dx, dy, w, h, M8_MIX_SRC_VRAM | M8_MIX_REPLACE );
}

static void m8_copy_q( int sx, int sy, int dx, int dy, int w, int h, WORD mix, WORD cmd )
{
    m8_plain_q( mix );
    M8_Q( M8_CUR_X, sx );
    M8_Q( M8_CUR_Y, sy );
    M8_Q( M8_DESTX_DIASTP, dx );
    M8_Q( M8_DESTY_AXSTP, dy );
    M8_Q_SIZE( w, h );
    M8_Q( M8_CMD, cmd );
}

/* As m8_hw_copy, through any mix of source and destination (a full mix-register
 * value with the VRAM source). */
void m8_hw_copy_mix( int sx, int sy, int dx, int dy, int w, int h, WORD mix )
{
    WORD cmd = M8_CMD_BLIT | M8_CMD_INC_X | M8_CMD_INC_Y;

    if( m8_hw_off ) {
        return;
    }
    if( w <= 0 || h <= 0 ) {
        return;
    }
    if( dy > sy ) {
        cmd &= ~M8_CMD_INC_Y;
        sy += h - 1;
        dy += h - 1;
    } else if( dy == sy && dx > sx ) {
        cmd &= ~M8_CMD_INC_X;
        sx += w - 1;
        dx += w - 1;
    }
    ++m8_stats[M8_STAT_COPY_HW];
    m8_copy_q( sx, sy, dx, dy, w, h, mix, cmd );
    if( !m8_q_send() ) {
        m8_copy_q( sx, sy, dx, dy, w, h, mix, cmd );
        if( !m8_q_send() ) {
            return;
        }
    }
    m8_dp_sent( mix, 1 );
}

/* The polygon fill (guide 7-10; M8PF and M8SPAN on the card). The outline goes
 * by LINEDRAW in POLY_MODE into one bit-plane of a scratch area at sx, sy; an
 * extended blit then fills between its pixels, row by row, onto dx, dy. Each
 * polygon draws its outline in its own plane (WRT_MASK) and the fill reads only
 * that plane (RD_MASK), so one clear of the scratch serves eight polygons.
 * Only the rows strictly between the top and bottom vertex are filled: an apex
 * row can hold a single outline pixel, and the fill would then run to the end
 * of the row; the outline is then drawn over the fill in the face's colour,
 * which supplies those rows and the edge pixels. v holds n (x, y) pairs, n 3..M8_POLY_MAX, relative to both
 * origins. m8_hw_poly_end hands the engine back to the shadowed routines. */
int m8_hw_poly( int dx, int dy, int sx, int sy, const short FAR *v, int n, BYTE plane,
                BYTE color )
{
    int l = v[0];
    int r = v[0];
    int t = v[1];
    int b = v[1];
    int i;

    if( m8_hw_off || n < 3 || n > M8_POLY_MAX ) {
        return( 0 );
    }
    for( i = 1; i < n; ++i ) {
        if( v[2 * i] < l ) {
            l = v[2 * i];
        }
        if( v[2 * i] > r ) {
            r = v[2 * i];
        }
        if( v[2 * i + 1] < t ) {
            t = v[2 * i + 1];
        }
        if( v[2 * i + 1] > b ) {
            b = v[2 * i + 1];
        }
    }
    if( b - t < 2 ) {
        return( 1 );
    }
    /* XOR: where both edges fall on one pixel of a row (a corner, a face seen
     * edge-on) they cancel, so that row holds no outline pixel rather than one,
     * and the fill skips it instead of running to the end of the row. The
     * outline drawn over the fill below covers what is skipped. */
    M8_Q( M8_WRT_MASK, plane );
    M8_Q( M8_FRGD_COLOR, 0x00FF );
    M8_Q( M8_DP_CONFIG, M8_DP_8514 );
    M8_Q( M8_ALU_FG_FN, M8_MIX_XOR );
    M8_Q( M8_LINEDRAW_OPT, M8_LINEDRAW_POLY | M8_LINEDRAW_LAST_OFF );
    M8_Q( M8_LINEDRAW_INDEX, 0 );
    for( i = 0; i < n; ++i ) {
        M8_Q( M8_LINEDRAW, sx + v[2 * i] );
        M8_Q( M8_LINEDRAW, sy + v[2 * i + 1] );
    }
    M8_Q( M8_LINEDRAW, sx + v[0] );
    M8_Q( M8_LINEDRAW, sy + v[1] );
    if( !m8_q_send() ) {
        return( 0 );
    }
    M8_Q( M8_WRT_MASK, 0x00FF );
    M8_Q( M8_RD_MASK, plane );
    M8_Q( M8_DP_CONFIG, M8_DP_POLY_FILL );
    M8_Q( M8_ALU_FG_FN, M8_MIX_REPLACE );      /* not the outline's XOR */
    M8_Q( M8_FRGD_COLOR, color );
    M8_Q( M8_DESTX_DIASTP, sx + l );            /* the outline: source x, y */
    M8_Q( M8_DESTY_AXSTP, sy + t + 1 );
    M8_Q( M8_SRC_X_START, sx + l );
    M8_Q( M8_SRC_X_END, sx + r + 1 );
    M8_Q( M8_SRC_Y_DIR, 1 );
    M8_Q( M8_CUR_X, dx + l );
    M8_Q( M8_DEST_X_START, dx + l );
    M8_Q( M8_DEST_X_END, dx + r + 1 );
    M8_Q( M8_CUR_Y, dy + t + 1 );
    M8_Q( M8_DEST_Y_END, dy + b );              /* starts the fill */
    if( !m8_q_send() ) {
        return( 0 );
    }
    /* The outline itself in the face's colour: the top and bottom rows, and
     * the rows the XOR emptied. */
    M8_Q( M8_RD_MASK, 0x00FF );
    M8_Q( M8_DP_CONFIG, M8_DP_8514 );
    M8_Q( M8_ALU_FG_FN, M8_MIX_REPLACE );
    M8_Q( M8_LINEDRAW_OPT, M8_LINEDRAW_LAST_OFF );
    M8_Q( M8_LINEDRAW_INDEX, 0 );
    for( i = 0; i < n; ++i ) {
        M8_Q( M8_LINEDRAW, dx + v[2 * i] );
        M8_Q( M8_LINEDRAW, dy + v[2 * i + 1] );
    }
    M8_Q( M8_LINEDRAW, dx + v[0] );
    M8_Q( M8_LINEDRAW, dy + v[1] );
    return( m8_q_send() );
}

/* Before the first m8_hw_poly: scissors open and the plain pixel path, which
 * the shadows may not hold. */
int m8_hw_poly_begin( void )
{
    if( m8_hw_off ) {
        return( 0 );
    }
    m8_scan_y = -1;
    M8_Q( M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_MIN );
    M8_Q( M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_MIN );
    M8_Q( M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_MAX );
    M8_Q( M8_EXT_SCISSOR_B, M8_EXT_SCISSOR_MAX );
    M8_Q( M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL );
    return( m8_q_send() );
}

/* After the last m8_hw_poly: every shadow is stale. */
void m8_hw_poly_end( void )
{
    m8_sh_clear();
    m8_scan_y = -1;
}

/* Host transfers move two pixels per word, so x and w must be even: the caller
 * aligns the rectangle. Rows are copied to or from pitch-spaced RAM. */
void m8_hw_read_rect( int x, int y, int w, int h, BYTE FAR *dst, WORD pitch )
{
    int     row;
    WORD    words = (WORD)w / 2;
    WORD    n;

    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    m8_wait_fifo_empty();
    m8_hw_wait_idle();
    m8_plain();
    m8_put( M8_SH_FRGD_MIX, M8_MIX_SRC_HOST | M8_MIX_REPLACE );
    m8_room_for( 5 );
    outpw( M8_CUR_X, x );
    outpw( M8_CUR_Y, y );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_HOST_READ );
    /* One wait for the first word, then the whole rectangle unpolled, as
     * ATIM8 reads it: the card keeps pace with the bus once data flows. A read
     * of PIX_TRANS before DATA_READY locks the FIFO (guide 8-14), so without it
     * the read is abandoned and the engine reset. */
    for( n = 0; n < M8_WAIT_LIMIT; ++n ) {
        if( inpw( M8_GP_STAT ) & M8_GP_DATA_READY ) {
            break;
        }
    }
    if( n == M8_WAIT_LIMIT ) {
        m8_engine_reset();
        return;
    }
    for( row = 0; row < h; ++row ) {
        m8_insw( (WORD FAR *)(dst + (DWORD)row * pitch), words );
    }
}

/* Pixel data goes to PIX_TRANS without FIFO checks between words, as M8TIME's
 * raw upload does on the card. */
void m8_hw_write_rect( int x, int y, int w, int h, const BYTE FAR *src, WORD pitch )
{
    int         row;
    WORD        words = (WORD)w / 2;

    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    /* Host transfers start from an idle engine, as ATIM8's do: the set-up
     * rewrites DP_CONFIG, which halts a blit still running (guide 9-41). */
    m8_hw_wait_idle();
    m8_wait_fifo_empty();
    m8_plain();
    m8_put( M8_SH_FRGD_MIX, M8_MIX_SRC_HOST | M8_MIX_REPLACE );
    m8_room_for( 5 );
    outpw( M8_CUR_X, x );
    outpw( M8_CUR_Y, y );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_HOST_WRITE );
    for( row = 0; row < h; ++row ) {
        m8_outsw( (const WORD FAR *)(src + (DWORD)row * pitch), words );
    }
    /* Idle before any colour write: while a command still takes host data,
     * FRGD_COLOR and BKGD_COLOR writes are consumed as pixels (guide 8-14). */
    m8_hw_wait_idle();
    m8_sh_ok[M8_SH_BKGD_COLOR] = 0;
}

/* An 8bpp DIB straight to the card, each row through `tbl` (index to device
 * colour) as it goes: no copy of the rectangle in RAM. The blit is `x`, `w`
 * even, so a word carries two pixels; the scissors cut it to `clip_l` ..
 * `clip_r` - 1. Row `row` of the blit is `row0` + `row` * `step` (negative
 * for a bottom-up DIB), its pixel `x` at column `col0` of the DIB row, which
 * has `cols` columns; a column outside them is clipped away, and is sent as
 * 0 rather than read. */
#define M8_XROW_MAX         1024        /* the widest mode */
/* xlat.asm: n pixels from src through the table into dst. The table goes as
 * two words: a pair of general registers does not say which holds the
 * segment. */
extern void M8_XLAT( BYTE FAR *dst, const BYTE FAR *src, WORD tbl_off, WORD tbl_seg, WORD n );
#pragma aux M8_XLAT "*" parm [es di] [dx si] [bx] [ax] [cx] modify [ax bx cx dx si di fs];

void m8_hw_write_xlat( int x, int y, int w, int h, int clip_l, int clip_r,
                       const BYTE FAR *row0, long step, int col0, int cols, const BYTE *tbl )
{
    int             row;
    int             k;
    int             n;
    int             band;
    int             lo = col0 < 0 ? -col0 : 0;          /* the DIB's columns in the row: [lo, hi) */
    int             hi = cols - col0 < w ? cols - col0 : w;
    BYTE            *q;

    if( m8_hw_off || w <= 0 || h <= 0 || w > M8_XROW_MAX ) {
        return;
    }
    m8_hw_wait_idle();
    m8_wait_fifo_empty();
    m8_plain();
    m8_scissors( clip_l, M8_EXT_SCISSOR_MIN, clip_r - 1, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_FRGD_MIX, M8_MIX_SRC_HOST | M8_MIX_REPLACE );
    m8_room_for( 5 );
    outpw( M8_CUR_X, x );
    outpw( M8_CUR_Y, y );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_HOST_WRITE );
    /* An odd width sends w / 2 words a row, so its rows cannot be packed. */
    band = (w & 1) ? 1 : (int)(sizeof( m8_xrow ) / w);
    for( row = 0; row < h; row += n ) {
        n = h - row < band ? h - row : band;
        for( k = 0; k < n; ++k ) {
            q = m8_xrow + k * w;
            if( hi <= lo ) {
                memset( q, 0, w );
                continue;
            }
            if( lo > 0 ) {
                memset( q, 0, lo );
            }
            M8_XLAT( q + lo, row0 + (row + k) * step + col0 + lo, FP_OFF( tbl ), FP_SEG( tbl ),
                     (WORD)(hi - lo) );
            if( hi < w ) {
                memset( q + hi, 0, w - hi );
            }
        }
        m8_outsw( (const WORD FAR *)m8_xrow, (WORD)(n * (w / 2)) );
    }
    /* Idle before any colour write: while a command still takes host data,
     * FRGD_COLOR and BKGD_COLOR writes are consumed as pixels (guide 8-14). */
    m8_hw_wait_idle();
    m8_sh_ok[M8_SH_BKGD_COLOR] = 0;
}

static void m8_spread_copy( int sx, int sy, int dx, int dy, int w, int h )
{
    if( !m8_hw_copy_fast( sx, sy, dx, dy, w, h, M8_MIX_SRC_VRAM | M8_MIX_REPLACE ) ) {
        m8_hw_copy( sx, sy, dx, dy, w, h );
    }
}

/* Enlarges the sw x sh pixels at x, y in place to sw * kx x sh * ky with
 * engine copies: the columns spread right to left, then the rows bottom up,
 * so no copy overwrites a column or row not yet spread. Every pixel of the
 * result is in the enlarged rectangle; nothing outside it is touched. */
void m8_hw_spread( int x, int y, int sw, int sh, int kx, int ky )
{
    int j;
    int t;

    /* After the first copy has set the data path, the rest are 7 writes each. */
    for( j = sw - 1; j >= 0; --j ) {
        for( t = kx - 1; t >= (j == 0); --t ) {
            m8_spread_copy( x + j, y, x + j * kx + t, y, 1, sh );
        }
    }
    for( j = sh - 1; j >= 0; --j ) {
        for( t = ky - 1; t >= (j == 0); --t ) {
            m8_spread_copy( x, y + j, x, y + j * ky + t, sw * kx, 1 );
        }
    }
}

/* Mono expansion through the Mach8 extended path (DP_CONFIG 3251: a 1 bit takes
 * the foreground mix, a 0 bit the background mix), as ATIM8 draws text. The
 * bits run on across rows with no padding (M8DPM, card = bed), so the expansion
 * is `width_bytes` x 8 wide and the buffer streams as it is; the extended
 * scissors cut it back to the clip (inclusive edges), and they clip this path
 * (bed, 10-16: no text past window edges). Mixes are full mix-register values. */
static void m8_mono( int x, int y, WORD width_bytes, WORD height, const BYTE FAR *bits,
                     WORD stride, WORD fg_mix, BYTE fg, WORD bg_mix, BYTE bg,
                     int clip_l, int clip_t, int clip_r, int clip_b, WORD wrt_mask )
{
    DWORD       bytes = (DWORD)width_bytes * height;
    WORD        words = (WORD)(bytes / 2);

    /* An empty blit is indeterminate (guide 9-40), and one left waiting for
     * host data wedges the engine. */
    if( width_bytes == 0 || height == 0 ) {
        return;
    }
    m8_hw_wait_idle();
    m8_wait_fifo_empty();
    m8_scissors( clip_l, clip_t, clip_r, clip_b );
    M8_SET( M8_SH_WRT_MASK, wrt_mask );
    M8_SET( M8_SH_RD_MASK, 0x00FF );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL );
    m8_put( M8_SH_FRGD_MIX, fg_mix );
    M8_SET( M8_SH_FRGD_COLOR, fg );
    m8_put( M8_SH_BKGD_MIX, bg_mix );
    M8_SET( M8_SH_BKGD_COLOR, bg );
    /* Written every time, and after FRGD_MIX: a DP_CONFIG write is what halts
     * and flushes the blit source FIFO (guide p. 9-41), so without it this
     * blit carries on from the last one's data and waits for host data that
     * never comes. Written last, it also gives DP_CONFIG the choice of
     * foreground source over FRGD_MIX. */
    m8_put( M8_SH_DP_CONFIG, M8_DP_MONO_HOST );
    m8_room_for( 5 );
    outpw( M8_CUR_X, x );
    outpw( M8_DEST_X_START, x );
    outpw( M8_DEST_X_END, x + width_bytes * 8 );
    outpw( M8_CUR_Y, y );
    M8_OUT_MM( M8_DEST_Y_END, y + height );
    if( stride != width_bytes ) {
        /* Rows `stride` apart, sent one at a time: an even width_bytes keeps
         * each row on whole words. */
        WORD row;

        for( row = 0; row < height; ++row ) {
            m8_outsw( (const WORD FAR *)(bits + row * stride), width_bytes / 2 );
        }
    } else {
        m8_outsw( (const WORD FAR *)bits, words );
        /* An odd byte count: the last byte alone, never a word read past the
         * end of the caller's buffer. */
        if( bytes & 1 ) {
            outpw( M8_PIX_TRANS, bits[bytes - 1] );
        }
    }
    m8_hw_wait_idle();
    /* PIX_TRANS is BKGD_COLOR under another address: data the engine does not
     * take as pixels lands there (guide 8-14, 9-42). */
    m8_sh_ok[M8_SH_BKGD_COLOR] = 0;
    ++m8_stats[M8_STAT_TEXT_HW];
}

void m8_hw_mono( int x, int y, WORD width_bytes, WORD height, const BYTE FAR *bits,
                 WORD fg_mix, BYTE fg, WORD bg_mix, BYTE bg,
                 int clip_l, int clip_t, int clip_r, int clip_b )
{
    if( m8_hw_off ) {
        return;
    }
    m8_mono( x, y, width_bytes, height, bits, width_bytes, fg_mix, fg, bg_mix, bg,
             clip_l, clip_t, clip_r, clip_b, 0x00FF );
}

/* m8_hw_mono from rows `stride` bytes apart; width_bytes even. */
void m8_hw_mono_rows( int x, int y, WORD width_bytes, WORD height, const BYTE FAR *bits,
                      WORD stride, WORD fg_mix, BYTE fg, WORD bg_mix, BYTE bg,
                      int clip_l, int clip_t, int clip_r, int clip_b )
{
    if( m8_hw_off || (width_bytes & 1) ) {
        return;
    }
    m8_mono( x, y, width_bytes, height, bits, stride, fg_mix, fg, bg_mix, bg,
             clip_l, clip_t, clip_r, clip_b, 0x00FF );
}

/* A polyline through the Mach8's direct linedraw register (guide 9-21, as
 * XFree86's mach8line.c uses it): one write per coordinate and the card runs
 * Bresenham. Index 0 makes the first point a move; after each end point the
 * index returns to 2, so the next pair draws on. LAST_PEL_OFF leaves each
 * segment's end pixel to the next segment, and the last point undrawn, as GDI
 * wants. The extended scissors clip (inclusive edges). The caller keeps the
 * points on the 0-1023 grid. LINEDRAW is an extended register: on a full FIFO
 * the write waits (guide 8-14), but bursts are still counted.
 *
 * Styles 1-4 (dash, dot, dash-dot, dash-dot-dot) are drawn as ATIM8 draws them
 * (seg08:03a5): a 32-bit mono pattern picks foreground or background per pixel,
 * the background left alone unless the mode is opaque. The pattern position
 * runs on from segment to segment, so it is written before each one and moved
 * on by the segment's length. Clip mode 3 is not used: a line partly outside
 * the device would make the engine ignore LINEDRAW writes (guide 9-34). */
static const WORD m8_dash[4][2] = {
    { 0xFCFC, 0xFCFC }, { 0xCCCC, 0xCCCC }, { 0x30FC, 0x30FC }, { 0xCCFC, 0xCCFC }
};

/* The data path a styled line leaves, as m8_dp_mix records it: the pattern,
 * the ALU functions and the mono-pattern DP_CONFIG. No real mix has bit 15,
 * so the plain short paths never take it for theirs, and m8_dp_q rewrites. */
#define M8_DP_DASH( style, fn, opaque ) \
    (0x8000 | ((style) << 8) | ((opaque) ? 0x80 : 0) | (fn))

/* A styled polyline of up to four points when the engine holds that line's
 * set-up and the plain scissors; as m8_hw_line_fast. The phase is written
 * before each segment, as the full path writes it. */
int m8_hw_dash_fast( const POINT FAR *pts, WORD count, BYTE color, WORD fn, WORD style,
                     int opaque, BYTE bg )
{
    WORD    i;
    WORD    phase = 0;
    int     dx;
    int     dy;
    int     n = 4 + 3 * count - 1;

    if( m8_hw_off || !m8_dp_ok || !m8_dp_plain || m8_dp_mix != M8_DP_DASH( style, fn, opaque ) ||
        !m8_room_ok || !m8_sh_ok[M8_SH_FRGD_COLOR] ||
        (opaque && !m8_sh_ok[M8_SH_BKGD_COLOR]) || count > 4 ) {
        return( 0 );
    }
    if( m8_room < n && !m8_fifo_need( n ) ) {
        return( 0 );
    }
    m8_room -= n;
    if( m8_sh_val[M8_SH_FRGD_COLOR] != color ) {
        m8_sh_val[M8_SH_FRGD_COLOR] = color;
        outpw( M8_FRGD_COLOR, color );
    }
    if( opaque && m8_sh_val[M8_SH_BKGD_COLOR] != bg ) {
        m8_sh_val[M8_SH_BKGD_COLOR] = bg;
        outpw( M8_BKGD_COLOR, bg );
    }
    outpw( M8_LINEDRAW_OPT, M8_LINEDRAW_LAST_OFF );
    outpw( M8_LINEDRAW_INDEX, 0 );
    outpw( M8_LINEDRAW, pts[0].xcoord );
    outpw( M8_LINEDRAW, pts[0].ycoord );
    for( i = 1; i < count; ++i ) {
        outpw( M8_PATT_INDEX, phase );
        outpw( M8_LINEDRAW, pts[i].xcoord );
        outpw( M8_LINEDRAW, pts[i].ycoord );
        dx = pts[i].xcoord - pts[i - 1].xcoord;
        dy = pts[i].ycoord - pts[i - 1].ycoord;
        if( dx < 0 ) {
            dx = -dx;
        }
        if( dy < 0 ) {
            dy = -dy;
        }
        phase = (phase + (dx > dy ? dx : dy)) & 31;
    }
    return( 1 );
}

/* Solid lines: the points are read into the queue between bursts, not
 * between writes. A send that fails has reset the engine part way through the
 * line; it is not redrawn, as an XOR line drawn twice would vanish. */
static void m8_line_solid( const POINT FAR *pts, WORD count, BYTE color, WORD mix,
                           int clip_l, int clip_t, int clip_r, int clip_b, int plain )
{
    WORD    i;
    int     first = 1;

    mix |= M8_MIX_SRC_FRGD;
    m8_dp_q( mix, clip_l, clip_t, clip_r, clip_b );
    M8_QSET( M8_SH_FRGD_COLOR, color );
    /* Not cached: a CMD write sets LINEDRAW_OPT's line bits from its own. */
    M8_Q( M8_LINEDRAW_OPT, M8_LINEDRAW_LAST_OFF );
    M8_Q( M8_LINEDRAW_INDEX, 0 );
    for( i = 0; i < count; ++i ) {
        if( m8_qn > 2 * (M8_Q_MAX - 2) ) {
            if( !m8_q_send() ) {
                return;
            }
            if( first ) {
                m8_dp_sent( mix, plain );
                first = 0;
            }
        }
        M8_Q( M8_LINEDRAW, pts[i].xcoord );
        M8_Q( M8_LINEDRAW, pts[i].ycoord );
    }
    if( m8_q_send() && first ) {
        m8_dp_sent( mix, plain );
    }
}

/* A solid polyline the caller has found inside the clip and the screen: the
 * plain scissors, so it shares the data path left by fills and other lines. */
void m8_hw_polyline_plain( const POINT FAR *pts, WORD count, BYTE color, WORD mix )
{
    if( m8_hw_off || count < 2 ) {
        return;
    }
    ++m8_stats[M8_STAT_LINE_HW];
    m8_line_solid( pts, count, color, mix, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN,
                   M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX, 1 );
}

void m8_hw_polyline( const POINT FAR *pts, WORD count, BYTE color, WORD mix,
                     WORD style, int opaque, BYTE bg,
                     int clip_l, int clip_t, int clip_r, int clip_b )
{
    WORD    i;
    WORD    phase = 0;
    int     dx;
    int     dy;

    if( m8_hw_off || count < 2 || style > 4 ) {
        return;
    }
    if( style == 0 ) {
        ++m8_stats[M8_STAT_LINE_HW];
        m8_line_solid( pts, count, color, mix, clip_l, clip_t, clip_r, clip_b, 0 );
        return;
    }
    m8_wait_fifo_empty();
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    M8_SET( M8_SH_RD_MASK, 0x00FF );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL );
    m8_scissors( clip_l, clip_t, clip_r, clip_b );
    if( style == 0 ) {
        m8_put( M8_SH_DP_CONFIG, M8_DP_8514 );
        m8_put( M8_SH_FRGD_MIX, M8_MIX_SRC_FRGD | mix );
        M8_SET( M8_SH_FRGD_COLOR, color );
    } else {
        m8_put( M8_SH_DP_CONFIG, M8_DP_MONO_PATT );
        M8_SET( M8_SH_FRGD_COLOR, color );
        if( opaque ) {
            M8_SET( M8_SH_BKGD_COLOR, bg );
        }
        /* The ALU registers are the mixes' function half: the data path. */
        m8_sh_ok[M8_SH_FRGD_MIX] = 0;
        m8_sh_ok[M8_SH_BKGD_MIX] = 0;
        m8_room_for( 7 );
        outpw( M8_ALU_FG_FN, mix );
        outpw( M8_ALU_BG_FN, opaque ? mix : M8_MIX_LEAVE );
        outpw( M8_PATT_LENGTH, 31 );
        outpw( M8_PATT_DATA_INDEX, 0x10 );
        outpw( M8_PATT_DATA, m8_dash[style - 1][0] );
        outpw( M8_PATT_DATA, m8_dash[style - 1][1] );
        outpw( M8_PATT_INDEX, 0 );
        m8_room -= 7;
    }
    /* Not cached: a CMD write sets LINEDRAW_OPT's line bits from its own. The points and phases
     * are queued between bursts, as m8_line_solid; a failed send has reset the engine part way
     * and the line is not redrawn. */
    M8_Q( M8_LINEDRAW_OPT, M8_LINEDRAW_LAST_OFF );
    M8_Q( M8_LINEDRAW_INDEX, 0 );
    for( i = 0; i < count; ++i ) {
        if( m8_qn > 2 * (M8_Q_MAX - 3) && !m8_q_send() ) {
            return;
        }
        if( style != 0 && i > 0 ) {
            M8_Q( M8_PATT_INDEX, phase );
        }
        M8_Q( M8_LINEDRAW, pts[i].xcoord );
        M8_Q( M8_LINEDRAW, pts[i].ycoord );
        if( style != 0 && i > 0 ) {
            dx = pts[i].xcoord - pts[i - 1].xcoord;
            dy = pts[i].ycoord - pts[i - 1].ycoord;
            if( dx < 0 ) {
                dx = -dx;
            }
            if( dy < 0 ) {
                dy = -dy;
            }
            phase = (phase + (dx > dy ? dx : dy)) & 31;
        }
    }
    if( !m8_q_send() ) {
        return;
    }
    /* The engine keeps this set-up for the next line of the same style. */
    m8_dp_sent( M8_DP_DASH( style, mix, opaque ), clip_l == M8_EXT_SCISSOR_MIN &&
                clip_t == M8_EXT_SCISSOR_MIN && clip_r == M8_EXT_SCISSOR_MAX &&
                clip_b == M8_EXT_SCISSOR_MAX );
    /* No idle wait: nothing after a line reads its pixels before the next
     * routine's own wait, and commands run in FIFO order. */
    ++m8_stats[M8_STAT_LINE_HW];
}

/* Write 1-bit data into one bit-plane of video memory (the string cache): the
 * mono expansion with WRT_MASK limited to that plane, 1 bits as FFh and 0 bits
 * as 00h, so only the plane's bit changes. */
void m8_hw_mono_plane( int x, int y, WORD width_bytes, WORD height, const BYTE FAR *bits,
                       int plane )
{
    if( m8_hw_off ) {
        return;
    }
    m8_mono( x, y, width_bytes, height, bits, width_bytes,
             M8_MIX_SRC_FRGD | M8_MIX_REPLACE, 0xFF,
             M8_MIX_SRC_BKGD | M8_MIX_REPLACE, 0x00,
             x, y, x + width_bytes * 8 - 1, y + height - 1, 1 << plane );
}

/* Draw 1-bit data from a bit-plane of video memory: the plane-select blit
 * (M8TIME test A on the card, 51 us a glyph). PIX_CNTL lets the plane that
 * RD_MASK selects pick the foreground or background mix; RD_MASK is the plane's
 * bit rotated left by one (plane 5 -> 40h, measured). */
void m8_hw_plane_blit( int sx, int sy, int dx, int dy, int w, int h, int plane,
                       BYTE fg, BYTE bg, int transparent )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    m8_wait_fifo_empty();
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    m8_put( M8_SH_DP_CONFIG, M8_DP_8514 );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL | 0x00C0 );
    M8_SET( M8_SH_RD_MASK, (1 << ((plane + 1) & 7)) & 0xFF );
    m8_put( M8_SH_FRGD_MIX, M8_MIX_SRC_FRGD | M8_MIX_REPLACE );
    M8_SET( M8_SH_FRGD_COLOR, fg );
    if( transparent ) {
        m8_put( M8_SH_BKGD_MIX, M8_MIX_LEAVE );
    } else {
        M8_SET( M8_SH_BKGD_COLOR, bg );
        m8_put( M8_SH_BKGD_MIX, M8_MIX_SRC_BKGD | M8_MIX_REPLACE );
    }
    m8_room_for( 7 );
    outpw( M8_CUR_X, sx );
    outpw( M8_CUR_Y, sy );
    outpw( M8_DESTX_DIASTP, dx );
    outpw( M8_DESTY_AXSTP, dy );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_PLANE_BLIT );
    ++m8_stats[M8_STAT_TEXT_HW];
}

/* Off-screen to screen, leaving the screen where the source is `key`: the
 * Graphics Ultra's source compare (92EEh bits 3-5; EAEEh the colour) sends a
 * pixel it holds true for through the background mix, here leave. 28h is
 * "source equal to the colour" (fork model 8283ed2bc, matched to the card).
 * The writes and their order are TEST.COM's extended blit (tools/m8seq/
 * M8SCMP.ASM). An engine reset does not clear 92EEh: it goes back to 0 before
 * anything else draws. */
void m8_hw_copy_keyed( int sx, int sy, int dx, int dy, int w, int h, BYTE key )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    m8_wait_fifo_empty();
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    M8_SET( M8_SH_RD_MASK, 0x00FF );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_DP_CONFIG, M8_DP_VRAM_BLIT );
    /* The ALU registers are the mixes' function half: the data path. */
    m8_sh_ok[M8_SH_FRGD_MIX] = 0;
    m8_sh_ok[M8_SH_BKGD_MIX] = 0;
    m8_room_for( 15 );
    outpw( M8_ALU_FG_FN, M8_MIX_REPLACE );
    outpw( M8_ALU_BG_FN, M8_MIX_LEAVE );
    outpw( M8_SRC_CMP_COLOR, key );
    outpw( M8_SRC_CMP_FN, 0x0028 );
    outpw( M8_SRC_Y_DIR, 1 );
    outpw( M8_CUR_X, dx );
    outpw( M8_CUR_Y, dy );
    outpw( M8_DEST_X_START, dx );
    outpw( M8_DEST_X_END, dx + w );
    outpw( M8_DESTX_DIASTP, sx );
    outpw( M8_DESTY_AXSTP, sy );
    outpw( M8_SRC_X_START, sx );
    outpw( M8_SRC_X_END, sx + w );
    /* 92EEh is an extended register: its 0 queues behind the blit. */
    M8_OUT_MM( M8_DEST_Y_END, dy + h );
    outpw( M8_SRC_CMP_FN, 0 );
    m8_room -= 15;
}

/* A cursor move in one run of writes: the old area back from its save, the
 * new area saved, the cursor drawn through the colour key. The general path
 * reaches the same state through three set-ups and the register cache, and
 * on this bus that CPU work costs more than the writes. The state is written
 * whole (the last drawing call may have left anything), and the cache is
 * forgotten after. ox, oy: the old area; nx, ny: the new; svx, svy: the save
 * area; mx, my: the cursor's image, w x h as both areas. */
void m8_hw_cursor_move( int ox, int oy, int nx, int ny, int w, int h, int svx, int svy,
                        int mx, int my, BYTE key )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    m8_wait_fifo_empty();
    m8_room_for( 9 );
    outpw( M8_WRT_MASK, 0x00FF );
    outpw( M8_RD_MASK, 0x00FF );
    outpw( M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_MIN );
    outpw( M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_MIN );
    outpw( M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_MAX );
    outpw( M8_EXT_SCISSOR_B, M8_EXT_SCISSOR_MAX );
    outpw( M8_DP_CONFIG, M8_DP_8514 );
    outpw( M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL );
    outpw( M8_FRGD_MIX, M8_MIX_SRC_VRAM | M8_MIX_REPLACE );
    m8_room -= 9;
    m8_room_for( 7 );
    outpw( M8_CUR_X, svx );
    outpw( M8_CUR_Y, svy );
    outpw( M8_DESTX_DIASTP, ox );
    outpw( M8_DESTY_AXSTP, oy );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_BLIT | M8_CMD_INC_X | M8_CMD_INC_Y );
    m8_room -= 7;
    m8_room_for( 7 );
    outpw( M8_CUR_X, nx );
    outpw( M8_CUR_Y, ny );
    outpw( M8_DESTX_DIASTP, svx );
    outpw( M8_DESTY_AXSTP, svy );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_BLIT | M8_CMD_INC_X | M8_CMD_INC_Y );
    m8_room -= 7;
    /* As m8_hw_copy_keyed: the extended set-up waits for an empty FIFO. */
    m8_wait_fifo_empty();
    outpw( M8_DP_CONFIG, M8_DP_VRAM_BLIT );
    m8_room_for( 15 );
    outpw( M8_ALU_FG_FN, M8_MIX_REPLACE );
    outpw( M8_ALU_BG_FN, M8_MIX_LEAVE );
    outpw( M8_SRC_CMP_COLOR, key );
    outpw( M8_SRC_CMP_FN, 0x0028 );
    outpw( M8_SRC_Y_DIR, 1 );
    outpw( M8_CUR_X, nx );
    outpw( M8_CUR_Y, ny );
    outpw( M8_DEST_X_START, nx );
    outpw( M8_DEST_X_END, nx + w );
    outpw( M8_DESTX_DIASTP, mx );
    outpw( M8_DESTY_AXSTP, my );
    outpw( M8_SRC_X_START, mx );
    outpw( M8_SRC_X_END, mx + w );
    M8_OUT_MM( M8_DEST_Y_END, ny + h );
    outpw( M8_SRC_CMP_FN, 0 );
    m8_room -= 15;
    m8_stats[M8_STAT_COPY_HW] += 2;
    m8_sh_clear();
}

/* As m8_hw_plane_blit, transparent, with any foreground mix: where the plane
 * holds 1, fg through fg_mix; where 0, the screen is left. */
void m8_hw_plane_mix( int sx, int sy, int dx, int dy, int w, int h, int plane,
                      BYTE fg, WORD fg_mix )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    m8_wait_fifo_empty();
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    m8_put( M8_SH_DP_CONFIG, M8_DP_8514 );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL | 0x00C0 );
    M8_SET( M8_SH_RD_MASK, (1 << ((plane + 1) & 7)) & 0xFF );
    m8_put( M8_SH_FRGD_MIX, fg_mix );
    M8_SET( M8_SH_FRGD_COLOR, fg );
    m8_put( M8_SH_BKGD_MIX, M8_MIX_LEAVE );
    m8_room_for( 7 );
    outpw( M8_CUR_X, sx );
    outpw( M8_CUR_Y, sy );
    outpw( M8_DESTX_DIASTP, dx );
    outpw( M8_DESTY_AXSTP, dy );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_PLANE_BLIT );
    m8_hw_wait_idle();
}

/* As m8_hw_plane_blit with any two mixes (full mix-register values): where
 * the plane holds 1, fg through fg_mix; where 0, bg through bg_mix. */
void m8_hw_plane_mixes( int sx, int sy, int dx, int dy, int w, int h, int plane,
                        WORD fg_mix, BYTE fg, WORD bg_mix, BYTE bg )
{
    if( m8_hw_off || w <= 0 || h <= 0 ) {
        return;
    }
    m8_wait_fifo_empty();
    M8_SET( M8_SH_WRT_MASK, 0x00FF );
    m8_put( M8_SH_DP_CONFIG, M8_DP_8514 );
    m8_scissors( M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MIN, M8_EXT_SCISSOR_MAX, M8_EXT_SCISSOR_MAX );
    m8_put( M8_SH_PIX_CNTL, M8_MF_PIX_CNTL | 0x00C0 );
    M8_SET( M8_SH_RD_MASK, (1 << ((plane + 1) & 7)) & 0xFF );
    m8_put( M8_SH_FRGD_MIX, fg_mix );
    M8_SET( M8_SH_FRGD_COLOR, fg );
    m8_put( M8_SH_BKGD_MIX, bg_mix );
    M8_SET( M8_SH_BKGD_COLOR, bg );
    m8_room_for( 7 );
    outpw( M8_CUR_X, sx );
    outpw( M8_CUR_Y, sy );
    outpw( M8_DESTX_DIASTP, dx );
    outpw( M8_DESTY_AXSTP, dy );
    M8_OUT_SIZE( w, h );
    outpw( M8_CMD, M8_CMD_PLANE_BLIT );
    m8_room -= 7;
    ++m8_stats[M8_STAT_TEXT_HW];
}

/* A value the tap logs between operations, so a capture splits per GDI call. */
void m8_hw_marker( WORD value )
{
    outpw( M8_SCRATCH_PAD_1, value );
}
