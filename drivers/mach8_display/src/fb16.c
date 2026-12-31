/* 16 bpp on an 8 bpp card (docs/mach8_directdraw_plan.md, "16 bpp").
 *
 * Copyright (c) 2026 the win95-intel-inboard-386pc project. GPL-3.0-or-later.
 *
 * The Mach8 shows 256 colours. In this mode GDI sees a 640x480 or 800x600 5-6-5 frame
 * buffer in RAM, drawn by the DIB Engine as any frame buffer; the screen
 * device lacks NOT_FRAMEBUFFER and is not m8_hot.screen, so every entry in
 * screen.c, blt.asm and pixel.asm passes it to the DIB Engine as it would a
 * memory bitmap. The DIB Engine brackets each drawing call with the access
 * callbacks; what they name goes to the card when the outermost call ends,
 * each pixel dithered (4x4 ordered) into a fixed palette. Only a byte per
 * pixel crosses the bus, as at 8 bpp, so the rectangles are kept tight:
 * Output, BitBlt and Pixel narrow them to what the call can change (the DIB
 * Engine names a line's clip rectangle, and a copy's source).
 *
 * The pointer is screen.c's, drawn on the card as at 8 bpp: the frame buffer
 * never holds it, and a send lifts it where they overlap.
 */

#include "m8ddi.h"
#include <string.h>
#include <dos.h>
#include <conio.h>
#include "m8.h"

/* Every 386 helper here saves the full ESI/EDI it uses: Watcom only tracks their low
 * halves, and Win95's 16-bit USER and GDI keep 32-bit values in them across our calls.
 *
 * n bytes from sel:off (a 32-bit offset: the frame buffer's selector spans
 * the whole block, as the DIB Engine also requires) to dst. */
static void m8_copy32( WORD sel, DWORD off, BYTE FAR *dst, WORD n );
#pragma aux m8_copy32 =     ".386"     "push ds"     "push esi"     "push edi"     "mov ds, dx"     "shl ecx, 16"     "mov cx, bx"     "mov esi, ecx"     "movzx ecx, ax"     "movzx edi, di"     "cld"     "db 67h, 0F3h, 0A4h"     "pop edi"     "pop esi"     "pop ds"     parm [dx] [cx bx] [es di] [ax] modify [cx si di];

/* 1 if the n words (n > 0) at sel:off all equal v: repe scasw, 32-bit address. */
static int m8_fb16_same( WORD sel, DWORD off, WORD n, WORD v );
#pragma aux m8_fb16_same = ".386" "push es" "push edi" "mov es, dx" "shl ecx, 16" "mov cx, bx" "mov edi, ecx" "movzx ecx, si" "cld" "db 67h, 0F3h, 0AFh" "setz al" "mov ah, 0" "pop edi" "pop es" parm [dx] [cx bx] [si] [ax] value [ax] modify [cx di];

#define M8_FB16_MAXW    800         /* the largest 16 bpp mode */
#define M8_FB16_MAXH    600
#define M8_FB16_PITCH   ((DWORD)m8_scr_x * 2)

/* Row y's byte offset in the frame buffer by one MUL, as dd16.c's m8dd_mul: the
 * compiler's 32-bit multiply is a call into _TEXT, which the cold segment cannot
 * make near, and a call on every row of a send. y < 600 and the pitch <= 1600. */
static DWORD m8_fb16_mul( WORD a, WORD b );
#pragma aux m8_fb16_mul = "mul dx" parm [ax] [dx] value [dx ax];
#define M8_FB16_ROWOFF( y ) m8_fb16_mul( (WORD)(y), (WORD)(m8_scr_x * 2) )

int                     m8_fb16;        /* this session's screen is 16 bpp */
RGBQUAD                 m8_fb16_pal[256];

static HGLOBAL          m8_fb16_mem;
static WORD             m8_fb16_sel;    /* the buffer the card shows */
static WORD             m8_fb16_msel;   /* GDI's: the frame buffer */
static HGLOBAL          m8_fb16_bmem;   /* DirectDraw's back buffer, while it has one */
static WORD             m8_fb16_bsel;
static LPDIBENGINE      m8_fb16_dev;
static int              m8_fb16_depth;  /* access calls open */

/* What the card shows, as fingerprints of the frame buffer: one per
 * M8_FB16_SEG_W pixels of each row, taken when that piece was last sent, 0
 * where the card may differ (a fill or copy it drew itself, or nothing sent
 * yet). A send skips the pieces whose fingerprint has not changed: hashing a
 * pixel costs the CPU a few cycles, sending it 3.8 us of bus. */
#define M8_FB16_SEG_W   32
#define M8_FB16_HASH_MIN 1024       /* pixels: smaller sends skip the fingerprints */
static HGLOBAL          m8_fb16_hmem;
static DWORD FAR        *m8_fb16_hash;  /* rows x m8_fb16_nseg */
static int              m8_fb16_nseg;

/* Fine dither: when the screen has been still for a while, m8_fb16_refine sends
 * the pieces whose fingerprint matches RAM again, dithered by the R2 sequence
 * (aperiodic, as m8d3d.c's patches) instead of the 4x4 Bayer matrix: a high
 * colour picture without the cross-hatch. 1 = the card shows the piece that way.
 * A send or fill over a piece clears it. A copy moves fine pieces' dither with
 * them: still noise to the eye, but not what FB16CHK expects there until the next
 * send. Forgotten pieces are never refined: they also mark where Direct3D drew on
 * the card, which a send from RAM would overwrite. */
static HGLOBAL          m8_fb16_fmem;
static BYTE FAR         *m8_fb16_fine;  /* rows x m8_fb16_nseg */
/* BIOS tick of the last call that drew, on the screen or off it, or moved the pointer: a refine
 * takes the bus, and a program drawing into memory bitmaps leaves the screen still. */
DWORD                   m8_fb16_drawn;
#define M8_FB16_TICKS   (*(volatile DWORD FAR *)MK_FP( 0x40, 0x6C ))
#define M8_FB16_STILL   8               /* ticks (55 ms) without drawing before refining */
#define M8_FB16_FINE_PX 6144L           /* pixels sent a refine call: ~25 ms of bus */

/* M8FINE sleeps on an event once a pass finds nothing to do, and M8FINE.VXD sets it when the
 * driver next draws: asking on a timer would cost the bus while the screen is still. The VxD
 * stays loaded once M8FINE has loaded it, so the address found here stays good. */
static DWORD            m8_fine_vxd;
static BYTE             m8_fine_armed;
static BYTE             m8_fine_work;   /* a piece lost its fine dither since the pass ended */
static const char       m8_fine_name[8] = { 'M', '8', 'F', 'I', 'N', 'E', ' ', ' ' };
static DWORD m8_fine_find( unsigned ax, unsigned bx, const char FAR *name );
#pragma aux m8_fine_find = "int 2Fh" "mov ax, di" "mov dx, es" parm [ax] [bx] [es di] value [dx ax];
static void m8_fine_ring( void );
#pragma aux m8_fine_ring = "call dword ptr m8_fine_vxd" modify [ax bx cx dx si di es];

/* Every call that draws, except the pointer's (it may run at interrupt time, and moves no
 * pixel a refine would resend). M8FINE is woken only once a piece has lost its fine dither,
 * at the next call on the screen: memory drawing and screen reads leave it nothing to do. */
void m8_fb16_active( int screen )
{
    m8_fb16_drawn = M8_FB16_TICKS;
    if( screen && m8_fine_armed && m8_fine_work ) {
        m8_fine_armed = 0;
        m8_fine_ring();
    }
}

/* The background store. In 16 bpp mode GDI draws in RAM, so video memory off
 * the screen holds only the pointer's corner (x >= 992, m8.h). At 800x600 the
 * rest keeps a copy of what the card shows, piece by piece, with each piece's
 * fingerprint: a send of a piece whose new fingerprint is the stored one is an
 * engine copy from there, not 32 bytes a row over the bus, so a desktop
 * background shown again costs no bus. It holds what the card showed, so a
 * fine piece comes back fine. A piece keeps its first content, then any
 * content it shows twice in a row (m8_fb16_bgc), so the background replaces a
 * window that covered it when the store was filled. Emptied when something
 * else may draw there: DirectDraw's lent rows, a DOS session, a mode set.
 * Rows below M8_FB16_BG_SPLIT go under the screen at the same x; the rest
 * right of it, M8_FB16_BG_CW pieces wide (up to x 992), column after column. */
#define M8_FB16_BG_N      ((WORD)M8_FB16_MAXH * (M8_FB16_MAXW / M8_FB16_SEG_W))
#define M8_FB16_BG_FINE   0x80000000UL
#define M8_FB16_BG_SPLIT  (M8_PITCH - M8_FB16_MAXH)
#define M8_FB16_BG_CW     6
static HGLOBAL          m8_fb16_bgmem;
static HGLOBAL          m8_fb16_bgcmem;
static DWORD FAR        *m8_fb16_bgh;   /* fingerprint | M8_FB16_BG_FINE if fine; 0 empty */
static WORD FAR         *m8_fb16_bgc;   /* low half of the last content not kept */
static int              m8_fb16_bg_lent;
/* [display] bgpaint=1: the desktop colour M8_BG_MAGIC is painted over (m8_bg_paint). The desktop
 * colour must be RGB(255, 0, 255): the DIB Engine fills with a 4x4 dither any colour it cannot
 * hold exactly, which leaves few or no pixels in the magic value; full and empty channels it
 * always holds exactly. */
#define M8_BG_MAGIC     0xF81F
static int              m8_bg_on;
static int              m8_bg_skip;     /* set while DirectDraw's own sends pass through */
void __far m8_bg_paint( int l, int t, int r, int b );

#pragma pack( push, 1 )
typedef struct {
    WORD    fbsel;
    DWORD   fboff;
    WORD    htsel;
    WORD    htoff;
    WORD    count;
    short   first;
    short   last;
} M8_FB16_RD;
#pragma pack( pop )

static M8_FB16_RD       m8_fb16_rd;

extern void M8_FB16_ROWDIFF( WORD rd );
#pragma aux M8_FB16_ROWDIFF "*" parm [bx] modify [];

static HGLOBAL __far m8_fb16_pageable( WORD flags, DWORD size );

/* What the open calls touched: a few rectangles, so a copy's source and
 * destination are not sent as the box around both. */
#define M8_FB16_DIRTY   4
typedef struct {
    int l;
    int t;
    int r;
    int b;
} M8_FB16_RECT;
static M8_FB16_RECT     m8_fb16_dirty[M8_FB16_DIRTY];
static int              m8_fb16_ndirty;

/* While set, what a call draws lies inside m8_fb16_lim (empty: it only
 * reads): the DIB Engine names the clip rectangle for a line. */
static int              m8_fb16_lim_on;
static M8_FB16_RECT     m8_fb16_lim;

/* The palette: a cube of 5 red x 9 green x 5 blue levels and a grey ramp.
 * Each channel has 0, 128, 192 and 255, so the Windows system colours are
 * entries and draw flat; only colours between levels are dithered. Green has
 * most levels, as the eye sees it best.
 *
 * Index i and 255 - i are inverse colours, black 00h and white FFh, as the
 * pointer code in screen.c assumes: it draws white as FFh and inverts with
 * XOR FFh. Cube entry c (red * 45 + green * 5 + blue) and 224 - c are
 * inverse, so the cube sits at c + 15 below its middle grey and c + 16 above
 * it; the middle grey takes 7Fh and 80h both. */
#define M8_FB16_RL      5
#define M8_FB16_GL      9
#define M8_FB16_BL      5
#define M8_FB16_NCUBE   (M8_FB16_RL * M8_FB16_GL * M8_FB16_BL)
#define M8_FB16_MID     (M8_FB16_NCUBE / 2)
static const BYTE m8_fb16_rb_lv[M8_FB16_RL] = { 0, 64, 128, 192, 255 };
static const BYTE m8_fb16_g_lv[M8_FB16_GL] = { 0, 32, 64, 96, 128, 160, 192, 224, 255 };
static BYTE             m8_fb16_cube[M8_FB16_NCUBE];   /* cube entry -> index */

/* Greys about every 8 steps: between cube levels a grey would dither with
 * unequal red, green and blue, which shows as coloured dots. Below the
 * middle they are 8 .. 120 at indices 1 .. 14, above it their inverses at
 * 255 - those. */
#define M8_FB16_YLOW    14
#define M8_FB16_YL      (2 * M8_FB16_YLOW + 5)
static const BYTE m8_fb16_y_low[M8_FB16_YLOW] = {
    8, 16, 24, 32, 40, 48, 56, 72, 80, 88, 96, 104, 112, 120
};
static BYTE             m8_fb16_y_lv[M8_FB16_YL];
static BYTE             m8_fb16_y_ix[M8_FB16_YL];

/* Cube entry parts per dither threshold: red * 45 + green * 5 + blue; and
 * the index of a grey by its green. */
static BYTE             m8_fb16_r[16][32];
static BYTE             m8_fb16_g[16][64];
static BYTE             m8_fb16_b[16][32];
static BYTE             m8_fb16_y[16][64];
static BYTE             m8_fb16_band[4096];

/* Counters for ExtEscape( M8_ESC_FB16STAT ): access calls, sends, pixels
 * sent, and a fourth. The fifth is not a counter: M8DD32 sets it while page 1
 * is shown, and GDI draws on page 0, so the first drawing call shows page 0. */
DWORD                   m8_fb16_stat[5];

static const BYTE m8_fb16_bayer[4][4] = {
    {  0,  8,  2, 10 },
    { 12,  4, 14,  6 },
    {  3, 11,  1,  9 },
    { 15,  7, 13,  5 }
};

/* Cold code (the tables, the allocation, FB16CHK) lives in dd16.c's segment: the
 * compact model's one code segment is full. What is called across the two is far:
 * m8_fb16_alloc, m8_fb16_pageable, m8_fb16_check, m8_fb16_row_fine and FB16CHK's
 * three helpers. Code in it must not use 32-bit multiply or divide: the
 * compiler's helpers for them sit in _TEXT. */
#pragma code_seg ( "M8DD_TEXT", "CODE" )
/* The level that channel value v of `bits` bits stores exactly, or -1. The
 * DIB Engine stores an 8-bit value c as c * max / 255 rounded down (colours
 * GDI realizes) or as c's top bits (DIBs it converts). Only those codes
 * match, so a gradient is not flattened around each level. */
static int m8_fb16_exact( int v, int bits, const BYTE *lv, int n )
{
    int max = (1 << bits) - 1;
    int i;

    for( i = 0; i < n; ++i ) {
        if( v == lv[i] * max / 255 || v == lv[i] >> (8 - bits) ) {
            return( i );
        }
    }
    return( -1 );
}

/* As m8_fb16_exact; icons reach the frame buffer with 5-bit green, doubled,
 * so an even green is also tried as that. */
static int m8_fb16_exact_any( int v, int bits, const BYTE *lv, int n )
{
    int i = m8_fb16_exact( v, bits, lv, n );

    if( i < 0 && bits == 6 && (v & 1) == 0 ) {
        i = m8_fb16_exact( v >> 1, 5, lv, n );
    }
    return( i );
}

/* The level for channel value v of `bits` bits, by threshold t. A colour
 * GDI was asked for exactly is taken as is: dithering it would only add
 * dots. */
static BYTE m8_fb16_level( int v, int bits, const BYTE *lv, int n, int t )
{
    int max = (1 << bits) - 1;
    int e = (v * 255 * 2 + max) / (2 * max);
    int i;

    i = m8_fb16_exact_any( v, bits, lv, n );
    if( i >= 0 ) {
        return( (BYTE)i );
    }
    for( i = 0; i < n - 1 && e > lv[i + 1]; ++i ) {
    }
    if( (e - lv[i]) * 32 > (2 * t + 1) * (lv[i + 1] - lv[i]) ) {
        ++i;
    }
    return( (BYTE)i );
}

static void m8_fb16_set( int i, BYTE r, BYTE g, BYTE b )
{
    m8_fb16_pal[i].rgbRed = r;
    m8_fb16_pal[i].rgbGreen = g;
    m8_fb16_pal[i].rgbBlue = b;
    m8_fb16_pal[i].rgbReserved = 0;
}

static void m8_fb16_tables( void )
{
    int t;
    int v;
    int c;
    int i;
    int k;

    for( c = 0; c < M8_FB16_NCUBE; ++c ) {
        m8_fb16_cube[c] = (BYTE)(c < M8_FB16_MID ? c + 15 : c == M8_FB16_MID ? 127 : c + 16);
        m8_fb16_set( m8_fb16_cube[c], m8_fb16_rb_lv[c / (M8_FB16_GL * M8_FB16_BL)],
                     m8_fb16_g_lv[c / M8_FB16_BL % M8_FB16_GL], m8_fb16_rb_lv[c % M8_FB16_BL] );
    }
    m8_fb16_set( 128, 128, 128, 128 );

    /* The ramp in order: cube greys at 0, 64, 128, 192 and 255, the low
     * greys between the first three, their inverses between the last. */
    i = 0;
    for( k = 0; k <= 4; ++k ) {
        m8_fb16_y_lv[i] = m8_fb16_rb_lv[k];
        m8_fb16_y_ix[i++] = (BYTE)(k == 0 ? 0x00 : k == 4 ? 0xFF :
                                   m8_fb16_cube[k * M8_FB16_GL * M8_FB16_BL +
                                                (k * 2) * M8_FB16_BL + k]);
        if( k == 4 ) {
            break;
        }
        for( c = 0; c < M8_FB16_YLOW / 2; ++c ) {
            v = k < 2 ? k * (M8_FB16_YLOW / 2) + c : (3 - k) * (M8_FB16_YLOW / 2) +
                                                     (M8_FB16_YLOW / 2 - 1 - c);
            m8_fb16_y_lv[i] = (BYTE)(k < 2 ? m8_fb16_y_low[v] : 255 - m8_fb16_y_low[v]);
            m8_fb16_y_ix[i++] = (BYTE)(k < 2 ? v + 1 : 254 - v);
        }
    }
    m8_fb16_set( 0x00, 0, 0, 0 );
    m8_fb16_set( 0xFF, 255, 255, 255 );
    for( k = 0; k < M8_FB16_YLOW; ++k ) {
        v = m8_fb16_y_low[k];
        m8_fb16_set( k + 1, (BYTE)v, (BYTE)v, (BYTE)v );
        m8_fb16_set( 254 - k, (BYTE)(255 - v), (BYTE)(255 - v), (BYTE)(255 - v) );
    }

    /* A system grey first: icons store 192 as green 46, which is also the
     * code of a ramp grey near it. */
    for( v = 0; v < 64; ++v ) {
        k = m8_fb16_exact_any( v, 6, m8_fb16_rb_lv, M8_FB16_RL );
        for( t = 0; t < 16; ++t ) {
            m8_fb16_y[t][v] = k >= 0 ?
                m8_fb16_cube[k * M8_FB16_GL * M8_FB16_BL + (k * 2) * M8_FB16_BL + k] :
                m8_fb16_y_ix[m8_fb16_level( v, 6, m8_fb16_y_lv, M8_FB16_YL, t )];
        }
    }
    for( t = 0; t < 16; ++t ) {
        for( v = 0; v < 32; ++v ) {
            m8_fb16_r[t][v] = (BYTE)(m8_fb16_level( v, 5, m8_fb16_rb_lv, M8_FB16_RL, t ) *
                                     M8_FB16_GL * M8_FB16_BL);
            m8_fb16_b[t][v] = m8_fb16_level( v, 5, m8_fb16_rb_lv, M8_FB16_BL, t );
        }
        for( v = 0; v < 64; ++v ) {
            m8_fb16_g[t][v] = (BYTE)(m8_fb16_level( v, 6, m8_fb16_g_lv, M8_FB16_GL, t ) *
                                     M8_FB16_BL);
        }
    }
}
#pragma code_seg ( "_TEXT", "CODE" )

static WORD m8_fb16_src[M8_FB16_MAXW];

/* DirectDraw's overlay (m8.h M8_OV, dd16.c). Whatever reaches the card
 * inside its destination goes through m8_fb16_row: a one-colour fill or a
 * card copy there would cover it. */
static int m8_ov_hits( int l, int t, int r, int b )
{
    return( m8_ov.on && l < m8_ov.dr && r > m8_ov.dl && t < m8_ov.db && b > m8_ov.dt );
}

/* fb16cv.asm's row tables: per phase (x & 3), near pointers to that dither
 * threshold's red, green, blue and grey parts; the cube; pattern scratch. */
typedef struct {
    WORD    r[4];
    WORD    g[4];
    WORD    b[4];
    WORD    y[4];
    WORD    cube;
    BYTE    pat[8];
} M8_FB16_CV;

static M8_FB16_CV       m8_fb16_cv;
static int              m8_fb16_cv_row = -1;    /* the y & 3 m8_fb16_cv is for */

extern void M8_FB16_CONV( WORD src, BYTE FAR *dst, WORD n, WORD cv, WORD phase );
#pragma aux M8_FB16_CONV "*" parm [si] [es di] [cx] [bx] [dx] modify [ax bx cx dx si di es];

/* Row y, columns l .. r - 1, dithered into dst. A grey stores red = blue =
 * green / 2 (5-bit red and blue, 6-bit green) and takes the grey ramp. */
/* The first n words of m8_fb16_src, as row y from column l, dithered. */
static void m8_fb16_conv( BYTE FAR *dst, int y, int l, int n )
{
    const BYTE  *th;
    int         k;

    if( m8_fb16_cv_row != (y & 3) ) {
        th = m8_fb16_bayer[y & 3];
        for( k = 0; k < 4; ++k ) {
            m8_fb16_cv.r[k] = FP_OFF( m8_fb16_r[th[k]] );
            m8_fb16_cv.g[k] = FP_OFF( m8_fb16_g[th[k]] );
            m8_fb16_cv.b[k] = FP_OFF( m8_fb16_b[th[k]] );
            m8_fb16_cv.y[k] = FP_OFF( m8_fb16_y[th[k]] );
        }
        m8_fb16_cv.cube = FP_OFF( m8_fb16_cube );
        m8_fb16_cv_row = y & 3;
    }
    M8_FB16_CONV( FP_OFF( m8_fb16_src ), dst, (WORD)n, FP_OFF( &m8_fb16_cv ), l & 3 );
}

static void m8_fb16_row( BYTE FAR *dst, int y, int l, int r )
{
    if( r <= l ) {
        return;
    }
    m8_copy32( m8_fb16_sel, M8_FB16_ROWOFF( y ) + (DWORD)l * 2, (BYTE FAR *)m8_fb16_src,
               (WORD)((r - l) * 2) );
    if( m8_ov.on ) {
        m8_ov_merge( (WORD FAR *)m8_fb16_src, y, l, r );
    }
    m8_fb16_conv( dst, y, l, r - l );
}


/* The pieces under l, t .. r, b no longer known to match the card. */
static void m8_fb16_forget( int l, int t, int r, int b )
{
    int y;
    int s;
    int s0;
    int s1;

    if( m8_fb16_hash == NULL ) {
        return;
    }
    if( l < 0 ) l = 0;
    if( t < 0 ) t = 0;
    if( r > m8_scr_x ) r = m8_scr_x;
    if( b > m8_scr_y ) b = m8_scr_y;
    if( r <= l || b <= t ) {
        return;
    }
    s0 = l / M8_FB16_SEG_W;
    s1 = (r - 1) / M8_FB16_SEG_W;
    for( y = t; y < b; ++y ) {
        for( s = s0; s <= s1; ++s ) {
            m8_fb16_hash[(long)y * m8_fb16_nseg + s] = 0;
            if( m8_fb16_fine != NULL ) {
                m8_fb16_fine[(long)y * m8_fb16_nseg + s] = 0;   /* no work: never refined */
            }
        }
    }
}

/* Nonzero if any piece of l, t .. r, b holds the fine dither: those pixels are
 * right only where they stand, so the card must not copy them elsewhere. */
static int m8_fb16_any_fine( int l, int t, int r, int b )
{
    BYTE FAR    *f;
    int         y;
    int         s0;
    int         n;

    if( m8_fb16_fine == NULL || r <= l || b <= t ) {
        return( 0 );
    }
    s0 = l / M8_FB16_SEG_W;
    n = (r - 1) / M8_FB16_SEG_W - s0 + 1;
    for( y = t; y < b; ++y ) {
        f = m8_fb16_fine + (long)y * m8_fb16_nseg + s0;
        if( _fmemchr( f, 1, n ) != NULL ) {
            return( 1 );
        }
    }
    return( 0 );
}

/* Nonzero if l, t .. r, b cuts through a fine piece at its left or right
 * edge: drawing it would clear the piece's mark while the rest of the piece
 * still shows the fine dither, so the drawing must go out as whole pieces. */
static int m8_fb16_edge_fine( int l, int t, int r, int b )
{
    BYTE FAR    *f;
    int         y;
    int         sl;
    int         sr;
    int         cutl;
    int         cutr;

    if( l < 0 ) l = 0;
    if( t < 0 ) t = 0;
    if( r > m8_scr_x ) r = m8_scr_x;
    if( b > m8_scr_y ) b = m8_scr_y;
    sl = l / M8_FB16_SEG_W;
    sr = (r - 1) / M8_FB16_SEG_W;
    cutl = l % M8_FB16_SEG_W != 0;
    cutr = r % M8_FB16_SEG_W != 0 && r < m8_scr_x;
    if( m8_fb16_fine == NULL || r <= l || b <= t || (!cutl && !cutr) ) {
        return( 0 );
    }
    for( y = t; y < b; ++y ) {
        f = m8_fb16_fine + (long)y * m8_fb16_nseg;
        if( (cutl && f[sl]) || (cutr && f[sr]) ) {
            return( 1 );
        }
    }
    return( 0 );
}

/* The fingerprint of a piece whose pixels are all c: M8_FB16_ROWDIFF's hash
 * of 16 dwords of c | c << 16. */
static DWORD m8_fb16_hash_colour( WORD c )
{
    DWORD   d = c | ((DWORD)c << 16);
    DWORD   h = 0x811C9DC5UL;
    int     i;

    for( i = 0; i < M8_FB16_SEG_W / 2; ++i ) {
        h += d;
        h += h << 10;
        h ^= h >> 6;
    }
    return( h != 0 ? h : 1 );
}

/* A one-colour fill the card now shows exactly: the pieces it covers whole
 * take c's fingerprint, so a later send of the same pixels skips them; the
 * pieces it covers in part are forgotten. */
static void m8_fb16_known( int l, int t, int r, int b, WORD c )
{
    DWORD   h;
    int     y;
    int     s;
    int     f0;
    int     f1;

    if( m8_fb16_hash == NULL ) {
        return;
    }
    f0 = (l + M8_FB16_SEG_W - 1) / M8_FB16_SEG_W;
    f1 = r / M8_FB16_SEG_W;
    if( f1 <= f0 ) {
        m8_fb16_forget( l, t, r, b );
        return;
    }
    m8_fb16_forget( l, t, f0 * M8_FB16_SEG_W, b );
    m8_fb16_forget( f1 * M8_FB16_SEG_W, t, r, b );
    h = m8_fb16_hash_colour( c );
    for( y = t; y < b; ++y ) {
        for( s = f0; s < f1; ++s ) {
            m8_fb16_hash[(long)y * m8_fb16_nseg + s] = h;
            if( m8_fb16_fine != NULL ) {
                m8_fb16_fine[(long)y * m8_fb16_nseg + s] = 0;
                m8_fine_work = 1;
            }
        }
    }
}

/* The background store, in the cold segment (below). */
static int __far m8_fb16_changed( int y, int l, int r, int *cl, int *cr );
static void __far m8_fb16_bg_keep( int l, int t, int r, int b );
static void __far m8_fb16_bg_flush( void );

/* The rectangle to the card, in bands through m8_fb16_band, with the pointer
 * lifted if they overlap. Host transfers carry two pixels a word, so it
 * widens to even columns. */
/* Set while a send is known to be exactly what changed (M8DD32 compared it
 * with the frame buffer): fingerprinting it would find every piece changed. */
static int m8_fb16_whole;

/* A send holds one shared band and one shared fingerprint request, and its source can page: a
 * second send while one waits would overwrite them, with the fingerprints already updated. */
static int      m8_fb16_sending;
static DWORD    m8_fb16_reenter;

static void m8_fb16_entered( void )
{
    if( m8_fb16_sending != 0 ) {
        ++m8_fb16_reenter;
    }
    ++m8_fb16_sending;
}

static void m8_fb16_solid_core( int l, int t, int r, int b, WORD c );

/* In the cold segment: the one-colour box in a group of changed rows, even-edged, to box[] as
 * l, t, r, b, its 5-6-5 colour to *c; 0 if none is worth a fill. */
int __far m8_fb16_box_far( int l, int t, int r, int b, int FAR *box, WORD FAR *c );

/* Smaller groups go as pixels without looking for a box: the scan would cost more than it saves. */
#define M8_FB16_BOX_MIN     2048

static void m8_fb16_part( int x, int y, int w, int h, const BYTE *p, WORD pitch )
{
    if( w > 0 && h > 0 ) {
        m8_hw_write_rect( x, y, w, h, p, pitch );
    }
}

/* A group of rows whose changed span is l .. r, dithered in m8_fb16_band, to the card. The
 * fingerprints already describe these rows, so a one-colour box in them goes as a fill and the
 * rest from the band, never through m8_fb16_send again: it would find nothing changed. Only
 * pixels that changed are looked at, so content redrawn the same stays skipped. */
static void m8_fb16_emit( int l, int y, int r, int n )
{
    int         box[4];
    WORD        c;
    int         w = r - l;
    const BYTE  *p = m8_fb16_band;

    if( (long)w * n < M8_FB16_BOX_MIN || m8_ov_hits( l, y, r, y + n ) ||
        !m8_fb16_box_far( l, y, r, y + n, (int FAR *)box, (WORD FAR *)&c ) ) {
        m8_hw_write_rect( l, y, w, n, p, (WORD)w );
        return;
    }
    m8_fb16_part( l, y, w, box[1] - y, p, (WORD)w );
    m8_fb16_part( l, box[3], w, y + n - box[3], p + (box[3] - y) * w, (WORD)w );
    p += (box[1] - y) * w;
    m8_fb16_part( l, box[1], box[0] - l, box[3] - box[1], p, (WORD)w );
    m8_fb16_part( box[2], box[1], r - box[2], box[3] - box[1], p + (box[2] - l), (WORD)w );
    m8_fb16_solid_core( box[0], box[1], box[2], box[3], c );
}

static void m8_fb16_send( int l, int t, int r, int b );

/* A send that cuts fine pieces, in runs of rows: each run is widened to whole pieces only on
 * the side whose cut piece is fine in those rows, so rows with no fine cut go at their width.
 * Every run's own cuts are then clear, so m8_fb16_send takes it as it is. */
static void m8_fb16_send_rows( int l, int t, int r, int b )
{
    BYTE FAR    *f;
    int         sl = l / M8_FB16_SEG_W;
    int         sr = (r - 1) / M8_FB16_SEG_W;
    int         cutl = l % M8_FB16_SEG_W != 0;
    int         cutr = r % M8_FB16_SEG_W != 0 && r < m8_scr_x;
    int         wl = l - l % M8_FB16_SEG_W;
    int         wr = (sr + 1) * M8_FB16_SEG_W;
    int         y0;
    int         y;
    int         k;
    int         k0;

    if( wr > m8_scr_x ) wr = m8_scr_x;
    for( y0 = t; y0 < b; y0 = y ) {
        k0 = -1;
        for( y = y0; y < b; ++y ) {
            f = m8_fb16_fine + (long)y * m8_fb16_nseg;
            k = (cutl && f[sl] ? 1 : 0) | (cutr && f[sr] ? 2 : 0);
            if( k0 < 0 ) {
                k0 = k;
            } else if( k != k0 ) {
                break;
            }
        }
        m8_fb16_send( k0 & 1 ? wl : l, y0, k0 & 2 ? wr : r, y );
    }
}

static void m8_fb16_send( int l, int t, int r, int b )
{
    int w;
    int n;
    int y;
    int k;
    int whole;

    if( l < 0 ) l = 0;
    if( t < 0 ) t = 0;
    if( r > m8_scr_x ) r = m8_scr_x;
    if( b > m8_scr_y ) b = m8_scr_y;
    if( m8_fb16_edge_fine( l, t, r, b ) ) {
        m8_fb16_send_rows( l, t, r, b );
        return;
    }
    l &= ~1;
    r = (r + 1) & ~1;
    w = r - l;
    if( w <= 0 || b <= t ) {
        return;
    }
    ++m8_fb16_stat[1];
    m8_fb16_entered();
    m8_cur_lift( l, t, r, b );
    /* A small change costs the bus less than fingerprinting its pieces costs
     * the CPU: it is sent whole, and its pieces are forgotten so a later send
     * cannot skip them. */
    whole = m8_fb16_whole || (long)w * (b - t) < M8_FB16_HASH_MIN;
    if( m8_fb16_hash != NULL && whole ) {
        m8_fb16_forget( l, t, r, b );
    }
    if( m8_fb16_hash == NULL || whole ) {
        m8_fb16_stat[2] += (DWORD)w * (b - t);
        n = (int)(sizeof( m8_fb16_band ) / w);
        for( y = t; y < b; y += n ) {
            if( n > b - y ) {
                n = b - y;
            }
            for( k = 0; k < n; ++k ) {
                m8_fb16_row( m8_fb16_band + k * w, y + k, l, r );
            }
            m8_hw_write_rect( l, y, w, n, m8_fb16_band, (WORD)w );
        }
        m8_leave();
        --m8_fb16_sending;
        return;
    }
    /* Rows whose changed span is the same go out together; a row with
     * nothing changed is skipped. */
    {
        int bl = 0;
        int br = 0;
        int by = 0;
        int bn = 0;
        int cl;
        int cr;

        for( y = t; y < b; ++y ) {
            if( !m8_fb16_changed( y, l, r, &cl, &cr ) ) {
                cl = cr = 0;
            } else {
                cl &= ~1;
                cr = (cr + 1) & ~1;
            }
            if( bn > 0 && (cl != bl || cr != br || (bn + 1) * (br - bl) > (int)sizeof( m8_fb16_band )) ) {
                m8_fb16_emit( bl, by, br, bn );
                m8_fb16_stat[2] += (DWORD)(br - bl) * bn;
                bn = 0;
            }
            if( cr <= cl ) {
                continue;
            }
            if( bn == 0 ) {
                bl = cl;
                br = cr;
                by = y;
            }
            m8_fb16_row( m8_fb16_band + bn * (br - bl), y, bl, br );
            ++bn;
        }
        if( bn > 0 ) {
            m8_fb16_emit( bl, by, br, bn );
            m8_fb16_stat[2] += (DWORD)(br - bl) * bn;
        }
    }
    m8_fb16_bg_keep( l, t, r, b );
    m8_leave();
    --m8_fb16_sending;
}

/* Row y, columns l .. r - 1, dithered by the R2 sequence: the threshold of pixel
 * (x, y) is frac(0.7549 x + 0.5698 y) in 16ths, the same tables as the 4x4
 * matrix, so a colour on a palette entry comes out the same either way. */
static void __far m8_fb16_row_fine( BYTE FAR *dst, int y, int l, int r )
{
    WORD    *p = m8_fb16_src;
    WORD    a = (WORD)((WORD)l * 49473u + (WORD)y * 37345u);
    WORD    c;
    WORD    rb;
    WORD    g;
    int     t;
    int     x;

    m8_copy32( m8_fb16_sel, M8_FB16_ROWOFF( y ) + (DWORD)l * 2, (BYTE FAR *)m8_fb16_src,
               (WORD)((r - l) * 2) );
    for( x = l; x < r; ++x, a += 49473u ) {
        c = *p++;
        t = a >> 12;
        rb = c & 31;
        g = (c >> 5) & 63;
        if( (c >> 11) == rb && (g >> 1) == rb ) {
            *dst++ = m8_fb16_y[t][g];
        } else {
            *dst++ = m8_fb16_cube[m8_fb16_r[t][c >> 11] + m8_fb16_g[t][g] + m8_fb16_b[t][rb]];
        }
    }
}

/* Smaller than this, a one-colour rectangle goes as pixels: the scan and the
 * copies would cost more than the bytes. */
#define M8_FB16_SOLID_MIN   64

/* 1 if every pixel of the rectangle is the 5-6-5 colour *c. */
static int m8_fb16_uniform( int l, int t, int r, int b, WORD *c )
{
    DWORD   off = M8_FB16_ROWOFF( t ) + (DWORD)l * 2;
    WORD    v;
    int     y;

    m8_copy32( m8_fb16_sel, off, (BYTE FAR *)&v, 2 );
    for( y = t; y < b; ++y, off += M8_FB16_PITCH ) {
        if( !m8_fb16_same( m8_fb16_sel, off, (WORD)(r - l), v ) ) {
            return( 0 );
        }
    }
    *c = v;
    return( 1 );
}

/* A rectangle of colour c, which RAM need not hold: the dither repeats every
 * 4 pixels both ways, so a 4x4 block crosses the bus and engine copies double
 * it across and then down, each distance a multiple of 4. A colour that
 * dithers to one index is a plain fill. */
/* The card's part of m8_fb16_solid, for a caller that has lifted the pointer and keeps the
 * fingerprints itself. */
static void m8_fb16_solid_core( int l, int t, int r, int b, WORD c )
{
    BYTE    blk[16];
    int     w = r - l;
    int     h = b - t;
    int     bw = w < 4 ? w : 4;
    int     bh = h < 4 ? h : 4;
    int     done;
    int     n;
    int     k;

    for( k = 0; k < 4; ++k ) {
        m8_fb16_src[k] = c;
    }
    for( k = 0; k < bh; ++k ) {
        m8_fb16_conv( (BYTE FAR *)&blk[k * 4], t + k, l, bw );
    }
    for( k = 1; k < bw * bh && blk[(k / bw) * 4 + k % bw] == blk[0]; ++k ) {
    }
    ++m8_fb16_stat[3];
    if( k == bw * bh ) {
        m8_hw_fill( l, t, w, h, blk[0] );
        return;
    }
    /* Host words carry two pixels: an odd-width block goes a pixel at a time. */
    if( bw & 1 ) {
        for( k = 0; k < bw * bh; ++k ) {
            m8_hw_fill( l + k % bw, t + k / bw, 1, 1, blk[(k / bw) * 4 + k % bw] );
        }
    } else {
        m8_hw_write_rect( l, t, bw, bh, (BYTE FAR *)blk, 4 );
    }
    for( done = bw; done < w; done += n ) {
        n = w - done < done ? w - done : done;
        m8_hw_copy( l, t, l + done, t, n, bh );
    }
    for( done = bh; done < h; done += n ) {
        n = h - done < done ? h - done : done;
        m8_hw_copy( l, t, l, t + done, w, n );
    }
}

/* Fine pieces cut by l .. r at its left or right edge, already forgotten, sent whole from RAM:
 * left part fine and part redrawn under one mark, they would no longer match it. */
static void m8_fb16_send_edges( int l, int t, int r, int b )
{
    int el = l - l % M8_FB16_SEG_W;
    int er = (r - 1) - (r - 1) % M8_FB16_SEG_W;

    if( l % M8_FB16_SEG_W != 0 ) {
        m8_fb16_send( el, t, el + M8_FB16_SEG_W, b );
    }
    if( r % M8_FB16_SEG_W != 0 && r < m8_scr_x && (er != el || l % M8_FB16_SEG_W == 0) ) {
        m8_fb16_send( er, t, er + M8_FB16_SEG_W, b );
    }
}

static void m8_fb16_solid( int l, int t, int r, int b, WORD c )
{
    int edge = m8_fb16_edge_fine( l, t, r, b );

    m8_cur_lift( l, t, r, b );
    m8_fb16_solid_core( l, t, r, b, c );
    m8_leave();
    m8_fb16_known( l, t, r, b, c );
    if( edge ) {
        m8_fb16_send_edges( l, t, r, b );
    }
}

static long m8_fb16_area( const M8_FB16_RECT *a )
{
    return( (long)(a->r - a->l) * (a->b - a->t) );
}

static void m8_fb16_union( M8_FB16_RECT *a, const M8_FB16_RECT *n )
{
    if( n->l < a->l ) a->l = n->l;
    if( n->t < a->t ) a->t = n->t;
    if( n->r > a->r ) a->r = n->r;
    if( n->b > a->b ) a->b = n->b;
}

/* Into the list: joined to a rectangle it touches, else added, else joined
 * to the one that grows least. */
static void m8_fb16_add( const M8_FB16_RECT *n )
{
    M8_FB16_RECT    u;
    M8_FB16_RECT    *d;
    long            grow;
    long            best_grow = 0;
    int             best = 0;
    int             k;

    for( k = 0; k < m8_fb16_ndirty; ++k ) {
        d = &m8_fb16_dirty[k];
        if( n->l <= d->r && d->l <= n->r && n->t <= d->b && d->t <= n->b ) {
            m8_fb16_union( d, n );
            return;
        }
    }
    if( m8_fb16_ndirty < M8_FB16_DIRTY ) {
        m8_fb16_dirty[m8_fb16_ndirty++] = *n;
        return;
    }
    for( k = 0; k < M8_FB16_DIRTY; ++k ) {
        u = m8_fb16_dirty[k];
        m8_fb16_union( &u, n );
        grow = m8_fb16_area( &u ) - m8_fb16_area( &m8_fb16_dirty[k] );
        if( k == 0 || grow < best_grow ) {
            best = k;
            best_grow = grow;
        }
    }
    m8_fb16_union( &m8_fb16_dirty[best], n );
}

/* One dirty rectangle to the card, clipped to the screen. */
static void m8_fb16_flush( const M8_FB16_RECT *d )
{
    int     l = d->l < 0 ? 0 : d->l;
    int     t = d->t < 0 ? 0 : d->t;
    int     r = d->r > m8_scr_x ? m8_scr_x : d->r;
    int     b = d->b > m8_scr_y ? m8_scr_y : d->b;
    WORD    c;
    DWORD   pf;

    if( r <= l || b <= t ) {
        return;
    }
    pf = M8_PF_START();
    /* The desktop's fills and its icon labels' boxes start on a magic pixel: one read, not a scan. */
    if( m8_bg_on && !m8_bg_skip ) {
        WORD v;

        m8_copy32( m8_fb16_msel, M8_FB16_ROWOFF( t ) + (DWORD)l * 2, (BYTE FAR *)&v, 2 );
        if( v == M8_BG_MAGIC ) {
            m8_bg_paint( l, t, r, b );
        }
    }
    if( (long)(r - l) * (b - t) >= M8_FB16_SOLID_MIN && !m8_ov_hits( l, t, r, b ) &&
        m8_fb16_uniform( l, t, r, b, &c ) ) {
        m8_fb16_solid( l, t, r, b, c );
    } else {
        m8_fb16_send( l, t, r, b );
    }
    M8_PF_SLOT( 45, pf );       /* what was drawn, put on the card */
}

/* A rectangle DirectDraw changed (M8_ESC_FB16SEND), as GDI's are sent;
 * `solid` 1: DirectDraw filled it with one colour, so it is not scanned;
 * 2: it is exactly what changed, so it is sent whole. */
void m8_fb16_send_rect( int l, int t, int r, int b, int solid )
{
    M8_FB16_RECT    d;

    if( solid == 2 ) {
        m8_fb16_whole = 1;
        m8_fb16_send( l, t, r, b );
        m8_fb16_whole = 0;
        return;
    }

    if( solid ) {
        if( l < 0 ) l = 0;
        if( t < 0 ) t = 0;
        if( r > m8_scr_x ) r = m8_scr_x;
        if( b > m8_scr_y ) b = m8_scr_y;
        if( r > l && b > t && m8_ov_hits( l, t, r, b ) ) {
            m8_fb16_whole = 1;
            m8_fb16_send( l, t, r, b );
            m8_fb16_whole = 0;
        } else if( r > l && b > t ) {
            WORD c;

            m8_copy32( m8_fb16_sel, M8_FB16_ROWOFF( t ) + (DWORD)l * 2, (BYTE FAR *)&c, 2 );
            m8_fb16_solid( l, t, r, b, c );
        }
        return;
    }
    d.l = l;
    d.t = t;
    d.r = r;
    d.b = b;
    m8_bg_skip = 1;
    m8_fb16_flush( &d );
    m8_bg_skip = 0;
}

/* How many of the n words (n > 0) at sel:off equal v before the first that does not. */
static WORD m8_fb16_run( WORD sel, DWORD off, WORD n, WORD v );
#pragma aux m8_fb16_run = ".386" "push es" "push edi" "mov es, dx" "shl ecx, 16" "mov cx, bx" "mov edi, ecx" "movzx ecx, si" "cld" "db 67h, 0F3h, 0AFh" "setnz al" "mov ah, 0" "add ax, cx" "sub si, ax" "pop edi" "pop es" parm [dx] [cx bx] [si] [ax] value [si] modify [ax cx di];

static int m8_fb16_flat( WORD c );

/* 1 if every pixel of l, t .. r, b dithers to one index at every phase: the card's copy of
 * such pixels is exact at any offset. Checked a run of one colour at a time, and given up at
 * the first other pixel, so a picture costs little to refuse. */
static int m8_fb16_all_flat( int l, int t, int r, int b )
{
    DWORD   off;
    WORD    v;
    WORD    k;
    int     x;
    int     y;

    for( y = t; y < b; ++y ) {
        off = M8_FB16_ROWOFF( y ) + (DWORD)l * 2;
        for( x = l; x < r; x += k, off += (DWORD)k * 2 ) {
            m8_copy32( m8_fb16_sel, off, (BYTE FAR *)&v, 2 );
            if( m8_fb16_flat( v ) < 0 ) {
                return( 0 );
            }
            k = m8_fb16_run( m8_fb16_sel, off, (WORD)(r - x), v );
        }
    }
    return( 1 );
}

/* The screen copied from (sx, sy) to l, t .. r, b, already done in RAM. The
 * 4x4 dither depends on x & 3 and y & 3 only, so a copy that moves by a multiple
 * of 4 both ways, from no fine piece, is the card's own copy, exact; so is one at
 * any offset whose pixels each dither to one index (RAM's destination now holds
 * them), fine piece or not, as both dithers give that index. Any other is sent. The pointer
 * is lifted from both areas, as the engine would copy it too. */
void m8_fb16_copy_rect( int sx, int sy, int l, int t, int r, int b )
{
    M8_FB16_RECT    d;
    int             w = r - l;
    int             h = b - t;

    if( w <= 0 || h <= 0 ) {
        return;
    }
    if( !m8_ov_hits( l, t, r, b ) && !m8_ov_hits( sx, sy, sx + w, sy + h ) &&
        l >= 0 && t >= 0 && sx >= 0 &&
        sy >= 0 && r <= m8_scr_x && b <= m8_scr_y && sx + w <= m8_scr_x &&
        sy + h <= m8_scr_y &&
        ( ( ((sx - l) & 3) == 0 && ((sy - t) & 3) == 0 &&
            !m8_fb16_any_fine( sx, sy, sx + w, sy + h ) ) || m8_fb16_all_flat( l, t, r, b ) ) ) {
        int edge = m8_fb16_edge_fine( l, t, r, b );

        ++m8_fb16_stat[3];
        m8_fb16_forget( l, t, r, b );
        m8_cur_lift( l < sx ? l : sx, t < sy ? t : sy, r > sx + w ? r : sx + w,
                     b > sy + h ? b : sy + h );
        m8_hw_copy( sx, sy, l, t, w, h );
        m8_leave();
        if( edge ) {
            m8_fb16_send_edges( l, t, r, b );
        }
        return;
    }
    d.l = l;
    d.t = t;
    d.r = r;
    d.b = b;
    m8_fb16_flush( &d );
}


static int m8_fb16_flushing;

/* n words of v from sel:off (32-bit offset). */
static void m8_fb16_fillw( WORD sel, DWORD off, WORD n, WORD v );
#pragma aux m8_fb16_fillw = ".386" "push es" "push edi" "mov es, dx" "shl ecx, 16" "mov cx, bx" "mov edi, ecx" "movzx ecx, si" "cld" "db 67h, 0F3h, 0ABh" "pop edi" "pop es" parm [dx] [cx bx] [si] [ax] modify [cx di];

M8_DDDESC FAR   *m8_fb16_desc0;

#pragma code_seg ( "M8DD_TEXT", "CODE" )
/* GDI is about to draw c in the frame buffer while M8DD32 describes it (m8.h M8_DDDESC): the
 * colour goes into RAM over c, outside the rectangles RAM already holds, and c joins them, so
 * M8DD32 never writes the colour over what GDI draws. With no rectangle free, the whole buffer. */
static void __far m8_fb16_desc_take( int cl, int ct, int cr, int cb )
{
    M8_DDDESC FAR   *d = m8_fb16_desc0;
    const long FAR  *q;
    int             whole = d->n >= M8_DD_RECTS;
    int             l = whole || cl < 0 ? 0 : cl;
    int             t = whole || ct < 0 ? 0 : ct;
    int             r = whole || cr > m8_scr_x ? m8_scr_x : cr;
    int             b = whole || cb > m8_scr_y ? m8_scr_y : cb;
    int             y;
    int             x;
    int             e;
    int             i;

    for( y = t; y < b; ++y ) {
        x = l;
        while( x < r ) {
            e = r;
            for( i = 0; i < (int)d->n; ++i ) {
                q = d->d[i];
                if( y < q[1] || y >= q[3] || q[2] <= x || q[0] >= e ) {
                    continue;
                }
                if( q[0] <= x ) {
                    x = (int)q[2];
                    e = -1;
                    break;
                }
                e = (int)q[0];
            }
            if( e >= 0 ) {
                m8_fb16_fillw( m8_fb16_msel, M8_FB16_ROWOFF( y ) + (DWORD)x * 2, (WORD)(e - x),
                               d->colour );
                x = e;
            }
        }
    }
    if( whole ) {
        d->filled = 1;
    } else if( r > l && b > t ) {
        i = (int)d->n++;
        d->d[i][0] = l;
        d->d[i][1] = t;
        d->d[i][2] = r;
        d->d[i][3] = b;
    }
}
#pragma code_seg ( "_TEXT", "CODE" )

/* Right and bottom are the last pixel drawn, not one past it. */
static VOID WINAPI __loadds m8_fb16_begin( LPPDEVICE lpDevice, WORD wLeft, WORD wTop,
                                           WORD wRight, WORD wBottom, WORD wFlags )
{
    M8_FB16_RECT    n;

    ++m8_fb16_stat[0];
    if( m8_fb16_flushing ) {
        ++m8_fb16_reenter;
    }
    if( m8_fb16_stat[4] ) {
        m8_fb16_stat[4] = 0;
        outpw( M8_CRT_OFFSET_HI, 0 );
    }
    DIB_BeginAccess( lpDevice, wLeft, wTop, wRight, wBottom, wFlags );
    ++m8_fb16_depth;
    n.l = (short)wLeft;
    n.t = (short)wTop;
    n.r = ((short)wRight >= n.l ? (short)wRight : n.l) + 1;
    n.b = ((short)wBottom >= n.t ? (short)wBottom : n.t) + 1;
    if( m8_fb16_bsel != 0 && m8_fb16_desc0 != NULL && m8_fb16_desc0->known &&
        !m8_fb16_desc0->filled ) {
        m8_fb16_desc_take( n.l, n.t, n.r, n.b );
    }
    if( m8_fb16_lim_on ) {
        if( m8_fb16_lim.l > n.l ) n.l = m8_fb16_lim.l;
        if( m8_fb16_lim.t > n.t ) n.t = m8_fb16_lim.t;
        if( m8_fb16_lim.r < n.r ) n.r = m8_fb16_lim.r;
        if( m8_fb16_lim.b < n.b ) n.b = m8_fb16_lim.b;
        if( n.r <= n.l || n.b <= n.t ) {
            return;
        }
    }
    m8_fb16_add( &n );
}

static VOID WINAPI __loadds m8_fb16_end( LPPDEVICE lpDevice, WORD wFlags )
{
    int k;

    DIB_EndAccess( lpDevice, wFlags );
    m8_fb16_active( 1 );
    if( m8_fb16_depth > 0 && --m8_fb16_depth == 0 ) {
        /* GDI draws in the frame buffer only. With the back buffer on show, what it
         * drew is not visible, and a send would read the back buffer's RAM, which a
         * described frame leaves unwritten. */
        if( m8_fb16_sel == m8_fb16_msel ) {
            m8_fb16_flushing = 1;
            for( k = 0; k < m8_fb16_ndirty; ++k ) {
                m8_fb16_flush( &m8_fb16_dirty[k] );
            }
            m8_fb16_flushing = 0;
        }
        m8_fb16_ndirty = 0;
    }
}

/* Lines and shapes: inside the box around their points, widened for the
 * pen. Scanline lists and markers are not boxes of their points. */
/* A segment's pixels lie within one of the ideal line (a pen here is one
 * pixel wide), so it goes as strips M8_FB16_SEG long on its major axis, each
 * as high as the line moves across it, clipped as the DIB Engine clips. */
#define M8_FB16_SEG     32

static void m8_fb16_strip( int l, int t, int r, int b, LPRECT clip )
{
    M8_FB16_RECT    d;

    d.l = l;
    d.t = t;
    d.r = r;
    d.b = b;
    if( clip != NULL ) {
        if( d.l < clip->left ) d.l = clip->left;
        if( d.t < clip->top ) d.t = clip->top;
        if( d.r > clip->right ) d.r = clip->right;
        if( d.b > clip->bottom ) d.b = clip->bottom;
    }
    m8_fb16_flush( &d );
}

static void m8_fb16_segment( int x0, int y0, int x1, int y1, LPRECT clip )
{
    long    dx = (long)x1 - x0;
    long    dy = (long)y1 - y0;
    long    a;
    long    b;
    long    m0;
    long    m1;
    int     xmajor = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy);
    int     lo = xmajor ? (x0 < x1 ? x0 : x1) : (y0 < y1 ? y0 : y1);
    int     hi = xmajor ? (x0 < x1 ? x1 : x0) : (y0 < y1 ? y1 : y0);
    int     m;

    /* A level or upright segment is one strip, which the solid path takes;
     * a segment never draws its end point, so the strip stops short of it. */
    if( (xmajor ? dy : dx) == 0 ) {
        if( xmajor ) {
            m8_fb16_strip( x1 > x0 ? x0 : x1 + 1, y0, x1 > x0 ? x1 : x0 + 1, y0 + 1, clip );
        } else {
            m8_fb16_strip( x0, y1 > y0 ? y0 : y1 + 1, x0 + 1, y1 > y0 ? y1 : y0 + 1, clip );
        }
        return;
    }
    for( m = lo; m <= hi; m += M8_FB16_SEG ) {
        a = m;
        b = m + M8_FB16_SEG - 1 < hi ? m + M8_FB16_SEG - 1 : hi;
        /* The minor coordinate at both ends of the strip, rounded down. */
        if( xmajor ) {
            m0 = dx == 0 ? y0 : y0 + (a - x0) * dy / dx;
            m1 = dx == 0 ? y0 : y0 + (b - x0) * dy / dx;
        } else {
            m0 = dy == 0 ? x0 : x0 + (a - y0) * dx / dy;
            m1 = dy == 0 ? x0 : x0 + (b - y0) * dx / dy;
        }
        if( m0 > m1 ) {
            long k = m0;
            m0 = m1;
            m1 = k;
        }
        if( (xmajor ? dy : dx) != 0 ) {
            --m0;
            m1 += 1;
        }
        if( xmajor ) {
            m8_fb16_strip( (int)a, (int)m0, (int)b + 1, (int)m1 + 1, clip );
        } else {
            m8_fb16_strip( (int)m0, (int)a, (int)m1 + 1, (int)b + 1, clip );
        }
    }
}

/* GDI hands a curve's outline over as hundreds of segments a pixel or two long. A send's set-up
 * costs what about 40 pixels cost, so short segments in a row share a box, up to this many pixels. */
#define M8_FB16_GATHER      144
#define M8_FB16_SHORT       4

static void m8_fb16_polyline_sent( WORD count, LPPOINT p, LPRECT clip )
{
    M8_FB16_RECT    box;
    M8_FB16_RECT    n;
    M8_FB16_RECT    u;
    int             open = 0;
    int             dx;
    int             dy;
    WORD            i;

    for( i = 1; i < count; ++i ) {
        dx = p[i].xcoord - p[i - 1].xcoord;
        dy = p[i].ycoord - p[i - 1].ycoord;
        if( dx < -M8_FB16_SHORT || dx > M8_FB16_SHORT || dy < -M8_FB16_SHORT || dy > M8_FB16_SHORT ) {
            if( open ) {
                m8_fb16_strip( box.l, box.t, box.r, box.b, clip );
                open = 0;
            }
            m8_fb16_segment( p[i - 1].xcoord, p[i - 1].ycoord, p[i].xcoord, p[i].ycoord, clip );
            continue;
        }
        /* A line stays inside the box of its end points. */
        n.l = dx < 0 ? p[i].xcoord : p[i - 1].xcoord;
        n.r = (dx < 0 ? p[i - 1].xcoord : p[i].xcoord) + 1;
        n.t = dy < 0 ? p[i].ycoord : p[i - 1].ycoord;
        n.b = (dy < 0 ? p[i - 1].ycoord : p[i].ycoord) + 1;
        if( !open ) {
            box = n;
            open = 1;
            continue;
        }
        u = box;
        m8_fb16_union( &u, &n );
        if( m8_fb16_area( &u ) > M8_FB16_GATHER ) {
            m8_fb16_strip( box.l, box.t, box.r, box.b, clip );
            box = n;
        } else {
            box = u;
        }
    }
    if( open ) {
        m8_fb16_strip( box.l, box.t, box.r, box.b, clip );
    }
}

/* The index colour c dithers to at every phase, or -1. The last answer is kept: a shape's
 * scanline calls repeat one colour. */
static int m8_fb16_flat( WORD c )
{
    static WORD last_c;
    static int  last_i = -2;
    BYTE        px[4];
    int         y;
    int         k;

    if( last_i != -2 && c == last_c ) {
        return( last_i );
    }
    for( k = 0; k < 4; ++k ) {
        m8_fb16_src[k] = c;
    }
    last_c = c;
    last_i = -1;
    for( y = 0; y < 4; ++y ) {
        m8_fb16_conv( (BYTE FAR *)px, y, 0, 4 );
        for( k = 0; k < 4; ++k ) {
            if( (y != 0 || k != 0) && px[k] != (BYTE)last_i ) {
                last_i = -1;
                return( -1 );
            }
            last_i = px[k];
        }
    }
    return( last_i );
}

static int __far m8_fb16_two( WORD c, BYTE *fg, BYTE *bg, const BYTE **pat );

/* The spans of a scanline list, filled by the engine, forgotten piece by piece; with `fine`, a
 * fine piece a span cuts at either end first goes out whole from RAM, as m8_fb16_send_edges.
 * Pieces in the list's box that no span touches keep their marks. */
static void m8_fb16_spans_done( WORD wStyle, WORD wCount, const short FAR *w, int cl, int ct,
                                int cr, int cb, int fine )
{
    const short FAR *p = w;
    const short FAR *xs;
    WORD            recs = wStyle == OS_POLYSCANLINE ? wCount : 1;
    WORD            n;
    WORD            i;
    int             y0;
    int             y1;
    int             x0;
    int             x1;

    for( ; recs > 0; --recs ) {
        if( wStyle == OS_POLYSCANLINE ) {
            n = (WORD)p[0];
            y0 = p[1];
            y1 = p[2];
            xs = p + 3;
            p += n + 4;
        } else {
            n = (WORD)((wCount - 1) * 2);
            y0 = p[1];
            y1 = y0 + 1;
            xs = p + 2;
        }
        if( y0 < ct ) y0 = ct;
        if( y1 > cb ) y1 = cb;
        for( i = 0; y0 < y1 && i + 1 < n; i += 2 ) {
            x0 = xs[i] < cl ? cl : xs[i];
            x1 = xs[i + 1] > cr ? cr : xs[i + 1];
            if( x0 >= x1 ) {
                continue;
            }
            if( fine && m8_fb16_edge_fine( x0, y0, x1, y1 ) ) {
                m8_fb16_forget( x0, y0, x1, y1 );
                m8_fb16_send_edges( x0, y0, x1, y1 );
            } else {
                m8_fb16_forget( x0, y0, x1, y1 );
            }
        }
    }
}

/* A scanline list already drawn in RAM. In one colour the palette holds exactly, or dithers from
 * two of its colours, it goes as engine spans, which cost a few writes a row where its box as
 * pixels costs a word per two pixels. RAM is what decides: a pattern or a mix over mixed pixels is not one colour, so it is sent; with
 * `open`, an access is open and its box is marked instead, as each call may be a single row. */
static void m8_fb16_scan_sent( WORD wStyle, WORD wCount, const short FAR *w, LPRECT clip, int open )
{
    M8_FB16_RECT    box;
    const short FAR *xs;
    WORD            recs = wStyle == OS_POLYSCANLINE ? wCount : 1;
    WORD            n;
    WORD            i;
    int             y;
    int             y0;
    int             y1;
    int             x0;
    int             x1;
    int             one = 1;
    int             any = 0;
    int             ix;
    BYTE            fg = 0;
    BYTE            bg = 0;
    const BYTE      *pat = NULL;
    WORD            c = 0;
    int             cl = clip != NULL ? clip->left : 0;
    int             ct = clip != NULL ? clip->top : 0;
    int             cr = clip != NULL ? clip->right : m8_scr_x;
    int             cb = clip != NULL ? clip->bottom : m8_scr_y;
    const short FAR *p = w;

    if( cl < 0 ) cl = 0;
    if( ct < 0 ) ct = 0;
    if( cr > m8_scr_x ) cr = m8_scr_x;
    if( cb > m8_scr_y ) cb = m8_scr_y;
    for( ; recs > 0; --recs ) {
        if( wStyle == OS_POLYSCANLINE ) {
            n = (WORD)p[0];
            y0 = p[1];
            y1 = p[2];
            xs = p + 3;
            p += n + 4;
        } else {
            n = (WORD)((wCount - 1) * 2);
            y0 = p[1];
            y1 = y0 + 1;
            xs = p + 2;
        }
        if( y0 < ct ) y0 = ct;
        if( y1 > cb ) y1 = cb;
        for( i = 0; y0 < y1 && i + 1 < n; i += 2 ) {
            x0 = xs[i] < cl ? cl : xs[i];
            x1 = xs[i + 1] > cr ? cr : xs[i + 1];
            if( x0 >= x1 ) {
                continue;
            }
            if( !any ) {
                box.l = x0;
                box.t = y0;
                box.r = x1;
                box.b = y1;
                any = 1;
                m8_copy32( m8_fb16_sel, M8_FB16_ROWOFF( y0 ) + (DWORD)x0 * 2,
                           (BYTE FAR *)&c, 2 );
            } else {
                if( x0 < box.l ) box.l = x0;
                if( y0 < box.t ) box.t = y0;
                if( x1 > box.r ) box.r = x1;
                if( y1 > box.b ) box.b = y1;
            }
            for( y = y0; one && y < y1; ++y ) {
                if( !m8_fb16_same( m8_fb16_sel, M8_FB16_ROWOFF( y ) + (DWORD)x0 * 2,
                                   (WORD)(x1 - x0), c ) ) {
                    one = 0;
                }
            }
        }
    }
    if( !any ) {
        return;
    }
    /* USER fills the desktop's update region as scanlines: in the magic colour it is painted, and
     * the box's corner need not be in the region, so the flush's one-pixel check would miss it. */
    ix = -1;
    if( one && !m8_ov_hits( box.l, box.t, box.r, box.b ) ) {
        ix = m8_fb16_flat( c );
        if( ix < 0 && m8_fb16_two( c, &fg, &bg, &pat ) ) {
            ix = fg;
        }
    }
    if( m8_bg_on && c == M8_BG_MAGIC ) {
        m8_bg_paint( box.l, box.t, box.r, box.b );
        ix = -1;
    }
    if( ix < 0 ) {
        if( open ) {
            m8_fb16_add( &box );
        } else {
            m8_fb16_flush( &box );
        }
        return;
    }
    m8_cur_lift( box.l, box.t, box.r, box.b );
    if( pat != NULL ) {
        m8_hw_pattern_begin( fg, bg, M8_MIX_REPLACE, M8_MIX_REPLACE );
    } else {
        m8_hw_fill_begin( (BYTE)ix, M8_MIX_SRC_FRGD | M8_MIX_REPLACE );
    }
    m8_hw_scan_spans( wStyle == OS_POLYSCANLINE, wCount, w, cl, ct, cr, cb, pat );
    m8_leave();
    m8_fb16_spans_done( wStyle, wCount, w, cl, ct, cr, cb,
                        m8_fb16_any_fine( box.l, box.t, box.r, box.b ) );
}

/* The box a scanline list's spans cover, clipped to the screen: added to the dirty list, so the
 * access that is open goes out when it closes. Its records are counts and spans, not points. */
static void m8_fb16_scan_mark( WORD wStyle, WORD wCount, const short FAR *w )
{
    M8_FB16_RECT    box;
    const short FAR *p = w;
    const short FAR *xs;
    WORD            recs = wStyle == OS_POLYSCANLINE ? wCount : 1;
    WORD            n;
    WORD            i;
    int             y0;
    int             y1;
    int             x0;
    int             x1;
    int             any = 0;

    for( ; recs > 0; --recs ) {
        if( wStyle == OS_POLYSCANLINE ) {
            n = (WORD)p[0];
            y0 = p[1];
            y1 = p[2];
            xs = p + 3;
            p += n + 4;
        } else {
            n = (WORD)((wCount - 1) * 2);
            y0 = p[1];
            y1 = y0 + 1;
            xs = p + 2;
        }
        if( y0 < 0 ) y0 = 0;
        if( y1 > m8_scr_y ) y1 = m8_scr_y;
        for( i = 0; y0 < y1 && i + 1 < n; i += 2 ) {
            x0 = xs[i] < 0 ? 0 : xs[i];
            x1 = xs[i + 1] > m8_scr_x ? m8_scr_x : xs[i + 1];
            if( x0 >= x1 ) {
                continue;
            }
            if( !any ) {
                box.l = x0;
                box.t = y0;
                box.r = x1;
                box.b = y1;
                any = 1;
            } else {
                if( x0 < box.l ) box.l = x0;
                if( y0 < box.t ) box.t = y0;
                if( x1 > box.r ) box.r = x1;
                if( y1 > box.b ) box.b = y1;
            }
        }
    }
    if( any ) {
        m8_fb16_add( &box );
    }
}

WORD m8_fb16_output( LPPDEVICE lpDestDev, WORD wStyle, WORD wCount, LPPOINT lpPoints,
                     LPPPEN lpPPen, LPPBRUSH lpPBrush, LPDRAWMODE lpDrawMode,
                     LPRECT lpClipRect )
{
    WORD    rc;
    WORD    i;

    m8_fb16_active( (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev );
    if( (wStyle == OS_SCANLINES || wStyle == OS_POLYSCANLINE) && lpPoints != NULL &&
        wCount >= 1 && m8_fb16_depth == 0 && (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev &&
        m8_fb16_sel == m8_fb16_msel ) {
        /* Nothing marked while the DIB Engine draws; the spans go after. */
        m8_fb16_lim.l = m8_fb16_lim.r = 0;
        m8_fb16_lim_on = 1;
        rc = DIB_Output( lpDestDev, wStyle, wCount, lpPoints, lpPPen, lpPBrush, lpDrawMode,
                         lpClipRect );
        m8_fb16_lim_on = 0;
        m8_fb16_scan_sent( wStyle, wCount, (const short FAR *)lpPoints, lpClipRect, 0 );
        return( rc );
    }
    if( (wStyle == OS_SCANLINES || wStyle == OS_POLYSCANLINE) && lpPoints != NULL &&
        wCount >= 1 && m8_fb16_depth > 0 && (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev ) {
        /* Inside GDI's BEGINNSCAN/ENDNSCAN bracket the access is opened once, for the whole
         * device, and the scanline calls open none: their spans go, or are marked, here. */
        rc = DIB_Output( lpDestDev, wStyle, wCount, lpPoints, lpPPen, lpPBrush, lpDrawMode,
                         lpClipRect );
        if( m8_fb16_sel == m8_fb16_msel ) {
            m8_fb16_scan_sent( wStyle, wCount, (const short FAR *)lpPoints, lpClipRect, 1 );
        } else {
            m8_fb16_scan_mark( wStyle, wCount, (const short FAR *)lpPoints );
        }
        return( rc );
    }
    if( wStyle == OS_POLYLINE && lpPoints != NULL && wCount >= 2 && m8_fb16_depth == 0 &&
        (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev ) {
        /* Nothing marked while the DIB Engine draws; the strips go after. */
        m8_fb16_lim.l = m8_fb16_lim.r = 0;
        m8_fb16_lim_on = 1;
        rc = DIB_Output( lpDestDev, wStyle, wCount, lpPoints, lpPPen, lpPBrush, lpDrawMode,
                         lpClipRect );
        m8_fb16_lim_on = 0;
        m8_fb16_polyline_sent( wCount, lpPoints, lpClipRect );
        return( rc );
    }
    if( lpPoints != NULL && wCount > 0 && wStyle != OS_SCANLINES && wStyle != OS_POLYMARKER &&
        wStyle != OS_BEGINNSCAN && wStyle != OS_ENDNSCAN ) {
        m8_fb16_lim.l = m8_fb16_lim.r = lpPoints[0].xcoord;
        m8_fb16_lim.t = m8_fb16_lim.b = lpPoints[0].ycoord;
        for( i = 1; i < wCount; ++i ) {
            if( lpPoints[i].xcoord < m8_fb16_lim.l ) m8_fb16_lim.l = lpPoints[i].xcoord;
            if( lpPoints[i].xcoord > m8_fb16_lim.r ) m8_fb16_lim.r = lpPoints[i].xcoord;
            if( lpPoints[i].ycoord < m8_fb16_lim.t ) m8_fb16_lim.t = lpPoints[i].ycoord;
            if( lpPoints[i].ycoord > m8_fb16_lim.b ) m8_fb16_lim.b = lpPoints[i].ycoord;
        }
        m8_fb16_lim.l -= 2;
        m8_fb16_lim.t -= 2;
        m8_fb16_lim.r += 3;
        m8_fb16_lim.b += 3;
        m8_fb16_lim_on = 1;
    }
    rc = DIB_Output( lpDestDev, wStyle, wCount, lpPoints, lpPPen, lpPBrush, lpDrawMode,
                     lpClipRect );
    m8_fb16_lim_on = 0;
    return( rc );
}

/* A copy changes its destination rectangle only (the DIB Engine names the
 * box around source and destination); to anywhere but the screen it only
 * reads it. */
BOOL m8_fb16_bitblt( LPPDEVICE lpDestDev, WORD wDestX, WORD wDestY, LPPDEVICE lpSrcDev,
                     WORD wSrcX, WORD wSrcY, WORD wXext, WORD wYext, DWORD dwRop3,
                     LPBRUSH lpPBrush, LPDRAWMODE lpDrawMode )
{
    BOOL    rc;

    m8_fb16_active( (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev );
    if( (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev && (LPVOID)lpSrcDev == (LPVOID)m8_fb16_dev &&
        m8_fb16_sel == m8_fb16_msel &&
        dwRop3 == 0x00CC0020UL && m8_fb16_depth == 0 && (short)wXext > 0 && (short)wYext > 0 ) {
        /* Nothing marked while the DIB Engine copies; then the card copies, or sends what it cannot
         * copy exactly (m8_fb16_copy_rect). */
        m8_fb16_lim.l = m8_fb16_lim.r = 0;
        m8_fb16_lim_on = 1;
        rc = DIB_BitBlt( lpDestDev, wDestX, wDestY, lpSrcDev, wSrcX, wSrcY, wXext, wYext,
                         dwRop3, lpPBrush, lpDrawMode );
        m8_fb16_lim_on = 0;
        m8_fb16_copy_rect( (short)wSrcX, (short)wSrcY, (short)wDestX, (short)wDestY,
                           (short)wDestX + (short)wXext, (short)wDestY + (short)wYext );
        return( rc );
    }
    if( (LPVOID)lpDestDev != (LPVOID)m8_fb16_dev ) {
        m8_fb16_lim.l = m8_fb16_lim.r = 0;
    } else {
        m8_fb16_lim.l = (short)wDestX;
        m8_fb16_lim.t = (short)wDestY;
        m8_fb16_lim.r = (short)wDestX + (short)wXext;
        m8_fb16_lim.b = (short)wDestY + (short)wYext;
    }
    m8_fb16_lim_on = 1;
    rc = DIB_BitBlt( lpDestDev, wDestX, wDestY, lpSrcDev, wSrcX, wSrcY, wXext, wYext, dwRop3,
                     lpPBrush, lpDrawMode );
    m8_fb16_lim_on = 0;
    return( rc );
}

/* No draw mode: a get. */
DWORD m8_fb16_pixel( LPPDEVICE lpDestDev, WORD X, WORD Y, DWORD dwPhysColor,
                     LPDRAWMODE lpDrawMode )
{
    DWORD   rc;

    m8_fb16_active( (LPVOID)lpDestDev == (LPVOID)m8_fb16_dev );
    if( lpDrawMode == NULL ) {
        m8_fb16_lim.l = m8_fb16_lim.r = 0;
        m8_fb16_lim_on = 1;
    }
    rc = DIB_Pixel( lpDestDev, X, Y, dwPhysColor, lpDrawMode );
    m8_fb16_lim_on = 0;
    return( rc );
}

/* `dwords` zero dwords from sel:0, a 32-bit address (addr32 rep stosd). */
static void m8_fb16_zero( WORD sel, DWORD dwords );
#pragma aux m8_fb16_zero = ".386" "push es" "push edi" "mov es, dx" "shl ecx, 16" "mov cx, bx" "xor edi, edi" "xor eax, eax" "cld" "db 67h, 0F3h, 66h, 0ABh" "pop edi" "pop es" parm [dx] [cx bx] modify [ax cx di];

/* A block at a fixed linear address that may still be paged: DirectDraw holds the address, but
 * only ring 3 touches the bytes, where a page fault is allowed. The cursor runs at interrupt time
 * and draws through the engine, never from these. GMEM_FIXED from a DLL would hold it in RAM. */
#pragma code_seg ( "M8DD_TEXT", "CODE" )
/* A new size: what the frame buffer holds is at the old pitch, and a program
 * that only erases what it moves keeps it as its background. */
void __far m8_fb16_clear( void )
{
    if( m8_fb16_msel != 0 ) {
        m8_fb16_zero( m8_fb16_msel, (DWORD)M8_FB16_MAXW * M8_FB16_MAXH / 2 );
    }
}

/* The frame buffer's linear address, DirectDraw's primary; 0 if none. */
DWORD __far m8_fb16_lin( void )
{
    return( m8_fb16_sel != 0 ? GetSelectorBase( m8_fb16_sel ) : 0 );
}

static HGLOBAL __far m8_fb16_pageable( WORD flags, DWORD size )
{
    HGLOBAL h = GlobalAlloc( GMEM_MOVEABLE | flags, size );

    if( h != 0 ) {
        GlobalFix( h );
    }
    return( h );
}

/* The frame buffer, once. 0 = no memory. */
int __far m8_fb16_alloc( void )
{
    if( m8_fb16_sel != 0 ) {
        return( 1 );
    }
    /* Sized for the largest 16 bpp mode, so a resolution change reuses it:
     * DirectDraw holds its linear address. */
    m8_fb16_mem = m8_fb16_pageable( GMEM_SHARE | GMEM_ZEROINIT, (DWORD)M8_FB16_MAXW * 2 * M8_FB16_MAXH );
    if( m8_fb16_mem == 0 ) {
        return( 0 );
    }
    m8_fb16_sel = FP_SEG( GlobalLock( m8_fb16_mem ) );
    m8_fb16_msel = m8_fb16_sel;
    m8_fb16_tables();
    /* The fingerprints, if memory allows: without them every send is whole. */
    m8_fb16_nseg = M8_FB16_MAXW / M8_FB16_SEG_W;
    m8_fb16_hmem = m8_fb16_pageable( GMEM_ZEROINIT, (DWORD)M8_FB16_MAXH * (M8_FB16_MAXW / M8_FB16_SEG_W) * sizeof( DWORD ) );
    if( m8_fb16_hmem != 0 && (DWORD)M8_FB16_MAXH * (M8_FB16_MAXW / M8_FB16_SEG_W) * sizeof( DWORD ) < 0x10000UL ) {
        m8_fb16_hash = (DWORD FAR *)GlobalLock( m8_fb16_hmem );
        m8_fb16_fmem = m8_fb16_pageable( GMEM_ZEROINIT, (DWORD)M8_FB16_MAXH * (M8_FB16_MAXW / M8_FB16_SEG_W) );
        if( m8_fb16_fmem != 0 ) {
            m8_fb16_fine = (BYTE FAR *)GlobalLock( m8_fb16_fmem );
        }
        m8_fb16_bgmem = m8_fb16_pageable( GMEM_ZEROINIT, M8_FB16_BG_N * sizeof( DWORD ) );
        m8_fb16_bgcmem = m8_fb16_pageable( GMEM_ZEROINIT, M8_FB16_BG_N * sizeof( WORD ) );
        if( m8_fb16_bgmem != 0 && m8_fb16_bgcmem != 0 ) {
            m8_fb16_bgh = (DWORD FAR *)GlobalLock( m8_fb16_bgmem );
            m8_fb16_bgc = (WORD FAR *)GlobalLock( m8_fb16_bgcmem );
        }
    }
    return( 1 );
}

/* The screen device over the frame buffer. `info` has room for the header
 * and three colour masks. */
void __far m8_fb16_device( LPDIBENGINE dev, LPBITMAPINFO info )
{
    DWORD FAR *masks = (DWORD FAR *)info->bmiColors;

    _fmemset( &info->bmiHeader, 0, sizeof( info->bmiHeader ) );
    info->bmiHeader.biSize = sizeof( info->bmiHeader );
    info->bmiHeader.biWidth = m8_scr_x;
    info->bmiHeader.biHeight = m8_scr_y;
    info->bmiHeader.biPlanes = 1;
    info->bmiHeader.biBitCount = 16;
    info->bmiHeader.biCompression = BI_BITFIELDS;
    masks[0] = 0xF800UL;
    masks[1] = 0x07E0UL;
    masks[2] = 0x001FUL;

    dev->deType = TYPE_DIBENG;
    dev->deFlags = MINIDRIVER | VRAM | FIVE6FIVE;
    dev->deWidth = m8_scr_x;
    dev->deHeight = m8_scr_y;
    dev->deWidthBytes = M8_FB16_PITCH;
    dev->deDeltaScan = M8_FB16_PITCH;
    dev->dePlanes = 1;
    dev->deBitsPixel = 16;
    dev->deReserved1 = 0;
    dev->delpPDevice = 0;
    dev->deBitsOffset = 0;
    dev->deBitsSelector = m8_fb16_sel;
    dev->deBitmapInfo = info;
    dev->deVersion = 0x400;
    dev->deBeginAccess = (void (WINAPI *)())m8_fb16_begin;
    dev->deEndAccess = (void (WINAPI *)())m8_fb16_end;
    m8_fb16_dev = dev;
    m8_fb16_depth = 0;
    m8_bg_on = GetPrivateProfileInt( "display", "bgpaint", 0, "system.ini" ) != 0;
}

/* The painted desktop background (X41, docs/x41_painted_background_2026_12_01.md). With
 * [display] bgpaint=1, every pixel GDI leaves in M8_BG_MAGIC is replaced, before it is sent,
 * by an aperiodic pattern computed from its position under the 800x600 lettering (bgpaint.h).
 * A wallpaper bitmap costs ~2.3 MB on the 5160; this costs a few KB of code and the lettering's
 * 8 KB, both in this fixed segment. */
#define M8_BG_FAR       __based( __segname( "M8DD_TEXT" ) )

/* a * b: one 386 multiply, no helper. */
static long m8_bg_mul( int a, long b );
#pragma aux m8_bg_mul = ".386" "movsx eax, ax" "shl edx, 16" "mov dx, bx" "imul eax, edx" "mov edx, eax" "shr edx, 16" parm [ax] [dx bx] value [dx ax];

/* To sel:off, a 32-bit offset, n bytes from the near buffer src. */
static void m8_bg_put( WORD sel, DWORD off, const void *src, WORD n );
#pragma aux m8_bg_put = ".386" "push es" "push esi" "push edi" "mov es, dx" "shl ecx, 16" "mov cx, bx" "mov edi, ecx" "movzx esi, si" "movzx ecx, ax" "cld" "db 67h, 0F3h, 0A4h" "pop edi" "pop esi" "pop es" parm [dx] [cx bx] [si] [ax] modify [cx si di];

#include "bgpaint.h"

/* Row y's magic pixels in [l, r), painted in the frame buffer. */
static void m8_bg_row( int y, int l, int r )
{
    WORD    *px = m8_fb16_src;
    DWORD   off = M8_FB16_ROWOFF( y ) + (DWORD)l * 2;
    int     n = r - l;

    m8_copy32( m8_fb16_msel, off, (BYTE FAR *)px, (WORD)(n * 2) );
    if( m8_bg_paint_px( px, n, l, y, m8_scr_x, m8_scr_y ) ) {
        m8_bg_put( m8_fb16_msel, off, px, (WORD)(n * 2) );
    }
}

/* Before a dirty rectangle goes to the card: its magic pixels become the background. */
void __far m8_bg_paint( int l, int t, int r, int b )
{
    int y;

    for( y = t; y < b; ++y ) {
        m8_bg_row( y, l, r );
    }
}
#pragma code_seg ( "_TEXT", "CODE" )

/* FB16CHK and the background store run from the cold segment: the helpers
 * they need, reached far. */
static void __far m8_fb16_lift_far( int l, int t, int r, int b ) { m8_cur_lift( l, t, r, b ); }
static void __far m8_fb16_leave_far( void ) { m8_leave(); }
static void __far m8_fb16_read_far( int x, int y, int w, int h, BYTE FAR *dst, WORD pitch )
{
    m8_hw_read_rect( x, y, w, h, dst, pitch );
}
static void __far m8_fb16_copy_far( int sx, int sy, int dx, int dy, int w )
{
    m8_hw_copy( sx, sy, dx, dy, w, 1 );
}
/* Its own row: a send may hold rows in m8_fb16_band while one is drawn here. */
static BYTE m8_fb16_bgrow[M8_FB16_MAXW];
static void __far m8_fb16_out_far( int y, int l, int r )
{
    m8_fb16_row( m8_fb16_bgrow, y, l, r );
    m8_hw_write_rect( l, y, r - l, 1, m8_fb16_bgrow, (WORD)(r - l) );
}
static void __far m8_fb16_conv_far( BYTE FAR *dst, int y, int l, int n ) { m8_fb16_conv( dst, y, l, n ); }

/* A row search only reads, but the DIB Engine opens the whole row for it: with nothing to mark,
 * a flood fill does not send every row it looks at. */
WORD __far m8_fb16_scanlr( LPPDEVICE lpDestDev, WORD X, WORD Y, DWORD dwPhysColor, WORD wStyle )
{
    WORD    rc;

    m8_fb16_lim.l = m8_fb16_lim.r = 0;
    m8_fb16_lim_on = 1;
    rc = DIB_ScanLR( lpDestDev, X, Y, dwPhysColor, wStyle );
    m8_fb16_lim_on = 0;
    return( rc );
}
static void __far m8_fb16_rowdiff_far( void ) { M8_FB16_ROWDIFF( FP_OFF( &m8_fb16_rd ) ); }
static void __far m8_fb16_row_far( BYTE FAR *dst, int y, int l, int r ) { m8_fb16_row( dst, y, l, r ); }
static void __far m8_fb16_write_far( int x, int y, int w, int h, const BYTE FAR *src, WORD pitch )
{
    m8_hw_write_rect( x, y, w, h, src, pitch );
}

#pragma code_seg ( "M8DD_TEXT", "CODE" )

/* The two index colours c dithers to, as the engine's 8x8 pattern (a set bit is *fg, bit 7 at x & 7
 * = 0), or 0 when it takes more: a grey lies between two steps of the ramp. The last answer is kept. */
static int __far m8_fb16_two( WORD c, BYTE *fg, BYTE *bg, const BYTE **pat )
{
    static WORD last_c;
    static int  last_ok = -1;
    static BYTE ix[2];
    static BYTE bits[8];
    BYTE        px[4];
    int         n = 1;
    int         y;
    int         k;

    if( last_ok < 0 || c != last_c ) {
        last_c = c;
        last_ok = 1;
        for( k = 0; k < 4; ++k ) {
            m8_fb16_src[k] = c;
        }
        for( y = 0; y < 4; ++y ) {
            m8_fb16_conv_far( (BYTE FAR *)px, y, 0, 4 );
            if( y == 0 ) {
                ix[0] = ix[1] = px[0];
            }
            bits[y] = 0;
            for( k = 0; k < 4; ++k ) {
                if( px[k] == ix[0] ) {
                    continue;
                }
                if( n == 1 ) {
                    ix[1] = px[k];
                    n = 2;
                } else if( px[k] != ix[1] ) {
                    last_ok = 0;
                }
                bits[y] |= 0x88 >> k;
            }
            bits[y + 4] = bits[y];
        }
    }
    *bg = ix[0];
    *fg = ix[1];
    *pat = bits;
    return( last_ok );
}

/* The same row a pixel at a time in C: FB16CHK's reference, so the check
 * does not trust the routine it checks. */
static void m8_fb16_row_ref( BYTE FAR *dst, int y, int l, int r )
{
    const BYTE  *th = m8_fb16_bayer[y & 3];
    WORD        *p = m8_fb16_src;
    WORD        c;
    WORD        rb;
    WORD        g;
    int         t;
    int         x;

    m8_copy32( m8_fb16_sel, M8_FB16_ROWOFF( y ) + (DWORD)l * 2, (BYTE FAR *)m8_fb16_src,
               (WORD)((r - l) * 2) );
    for( x = l; x < r; ++x ) {
        c = *p++;
        t = th[x & 3];
        rb = c & 31;
        g = (c >> 5) & 63;
        if( (c >> 11) == rb && (g >> 1) == rb ) {
            *dst++ = m8_fb16_y[t][g];
        } else {
            *dst++ = m8_fb16_cube[m8_fb16_r[t][c >> 11] + m8_fb16_g[t][g] + m8_fb16_b[t][rb]];
        }
    }
}

/* The card against the frame buffer, row by row, with the pointer lifted:
 * out[0] = pixels that differ from what the frame buffer dithers to, out[1..4]
 * = the box around them (left, top, right, bottom; exclusive). */
void __far m8_fb16_check( DWORD FAR *out )
{
    BYTE    *want = m8_fb16_band;
    BYTE    *have = m8_fb16_band + m8_scr_x;
    int     x;
    int     y;

    out[0] = 0;
    out[1] = m8_scr_x;
    out[2] = m8_scr_y;
    out[3] = 0;
    out[4] = 0;
    out[5] = m8_fb16_reenter;
    m8_fb16_lift_far( 0, 0, m8_scr_x, m8_scr_y );
    for( y = 0; y < m8_scr_y; ++y ) {
        m8_fb16_row_ref( (BYTE FAR *)want, y, 0, m8_scr_x );
        if( m8_fb16_fine != NULL ) {
            BYTE    *fw = m8_fb16_band + 2 * m8_scr_x;
            int     s;

            m8_fb16_row_fine( (BYTE FAR *)fw, y, 0, m8_scr_x );
            for( s = 0; s < m8_scr_x / M8_FB16_SEG_W; ++s ) {
                if( m8_fb16_fine[(long)y * m8_fb16_nseg + s] ) {
                    memcpy( want + s * M8_FB16_SEG_W, fw + s * M8_FB16_SEG_W, M8_FB16_SEG_W );
                }
            }
        }
        m8_fb16_read_far( 0, y, m8_scr_x, 1, (BYTE FAR *)have, m8_scr_x );
        for( x = 0; x < m8_scr_x; ++x ) {
            if( want[x] != have[x] ) {
                ++out[0];
                if( x < (int)out[1] ) out[1] = x;
                if( y < (int)out[2] ) out[2] = y;
                if( x >= (int)out[3] ) out[3] = x + 1;
                if( y >= (int)out[4] ) out[4] = y + 1;
            }
        }
    }
    m8_fb16_leave_far();
}

/* The store may be used: the card is ours, GDI's frame buffer is shown, and
 * nothing else draws off the screen or over it. */
static int m8_fb16_bg_ok( void )
{
    return( m8_fb16_bgh != NULL && m8_scr_x == M8_FB16_MAXW && m8_scr_y == M8_FB16_MAXH &&
            !m8_fb16_bg_lent && !m8_hw_off && m8_fb16_sel == m8_fb16_msel &&
            m8_fb16_stat[4] == 0 && !m8_ov.on );
}

/* Pieces a .. b - 1 of row y to the store (keep) or back from it, one engine
 * copy per run that the store's layout keeps together. */
static void m8_fb16_bg_copy( int y, int a, int b, int keep )
{
    int e;
    int x;
    int sy;

    while( a < b ) {
        e = b;
        if( y < M8_FB16_BG_SPLIT ) {
            x = a * M8_FB16_SEG_W;
            sy = y + M8_FB16_MAXH;
        } else {
            if( e > (a / M8_FB16_BG_CW + 1) * M8_FB16_BG_CW ) {
                e = (a / M8_FB16_BG_CW + 1) * M8_FB16_BG_CW;
            }
            x = M8_FB16_MAXW + a % M8_FB16_BG_CW * M8_FB16_SEG_W;
            sy = a / M8_FB16_BG_CW * (M8_FB16_MAXH - M8_FB16_BG_SPLIT) + y - M8_FB16_BG_SPLIT;
        }
        if( keep ) {
            m8_fb16_copy_far( a * M8_FB16_SEG_W, y, x, sy, (e - a) * M8_FB16_SEG_W );
        } else {
            m8_fb16_copy_far( x, sy, a * M8_FB16_SEG_W, y, (e - a) * M8_FB16_SEG_W );
        }
        a = e;
    }
}

/* Row y's changed span within columns l .. r - 1 (even edges), with the
 * fingerprints brought up to date: 0 if nothing is left to send. Where a
 * changed piece inside l .. r is the one the store holds, the row is drawn
 * here, the stored pieces copied back and the others sent, and 0 returned. */
static int __far m8_fb16_changed( int y, int l, int r, int *cl, int *cr )
{
    DWORD       old[M8_FB16_MAXW / M8_FB16_SEG_W];
    DWORD FAR   *h = m8_fb16_hash + (WORD)y * m8_fb16_nseg;
    DWORD FAR   *g = NULL;
    BYTE FAR    *f = m8_fb16_fine != NULL ? m8_fb16_fine + (WORD)y * m8_fb16_nseg : NULL;
    int         s0 = l / M8_FB16_SEG_W;
    int         s1 = (r - 1) / M8_FB16_SEG_W;
    int         first;
    int         last;
    int         rp = -1;
    int         sp = -1;
    int         s;
    int         k;

    if( m8_fb16_bg_ok() ) {
        g = m8_fb16_bgh + (WORD)y * m8_fb16_nseg;
        _fmemcpy( old, h + s0, (s1 - s0 + 1) * sizeof( DWORD ) );
    }
    m8_fb16_rd.fbsel = m8_fb16_sel;
    m8_fb16_rd.fboff = M8_FB16_ROWOFF( y ) + (DWORD)s0 * (M8_FB16_SEG_W * 2);
    m8_fb16_rd.htsel = FP_SEG( h );
    m8_fb16_rd.htoff = FP_OFF( h + s0 );
    m8_fb16_rd.count = (WORD)(s1 - s0 + 1);
    m8_fb16_rowdiff_far();
    if( m8_fb16_rd.first < 0 ) {
        return( 0 );
    }
    first = s0 + m8_fb16_rd.first;
    last = s0 + m8_fb16_rd.last;
    for( s = first; g != NULL && s <= last; ++s ) {
        if( h[s] != old[s - s0] && s * M8_FB16_SEG_W >= l && (s + 1) * M8_FB16_SEG_W <= r &&
            g[s] != 0 && ((g[s] ^ h[s]) & ~M8_FB16_BG_FINE) == 0 ) {
            break;
        }
    }
    if( g == NULL || s > last ) {
        if( f != NULL ) {
            _fmemset( f + first, 0, last - first + 1 );
        }
        *cl = first * M8_FB16_SEG_W > l ? first * M8_FB16_SEG_W : l;
        *cr = (last + 1) * M8_FB16_SEG_W < r ? (last + 1) * M8_FB16_SEG_W : r;
        return( 1 );
    }
    /* k: 0 unchanged, 1 from the store, 2 from RAM. */
    for( s = first; s <= last + 1; ++s ) {
        k = 0;
        if( s <= last && h[s] != old[s - s0] ) {
            k = s * M8_FB16_SEG_W >= l && (s + 1) * M8_FB16_SEG_W <= r && g[s] != 0 &&
                ((g[s] ^ h[s]) & ~M8_FB16_BG_FINE) == 0 ? 1 : 2;
        }
        if( k != 1 && rp >= 0 ) {
            m8_fb16_bg_copy( y, rp, s, 0 );
            rp = -1;
        }
        if( k != 2 && sp >= 0 ) {
            int a = (sp * M8_FB16_SEG_W > l ? sp * M8_FB16_SEG_W : l) & ~1;
            int b = ((s * M8_FB16_SEG_W < r ? s * M8_FB16_SEG_W : r) + 1) & ~1;

            m8_fb16_out_far( y, a, b );
            m8_fb16_stat[2] += b - a;
            sp = -1;
        }
        if( k == 1 && rp < 0 ) {
            rp = s;
        }
        if( k == 2 && sp < 0 ) {
            sp = s;
        }
        if( k != 0 && f != NULL ) {
            f[s] = k == 1 && (g[s] & M8_FB16_BG_FINE) != 0;
            m8_fine_work |= f[s] == 0 && h[s] != 0;
        }
    }
    return( 0 );
}

/* After a send or a refine of l, t .. r, b, with the pointer still lifted:
 * the pieces wholly inside, which the card shows as RAM holds them, go to the
 * store where it keeps them (above). */
static void __far m8_fb16_bg_keep( int l, int t, int r, int b )
{
    DWORD FAR   *h;
    DWORD FAR   *g;
    WORD FAR    *c;
    BYTE FAR    *f;
    DWORD       v;
    DWORD       fine;
    int         s0 = (l + M8_FB16_SEG_W - 1) / M8_FB16_SEG_W;
    int         s1 = r / M8_FB16_SEG_W;
    int         a;
    int         s;
    int         y;
    int         k;

    if( !m8_fb16_bg_ok() || m8_fb16_hash == NULL ) {
        return;
    }
    for( y = t; y < b; ++y ) {
        h = m8_fb16_hash + (WORD)y * m8_fb16_nseg;
        g = m8_fb16_bgh + (WORD)y * m8_fb16_nseg;
        c = m8_fb16_bgc + (WORD)y * m8_fb16_nseg;
        f = m8_fb16_fine != NULL ? m8_fb16_fine + (WORD)y * m8_fb16_nseg : NULL;
        a = -1;
        for( s = s0; s <= s1; ++s ) {
            k = 0;
            v = s < s1 ? h[s] & ~M8_FB16_BG_FINE : 0;
            if( v != 0 ) {
                fine = f != NULL && f[s] ? M8_FB16_BG_FINE : 0;
                if( (g[s] & ~M8_FB16_BG_FINE) == v ) {
                    k = fine != 0 && (g[s] & M8_FB16_BG_FINE) == 0;
                } else if( g[s] == 0 || c[s] == (WORD)v ) {
                    k = 1;
                } else {
                    c[s] = (WORD)v;
                }
                if( k ) {
                    g[s] = v | fine;
                }
            }
            if( k && a < 0 ) {
                a = s;
            } else if( !k && a >= 0 ) {
                m8_fb16_bg_copy( y, a, s, 1 );
                a = -1;
            }
        }
    }
}

static void __far m8_fb16_bg_flush( void )
{
    if( m8_fb16_bgh != NULL ) {
        _fmemset( m8_fb16_bgh, 0, M8_FB16_BG_N * sizeof( DWORD ) );
        _fmemset( m8_fb16_bgc, 0, M8_FB16_BG_N * sizeof( WORD ) );
    }
}

/* DirectDraw takes off-screen rows (on != 0) or gives them back: either way
 * what the store held may have been drawn over. */
void __far m8_fb16_bg_lend( int on )
{
    m8_fb16_bg_lent = on != 0;
    m8_fb16_bg_flush();
}

/* Row y's longest one-colour run within l .. r - 1, from RAM, to *rl .. *rr (relative to l) and
 * *rc. The row is left in m8_fb16_src. Nothing is stored in the run loop: the cache writes
 * through to the slow bus. */
static void m8_fb16_longest( int y, int l, int r, int *rl, int *rr, WORD *rc )
{
    int     w = r - l;
    int     x;
    int     x0;
    int     cl = 0;
    int     cr = 0;
    WORD    cc = 0;

    m8_copy32( m8_fb16_sel, M8_FB16_ROWOFF( y ) + (DWORD)l * 2, (BYTE FAR *)m8_fb16_src,
               (WORD)(w * 2) );
    for( x0 = 0; x0 < w; x0 = x ) {
        WORD v = m8_fb16_src[x0];

        for( x = x0 + 1; x < w && m8_fb16_src[x] == v; ++x ) {
        }
        if( x - x0 > cr - cl ) {
            cl = x0;
            cr = x;
            cc = v;
        }
    }
    *rl = cl;
    *rr = cr;
    *rc = cc;
}

/* A group of changed rows is often one colour inside a frame: a box redrawn in a new colour,
 * a window's client area. Where the same longest run repeats down the most rows is that box;
 * it is worth a fill when it covers at least half the group (less, and the extra writes round
 * it cost more than the fill saves). Areas in 4x4 blocks, 16-bit: this segment cannot call the
 * 32-bit multiply. The middle row is looked at first, so a group with no long run costs one
 * row's read. Edges are made even: host words carry two pixels. */
int __far m8_fb16_box_far( int l, int t, int r, int b, int FAR *box, WORD FAR *c )
{
    int     w = r - l;
    int     y;
    int     cl;
    int     cr;
    WORD    cc;
    int     sl = 0;
    int     sr = 0;
    int     st = 0;
    WORD    sc = 0;
    int     bl = 0;
    int     br = 0;
    int     bt = 0;
    int     bb = 0;
    WORD    best = 0;
    WORD    bc = 0;
    WORD    half = (WORD)(w >> 2) * (WORD)((b - t) >> 2) / 2;
    WORD    a;

    if( w <= 0 || w > M8_FB16_MAXW || half == 0 ) {
        return( 0 );
    }
    m8_fb16_longest( (t + b) / 2, l, r, &cl, &cr, &cc );
    if( (cr - cl) * 2 < w ) {
        return( 0 );
    }
    for( y = t; y <= b; ++y ) {
        cl = cr = 0;
        if( y < b ) {
            m8_fb16_longest( y, l, r, &cl, &cr, &cc );
            if( (cr - cl) * 2 < w ) {
                cl = cr = 0;
            }
        }
        if( sr > sl && (cl != sl || cr != sr || cc != sc) ) {
            a = (WORD)((sr - sl) >> 2) * (WORD)((y - st) >> 2);
            if( a > best ) {
                best = a;
                bl = sl;
                br = sr;
                bt = st;
                bb = y;
                bc = sc;
            }
            sl = sr = 0;
        }
        if( sr <= sl && cr > cl ) {
            sl = cl;
            sr = cr;
            sc = cc;
            st = y;
        }
    }
    bl = (l + bl + 1) & ~1;
    br = (l + br) & ~1;
    if( best < half || br <= bl ) {
        return( 0 );
    }
    box[0] = bl;
    box[1] = bt;
    box[2] = br;
    box[3] = bb;
    *c = bc;
    return( 1 );
}

/* Runs only when the screen has been still, so it lives here, its helpers reached far. */
/* M8_ESC_FB16FINE, from M8FINE.EXE's timer: once nothing has been drawn for
 * M8_FB16_STILL ticks, the next rows of pieces the card shows as RAM holds them
 * (fingerprint set) but with the 4x4 dither go again with the fine one. A piece
 * both ways alike (a colour on a palette entry: most of a desktop) costs the CPU
 * only. out: pixels sent, pieces made fine, rows looked at, 1 once a whole pass
 * found nothing to do. */
static int      m8_fb16_fine_y;
static int      m8_fb16_fine_left;      /* pieces made fine since the pass began */

void __far m8_fb16_refine( DWORD FAR *out, int wake )
{
    BYTE    *coarse = m8_fb16_band;
    BYTE    *fine = m8_fb16_band + M8_FB16_MAXW;
    long    sent = 0;
    int     rows = 0;
    int     y;

    out[0] = out[1] = out[2] = out[3] = 0;
    if( wake && m8_fine_vxd == 0 ) {
        m8_fine_vxd = m8_fine_find( 0x1684, 0, m8_fine_name );
        if( m8_fine_vxd == (DWORD)(const char FAR *)m8_fine_name ) {
            m8_fine_vxd = 0;            /* ES:DI came back as passed: no such lookup */
        }
    }
    if( m8_fb16_hash == NULL || m8_fb16_fine == NULL || m8_fb16_sending || m8_fb16_depth ||
        m8_fb16_sel != m8_fb16_msel || m8_ov.on ||
        M8_FB16_TICKS - m8_fb16_drawn < M8_FB16_STILL ) {
        return;
    }
    if( m8_fb16_sending != 0 ) {
        ++m8_fb16_reenter;
    }
    ++m8_fb16_sending;
    while( sent < M8_FB16_FINE_PX && rows < m8_scr_y ) {
        DWORD FAR   *h;
        BYTE FAR    *fb;
        int         s;
        int         any = 0;
        int         run = -1;

        if( m8_fb16_fine_y >= m8_scr_y ) {
            m8_fb16_fine_y = 0;
            if( m8_fb16_fine_left == 0 ) {
                /* 2: armed, M8FINE waits for the event; 1: it asks again later */
                m8_fine_armed = wake && m8_fine_vxd != 0;
                m8_fine_work = 0;
                out[3] = m8_fine_armed ? 2 : 1;
                break;
            }
            m8_fb16_fine_left = 0;
        }
        y = m8_fb16_fine_y++;
        ++rows;
        h = m8_fb16_hash + (WORD)y * m8_fb16_nseg;
        fb = m8_fb16_fine + (WORD)y * m8_fb16_nseg;
        for( s = 0; s < m8_scr_x / M8_FB16_SEG_W; ++s ) {
            any |= h[s] != 0 && fb[s] == 0;
        }
        if( !any ) {
            continue;
        }
        m8_fb16_row_far( (BYTE FAR *)coarse, y, 0, m8_scr_x );
        m8_fb16_row_fine( (BYTE FAR *)fine, y, 0, m8_scr_x );
        m8_fb16_lift_far( 0, y, m8_scr_x, y + 1 );
        for( s = 0; s <= m8_scr_x / M8_FB16_SEG_W; ++s ) {
            int x = s * M8_FB16_SEG_W;
            int differ = 0;

            if( s < m8_scr_x / M8_FB16_SEG_W && h[s] != 0 && fb[s] == 0 ) {
                differ = _fmemcmp( coarse + x, fine + x, M8_FB16_SEG_W ) != 0;
                fb[s] = 1;
                ++out[1];
                ++m8_fb16_fine_left;
            }
            if( differ && run < 0 ) {
                run = x;
            } else if( !differ && run >= 0 ) {
                m8_fb16_write_far( run, y, x - run, 1, (BYTE FAR *)(fine + run), (WORD)(x - run) );
                sent += x - run;
                run = -1;
            }
        }
        m8_fb16_bg_keep( 0, y, m8_scr_x, y + 1 );
        m8_fb16_leave_far();
    }
    out[0] = sent;
    out[2] = rows;
    m8_fb16_stat[2] += sent;
    --m8_fb16_sending;
}
#pragma code_seg ( "_TEXT", "CODE" )

/* M8_ESC_FB16BATCH: M8DD32's flip in one call. `in` is a count, then that
 * many entries of six WORDs: op, l, t, r, b, arg. Ops: 0 send (arg as
 * m8_fb16_send_rect's `solid`); 1 fill with 5-6-5 colour arg, RAM not read;
 * 2 show buffer arg (0 the frame buffer, 1 the back buffer); 3 allocate the
 * back buffer, its linear address to *out (0: no memory); 4 free it; 5 the card
 * changed there behind the row fingerprints (Direct3D's triangles), so they are
 * dropped, or a later send would see RAM unchanged and leave those pixels. */
/* Take M8DD32's new description of the overlay; resend where it was and where
 * it is now. */
static void m8_ov_update( int l, int t, int r, int b )
{
    m8_ov_take();
    m8_fb16_whole = 1;
    if( r > l && b > t ) {
        m8_fb16_send( l, t, r, b );
    }
    if( m8_ov.on ) {
        m8_fb16_send( (int)m8_ov.dl, (int)m8_ov.dt, (int)m8_ov.dr, (int)m8_ov.db );
    }
    m8_fb16_whole = 0;
}

void m8_fb16_batch( const WORD FAR *in, DWORD FAR *out )
{
    const WORD FAR  *e = in + 1;
    WORD            n;
    int             l;
    int             t;
    int             r;
    int             b;

    /* Registers are written afresh at each flip: the shadows have been found
     * stale here (a black fill drawn white), cause not yet found. */
    m8_hw_forget();
    m8_fb16_active( 1 );
    for( n = in[0]; n > 0; --n, e += 6 ) {
        l = (short)e[1] < 0 ? 0 : (short)e[1];
        t = (short)e[2] < 0 ? 0 : (short)e[2];
        r = (short)e[3] > m8_scr_x ? m8_scr_x : (short)e[3];
        b = (short)e[4] > m8_scr_y ? m8_scr_y : (short)e[4];
        switch( e[0] ) {
        case 0:
            m8_fb16_send_rect( l, t, r, b, e[5] );
            break;
        case 1:
            if( r > l && b > t && m8_ov_hits( l, t, r, b ) ) {
                m8_fb16_whole = 1;
                m8_fb16_send( l, t, r, b );
                m8_fb16_whole = 0;
            } else if( r > l && b > t ) {
                m8_fb16_solid( l, t, r, b, e[5] );
            }
            break;
        case 2:
            m8_fb16_sel = (e[5] && m8_fb16_bsel) ? m8_fb16_bsel : m8_fb16_msel;
            break;
        case 3:
            if( m8_fb16_bmem == 0 ) {
                m8_fb16_bmem = m8_fb16_pageable( GMEM_SHARE, (DWORD)m8_scr_x * 2 * m8_scr_y );
                if( m8_fb16_bmem != 0 ) {
                    m8_fb16_bsel = FP_SEG( GlobalLock( m8_fb16_bmem ) );
                }
            }
            if( out != NULL ) {
                *out = m8_fb16_bsel ? GetSelectorBase( m8_fb16_bsel ) : 0;
            }
            break;
        case 4:
            m8_fb16_sel = m8_fb16_msel;
            if( m8_fb16_bmem != 0 ) {
                GlobalUnlock( m8_fb16_bmem );
                GlobalUnfix( m8_fb16_bmem );
                GlobalFree( m8_fb16_bmem );
                m8_fb16_bmem = 0;
                m8_fb16_bsel = 0;
            }
            break;
        case 5:
            if( r > l && b > t ) {
                m8_fb16_forget( l, t, r, b );
            }
            break;
        case 6:
            /* The overlay changed: l..b is where it was. */
            m8_ov_update( l, t, r, b );
            break;
        }
    }
}

/* The whole frame buffer to the card, after the mode is set: what the card
 * held, the pointer and its masks among it, is gone. A mode set does not clear
 * video memory, and the send takes a visible time row by row, so one fill first
 * or the old contents show as static at the new pitch. */
void __far m8_fb16_send_all( void )
{
    m8_fb16_bg_flush();
    m8_hw_set_palette( 0, 256, m8_fb16_pal );
    m8_cur_reset();
    m8_hw_fill( 0, 0, m8_scr_x, m8_scr_y, 0 );
    m8_fb16_forget( 0, 0, m8_scr_x, m8_scr_y );
    m8_fb16_send( 0, 0, m8_scr_x, m8_scr_y );
}
