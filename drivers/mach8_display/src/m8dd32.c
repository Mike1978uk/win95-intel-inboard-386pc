/* M8DD32.DLL: the 32-bit DirectDraw HAL (docs/mach8_directdraw_plan.md).
 *
 * Copyright (c) 2026 the win95-intel-inboard-386pc project. GPL-3.0-or-later.
 * The DriverInit hand-over follows JHRobotics' vmhal9x (MIT, see
 * LICENSE-MIT.txt).
 *
 * DDRAW loads this into the shared arena and calls DriverInit with the
 * linear address of dd16.c's block; the callbacks written there go into the
 * tables DDRAW reads.
 *
 * The 8514 half has no frame buffer the CPU can see, so a surface on the
 * card - the primary, or one in the off-screen heap below it - has its
 * address in a shadow in system RAM: Lock reads the locked rectangle from the
 * card into it, Unlock writes it back, both through PIX_TRANS as
 * m8_hw_read_rect and m8_hw_write_rect do. DDRAW holds the Win16 lock from a
 * Lock to its Unlock unless the application asks for DDLOCK_NOSYSLOCK, so
 * GDI's entries do not run in between; the engine set-up GDI's shadows
 * describe is forgotten afterwards, so its next call writes it again.
 */

#include <windows.h>
#include <conio.h>
#include <stddef.h>
#include <ddraw.h>
#include <string.h>
#include <stdarg.h>

#define M8DD_MARKER     0x44443855UL

/* m8d3d.c */
extern void m8d3d_init( DWORD *global, DWORD *callbacks, DWORD *driver_info );
extern int  m8d3d_replay( const RECT *erase, int erase_n, BYTE black, int dy, const short *v,
                         const WORD *index, const DWORD *rgb, int n );
extern DWORD m8d3d_stat[136];
extern void m8d3d_feed_finish( void );
extern void m8d3d_feed_stop( int site );
extern int m8d3d_lores_on( void );
extern BYTE m8d3d_index565( WORD p );
extern int m8d3d_half_on( void );
extern void m8d3d_feed_go( void );
extern int m8d3d_live( void );
extern void m8d3d_feed_close( void );
extern void m8d3d_q_add( unsigned port, unsigned value );
extern int  m8d3d_feed_blank;
extern DWORD m8d3d_feed_showms;
extern DWORD m8d3d_flip_why[6];

#define M8DD_DIRTY_MAX      8           /* m8.h M8_DD_RECTS */

/* m8.h M8_DDDESC; see m8dd_desc. */
typedef struct {
    int     known;
    int     filled;
    WORD    colour;
    WORD    pad;
    int     n;
    RECT    d[M8DD_DIRTY_MAX + 1];      /* one over: m8dd_dirty */
} M8DD_DESC;

/* The head of dd16.c's M8DD_SHARE. */
#pragma pack( push, 1 )
typedef struct {
    DWORD   dwSize;
    DWORD   marker;
    DWORD   hInstance;
    DWORD   hot;
    DWORD   width;
    DWORD   height;
    DWORD   pitch;
    DWORD   destroy_driver;
    DWORD   create_surface;
    DWORD   can_create_surface;
    DWORD   wait_vblank;
    DWORD   destroy_surface;
    DWORD   flip;
    DWORD   lock;
    DWORD   unlock;
    DWORD   blt;
    DWORD   shadow;
    DWORD   heap;
    DWORD   heap_top;
    DWORD   heap_rows;
    DWORD   fb16;
    DWORD   fb_lin;
    DWORD   gdi_lin;
    DWORD   d3d_global;
    DWORD   d3d_callbacks;
    DWORD   d3d_info;
    DWORD   scratch_top;
    DWORD   scratch_rows;
    DWORD   update_overlay;
    DWORD   set_overlay_position;
    DWORD   ov_on;              /* m8.h M8_OV, read by fb16.c at batch op 6 */
    DWORD   ov_lin;
    DWORD   ov_pitch;
    long    ov_sl, ov_st, ov_sr, ov_sb;
    long    ov_dl, ov_dt, ov_dr, ov_db;
    DWORD   ov_key;
    DWORD   vga;                /* 1: the VGA half is shown; m8dd_vga_* serve it */
    DWORD   vga_sent;           /* what A0000 holds, as m8dd_vga_send sent it */
    DWORD   vga_sent_ok;        /* 0: vga_sent is not what A0000 holds */
    DWORD   oneshadow;          /* 1: card rows from M8DD_PAGE1_Y share the shadow's from 0 */
    DWORD   shadow_size;        /* bytes locked for the shadow */
    M8DD_DESC desc[2];          /* m8dd_desc */
} M8DD_SHARE;

/* DDHAL_LOCKDATA and DDHAL_UNLOCKDATA as DDRAW passes them (Microsoft's
 * DD_LOCKDATA has the same order). Only the fields up to dwFlags are read. */
typedef struct {
    LPVOID  lpDD;
    LPVOID  lpDDSurface;
    DWORD   bHasRect;
    RECTL   rArea;
    LPVOID  lpSurfData;
    HRESULT ddRVal;
    LPVOID  Lock;
    DWORD   dwFlags;
} M8DD_LOCK;

typedef struct {
    LPVOID  lpDD;
    LPVOID  lpDDSurface;
    HRESULT ddRVal;
    LPVOID  Unlock;
} M8DD_UNLOCK;
#pragma pack( pop )

/* DDHAL_BLTDATA (Microsoft's DD_BLTDATA has the same order); DDBLTFX is
 * ddraw.h's own. With IsClipped, the destination is the dwRectCnt rectangles
 * at prDestRects, and rOrigDest and rOrigSrc are the blit before clipping. */
typedef struct {
    LPVOID  lpDD;
    LPVOID  lpDDDestSurface;
    RECTL   rDest;
    LPVOID  lpDDSrcSurface;
    RECTL   rSrc;
    DWORD   dwFlags;
    DWORD   dwROPFlags;
    DDBLTFX bltFX;
    HRESULT ddRVal;
    LPVOID  Blt;
    BOOL    IsClipped;
    RECTL   rOrigDest;
    RECTL   rOrigSrc;
    DWORD   dwRectCnt;
    LPRECT  prDestRects;
} M8DD_BLT;

/* Pixel data by string I/O: the C loop costs more per word than the port
 * does. ISA wait states pace the card's FIFO. Flat model, so ES = DS. */
extern void m8dd_outsw( const WORD *src, unsigned words );
#pragma aux m8dd_outsw =     "mov dx, 0E2E8h" "rep outsw"     parm [esi] [ecx] modify [esi ecx edx];

extern void m8dd_insw( WORD *dst, unsigned words );
#pragma aux m8dd_insw =     "mov dx, 0E2E8h" "rep insw"     parm [edi] [ecx] modify [edi ecx edx];

typedef char m8dd_fx_size[sizeof( DDBLTFX ) == 100 ? 1 : -1];
typedef char m8dd_fill_at[offsetof( DDBLTFX, dwFillColor ) == 80 ? 1 : -1];

/* DDHAL_CREATESURFACEDATA, DDHAL_DESTROYSURFACEDATA, DDHAL_DESTROYDRIVERDATA. */
typedef struct {
    LPVOID  lpDD;
    LPVOID  lpDDSurfaceDesc;
    LPVOID  *lplpSList;
    DWORD   dwSCnt;
    HRESULT ddRVal;
    LPVOID  CreateSurface;
} M8DD_CREATE;

typedef struct {
    LPVOID  lpDD;
    LPVOID  lpDDSurface;
    HRESULT ddRVal;
    LPVOID  DestroySurface;
} M8DD_DESTROY;

typedef struct {
    LPVOID  lpDD;
    HRESULT ddRVal;
    LPVOID  DestroyDriver;
} M8DD_DESTROYDRV;

/* A surface's global part is the second pointer of its local part (ddrawi.h,
 * DirectX 7 DDK). A surface is on the card when its fpVidMem is in the shadow
 * (the primary, then the heap) with the screen's pitch; any other, or a
 * layout not as read here, goes back to DDRAW. */
#define M8DD_LCL_GBL        4
#define M8DD_LCL_FLAGS      28
#define M8DD_LCL_CAPS       32
#define M8DD_LCL_CKSRCBLT   60          /* DDCOLORKEY ddckCKSrcBlt */
#define M8DD_LCL_CKSRCOVL   76          /* DDCOLORKEY ddckCKSrcOverlay, overlay surfaces only */
#define M8DD_GBL_VIDMEM     20
#define M8DD_GBL_PITCH      24
#define M8DD_GBL_HEIGHT     28          /* WORD */
#define M8DD_GBL_WIDTH      30          /* WORD */
#define M8DD_GBL_PF_FLAGS   44          /* ddpfSurface.dwFlags */
#define M8DD_GBL_PF_BITS    52          /* ddpfSurface.dwRGBBitCount */
#define M8DD_GBL_PF_GMASK   60          /* ddpfSurface.dwGBitMask */
#define M8DD_HASPIXELFORMAT 0x00002000UL /* else the surface is in the primary's format */

#define DDHAL_DRIVER_NOTHANDLED 0
#define DDHAL_DRIVER_HANDLED    1
#define M8DD_DDERR_GENERIC      0x80004005L

/* M8_HOT (m8.h), at the offsets blt.asm reads it by. */
#define H_ROOM          4
#define H_ROOM_OK       8
#define H_DP_OK         9
#define H_HW_OFF        11
#define H_BUSY          12
#define H_RD_OK         15
#define H_MM_W          24
#define H_MM_H          26
#define H_SH_OK         28
#define H_SH_COUNT      12

/* m8.h */
#define M8_CUR_Y            0x82E8
#define M8_CUR_X            0x86E8
#define M8_MAJ_AXIS_PCNT    0x96E8
#define M8_GP_STAT          0x9AE8
#define M8_CMD              0x9AE8
#define M8_WRT_MASK         0xAAE8
#define M8_RD_MASK          0xAEE8
#define M8_FRGD_MIX         0xBAE8
#define M8_MULTIFUNC_CNTL   0xBEE8
#define M8_PIX_TRANS        0xE2E8
#define M8_EXT_FIFO_STATUS  0x9AEE
#define M8_DP_CONFIG        0xCEEE
#define M8_EXT_SCISSOR_L    0xDAEE
#define M8_EXT_SCISSOR_T    0xDEEE
#define M8_EXT_SCISSOR_R    0xE2EE
#define M8_EXT_SCISSOR_B    0xE6EE
#define M8_EXT_SCISSOR_MIN  0x0800
#define M8_EXT_SCISSOR_MAX  0x07FF
#define M8_DP_8514          0x2211
#define M8_GP_DATA_READY    0x0100
#define M8_GP_BUSY          0x0200
#define M8_MF_MIN_AXIS      0x0000
#define M8_MF_PIX_CNTL      0xA000
#define M8_MIX_HOST_REPLACE 0x0047
#define M8_CMD_HOST_WRITE   0x53B1
#define M8_CMD_HOST_READ    0x53B0
#define M8_FRGD_COLOR       0xA6E8
#define M8_DESTX_DIASTP     0x8EE8
#define M8_DESTY_AXSTP      0x8AE8
#define M8_MIX_FRGD_REPLACE 0x0027
#define M8_MIX_VRAM_REPLACE 0x0067
#define M8_CMD_FILL         0x40F3
#define M8_CMD_BLIT         0xC0F3      /* x and y increasing */
#define M8_CMD_INC_X        0x0020
#define M8_CMD_INC_Y        0x0080
#define M8DD_SRCCOPY        0x00CC0020UL
#define M8_WAIT_LIMIT       60000u
#define M8_XROW_WORDS       513         /* the widest mode, one word over for an odd start */
#define M8_ESC_DDLEND       0x4D39      /* m8.h */
#define M8DD_HELD_MAX       8
/* m8.h: the extended blit, for a colour-keyed copy. */
#define M8_DP_VRAM_BLIT     0x6011
#define M8_ALU_FG_FN        0xBAEE
#define M8_ALU_BG_FN        0xB6EE
#define M8_SRC_CMP_FN       0x92EE
#define M8_SRC_CMP_COLOR    0xEAEE
#define M8_SRC_Y_DIR        0xC2EE
#define M8_DEST_X_START     0xA6EE
#define M8_DEST_X_END       0xAAEE
#define M8_DEST_Y_END       0xAEEE
#define M8_SRC_X_START      0xB2EE
#define M8_SRC_X_END        0xBEEE
#define M8_MIX_REPLACE      0x0007
#define M8_MIX_LEAVE        0x0003

static HINSTANCE    m8dd_inst;
static M8DD_SHARE   *m8dd;

static BYTE *m8dd_row( long y );

/* A surface on the card: its card position and size. */
typedef struct {
    int     x;
    int     y;
    int     w;
    int     h;
} M8DD_SURF;

/* The rectangles Unlock writes back, card coordinates with even x and width. */
typedef struct {
    LPVOID  lcl;
    RECT    r;
    int     fill;               /* the one colour every locked row held, or -1 */
} M8DD_HELD;

static M8DD_HELD    m8dd_held[M8DD_HELD_MAX];
static DWORD        m8dd_held_sum[M8DD_HELD_MAX][1024];

/* At 8 bpp a Lock reads the card back into the shadow, about a second for a whole 640x480
 * screen on the 5160's bus, and Unlock writes it back. The shadow keeps matching the card
 * until something else draws there: GDI (its counters), the HAL's engine writes, or a Blt
 * here (m8dd_card_gen). While none has, a Lock inside the matched rectangle reads nothing;
 * Unlock sends only the rows whose hash changed. */
#define M8_ESC_STATS        0x4D41      /* m8.h */

static RECT         m8dd_synced;
static DWORD        m8dd_sync_epoch;
static DWORD        m8dd_card_gen;

/* The last fill, while nothing else has drawn there: a Lock inside it starts from one colour,
 * so its Unlock sends only each changed run's span of other colours. */
static RECT         m8dd_fill_r;
static int          m8dd_fill_on;
static BYTE         m8dd_fill_c;

/* A display DC for the driver's escapes, one per process, kept for its life: GetDC and ReleaseDC
 * are each a thunk into 16-bit USER that waits for the Win16 lock, on every send. The DLL's data
 * is shared by every process and a DC is freed with the process that made it, so each process has
 * its own entry, cleared when it detaches. */
#define M8DD_DCS    8

static struct { DWORD pid; HDC dc; } m8dd_dcs[M8DD_DCS];

HDC m8dd_dc( void )
{
    DWORD   pid = GetCurrentProcessId();
    int     i;
    int     free_i = -1;

    for( i = 0; i < M8DD_DCS; ++i ) {
        if( m8dd_dcs[i].dc != NULL && m8dd_dcs[i].pid == pid ) {
            return( m8dd_dcs[i].dc );
        }
        if( m8dd_dcs[i].dc == NULL && free_i < 0 ) {
            free_i = i;
        }
    }
    if( free_i < 0 ) {
        /* Full: a process that ended without detaching holds an entry. */
        static int next;
        free_i = next;
        next = (next + 1) % M8DD_DCS;
    }
    m8dd_dcs[free_i].pid = pid;
    m8dd_dcs[free_i].dc = CreateDC( "DISPLAY", NULL, NULL, NULL );
    return( m8dd_dcs[free_i].dc );
}

static void m8dd_dc_forget( void )
{
    DWORD   pid = GetCurrentProcessId();
    int     i;

    for( i = 0; i < M8DD_DCS; ++i ) {
        if( m8dd_dcs[i].pid == pid ) {
            m8dd_dcs[i].dc = NULL;
        }
    }
}

static DWORD m8dd_epoch( void )
{
    DWORD   gdi[20];
    DWORD   v = m8d3d_stat[25] + m8dd_card_gen;
    HDC     dc = m8dd_dc();
    int     i;
    int     ok = 0;

    if( dc != NULL ) {
        ok = ExtEscape( dc, M8_ESC_STATS, 0, NULL, sizeof( gdi ), (LPSTR)gdi ) > 0;
    }
    if( !ok ) {
        return( GetTickCount() ^ 0x5A5A5A5AUL );
    }
    for( i = 0; i < 20; ++i ) {
        v += gdi[i] * (DWORD)(2 * i + 1);
    }
    return( v );
}

/* No multiply: an imul per dword cost more than reading the row from RAM (card 11-17). The sum
 * catches any changed value, the rotated running xor where it moved to. */
static DWORD m8dd_row_hash( const BYTE *p, int w )
{
    const DWORD *d = (const DWORD *)p;
    DWORD       a = 0x9E3779B9UL;
    DWORD       b = (DWORD)w;
    int         i;

    for( i = 0; i < w / 4; ++i ) {
        a += d[i];
        b = ((b << 5) | (b >> 27)) ^ a;
    }
    if( w & 2 ) {
        a += *(const WORD *)(p + (w & ~3));
        b = ((b << 5) | (b >> 27)) ^ a;
    }
    return( a ^ b );
}

static void m8dd_forget( BYTE *hot );
static DWORD m8dd_ticks( void );

/* m8hw.c's m8_engine_init, compare off included: a reset does not clear the compare. */
static const WORD m8dd_engine_init[][2] = {
    { 0x76EE, 0x0080 }, { 0x6EEE, 0x0000 }, { 0x72EE, 0x0000 }, { 0xB2E8, 0x0000 },
    { M8_WRT_MASK, 0x00FF }, { M8_RD_MASK, 0x00FF }, { 0xB6EE, 0x0002 },
    { 0xDAEE, 0x0800 }, { 0xDEEE, 0x0800 }, { 0xE2EE, 0x07FF }, { 0xE6EE, 0x07FF },
    { M8_DP_CONFIG, 0x2211 }, { M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL }, { M8_SRC_CMP_FN, 0 },
};

static int m8dd_idle( void )
{
    unsigned n;
    int      i;

    for( n = 0; n < M8_WAIT_LIMIT; ++n ) {
        if( inpw( M8_EXT_FIFO_STATUS ) == 0 && !(inpw( M8_GP_STAT ) & M8_GP_BUSY) ) {
            return( 1 );
        }
    }
    /* Wedged: a transfer left unfinished, or a locked FIFO, which ignores every write until the
     * engine is reset (guide 8-14). The 16-bit driver resets here too; without it every entry
     * would wait out the limit again. The caller drops its work; the next wait succeeds. */
    outpw( 0x42E8, 0x900F );                /* SUBSYS_CNTL: engine reset */
    outpw( 0x42E8, 0x500F );
    for( i = 0; i < sizeof( m8dd_engine_init ) / sizeof( m8dd_engine_init[0] ); ++i ) {
        outpw( m8dd_engine_init[i][0], m8dd_engine_init[i][1] );
    }
    if( m8dd != NULL ) {
        m8dd_forget( (BYTE *)m8dd->hot );
    }
    return( 0 );
}

/* GDI's engine shadows say nothing true after this HAL has used the engine. */
static void m8dd_forget( BYTE *hot )
{
    int i;

    for( i = 0; i < H_SH_COUNT; ++i ) {
        hot[H_SH_OK + i] = 0;
    }
    *(short *)(hot + H_ROOM) = 0;
    hot[H_ROOM_OK] = 0;
    hot[H_DP_OK] = 0;
    hot[H_RD_OK] = 0;
    *(WORD *)(hot + H_MM_W) = 0;
    *(WORD *)(hot + H_MM_H) = 0;
}

/* The card rectangle `r` between the card and the shadow, from an idle
 * engine; the engine is idle again after a write, as a colour write while it
 * still takes host data would be taken as pixels (guide 8-14). */
static int m8dd_transfer( const RECT *r, int to_card )
{
    BYTE    *hot = (BYTE *)m8dd->hot;
    WORD    *row;
    int     w = r->right - r->left;
    int     h = r->bottom - r->top;
    int     y;
    int     ok = 0;
    unsigned n;
    LARGE_INTEGER t0;
    LARGE_INTEGER t1;

    if( hot[H_HW_OFF] || w <= 0 || h <= 0 ) {
        return( hot[H_HW_OFF] == 0 );
    }
    QueryPerformanceCounter( &t0 );
    /* The interrupt-time cursor defers its move while this is set. */
    hot[H_BUSY] = 1;
    if( m8dd_idle() ) {
        outpw( M8_WRT_MASK, 0x00FF );
        outpw( M8_RD_MASK, 0x00FF );
        outpw( M8_DP_CONFIG, M8_DP_8514 );
        outpw( M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL );
        outpw( M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_MIN );
        outpw( M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_MIN );
        outpw( M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_MAX );
        outpw( M8_EXT_SCISSOR_B, M8_EXT_SCISSOR_MAX );
        outpw( M8_FRGD_MIX, M8_MIX_HOST_REPLACE );
        outpw( M8_CUR_X, r->left );
        outpw( M8_CUR_Y, r->top );
        outpw( M8_MAJ_AXIS_PCNT, w - 1 );
        outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | (h - 1) );
        outpw( M8_CMD, to_card ? M8_CMD_HOST_WRITE : M8_CMD_HOST_READ );
        if( to_card ) {
            for( y = r->top; y < r->bottom; ++y ) {
                row = (WORD *)((DWORD)m8dd_row( y ) + r->left);
                m8dd_outsw( row, w / 2 );
            }
            ok = m8dd_idle();
        } else {
            /* A read of PIX_TRANS before DATA_READY locks the FIFO (guide 8-14). */
            for( n = 0; n < M8_WAIT_LIMIT; ++n ) {
                if( inpw( M8_GP_STAT ) & M8_GP_DATA_READY ) {
                    break;
                }
            }
            if( n < M8_WAIT_LIMIT ) {
                for( y = r->top; y < r->bottom; ++y ) {
                    row = (WORD *)((DWORD)m8dd_row( y ) + r->left);
                    m8dd_insw( row, w / 2 );
                }
                ok = 1;
            }
        }
    }
    m8dd_forget( hot );
    hot[H_BUSY] = 0;
    QueryPerformanceCounter( &t1 );
    m8d3d_stat[76] += t1.LowPart - t0.LowPart;
    return( ok );
}

/* [diag] trace=1 in C:\M8D3D.INI: one line per DirectDraw and Direct3D set-up step to
 * C:\M8TRACE.TXT, written through, so a run that hangs leaves its last step on disk. Opening the
 * file each time is slow: set-up steps only, and the first Flips. */
static int m8dd_trace_on = -1;

void m8dd_trace( const char *fmt, ... )
{
    char    b[200];
    HANDLE  f;
    DWORD   n;
    va_list a;

    if( m8dd_trace_on < 0 ) {
        m8dd_trace_on = (int)GetPrivateProfileInt( "diag", "trace", 0, "C:\\M8D3D.INI" );
    }
    if( !m8dd_trace_on ) {
        return;
    }
    va_start( a, fmt );
    n = (DWORD)wvsprintfA( b, fmt, a );
    va_end( a );
    b[n++] = '\r';
    b[n++] = '\n';
    f = CreateFileA( "C:\\M8TRACE.TXT", GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                     FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL );
    if( f == INVALID_HANDLE_VALUE ) {
        return;
    }
    SetFilePointer( f, 0, NULL, FILE_END );
    WriteFile( f, b, n, &n, NULL );
    CloseHandle( f );
}

/* At 8 bpp a flip chain's back buffer is the card's second page (m8dd_create8_flip): its gbl,
 * the rows its surfaces reach, and the page shown. */
static BYTE     *m8dd_flip8_back;
static DWORD    m8dd_flip8_rows;
static int      m8dd_flip8_page;
static int      m8dd_flip8_traced;

/* A fill of a whole flip-chain page is held back: the shadow takes it, and the page goes to the
 * card at Flip, or before anything reads or draws there, as only the rows that differ from what
 * the card holds. Per page and row: the card's row hash and the columns [l, r) holding other
 * than the page's background colour, valid while m8dd_card_known[p] and the epoch is
 * m8dd_card_epoch[p]. A program redrawing much the same frame then sends its changes, not the
 * background or its unchanged text. */
#define M8DD_DFR_ROWS   480
#define M8DD_DFR_COLS   640
#define M8DD_PAGE1_Y        512

/* Card row y in the shadow. With m8dd->oneshadow (dd16.c, [ddraw] oneshadow=1) the second page's
 * rows are the first page's, so a flip chain draws both pages in one block of RAM. */
static BYTE *m8dd_row( long y )
{
    if( m8dd->oneshadow && y >= M8DD_PAGE1_Y ) {
        y -= M8DD_PAGE1_Y;
    }
    return( (BYTE *)(m8dd->shadow + (DWORD)y * m8dd->pitch) );
}
static int      m8dd_dfr_on[2];
static BYTE     m8dd_dfr_c[2];
static int      m8dd_card_known[2];
/* Page p's shadow unwritten since its flush recorded its extents, so a clear need only wipe those.
 * Any Lock on the page or any Blt but the held clear (DDRAW may emulate it into the shadow) ends it. */
static int      m8dd_shadow_clean[2];
static BYTE     m8dd_card_bg[2];
static DWORD    m8dd_card_epoch[2];
static DWORD    m8dd_card_sum[2][M8DD_DFR_ROWS];
static WORD     m8dd_card_l[2][M8DD_DFR_ROWS];
static WORD     m8dd_card_r[2][M8DD_DFR_ROWS];

static int m8dd_dfr_page( const RECT *c );
static int m8dd_dfr_flush( int p );
static int m8dd_dfr_flush_all( void );

static int m8dd_surf( LPVOID lcl, M8DD_SURF *s )
{
    BYTE    *gbl;
    DWORD   f;
    DWORD   off;
    DWORD   rows;
    DWORD   srows;

    if( lcl == NULL ) {
        return( 0 );
    }
    gbl = *(BYTE **)((BYTE *)lcl + M8DD_LCL_GBL);
    if( gbl == NULL || *(long *)(gbl + M8DD_GBL_PITCH) != (long)m8dd->pitch ) {
        return( 0 );
    }
    f = *(DWORD *)(gbl + M8DD_GBL_VIDMEM);
    rows = m8dd->heap_rows ? m8dd->heap_top + m8dd->heap_rows : m8dd->height;
    if( rows < m8dd_flip8_rows ) {
        rows = m8dd_flip8_rows;
    }
    srows = rows;
    if( m8dd->oneshadow && srows > M8DD_PAGE1_Y ) {
        srows = srows > 2 * M8DD_PAGE1_Y ? srows - M8DD_PAGE1_Y : M8DD_PAGE1_Y;
    }
    if( f < m8dd->shadow || f - m8dd->shadow >= m8dd->pitch * srows ) {
        return( 0 );
    }
    off = f - m8dd->shadow;
    s->x = off % m8dd->pitch;
    s->y = off / m8dd->pitch;
    if( m8dd->oneshadow ) {
        /* Both chain surfaces start at the shadow's first row: the primary is the page shown,
         * the back buffer the other. DDRAW keeps the primary's caps on the surface shown. */
        if( m8dd_flip8_back != NULL && f == m8dd->shadow ) {
            int shown = (*(DWORD *)((BYTE *)lcl + M8DD_LCL_CAPS) & DDSCAPS_PRIMARYSURFACE) != 0;

            s->y = (shown ? m8dd_flip8_page : !m8dd_flip8_page) ? M8DD_PAGE1_Y : 0;
        } else if( s->y >= M8DD_PAGE1_Y ) {
            s->y += M8DD_PAGE1_Y;
        }
    }
    s->w = *(WORD *)(gbl + M8DD_GBL_WIDTH);
    s->h = *(WORD *)(gbl + M8DD_GBL_HEIGHT);
    if( s->x + s->w > (int)m8dd->pitch || s->y + s->h > (int)rows ) {
        return( 0 );
    }
    return( 1 );
}

/* `r` (surface coordinates) clipped to the surface and moved to the card. */
static void m8dd_to_card( RECT *c, const RECTL *r, const M8DD_SURF *s )
{
    c->left = (r->left < 0 ? 0 : r->left) + s->x;
    c->top = (r->top < 0 ? 0 : r->top) + s->y;
    c->right = (r->right > s->w ? s->w : r->right) + s->x;
    c->bottom = (r->bottom > s->h ? s->h : r->bottom) + s->y;
}

static DWORD m8dd_lock16( M8DD_LOCK *ld );
static DWORD m8dd_unlock16( M8DD_UNLOCK *ud );

/* The locked rectangle, clipped to the surface; host transfers move two
 * pixels a word, so its left edge goes down and its right edge up to even. */
static int m8dd_tex_lock( M8DD_LOCK *ld );
static int m8dd_tex_unlock( M8DD_UNLOCK *ud );
static int m8dd_tex_of_lcl( LPVOID lcl );
static DWORD m8dd_tex_blt( M8DD_BLT *bd );

DWORD __stdcall m8dd_lock( M8DD_LOCK *ld )
{
    M8DD_SURF   s;
    RECTL       all;
    RECT        r;
    int         k;

    if( m8dd->fb16 ) {
        if( (k = m8dd_tex_lock( ld )) >= 0 ) {
            return( (DWORD)k );
        }
        return( m8dd_lock16( ld ) );
    }
    m8d3d_feed_stop( 0 );
    if( !m8dd_surf( ld->lpDDSurface, &s ) ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( k = 0; k < M8DD_HELD_MAX && m8dd_held[k].lcl != NULL; ++k ) {
    }
    if( k == M8DD_HELD_MAX ) {
        ld->ddRVal = M8DD_DDERR_GENERIC;
        return( DDHAL_DRIVER_HANDLED );
    }
    all.left = 0;
    all.top = 0;
    all.right = s.w;
    all.bottom = s.h;
    m8dd_to_card( &r, ld->bHasRect ? &ld->rArea : &all, &s );
    /* One shadow: a page still held for Flip is in the RAM this Lock hands out; it goes first. */
    if( m8dd->oneshadow && m8dd_flip8_back != NULL ) {
        m8dd_dfr_flush( r.top < M8DD_PAGE1_Y );
    }
    ++m8d3d_stat[72];
    m8d3d_stat[83] += !ld->bHasRect;
    ld->lpSurfData = (LPVOID)((DWORD)m8dd_row( r.top ) + r.left);
    if( r.top < M8DD_DFR_ROWS ) {
        m8dd_shadow_clean[0] = 0;
    }
    if( r.bottom > M8DD_PAGE1_Y ) {
        m8dd_shadow_clean[1] = 0;
    }
    r.left &= ~1;
    r.right = (r.right + 1) & ~1;
    {
        DWORD   e = m8dd_epoch();
        int     y;

        m8dd_held[k].fill = -1;
        if( e == m8dd_sync_epoch && r.left >= m8dd_synced.left && r.top >= m8dd_synced.top &&
            r.right <= m8dd_synced.right && r.bottom <= m8dd_synced.bottom ) {
            ++m8d3d_stat[94];
            if( m8dd_fill_on && r.left >= m8dd_fill_r.left && r.top >= m8dd_fill_r.top &&
                r.right <= m8dd_fill_r.right && r.bottom <= m8dd_fill_r.bottom ) {
                m8dd_held[k].fill = m8dd_fill_c;
            }
        } else {
            /* A held page has to be on the card before the card is read. */
            m8dd_dfr_flush_all();
            m8dd_fill_on = 0;
            m8d3d_stat[73] += (DWORD)(r.right - r.left) * (r.bottom - r.top);
            if( !m8dd_transfer( &r, 0 ) ) {
                ld->ddRVal = M8DD_DDERR_GENERIC;
                return( DDHAL_DRIVER_HANDLED );
            }
            if( e == m8dd_sync_epoch ) {
                UnionRect( &m8dd_synced, &m8dd_synced, &r );
            } else {
                m8dd_synced = r;
            }
            m8dd_sync_epoch = e;
        }
        /* A held page's Unlock sends nothing, so it needs no row hashes; if the page is sent before
         * the Unlock, stale hashes only make the Unlock send rows it could have skipped. */
        y = m8dd_dfr_page( &r );
        if( y < 0 || !m8dd_dfr_on[y] ) {
            for( y = r.top; y < r.bottom && y - r.top < 1024; ++y ) {
                m8dd_held_sum[k][y - r.top] = m8dd_row_hash( (const BYTE *)((DWORD)m8dd_row( y )) + r.left, r.right - r.left );
            }
        }
    }
    m8dd_held[k].lcl = ld->lpDDSurface;
    m8dd_held[k].r = r;
    ld->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* Narrow run's columns to where its rows hold anything but colour c, even x and width. */
static void m8dd_span( RECT *run, BYTE c )
{
    long        y;
    int         l = run->right;
    int         r = run->left;
    int         x;
    const BYTE  *p;

    for( y = run->top; y < run->bottom; ++y ) {
        p = (const BYTE *)((DWORD)m8dd_row( y ));
        for( x = run->left; x < l && p[x] == c; ++x ) {
        }
        if( x < l ) {
            l = x;
        }
        for( x = run->right - 1; x >= r && p[x] == c; --x ) {
        }
        if( x + 1 > r ) {
            r = x + 1;
        }
    }
    if( r <= l ) {
        run->right = run->left;
        return;
    }
    run->left = l & ~1;
    run->right = (r + 1) & ~1;
}

static int m8dd_plain( WORD mix );
static int m8dd_rect( const RECT *d, int copy, int sx, int sy );
static int m8dd_rowcheck = -1;

DWORD __stdcall m8dd_unlock( M8DD_UNLOCK *ud )
{
    M8DD_SURF   s;
    int         k;

    if( m8dd->fb16 ) {
        if( (k = m8dd_tex_unlock( ud )) >= 0 ) {
            return( (DWORD)k );
        }
        return( m8dd_unlock16( ud ) );
    }
    m8d3d_feed_stop( 1 );
    if( !m8dd_surf( ud->lpDDSurface, &s ) ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( k = M8DD_HELD_MAX - 1; k >= 0 && m8dd_held[k].lcl != ud->lpDDSurface; --k ) {
    }
    if( k < 0 ) {
        ud->ddRVal = M8DD_DDERR_GENERIC;
        return( DDHAL_DRIVER_HANDLED );
    }
    ++m8d3d_stat[74];
    {
        const RECT  *h = &m8dd_held[k].r;
        int         valid = m8dd_epoch() == m8dd_sync_epoch;
        int         ok = 1;
        int         y = h->top;
        int         p = m8dd_dfr_page( h );

        static BYTE snd[1024];
        static BYTE dup[1024];
        DWORD       rh;
        DWORD       prev = 0;
        int         w = h->right - h->left;
        int         ndup = 0;
        int         i;

        /* A held page goes to the card at Flip; until then the shadow is the page. */
        if( p >= 0 && m8dd_dfr_on[p] ) {
            y = h->bottom;
        }
        /* Rows changed since Lock are sent, except one equal to the row above: that goes as an
         * engine copy of it once the sends are done, 7 writes against a row of PIX_TRANS words.
         * A frame shown doubled (Doom 95's 320x200 at 640x400) crosses the bus once a row pair.
         * Rows past the 1024 hashed are always sent. */
        for( i = 0; y < h->bottom && i < h->bottom - h->top && i < 1024; ++i ) {
            const BYTE *r = (const BYTE *)((DWORD)m8dd_row( h->top + i )) + h->left;

            rh = m8dd_row_hash( r, w );
            dup[i] = i > 0 && rh != m8dd_held_sum[k][i] && rh == prev &&
                     memcmp( r, (const BYTE *)((DWORD)m8dd_row( h->top + i - 1 )) + h->left, w ) == 0;
            snd[i] = rh != m8dd_held_sum[k][i] && !dup[i];
            ndup += dup[i];
            prev = rh;
        }
        /* Runs of rows to send, each one transfer. */
        while( ok && y < h->bottom ) {
            RECT    run;

            if( y - h->top < 1024 && !snd[y - h->top] ) {
                ++y;
                continue;
            }
            run = *h;
            run.top = y;
            while( y < h->bottom && (y - h->top >= 1024 || snd[y - h->top]) ) {
                ++y;
            }
            run.bottom = y;
            if( m8dd_held[k].fill >= 0 ) {
                m8dd_span( &run, (BYTE)m8dd_held[k].fill );
                if( run.right <= run.left ) {
                    continue;
                }
            }
            m8d3d_stat[75] += (DWORD)(run.right - run.left) * (run.bottom - run.top);
            ok = m8dd_transfer( &run, 1 );
        }
        /* Top down: the row above is final on the card, unchanged, sent or copied itself. */
        if( ok && ndup > 0 ) {
            BYTE    *hot = (BYTE *)m8dd->hot;

            /* [diag] rowcheck=1: each copied row read back from the card into the shadow and
             * compared with the row above; [131] rows read, [132] that differed. rowcheck=2
             * copies from two rows up instead, so the check is seen to fail. */
            if( m8dd_rowcheck < 0 ) {
                m8dd_rowcheck = (int)GetPrivateProfileInt( "diag", "rowcheck", 0, "C:\\M8D3D.INI" );
            }
            hot[H_BUSY] = 1;
            ok = m8dd_plain( M8_MIX_VRAM_REPLACE );
            for( i = 1; ok && i < h->bottom - h->top && i < 1024; ++i ) {
                RECT    d;

                if( dup[i] ) {
                    SetRect( &d, h->left, h->top + i, h->right, h->top + i + 1 );
                    ok = m8dd_rect( &d, 1, h->left, h->top + i - (m8dd_rowcheck == 2 && i >= 2 ? 2 : 1) );
                }
            }
            m8dd_forget( hot );
            hot[H_BUSY] = 0;
            m8d3d_stat[128] += ndup;
            for( i = 1; ok && m8dd_rowcheck > 0 && i < h->bottom - h->top && i < 1024; ++i ) {
                RECT    d;

                if( dup[i] ) {
                    SetRect( &d, h->left, h->top + i, h->right, h->top + i + 1 );
                    ok = m8dd_transfer( &d, 0 );
                    ++m8d3d_stat[131];
                    m8d3d_stat[132] += memcmp( (const BYTE *)((DWORD)m8dd_row( h->top + i )) + h->left,
                                               (const BYTE *)((DWORD)m8dd_row( h->top + i - 1 )) + h->left, w ) != 0;
                }
            }
        }
        m8dd_fill_on = 0;
        ud->ddRVal = ok ? DD_OK : M8DD_DDERR_GENERIC;
        if( valid && ok ) {
            m8dd_sync_epoch = m8dd_epoch();
        } else {
            SetRectEmpty( &m8dd_synced );
        }
    }
    m8dd_held[k].lcl = NULL;
    return( DDHAL_DRIVER_HANDLED );
}

/* The plain 8514 data path with no clip and this mix, from an idle engine. */
static int m8dd_plain( WORD mix )
{
    if( !m8dd_idle() ) {
        return( 0 );
    }
    outpw( M8_WRT_MASK, 0x00FF );
    outpw( M8_RD_MASK, 0x00FF );
    outpw( M8_DP_CONFIG, M8_DP_8514 );
    outpw( M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL );
    outpw( M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_MIN );
    outpw( M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_MIN );
    outpw( M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_MAX );
    outpw( M8_EXT_SCISSOR_B, M8_EXT_SCISSOR_MAX );
    outpw( M8_FRGD_MIX, mix );
    return( 1 );
}

/* One rectangle: a fill, or a copy from (sx, sy) in the direction that reads
 * every source pixel before it is overwritten. It waits for room for its
 * seven writes as m8_fifo_need( 7 ) does: EXT_FIFO_STATUS bit 15 - 7 clear
 * (guide 9-16). */
static int m8dd_rect( const RECT *d, int copy, int sx, int sy )
{
    int     w = d->right - d->left;
    int     h = d->bottom - d->top;
    int     dx = d->left;
    int     dy = d->top;
    WORD    cmd = M8_CMD_BLIT;
    unsigned n;

    if( w <= 0 || h <= 0 ) {
        return( 1 );
    }
    for( n = 0; n < M8_WAIT_LIMIT && (inpw( M8_EXT_FIFO_STATUS ) & (0x8000 >> 7)); ++n ) {
    }
    if( n == M8_WAIT_LIMIT ) {
        return( 0 );
    }
    if( copy ) {
        if( dy > sy ) {
            cmd &= ~M8_CMD_INC_Y;
            sy += h - 1;
            dy += h - 1;
        } else if( dy == sy && dx > sx ) {
            cmd &= ~M8_CMD_INC_X;
            sx += w - 1;
            dx += w - 1;
        }
        outpw( M8_CUR_X, sx );
        outpw( M8_CUR_Y, sy );
        outpw( M8_DESTX_DIASTP, dx );
        outpw( M8_DESTY_AXSTP, dy );
    } else {
        outpw( M8_CUR_X, dx );
        outpw( M8_CUR_Y, dy );
        cmd = M8_CMD_FILL;
    }
    outpw( M8_MAJ_AXIS_PCNT, w - 1 );
    outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | (h - 1) );
    outpw( M8_CMD, cmd );
    return( 1 );
}

/* One rectangle copied from (sx, sy) with the source's pixels of colour
 * `key` left out, as m8hw.c m8_hw_copy_keyed: the extended blit, left to right
 * and top down (the source is another surface, so the two never overlap).
 * Its set-up is extended registers, written from an empty FIFO; it restores
 * the plain data path's DP_CONFIG and turns the compare off behind it. */
static int m8dd_key_rect( const RECT *d, int sx, int sy, BYTE key )
{
    int     w = d->right - d->left;
    int     h = d->bottom - d->top;

    if( w <= 0 || h <= 0 ) {
        return( 1 );
    }
    if( !m8dd_idle() ) {
        return( 0 );
    }
    outpw( M8_DP_CONFIG, M8_DP_VRAM_BLIT );
    outpw( M8_ALU_FG_FN, M8_MIX_REPLACE );
    outpw( M8_ALU_BG_FN, M8_MIX_LEAVE );
    outpw( M8_SRC_CMP_COLOR, key );
    outpw( M8_SRC_CMP_FN, 0x0028 );
    outpw( M8_SRC_Y_DIR, 1 );
    outpw( M8_CUR_X, d->left );
    outpw( M8_CUR_Y, d->top );
    outpw( M8_DEST_X_START, d->left );
    outpw( M8_DEST_X_END, d->right );
    outpw( M8_DESTX_DIASTP, sx );
    outpw( M8_DESTY_AXSTP, sy );
    outpw( M8_SRC_X_START, sx );
    outpw( M8_SRC_X_END, sx + w );
    outpw( M8_DEST_Y_END, d->bottom );
    outpw( M8_SRC_CMP_FN, 0 );
    if( !m8dd_idle() ) {
        return( 0 );
    }
    outpw( M8_DP_CONFIG, M8_DP_8514 );
    return( 1 );
}

/* ---- 16 bpp (m8dd->fb16): the primary is fb16.c's frame buffer in RAM.
 * Locks point into it; what Unlock and Blt change is sent to the card by the
 * driver (M8_ESC_FB16SEND), dithered as GDI's drawing is, so a one-colour
 * rectangle costs the bus a few commands and anything else a byte a pixel. */

#define M8_ESC_FB16SEND     0x4D3C      /* m8.h */
#define M8_ESC_FB16COPY     0x4D3D

#define M8_ESC_FB16BATCH    0x4D40

/* Two buffers at most: 0 the frame buffer, 1 the back buffer of a flipping
 * primary. The card shows m8dd_front. A buffer's description, while `known`:
 * every pixel is `colour` except inside the rectangles d, whose pixels RAM
 * holds; outside them RAM holds the colour only once `filled`. So a clear is
 * one value, not a screen of writes, and a flip sends the rectangles that
 * changed and nothing else. Not `known`: RAM holds the buffer.
 *
 * Direct3D's triangles are part of the description too, over the rectangles:
 * RAM does not hold them until something reads the buffer (m8dd_tris_to_ram),
 * and Flip has the engine draw them.
 *
 * The descriptions live in dd16.c's shared block (m8.h M8_DDDESC): GDI draws
 * into buffer 0 without a call here, so fb16.c puts the colour into RAM, and
 * adds GDI's rectangle, before it draws. */
#define M8DD_TRIS_MAX       1024
#define m8dd_desc           (m8dd->desc)

static DWORD        m8dd_back;          /* the back buffer's linear address, 0 = none */
static int          m8dd_front;
static M8DD_DESC    m8dd_card;          /* what the card shows, while its `known` */
static DWORD        m8dd_gdi_seen;      /* fb16.c's GDI call count at the last Flip */
static int          m8dd_tri_n[2];
static short        m8dd_tri_v[2][M8DD_TRIS_MAX * 6];
static WORD         m8dd_tri_i[2][M8DD_TRIS_MAX];       /* the card's palette index */
static WORD         m8dd_tri_c[2][M8DD_TRIS_MAX];       /* 5-6-5, for RAM */
static DWORD        m8dd_tri_g[2][M8DD_TRIS_MAX * 3];   /* corner colours, for the card */
static short        m8dd_tri_z[2][M8DD_TRIS_MAX];       /* 0 near to 1023 far, -1 no depth */
static int          m8dd_tri_sorted[2];                 /* 0: a triangle with depth since the last sort */
static int          m8dd_written[2];                    /* a Lock or a copy since this buffer went to the back */
static int          m8dd_stale[2];                      /* flipped to the back, nothing drawn in it since */
static RECT         m8dd_card_box[M8DD_TRIS_MAX];       /* the triangles' boxes on the card */
static int          m8dd_card_boxes;
static short        m8dd_card_v[M8DD_TRIS_MAX * 6];     /* and the triangles themselves */
static WORD         m8dd_card_i[M8DD_TRIS_MAX];
static DWORD        m8dd_card_g[M8DD_TRIS_MAX * 3];
static int          m8dd_fp_stale;      /* the card changed behind fb16.c's row fingerprints */

/* The buffer a surface's memory is, or -1. */
static int m8dd_buf( LPVOID lcl )
{
    BYTE    *gbl;
    DWORD   m;

    if( lcl == NULL ) {
        return( -1 );
    }
    gbl = *(BYTE **)((BYTE *)lcl + M8DD_LCL_GBL);
    if( gbl == NULL ) {
        return( -1 );
    }
    m = *(DWORD *)(gbl + M8DD_GBL_VIDMEM);
    if( m == m8dd->fb_lin ) {
        return( 0 );
    }
    return( m8dd_back != 0 && m == m8dd_back ? 1 : -1 );
}

static WORD *m8dd_at( int k, int x, int y )
{
    return( (WORD *)((k ? m8dd_back : m8dd->fb_lin) + (DWORD)y * m8dd->pitch + (DWORD)x * 2) );
}

/* fb16.c's batch (m8_fb16_batch): entries queue, one ExtEscape sends them. */
#define M8DD_BATCH_MAX      24

static WORD     m8dd_bl[1 + 6 * M8DD_BATCH_MAX];

static DWORD m8dd_flush( void )
{
    HDC     dc;
    DWORD   out = 0;

    if( m8dd_bl[0] == 0 ) {
        return( 0 );
    }
    /* At 16 bpp the card is written only through the 16-bit driver's escapes, and a feed it
     * cuts loses the rest of its frame: the feed ends here, not on entry to Blt or Lock, so a
     * call that only describes or records leaves the card drawing. */
    m8d3d_feed_stop( 2 );
    dc = m8dd_dc();
    if( dc != NULL ) {
        ExtEscape( dc, M8_ESC_FB16BATCH, 2 + 12 * m8dd_bl[0], (LPCSTR)m8dd_bl,
                   sizeof( out ), (LPSTR)&out );
    }
    m8dd_bl[0] = 0;
    return( out );
}

/* r NULL: the whole screen. */
static void m8dd_op( WORD op, const RECT *r, WORD arg )
{
    WORD    *e;

    if( m8dd_bl[0] == M8DD_BATCH_MAX ) {
        m8dd_flush();
    }
    e = m8dd_bl + 1 + 6 * m8dd_bl[0]++;
    e[0] = op;
    e[1] = r ? (WORD)r->left : 0;
    e[2] = r ? (WORD)r->top : 0;
    e[3] = r ? (WORD)r->right : (WORD)m8dd->width;
    e[4] = r ? (WORD)r->bottom : (WORD)m8dd->height;
    e[5] = arg;
}

static void m8dd_fill16( WORD *p, int n, WORD c )
{
    while( n-- > 0 ) {
        *p++ = c;
    }
}

/* Buffer k's pixels within c put in RAM where its description has them as
 * the colour: before anything reads them or draws over part of them. */
static void m8dd_ready( int k, const RECT *c )
{
    M8DD_DESC   *d = &m8dd_desc[k];
    const RECT  *r;
    int         y;
    int         x;
    int         e;
    int         i;

    if( !d->known || d->filled ) {
        return;
    }
    for( y = c->top; y < c->bottom; ++y ) {
        x = c->left;
        while( x < c->right ) {
            e = c->right;
            for( i = 0; i < d->n; ++i ) {
                r = &d->d[i];
                if( y < r->top || y >= r->bottom || r->right <= x || r->left >= e ) {
                    continue;
                }
                if( r->left <= x ) {
                    x = r->right;
                    e = -1;
                    break;
                }
                e = r->left;
            }
            if( e >= 0 ) {
                m8dd_fill16( m8dd_at( k, x, y ), e - x, d->colour );
                x = e;
            }
        }
    }
}

static void m8dd_dirty( int k, const RECT *c );

/* One triangle in buffer k's RAM, a row at a time. The engine's edge pixels are
 * not matched exactly: a program that reads a frame back sees it within a pixel. */
static void m8dd_tri_ram( int k, const short *half, WORD colour )
{
    short   v[6];
    int     o[3] = { 0, 1, 2 };
    int     t;
    int     y;
    int     a;
    int     b;
    int     x0;
    int     x1;
    int     y0;
    int     y1;
    int     y2;
    RECT    r;

    /* Corners recorded at half size are for the 320x240 screen; RAM is the full-size buffer,
     * shown at full size unless the screen is at 320x240. */
    for( t = 0; t < 6; ++t ) {
        v[t] = m8d3d_half_on() && !m8d3d_lores_on() ? (short)(half[t] * 2) : half[t];
    }
    if( v[2 * o[1] + 1] < v[2 * o[0] + 1] ) {
        t = o[0]; o[0] = o[1]; o[1] = t;
    }
    if( v[2 * o[2] + 1] < v[2 * o[1] + 1] ) {
        t = o[1]; o[1] = o[2]; o[2] = t;
    }
    if( v[2 * o[1] + 1] < v[2 * o[0] + 1] ) {
        t = o[0]; o[0] = o[1]; o[1] = t;
    }
    y0 = v[2 * o[0] + 1];
    y1 = v[2 * o[1] + 1];
    y2 = v[2 * o[2] + 1];
    if( y2 == y0 ) {
        return;
    }
    r.left = v[0];
    r.right = v[0];
    for( t = 1; t < 3; ++t ) {
        if( v[2 * t] < r.left ) {
            r.left = v[2 * t];
        }
        if( v[2 * t] > r.right ) {
            r.right = v[2 * t];
        }
    }
    ++r.right;
    r.top = y0;
    r.bottom = y2 + 1;
    m8dd_ready( k, &r );
    for( y = y0; y <= y2; ++y ) {
        a = v[2 * o[0]] + (int)((long)(v[2 * o[2]] - v[2 * o[0]]) * (y - y0) / (y2 - y0));
        if( y < y1 ) {
            b = v[2 * o[0]] + (int)((long)(v[2 * o[1]] - v[2 * o[0]]) * (y - y0) / (y1 - y0));
        } else if( y2 != y1 ) {
            b = v[2 * o[1]] + (int)((long)(v[2 * o[2]] - v[2 * o[1]]) * (y - y1) / (y2 - y1));
        } else {
            b = v[2 * o[1]];
        }
        x0 = a < b ? a : b;
        x1 = a < b ? b : a;
        m8dd_fill16( m8dd_at( k, x0, y ), x1 - x0 + 1, colour );
    }
    m8dd_dirty( k, &r );
}

/* Furthest first, stably, so triangles of one depth, and a program's own order where it asked
 * for no depth, stay as sent. Counting, so its cost grows with the triangles and not their square:
 * a triangle without depth takes the depth of the one before it. */
#define M8DD_DEPTHS 1024
static WORD     m8dd_sort_count[M8DD_DEPTHS + 1];
static short    m8dd_sort_v[M8DD_TRIS_MAX * 6];
static WORD     m8dd_sort_i[M8DD_TRIS_MAX];
static WORD     m8dd_sort_c[M8DD_TRIS_MAX];
static DWORD    m8dd_sort_g[M8DD_TRIS_MAX * 3];

static void m8dd_tris_sort( int k )
{
    int     n = m8dd_tri_n[k];
    int     i;
    int     t;
    int     z;
    int     last = M8DD_DEPTHS - 1;
    short   *zs = m8dd_tri_z[k];

    if( m8dd_tri_sorted[k] || n < 2 ) {
        m8dd_tri_sorted[k] = 1;
        return;
    }
    m8dd_tri_sorted[k] = 1;
    memset( m8dd_sort_count, 0, sizeof( m8dd_sort_count ) );
    /* Largest z first: count each depth, then its first place counting down from the far end. */
    for( i = 0; i < n; ++i ) {
        z = zs[i] < 0 ? last : (zs[i] > M8DD_DEPTHS - 1 ? M8DD_DEPTHS - 1 : zs[i]);
        zs[i] = (short)z;
        last = z;
        ++m8dd_sort_count[z];
    }
    t = 0;
    for( z = M8DD_DEPTHS - 1; z >= 0; --z ) {
        int c = m8dd_sort_count[z];

        m8dd_sort_count[z] = (WORD)t;
        t += c;
    }
    memcpy( m8dd_sort_v, m8dd_tri_v[k], n * 6 * sizeof( short ) );
    memcpy( m8dd_sort_i, m8dd_tri_i[k], n * sizeof( WORD ) );
    memcpy( m8dd_sort_c, m8dd_tri_c[k], n * sizeof( WORD ) );
    memcpy( m8dd_sort_g, m8dd_tri_g[k], n * 3 * sizeof( DWORD ) );
    for( i = 0; i < n; ++i ) {
        int to = m8dd_sort_count[zs[i]]++;

        memcpy( &m8dd_tri_v[k][6 * to], &m8dd_sort_v[6 * i], 6 * sizeof( short ) );
        m8dd_tri_i[k][to] = m8dd_sort_i[i];
        m8dd_tri_c[k][to] = m8dd_sort_c[i];
        memcpy( &m8dd_tri_g[k][3 * to], &m8dd_sort_g[3 * i], 3 * sizeof( DWORD ) );
    }
}

/* Something is about to read buffer k's pixels or draw over part of them. */
/* 2D drawn over a frame's triangles (a game's text, timer, items): copies from system memory
 * onto the back buffer after the scene. Flushing the triangles to RAM for them would put the
 * whole frame on the bus. Instead each source rectangle is kept twice: in RAM as it was last
 * seen, and on the card at the screen's size in the rows below page 1, sent again only when
 * its pixels change. Flip has the engine draw the triangles, then the card copies each overlay
 * over them with its source compare. At 320x240 page 1 leaves rows 752 on; at 640x480 only
 * the last 32 rows are free, enough for a line or two of text. */
#define M8DD_OVL_MAX        16
#define M8DD_OVL_POOL       32768               /* pixels of RAM copies, all overlays */
#define M8DD_OVL_TOP(s)     ((s) == 2 ? 752 : 992)  /* below page 1, at 320x240 or 640x480 */
#define M8DD_OVL_BOTTOM     1024
#define M8DD_OVL_RIGHT      (m8d3d_half_on() ? 320 : 640)   /* in lores, textures hold x 320 on */
#define M8DD_OVL_NOKEY      0x10000UL           /* no 5-6-5 pixel matches it */

typedef struct {
    const BYTE  *src;                   /* the source rectangle's first pixel */
    long        pitch;
    int         w;
    int         h;
    DWORD       key;                    /* M8DD_OVL_NOKEY: a plain copy */
    WORD        *copy;                  /* its pixels when last sent */
    int         cx;                     /* its half-size copy on the card */
    int         cy;
    int         sent;                   /* the card's copy matches `copy` */
    int         direct;                 /* no copy: read from src at upload, changes found by hash */
    DWORD       hash;
} M8DD_OVC;

typedef struct {
    int     c;                          /* m8dd_ovc */
    RECT    d;                          /* on the full-size buffer */
} M8DD_OVL;

static int          m8dd_pages_ok;      /* this context's scratch leaves page 1 free */
static M8DD_OVC     m8dd_ovc[M8DD_OVL_MAX];
static int          m8dd_ovc_n;
static WORD         m8dd_ovc_pool[M8DD_OVL_POOL];
static int          m8dd_ovc_used;
static int          m8dd_ovc_x;
static int          m8dd_ovc_y = M8DD_OVL_TOP( 2 );
static int          m8dd_ovc_shelf;
static M8DD_OVL     m8dd_ovl[2][M8DD_OVL_MAX];
static int          m8dd_ovl_n[2];
static BYTE         m8dd_ovl_half[320 * 136];

static int m8dd_host_rect( const RECT *d, const BYTE *src, long pitch );

static void m8dd_ovc_reset( void )
{
    m8dd_ovc_n = 0;
    m8dd_ovc_used = 0;
    m8dd_ovc_x = 0;
    m8dd_ovc_y = M8DD_OVL_TOP( m8d3d_half_on() ? 2 : 1 );
    m8dd_ovc_shelf = 0;
    m8dd_ovl_n[0] = 0;
    m8dd_ovl_n[1] = 0;
}

/* A cache entry for the source rectangle, placed on shelves in the rows below page 1. */
static int m8dd_ovc_find( const BYTE *src, long pitch, int w, int h, DWORD key, int direct )
{
    M8DD_OVC    *e;
    int         sc = m8d3d_half_on() ? 2 : 1;
    int         hw = (w + sc - 1) / sc;
    int         hh = (h + sc - 1) / sc;
    int         i;

    for( i = 0; i < m8dd_ovc_n; ++i ) {
        e = &m8dd_ovc[i];
        if( e->src == src && e->pitch == pitch && e->w == w && e->h == h && e->key == key && e->direct == direct ) {
            return( i );
        }
    }
    if( hw * hh > (int)sizeof( m8dd_ovl_half ) || hw > M8DD_OVL_RIGHT ) {
        return( -1 );
    }
    if( m8dd_ovc_n == M8DD_OVL_MAX || (!direct && m8dd_ovc_used + w * h > M8DD_OVL_POOL) ) {
        return( -1 );
    }
    if( m8dd_ovc_x + hw > M8DD_OVL_RIGHT ) {
        m8dd_ovc_x = 0;
        m8dd_ovc_y += m8dd_ovc_shelf;
        m8dd_ovc_shelf = 0;
    }
    if( m8dd_ovc_y + hh > M8DD_OVL_BOTTOM ) {
        return( -1 );
    }
    e = &m8dd_ovc[m8dd_ovc_n];
    e->src = src;
    e->pitch = pitch;
    e->w = w;
    e->h = h;
    e->key = key;
    e->copy = direct ? NULL : m8dd_ovc_pool + m8dd_ovc_used;
    e->cx = m8dd_ovc_x;
    e->cy = m8dd_ovc_y;
    e->sent = 0;
    e->direct = direct;
    e->hash = 0;
    if( !direct ) {
        m8dd_ovc_used += w * h;
    }
    m8dd_ovc_x += hw;
    if( hh > m8dd_ovc_shelf ) {
        m8dd_ovc_shelf = hh;
    }
    return( m8dd_ovc_n++ );
}

/* As m8dd_row_hash: no multiply. */
static DWORD m8dd_rows_hash( const BYTE *src, long pitch, int w, int h )
{
    DWORD   a = 0x9E3779B9UL;
    DWORD   b = (DWORD)w;
    int     x;
    int     y;

    for( y = 0; y < h; ++y ) {
        const WORD *s = (const WORD *)(src + y * pitch);

        for( x = 0; x < w; ++x ) {
            a += s[x];
            b = ((b << 5) | (b >> 27)) ^ a;
        }
    }
    return( a ^ b );
}

/* A keyed copy onto back buffer k after its triangles, held as an overlay: 0 if it cannot be.
 * `direct`: src is the buffer itself, unchanged until Flip uploads it, so no copy is kept. */
static int m8dd_ovl_add_ex( int k, const BYTE *src, long pitch, const RECT *d, DWORD key, int direct )
{
    M8DD_OVC    *e;
    int         w = d->right - d->left;
    int         h = d->bottom - d->top;
    int         c;
    int         y;

    /* Not m8d3d_lores_on(): the screen goes to 320x240 with the replay that draws these. */
    if( !m8dd_pages_ok || m8dd_ovl_n[k] == M8DD_OVL_MAX ) {
        return( 0 );
    }
    if( (c = m8dd_ovc_find( src, pitch, w, h, key, direct )) < 0 ) {
        /* Full: start again, once. Lists that named the old entries go with them. */
        m8dd_ovc_reset();
        if( (c = m8dd_ovc_find( src, pitch, w, h, key, direct )) < 0 ) {
            return( 0 );
        }
    }
    e = &m8dd_ovc[c];
    if( direct ) {
        DWORD v = m8dd_rows_hash( src, pitch, w, h );

        if( v != e->hash ) {
            e->hash = v;
            e->sent = 0;
        }
        h = 0;
    }
    for( y = 0; y < h; ++y ) {
        const WORD  *s = (const WORD *)(src + y * pitch);
        WORD        *t = e->copy + y * w;

        if( memcmp( t, s, w * 2 ) != 0 ) {
            memcpy( t, s, w * 2 );
            e->sent = 0;
        }
    }
    m8dd_ovl[k][m8dd_ovl_n[k]].c = c;
    m8dd_ovl[k][m8dd_ovl_n[k]].d = *d;
    ++m8dd_ovl_n[k];
    return( 1 );
}

static int m8dd_ovl_add( int k, const BYTE *src, long pitch, const RECT *d, DWORD key )
{
    return( m8dd_ovl_add_ex( k, src, pitch, d, key, 0 ) );
}

/* A program that writes its HUD into the back buffer through Lock: the buffer keeps its
 * description (a black fill and the triangles), RAM holds the fill and what the program wrote.
 * At Flip the cells that are not black become keyed overlays over the triangles, so the frame
 * stays on the engine and only changed HUD pixels cross the bus. Black HUD pixels are lost to
 * the key. Triangles recorded after the Lock could lie under what it wrote: that frame goes
 * the slow way. Off unless [d3d] lockscan=1: a program that Locks before drawing its triangles
 * (Monster Truck Madness) shows a black screen with it. */
#define M8DD_CELL           16
#define M8DD_BOXES          32

static int      m8dd_lscan[2];
static int      m8dd_lscan_tris[2];
static RECT     m8dd_lscan_r[2];
static BYTE     m8dd_cells[480 / M8DD_CELL][640 / M8DD_CELL];

static int m8dd_lscan_ok( int b )
{
    static int  on = -1;
    M8DD_DESC   *t = &m8dd_desc[b];

    if( on < 0 ) {
        on = (int)GetPrivateProfileInt( "d3d", "lockscan", 0, "C:\\M8D3D.INI" );
    }
    return( on && m8dd_pages_ok && t->known && t->n == 0 && t->colour == 0 &&
            m8dd->width == 640 && m8dd->height == 480 );
}

/* Buffer k's written cells as at most `room` boxes on the screen; 0 if none fit. */
static int m8dd_lscan_make( int k )
{
    static RECT box[M8DD_BOXES];
    static BYTE stack[2 * (480 / M8DD_CELL) * (640 / M8DD_CELL)];
    const int   cw = 640 / M8DD_CELL;
    const int   ch = 480 / M8DD_CELL;
    RECT        u = m8dd_lscan_r[k];
    int         room = M8DD_OVL_MAX - m8dd_ovl_n[k];
    int         n = 0;
    long        area = 0;
    int         x;
    int         y;
    int         i;
    int         j;
    int         tries;

    memset( m8dd_cells, 0, sizeof( m8dd_cells ) );
    for( y = u.top; y < u.bottom; ++y ) {
        const DWORD *row = (const DWORD *)m8dd_at( k, 0, y );

        for( x = u.left / M8DD_CELL; x < (u.right + M8DD_CELL - 1) / M8DD_CELL; ++x ) {
            const DWORD *c = row + x * (M8DD_CELL / 2);

            if( !m8dd_cells[y / M8DD_CELL][x] &&
                (c[0] | c[1] | c[2] | c[3] | c[4] | c[5] | c[6] | c[7]) != 0 ) {
                m8dd_cells[y / M8DD_CELL][x] = 1;
            }
        }
    }
    /* Groups of touching cells, each as its bounding box. */
    for( y = 0; y < ch; ++y ) {
        for( x = 0; x < cw; ++x ) {
            int sp = 0;

            if( m8dd_cells[y][x] != 1 ) {
                continue;
            }
            if( n == M8DD_BOXES ) {
                return( 0 );
            }
            SetRect( &box[n], x, y, x + 1, y + 1 );
            m8dd_cells[y][x] = 2;
            stack[sp++] = (BYTE)x;
            stack[sp++] = (BYTE)y;
            while( sp > 0 ) {
                int cy = stack[--sp];
                int cx = stack[--sp];
                int dx;
                int dy;

                for( dy = -1; dy <= 1; ++dy ) {
                    for( dx = -1; dx <= 1; ++dx ) {
                        int nx = cx + dx;
                        int ny = cy + dy;

                        if( nx < 0 || ny < 0 || nx >= cw || ny >= ch || m8dd_cells[ny][nx] != 1 ) {
                            continue;
                        }
                        m8dd_cells[ny][nx] = 2;
                        stack[sp++] = (BYTE)nx;
                        stack[sp++] = (BYTE)ny;
                        box[n].left = nx < box[n].left ? nx : box[n].left;
                        box[n].top = ny < box[n].top ? ny : box[n].top;
                        box[n].right = nx + 1 > box[n].right ? nx + 1 : box[n].right;
                        box[n].bottom = ny + 1 > box[n].bottom ? ny + 1 : box[n].bottom;
                    }
                }
            }
            ++n;
        }
    }
    /* Too many: join the pair whose box grows least. */
    while( n > room && n > 1 ) {
        long    best = 0x7FFFFFFFL;
        int     bi = 0;
        int     bj = 1;
        RECT    m;

        for( i = 0; i < n; ++i ) {
            for( j = i + 1; j < n; ++j ) {
                long g;

                UnionRect( &m, &box[i], &box[j] );
                g = (long)(m.right - m.left) * (m.bottom - m.top) -
                    (long)(box[i].right - box[i].left) * (box[i].bottom - box[i].top) -
                    (long)(box[j].right - box[j].left) * (box[j].bottom - box[j].top);
                if( g < best ) {
                    best = g;
                    bi = i;
                    bj = j;
                }
            }
        }
        UnionRect( &box[bi], &box[bi], &box[bj] );
        box[bj] = box[--n];
    }
    if( n > room ) {
        return( 0 );
    }
    for( i = 0; i < n; ++i ) {
        box[i].left *= M8DD_CELL;
        box[i].top *= M8DD_CELL;
        box[i].right *= M8DD_CELL;
        box[i].bottom *= M8DD_CELL;
        area += (long)(box[i].right - box[i].left) * (box[i].bottom - box[i].top);
    }
    if( area > 640L * 480L / 4 ) {
        return( 0 );
    }
    /* A full cache starts again inside m8dd_ovl_add_ex and drops this frame's earlier boxes:
     * then add them all once more. */
    for( tries = 0; tries < 2; ++tries ) {
        int before;

        if( tries != 0 ) {
            m8dd_ovl_n[k] = 0;
        }
        before = m8dd_ovl_n[k];

        for( i = 0; i < n; ++i ) {
            if( !m8dd_ovl_add_ex( k, (const BYTE *)m8dd_at( k, box[i].left, box[i].top ), m8dd->pitch,
                                  &box[i], 0, 1 ) ) {
                return( 0 );
            }
        }
        if( m8dd_ovl_n[k] == before + n ) {
            return( 1 );
        }
    }
    return( 0 );
}

/* Buffer k's overlays whose pixels changed, to their place on the card, from an idle engine:
 * before the frame's queue, which then never waits on them. 0 if the card failed. */
static int m8dd_ovl_upload( int k )
{
    int i;
    int x;
    int y;
    int sc = m8d3d_half_on() ? 2 : 1;

    for( i = 0; i < m8dd_ovl_n[k]; ++i ) {
        M8DD_OVC    *e = &m8dd_ovc[m8dd_ovl[k][i].c];
        int         hw = (e->w + sc - 1) / sc;
        int         hh = (e->h + sc - 1) / sc;
        BYTE        kx = e->key == M8DD_OVL_NOKEY ? 0 : m8d3d_index565( (WORD)e->key );
        RECT        r;

        if( e->sent ) {
            continue;
        }
        m8d3d_feed_stop( 3 );
        /* At half size: of each 2x2 block, its first pixel that is not the key, so one-pixel
         * strokes survive. */
        for( y = 0; y < hh; ++y ) {
            for( x = 0; x < hw; ++x ) {
                int         stride = e->direct ? (int)(e->pitch / 2) : e->w;
                const WORD  *p = (e->direct ? (const WORD *)e->src : e->copy) + sc * y * stride + sc * x;
                int         two = sc == 2 && 2 * x + 1 < e->w;
                int         down = sc == 2 && 2 * y + 1 < e->h;
                WORD        q = p[0];

                if( q == e->key && two ) {
                    q = p[1];
                }
                if( q == e->key && down ) {
                    q = p[stride];
                }
                if( q == e->key && two && down ) {
                    q = p[stride + 1];
                }
                m8dd_ovl_half[y * hw + x] = q == e->key ? kx : m8d3d_index565( q );
            }
        }
        r.left = e->cx;
        r.top = e->cy;
        r.right = e->cx + hw;
        r.bottom = e->cy + hh;
        if( !m8dd_plain( M8_MIX_HOST_REPLACE ) || !m8dd_host_rect( &r, m8dd_ovl_half, hw ) ) {
            return( 0 );
        }
        e->sent = 1;
        ++m8d3d_stat[68];
    }
    return( 1 );
}

/* Buffer k's overlays copied onto the page at row `top`, in the frame's queue behind its
 * triangles, as m8dd_key_rect but without waiting: the card does them in order while the
 * program builds the next frame. A plain copy compares against index 0, which the colour
 * cube never gives; in the ramp palette ([d3d] palette=1) 0 is black, and a plain copy's
 * black pixels are left out. Each one's box goes in `box` (up to `room`); returns how many. */
static int m8dd_ovl_queue( int k, int top, RECT *box, int room )
{
    int i;
    int added = 0;
    int sc = m8d3d_half_on() ? 2 : 1;

    for( i = 0; i < m8dd_ovl_n[k]; ++i ) {
        M8DD_OVC    *e = &m8dd_ovc[m8dd_ovl[k][i].c];
        const RECT  *d = &m8dd_ovl[k][i].d;
        BYTE        kx = e->key == M8DD_OVL_NOKEY ? 0 : m8d3d_index565( (WORD)e->key );
        RECT        r;

        r.left = d->left / sc;
        r.top = d->top / sc;
        r.right = r.left + (e->w + sc - 1) / sc;
        r.bottom = r.top + (e->h + sc - 1) / sc;
        if( r.right > 640 / sc ) {
            r.right = 640 / sc;
        }
        if( r.bottom > 480 / sc ) {
            r.bottom = 480 / sc;
        }
        if( r.right <= r.left || r.bottom <= r.top ) {
            continue;
        }
        if( added < room ) {
            box[added++] = r;
        }
        m8d3d_q_add( M8_WRT_MASK, 0x00FF );
        m8d3d_q_add( M8_RD_MASK, 0x00FF );
        m8d3d_q_add( M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_MIN );
        m8d3d_q_add( M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_MIN );
        m8d3d_q_add( M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_MAX );
        m8d3d_q_add( M8_EXT_SCISSOR_B, M8_EXT_SCISSOR_MAX );
        m8d3d_q_add( M8_DP_CONFIG, M8_DP_VRAM_BLIT );
        m8d3d_q_add( M8_ALU_FG_FN, M8_MIX_REPLACE );
        m8d3d_q_add( M8_ALU_BG_FN, M8_MIX_LEAVE );
        m8d3d_q_add( M8_SRC_CMP_COLOR, kx );
        m8d3d_q_add( M8_SRC_CMP_FN, 0x0028 );
        m8d3d_q_add( M8_SRC_Y_DIR, 1 );
        m8d3d_q_add( M8_CUR_X, r.left );
        m8d3d_q_add( M8_CUR_Y, r.top + top );
        m8d3d_q_add( M8_DEST_X_START, r.left );
        m8d3d_q_add( M8_DEST_X_END, r.right );
        m8d3d_q_add( M8_DESTX_DIASTP, e->cx );
        m8d3d_q_add( M8_DESTY_AXSTP, e->cy );
        m8d3d_q_add( M8_SRC_X_START, e->cx );
        m8d3d_q_add( M8_SRC_X_END, e->cx + (r.right - r.left) );
        m8d3d_q_add( M8_DEST_Y_END, r.bottom + top );
        m8d3d_q_add( M8_SRC_CMP_FN, 0 );
        m8d3d_q_add( M8_DP_CONFIG, M8_DP_8514 );
        ++m8d3d_stat[67];
    }
    return( added );
}

/* Overlays put in buffer k's RAM, over whatever is there. */
static void m8dd_ovl_ram( int k )
{
    int i;
    int x;
    int y;

    for( i = 0; i < m8dd_ovl_n[k]; ++i ) {
        const M8DD_OVC  *e = &m8dd_ovc[m8dd_ovl[k][i].c];
        const RECT      *d = &m8dd_ovl[k][i].d;

        m8dd_ready( k, d );
        for( y = 0; y < e->h; ++y ) {
            WORD        *t = m8dd_at( k, d->left, d->top + y );
            const WORD  *s = e->copy + y * e->w;

            for( x = 0; x < e->w; ++x ) {
                if( s[x] != e->key ) {
                    t[x] = s[x];
                }
            }
        }
        m8dd_dirty( k, d );
    }
    m8dd_ovl_n[k] = 0;
}

static void m8dd_tris_to_ram( int k )
{
    int i;
    int n;

    m8dd_tris_sort( k );
    n = m8dd_tri_n[k];
    m8dd_tri_n[k] = 0;
    m8d3d_stat[64] += n != 0;
    for( i = 0; i < n; ++i ) {
        m8dd_tri_ram( k, &m8dd_tri_v[k][6 * i], m8dd_tri_c[k][i] );
    }
    m8dd_ovl_ram( k );
}

static void m8dd_ready_all( int k )
{
    RECT    all;

    m8dd_tris_to_ram( k );
    all.left = 0;
    all.top = 0;
    all.right = m8dd->width;
    all.bottom = m8dd->height;
    m8dd_ready( k, &all );
    m8dd_desc[k].filled = 1;
}

/* What a flip leaves in the back buffer is undefined, so the first thing drawn there
 * starts from black, not from the triangles and boxes of two frames ago: a program that
 * never clears would otherwise pile each frame's triangles onto the last, and past
 * M8DD_TRIS_MAX they go to RAM and over the bus. */
static void m8dd_fresh( int k )
{
    if( !m8dd_stale[k] ) {
        return;
    }
    m8dd_stale[k] = 0;
    if( m8dd_written[k] ) {
        return;
    }
    m8dd_desc[k].known = 1;
    m8dd_desc[k].filled = 0;
    m8dd_desc[k].colour = 0;
    m8dd_desc[k].n = 0;
    m8dd_tri_n[k] = 0;
    m8dd_ovl_n[k] = 0;
    m8dd_tri_sorted[k] = 1;
}

static int m8dd_inside( const RECT *a, const RECT *b )
{
    return( a->left >= b->left && a->top >= b->top && a->right <= b->right && a->bottom <= b->bottom );
}

/* c of buffer k now drawn in RAM. Past M8DD_DIRTY_MAX rectangles, the one
 * that grows least takes it, its new area put in RAM first. */
static void m8dd_dirty( int k, const RECT *c )
{
    M8DD_DESC   *d = &m8dd_desc[k];
    RECT        u;
    long        g;
    long        bg = 0;
    int         best = 0;
    int         i;

    if( !d->known ) {
        return;
    }
    for( i = 0; i < d->n; ++i ) {
        if( m8dd_inside( c, &d->d[i] ) ) {
            return;
        }
    }
    if( d->n < M8DD_DIRTY_MAX ) {
        d->d[d->n++] = *c;
        return;
    }
    for( i = 0; i < d->n; ++i ) {
        UnionRect( &u, &d->d[i], c );
        g = (long)(u.right - u.left) * (u.bottom - u.top) -
            (long)(d->d[i].right - d->d[i].left) * (d->d[i].bottom - d->d[i].top);
        if( i == 0 || g < bg ) {
            bg = g;
            best = i;
        }
    }
    UnionRect( &u, &d->d[best], c );
    /* c is drawn already: listed for the moment, so its pixels are not put back
     * to the colour. */
    d->d[d->n++] = *c;
    m8dd_ready( k, &u );
    --d->n;
    d->d[best] = u;
}

static void m8dd_send( const RECT *r, int solid )
{
    HDC     dc;
    WORD    w[5];

    if( r->right <= r->left || r->bottom <= r->top ) {
        return;
    }
    m8d3d_feed_stop( 4 );
    w[0] = (WORD)r->left;
    w[1] = (WORD)r->top;
    w[2] = (WORD)r->right;
    w[3] = (WORD)r->bottom;
    w[4] = (WORD)solid;
    dc = m8dd_dc();
    if( dc != NULL ) {
        ExtEscape( dc, M8_ESC_FB16SEND, sizeof( w ), (LPCSTR)w, 0, NULL );
    }
}

/* The screen copied from (sx, sy) to `r` in RAM: the driver has the card
 * copy it too when the dither allows, else sends it. */
static void m8dd_copied( int sx, int sy, const RECT *r )
{
    HDC     dc;
    WORD    w[6];

    m8d3d_feed_stop( 5 );
    w[0] = (WORD)sx;
    w[1] = (WORD)sy;
    w[2] = (WORD)r->left;
    w[3] = (WORD)r->top;
    w[4] = (WORD)r->right;
    w[5] = (WORD)r->bottom;
    dc = m8dd_dc();
    if( dc != NULL ) {
        ExtEscape( dc, M8_ESC_FB16COPY, sizeof( w ), (LPCSTR)w, 0, NULL );
    }
}

/* `r` clipped to the screen. */
static void m8dd_clip_fb( RECT *c, const RECTL *r )
{
    c->left = r->left < 0 ? 0 : r->left;
    c->top = r->top < 0 ? 0 : r->top;
    c->right = r->right > (long)m8dd->width ? (long)m8dd->width : r->right;
    c->bottom = r->bottom > (long)m8dd->height ? (long)m8dd->height : r->bottom;
}

/* The buffer the card shows. */
static WORD *m8dd_fb_at( int x, int y )
{
    return( m8dd_at( m8dd_front, x, y ) );
}

/* A frame copied over the screen is mostly the screen it replaces: each row
 * is compared with the frame buffer and only the part that differs is copied
 * and sent. Rows that change together go as one rectangle; a row with no
 * change ends it. M8_SEND_EXACT tells the driver this is all that changed, so
 * it sends it without fingerprinting. */
#define M8_SEND_EXACT       2

typedef struct {
    RECT    r;
    int     open;
} M8DD_DIFF;

static void m8dd_diff_close( M8DD_DIFF *g )
{
    if( g->open ) {
        m8dd_send( &g->r, M8_SEND_EXACT );
        g->open = 0;
    }
}

/* Row y of the screen from s, columns l .. l + w - 1. */
static void m8dd_diff_row( M8DD_DIFF *g, int y, int l, int w, const WORD *s )
{
    WORD    *d = m8dd_fb_at( l, y );
    int     a = 0;
    int     b = w;

    while( a < b && d[a] == s[a] ) {
        ++a;
    }
    if( a == b ) {
        m8dd_diff_close( g );
        return;
    }
    while( d[b - 1] == s[b - 1] ) {
        --b;
    }
    memcpy( d + a, s + a, (b - a) * 2 );
    a += l;
    b += l;
    if( !g->open ) {
        g->r.left = a;
        g->r.right = b;
        g->r.top = y;
        g->open = 1;
    } else {
        if( a < g->r.left ) {
            g->r.left = a;
        }
        if( b > g->r.right ) {
            g->r.right = b;
        }
    }
    g->r.bottom = y + 1;
}

static DWORD m8dd_lock16( M8DD_LOCK *ld )
{
    static int  keep = -1;
    RECTL   all;
    RECT    r;
    int     k;
    int     b = m8dd_buf( ld->lpDDSurface );

    if( b < 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    /* The program reads or writes the pixels itself: RAM must hold them all. Except a write to
     * a back buffer (a program's text through GetDC, after its scene): its triangles stay
     * described, and Flip sends RAM then has the engine draw them over it. Such a program
     * reading the buffer would not see them; [d3d] lockkeep=0 puts them in RAM as before. */
    if( keep < 0 ) {
        keep = (int)GetPrivateProfileInt( "d3d", "lockkeep", 1, "C:\\M8D3D.INI" );
    }
    all.left = 0;
    all.top = 0;
    all.right = m8dd->width;
    all.bottom = m8dd->height;
    m8dd_clip_fb( &r, ld->bHasRect ? &ld->rArea : &all );
    /* Locked again in the same frame: RAM holds the fill and what the earlier Locks wrote. */
    if( m8dd_lscan[b] && b != m8dd_front ) {
        ld->lpSurfData = (LPVOID)m8dd_at( b, r.left, r.top );
        ld->ddRVal = DD_OK;
        if( !(ld->dwFlags & DDLOCK_READONLY) ) {
            UnionRect( &m8dd_lscan_r[b], &m8dd_lscan_r[b], &r );
            ++m8d3d_stat[86];
            m8d3d_stat[87] += (DWORD)(r.bottom - r.top);
        }
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_fresh( b );
    if( keep && b != m8dd_front && !(ld->dwFlags & DDLOCK_READONLY) && m8dd_tri_n[b] != 0 ) {
        int n = m8dd_tri_n[b];

        m8dd_tri_n[b] = 0;
        m8dd_ready_all( b );
        m8dd_tri_n[b] = n;
        ++m8d3d_stat[61];
    } else {
        m8dd_ready_all( b );
    }
    ld->lpSurfData = (LPVOID)m8dd_at( b, r.left, r.top );
    ld->ddRVal = DD_OK;
    if( ld->dwFlags & DDLOCK_READONLY ) {
        return( DDHAL_DRIVER_HANDLED );
    }
    if( b != m8dd_front && keep && m8dd_lscan_ok( b ) ) {
        m8dd_lscan[b] = 1;
        m8dd_lscan_tris[b] = m8dd_tri_n[b];
        m8dd_lscan_r[b] = r;
        m8dd_desc[b].filled = 0;
        m8dd_written[b] = 1;
        ++m8d3d_stat[86];
        m8d3d_stat[87] += (DWORD)(r.bottom - r.top);
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_desc[b].known = 0;
    m8dd_written[b] = 1;
    if( b != m8dd_front ) {
        ++m8d3d_stat[86];
        m8d3d_stat[87] += (DWORD)(r.bottom - r.top);
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_card.known = 0;
    for( k = 0; k < M8DD_HELD_MAX && m8dd_held[k].lcl != NULL; ++k ) {
    }
    if( k == M8DD_HELD_MAX ) {
        /* Nowhere to remember it: the whole screen goes at the next unlock. */
        k = 0;
        r.left = 0;
        r.top = 0;
        r.right = m8dd->width;
        r.bottom = m8dd->height;
    }
    m8dd_held[k].lcl = ld->lpDDSurface;
    m8dd_held[k].r = r;
    return( DDHAL_DRIVER_HANDLED );
}

static DWORD m8dd_unlock16( M8DD_UNLOCK *ud )
{
    int k;

    if( m8dd_buf( ud->lpDDSurface ) < 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( k = 0; k < M8DD_HELD_MAX; ++k ) {
        if( m8dd_held[k].lcl == ud->lpDDSurface ) {
            m8dd_send( &m8dd_held[k].r, 0 );
            m8dd_held[k].lcl = NULL;
            break;
        }
    }
    ud->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* A system-memory surface in 5-6-5: its first pixel, pitch and size, or NULL. */
static BYTE *m8dd_sysmem16( LPVOID lcl, long *pitch, int *w, int *h )
{
    BYTE    *gbl;

    if( lcl == NULL || !(*(DWORD *)((BYTE *)lcl + M8DD_LCL_CAPS) & DDSCAPS_SYSTEMMEMORY) ) {
        return( NULL );
    }
    gbl = *(BYTE **)((BYTE *)lcl + M8DD_LCL_GBL);
    if( gbl == NULL ) {
        return( NULL );
    }
    if( (*(DWORD *)((BYTE *)lcl + M8DD_LCL_FLAGS) & M8DD_HASPIXELFORMAT) &&
        *(DWORD *)(gbl + M8DD_GBL_PF_BITS) != 16 ) {
        return( NULL );
    }
    *pitch = *(long *)(gbl + M8DD_GBL_PITCH);
    *w = *(WORD *)(gbl + M8DD_GBL_WIDTH);
    *h = *(WORD *)(gbl + M8DD_GBL_HEIGHT);
    return( (BYTE *)*(DWORD *)(gbl + M8DD_GBL_VIDMEM) );
}

/* Fills, and same-size copies (plain or with a one-colour source key) from
 * system memory or from the screen itself, all in RAM, then each changed
 * rectangle sent. Anything else goes back to DDRAW. */
static DWORD m8dd_blt16_do( M8DD_BLT *bd )
{
    DWORD       other = bd->dwFlags & ~(DDBLT_COLORFILL | DDBLT_ROP | DDBLT_WAIT | DDBLT_ASYNC |
                                        DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE);
    DWORD       keyed = bd->dwFlags & (DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE);
    const RECTL *od = bd->IsClipped ? &bd->rOrigDest : &bd->rDest;
    const RECTL *os = bd->IsClipped ? &bd->rOrigSrc : &bd->rSrc;
    const RECTL *rl;
    BYTE        *src = NULL;
    long        pitch = 0;
    int         sw;
    int         sh;
    int         self = 0;
    WORD        key = 0;
    WORD        fillc;
    DWORD       count;
    DWORD       i;
    RECT        c;
    int         w;
    int         y;
    int         x;
    int         step;
    int         y0;
    int         y1;
    WORD        *d;
    const WORD  *s;
    int         fsx = 0;
    int         fsy = 0;
    int         dk = m8dd_buf( bd->lpDDDestSurface );
    int         sk = -1;
    int         back;

    if( other != 0 || dk < 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    back = dk != m8dd_front;
    if( back ) {
        m8dd_fresh( dk );
    }
    if( bd->dwFlags & DDBLT_COLORFILL ) {
        if( keyed ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        fillc = (WORD)bd->bltFX.dwFillColor;
    } else if( bd->lpDDSrcSurface != NULL &&
               (!(bd->dwFlags & DDBLT_ROP) || bd->bltFX.dwROP == M8DD_SRCCOPY) ) {
        /* A source and no ROP is a plain copy. */
        sk = m8dd_buf( bd->lpDDSrcSurface );
        if( sk >= 0 ) {
            self = sk == dk;
            src = (BYTE *)m8dd_at( sk, 0, 0 );
            pitch = m8dd->pitch;
            sw = m8dd->width;
            sh = m8dd->height;
            if( keyed && self ) {
                return( DDHAL_DRIVER_NOTHANDLED );
            }
        } else if( (src = m8dd_sysmem16( bd->lpDDSrcSurface, &pitch, &sw, &sh )) == NULL ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( os->right - os->left != od->right - od->left ||
            os->bottom - os->top != od->bottom - od->top ||
            os->left < 0 || os->top < 0 || os->right > sw || os->bottom > sh ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( keyed ) {
            const DDCOLORKEY *ck = (bd->dwFlags & DDBLT_KEYSRCOVERRIDE) ?
                &bd->bltFX.ddckSrcColorkey :
                (const DDCOLORKEY *)((BYTE *)bd->lpDDSrcSurface + M8DD_LCL_CKSRCBLT);

            if( ck->dwColorSpaceLowValue != ck->dwColorSpaceHighValue ||
                ck->dwColorSpaceLowValue > 0xFFFF ) {
                return( DDHAL_DRIVER_NOTHANDLED );
            }
            key = (WORD)ck->dwColorSpaceLowValue;
        }
    } else {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    if( bd->IsClipped ) {
        rl = (const RECTL *)bd->prDestRects;
        count = bd->dwRectCnt;
        if( self && count > 1 ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
    } else {
        rl = od;
        count = 1;
    }
    if( back ) {
        /* A clear of the whole back buffer is its description, not writes. */
        m8dd_clip_fb( &c, &rl[0] );
        if( (bd->dwFlags & DDBLT_COLORFILL) && count == 1 && c.left == 0 && c.top == 0 &&
            c.right == (long)m8dd->width && c.bottom == (long)m8dd->height ) {
            m8dd_desc[dk].known = 1;
            m8dd_desc[dk].filled = 0;
            m8dd_desc[dk].colour = fillc;
            m8dd_desc[dk].n = 0;
            m8dd_tri_n[dk] = 0;
            m8dd_ovl_n[dk] = 0;
            ++m8d3d_stat[18];
            bd->ddRVal = DD_OK;
            return( DDHAL_DRIVER_HANDLED );
        }
        /* A part cleared to the colour the description already gives it, away from its
         * rectangles and before any triangle, changes nothing: programs that clear only
         * last frame's extents (the DX5 SDK framework) keep the fast Flip. */
        if( (bd->dwFlags & DDBLT_COLORFILL) && m8dd_desc[dk].known && !m8dd_desc[dk].filled &&
            fillc == m8dd_desc[dk].colour && m8dd_tri_n[dk] == 0 ) {
            int j;
            int hit = 0;

            for( i = 0; i < count && !hit; ++i ) {
                m8dd_clip_fb( &c, &rl[i] );
                for( j = 0; j < m8dd_desc[dk].n; ++j ) {
                    const RECT *r = &m8dd_desc[dk].d[j];

                    hit |= r->left < c.right && c.left < r->right && r->top < c.bottom && c.top < r->bottom;
                }
            }
            if( !hit ) {
                ++m8d3d_stat[66];
                bd->ddRVal = DD_OK;
                return( DDHAL_DRIVER_HANDLED );
            }
        }
        /* A copy from system memory over the scene: an overlay, drawn by the card. */
        if( keyed && sk < 0 && count == 1 && m8dd_tri_n[dk] != 0 &&
            c.left == od->left && c.top == od->top && c.right == od->right && c.bottom == od->bottom &&
            m8dd_ovl_add( dk, src + os->top * pitch + os->left * 2, pitch, &c, keyed ? key : M8DD_OVL_NOKEY ) ) {
            ++m8d3d_stat[88];
            bd->ddRVal = DD_OK;
            return( DDHAL_DRIVER_HANDLED );
        }
        if( m8dd_tri_n[dk] != 0 ) {
            ++m8d3d_stat[keyed ? 89 : 90];
        }
        m8dd_tris_to_ram( dk );
    } else {
        /* Drawn on the shown buffer directly: RAM is the truth from here. */
        m8dd_ready_all( dk );
        m8dd_desc[dk].known = 0;
        m8dd_written[dk] = 1;
        m8dd_card.known = 0;
    }
    if( sk >= 0 && sk != dk ) {
        m8dd_ready_all( sk );
    }
    for( i = 0; i < count; ++i ) {
        m8dd_clip_fb( &c, &rl[i] );
        w = c.right - c.left;
        if( w <= 0 || c.bottom <= c.top ) {
            continue;
        }
        if( back ) {
            m8dd_ready( dk, &c );
            if( self ) {
                RECT sr;

                sr.left = c.left - od->left + os->left;
                sr.top = c.top - od->top + os->top;
                sr.right = sr.left + w;
                sr.bottom = sr.top + (c.bottom - c.top);
                m8dd_ready( dk, &sr );
            }
        }
        if( bd->dwFlags & DDBLT_COLORFILL ) {
            DWORD   two = fillc | ((DWORD)fillc << 16);
            DWORD   *q;
            int     n;

            for( y = c.top; y < c.bottom; ++y ) {
                d = m8dd_at( dk, c.left, y );
                x = 0;
                if( (DWORD)d & 2 ) {
                    d[x++] = fillc;
                }
                q = (DWORD *)(d + x);
                for( n = (w - x) / 2; n > 0; --n ) {
                    *q++ = two;
                }
                if( (w - x) & 1 ) {
                    d[w - 1] = fillc;
                }
            }
            if( back ) {
                m8dd_dirty( dk, &c );
            } else {
                m8dd_send( &c, 1 );
            }
            continue;
        } else {
            /* Rows in the order that reads each source row before it is
             * overwritten; memmove takes care of a row onto itself. */
            long sx = c.left - od->left + os->left;
            long sy = c.top - od->top + os->top;

            fsx = (int)sx;
            fsy = (int)sy;

            if( self && c.top > sy ) {
                y0 = c.bottom - 1;
                y1 = c.top - 1;
                step = -1;
            } else {
                y0 = c.top;
                y1 = c.bottom;
                step = 1;
            }
            if( !self && !keyed && !back ) {
                M8DD_DIFF   g;

                g.open = 0;
                for( y = c.top; y < c.bottom; ++y ) {
                    m8dd_diff_row( &g, y, c.left, w,
                                   (const WORD *)(src + (sy + y - c.top) * pitch + sx * 2) );
                }
                m8dd_diff_close( &g );
                continue;
            }
            for( y = y0; y != y1; y += step ) {
                d = m8dd_at( dk, c.left, y );
                s = (const WORD *)(src + (sy + y - c.top) * pitch + sx * 2);
                if( keyed ) {
                    for( x = 0; x < w; ++x ) {
                        if( s[x] != key ) {
                            d[x] = s[x];
                        }
                    }
                } else {
                    memmove( d, s, w * 2 );
                }
            }
        }
        if( back ) {
            m8dd_dirty( dk, &c );
        } else if( self ) {
            m8dd_copied( fsx, fsy, &c );
        } else {
            m8dd_send( &c, 0 );
        }
    }
    bd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* A blit DDRAW does itself writes and reads RAM directly: the buffers it
 * touches are put in RAM first and held as unknown, so no description is
 * left that no longer matches their pixels. */
static DWORD m8dd_blt16( M8DD_BLT *bd )
{
    LARGE_INTEGER   t0;
    LARGE_INTEGER   t1;
    DWORD           rc;
    int             k;

    /* Nothing reads the Z buffer, and each frame is sorted afresh. */
    if( bd->dwFlags & DDBLT_DEPTHFILL ) {
        bd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    QueryPerformanceCounter( &t0 );
    rc = m8dd_blt16_do( bd );
    QueryPerformanceCounter( &t1 );
    m8d3d_stat[16] += t1.LowPart - t0.LowPart;
    ++m8d3d_stat[17];

    if( rc == DDHAL_DRIVER_NOTHANDLED ) {
        if( (k = m8dd_buf( bd->lpDDDestSurface )) >= 0 ) {
            m8dd_ready_all( k );
            m8dd_desc[k].known = 0;
            if( k == m8dd_front ) {
                m8dd_card.known = 0;
            }
        }
        if( (k = m8dd_buf( bd->lpDDSrcSurface )) >= 0 ) {
            m8dd_ready_all( k );
        }
    }
    return( rc );
}

/* DDHAL_FLIPDATA. */
typedef struct {
    LPVOID  lpDD;
    LPVOID  lpSurfCurr;
    LPVOID  lpSurfTarg;
    DWORD   dwFlags;
    HRESULT ddRVal;
    LPVOID  Flip;
} M8DD_FLIP;

/* The part of the card's old rectangle o that none of t's rectangles from
 * `from` on covers, filled with `colour`: a pixel the new frame draws over is
 * never filled first, so nothing on screen goes to the background and back. */
static void m8dd_fill_outside( const RECT *o, const M8DD_DESC *t, int from, WORD colour )
{
    const RECT  *n;
    RECT        p;
    long        top;
    long        bot;

    for( ; from < t->n; ++from ) {
        n = &t->d[from];
        if( n->left >= o->right || n->right <= o->left || n->top >= o->bottom || n->bottom <= o->top ) {
            continue;
        }
        top = o->top > n->top ? o->top : n->top;
        bot = o->bottom < n->bottom ? o->bottom : n->bottom;
        p = *o;
        if( o->top < n->top ) {
            p.bottom = n->top;
            m8dd_fill_outside( &p, t, from + 1, colour );
        }
        p = *o;
        if( n->bottom < o->bottom ) {
            p.top = n->bottom;
            m8dd_fill_outside( &p, t, from + 1, colour );
        }
        p.top = top;
        p.bottom = bot;
        if( o->left < n->left ) {
            p.left = o->left;
            p.right = n->left;
            m8dd_fill_outside( &p, t, from + 1, colour );
        }
        if( n->right < o->right ) {
            p.left = n->right;
            p.right = o->right;
            m8dd_fill_outside( &p, t, from + 1, colour );
        }
        return;
    }
    m8dd_op( 1, o, colour );
}

/* The target buffer shown. While both it and the card are described with the
 * same colour, only the card's old rectangles are filled back with it and the
 * target's rectangles sent: the static part of the frame never crosses the
 * bus, and RAM is not read outside the rectangles. */
/* Each of buffer k's triangles' boxes, for the next flip to erase. */
static void m8dd_note_boxes( int k, RECT *r )
{
    const short *v = m8dd_tri_v[k];
    int         i;
    int         j;

    m8dd_card_boxes = m8dd_tri_n[k];
    memcpy( m8dd_card_v, v, m8dd_card_boxes * 6 * sizeof( short ) );
    memcpy( m8dd_card_i, m8dd_tri_i[k], m8dd_card_boxes * sizeof( WORD ) );
    memcpy( m8dd_card_g, m8dd_tri_g[k], m8dd_card_boxes * 3 * sizeof( DWORD ) );
    for( i = 0; i < m8dd_card_boxes; ++i, v += 6, ++r ) {
        r->left = r->right = v[0];
        r->top = r->bottom = v[1];
        for( j = 1; j < 3; ++j ) {
            if( v[2 * j] < r->left ) {
                r->left = v[2 * j];
            }
            if( v[2 * j] > r->right ) {
                r->right = v[2 * j];
            }
            if( v[2 * j + 1] < r->top ) {
                r->top = v[2 * j + 1];
            }
            if( v[2 * j + 1] > r->bottom ) {
                r->bottom = v[2 * j + 1];
            }
        }
        ++r->right;
        ++r->bottom;
    }
}

/* Two pages on the card at 640x480, pitch 1024: a frame is drawn on the hidden page and
 * shown whole, so the beam never meets an erased box. The card takes CRT_OFFSET once a
 * frame, about the start of the blank, and until then the old page is on screen and must
 * not be drawn on. Only the high word is written: the pages differ in nothing else, and
 * other threads can run between two writes. m8dd_card_box holds page 0's boxes. */
#define M8DD_SUBSYS         0x42E8
#define M8DD_CRT_OFFSET_HI  0x2EEE
#define M8DD_PAGE1_HI       2           /* 512 rows x 1024 bytes / 4 = 0x20000 */
#define M8DD_PAGE_TICKS     18000       /* 15 ms at 1193180 Hz: over a frame at 72 Hz */

/* About 84 us at 83.5 MHz (LOOP is 7 clocks on a 486), in registers only: a loop that
 * stores uses the bus, which the Sound Blaster's DMA and the XT-CF need. */
extern void m8dd_spin( void );
#pragma aux m8dd_spin = "mov ecx, 1000" 0xE2 0xFE modify [ecx];

static int      m8dd_pages_on;
static int      m8dd_page;              /* the page last written to CRT_OFFSET */
static int      m8dd_page_pending;      /* that write may not have taken effect */
static DWORD    m8dd_page_t;            /* when it was written */
static int      m8dd_page_in_blank;     /* it landed during a blank */
static int      m8dd_page_fed;          /* it went in the frame's queue: the marker read the latch */
static RECT     m8dd_page1_box[M8DD_TRIS_MAX];
static int      m8dd_page_boxes[2];

static void m8dd_page_show( int p )
{
    ((DWORD *)m8dd->gdi_lin)[4] = p;
    outpw( M8DD_CRT_OFFSET_HI, p ? M8DD_PAGE1_HI : 0 );
    m8dd_page = p;
}

/* Back to page 0, whose frame is older: the card is no longer as described. */
static void m8dd_pages_leave( void )
{
    if( m8dd_pages_on ) {
        m8dd_page_show( 0 );
        m8dd_pages_on = 0;
        m8dd_page_pending = 0;
        m8dd_card.known = 0;
        m8dd_card_boxes = 0;
    }
}

/* Until the page last shown has taken effect. The latch was acknowledged at the write, so
 * set now means a blank has begun since: nothing to wait for. A write that landed inside a
 * blank misses it, and the latch sets again for as long as a blank lasts, so that one must see
 * the latch stay clear and then a new blank. */
static void m8dd_page_wait( void )
{
    LARGE_INTEGER   t0;
    LARGE_INTEGER   t1;
    unsigned        n = 480;            /* ~40 ms */

    if( !m8dd_page_pending ) {
        return;
    }
    m8dd_page_pending = 0;
    if( m8dd_page_fed ) {
        m8dd_page_fed = 0;
        m8dd_page_in_blank = m8d3d_feed_blank;
        /* GetTickCount is the VMM's system time, which the marker read. */
        if( GetTickCount() - m8d3d_feed_showms >= 15 ) {
            return;
        }
    }
    if( !m8dd_page_in_blank && (inpw( M8DD_SUBSYS ) & 1) ) {
        return;
    }
    QueryPerformanceCounter( &t0 );
    if( t0.LowPart - m8dd_page_t >= M8DD_PAGE_TICKS ) {
        return;
    }
    if( m8dd_page_in_blank ) {
        do {
            outpw( M8DD_SUBSYS, 0x0001 );
            m8dd_spin();
        } while( (inpw( M8DD_SUBSYS ) & 1) && --n != 0 );
    }
    while( n != 0 && !(inpw( M8DD_SUBSYS ) & 1) ) {
        m8dd_spin();
        --n;
    }
    QueryPerformanceCounter( &t1 );
    m8d3d_stat[19] += t1.LowPart - t0.LowPart;
}

/* DDHAL_WAITFORVERTICALBLANKDATA. */
typedef struct {
    DWORD   lpDD;
    DWORD   dwFlags;
    DWORD   bIsInVB;
    DWORD   hEvent;
    HRESULT ddRVal;
    DWORD   WaitForVerticalBlank;
} M8DD_WAITVB;

#define M8DD_WAITVB_BLOCKBEGIN  0x00000001
#define M8DD_WAITVB_BLOCKEND    0x00000004
#define M8DD_WAITVB_TESTVB      0x80000006

/* The 8514 side's blank, from the SUBSYS_STAT latch: without this DirectDraw times the VGA's
 * 3DAh, which runs at the VGA half's rate, not the picture's. The latch sets again for as long
 * as a blank lasts, so "in a blank" is the latch setting again straight after an
 * acknowledge. Seeing it set also means a blank began since the last CRT_OFFSET write (that
 * write acknowledges it), so a pending page has been shown. The VGA half keeps DirectDraw's own. */
static int m8dd_vb_set( void )
{
    if( inpw( M8DD_SUBSYS ) & 1 ) {
        m8dd_page_pending = 0;
        return( 1 );
    }
    return( 0 );
}

static int m8dd_vb_in( void )
{
    outpw( M8DD_SUBSYS, 0x0001 );
    m8dd_spin();
    return( m8dd_vb_set() );
}

/* One acknowledge can read clear inside a blank (card: BLOCKEND returned in 8 ms, faster than
 * the refresh), so the blank is taken as over only after two clear reads in a row. */
static int m8dd_vb_still( void )
{
    return( m8dd_vb_in() || m8dd_vb_in() );
}

static DWORD __stdcall m8dd_wait_vblank( M8DD_WAITVB *wd )
{
    unsigned n = 480;                   /* ~40 ms */

    if( m8dd->vga ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    switch( wd->dwFlags ) {
    case M8DD_WAITVB_TESTVB:
        wd->bIsInVB = m8dd_vb_set() && m8dd_vb_still();
        break;
    case M8DD_WAITVB_BLOCKBEGIN:
    case M8DD_WAITVB_BLOCKEND:
        while( m8dd_vb_still() && --n != 0 ) {
        }
        while( n != 0 && !m8dd_vb_set() ) {
            m8dd_spin();
            --n;
        }
        if( wd->dwFlags == M8DD_WAITVB_BLOCKEND ) {
            while( m8dd_vb_still() && n != 0 ) {
                --n;
            }
        }
        break;
    default:
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    wd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* Buffer k's triangles on the hidden page, then that page shown. 0, with page 0 shown and
 * the card not as described, if the engine could not be used. */
static int m8dd_page_frame( int k )
{
    /* At 320x240 the pages are that size: the rest of their rows holds textures. */
    RECT                all = { 0, 0, 640, 480 };
    LARGE_INTEGER       t;
    int                 h;
    int                 i;
    int                 extra = 0;
    RECT                ovbox[M8DD_OVL_MAX];

    if( m8d3d_half_on() ) {
        all.right = 320;
        all.bottom = 240;
    }
    if( !m8dd_pages_on ) {
        if( !m8d3d_replay( &all, 1, 0, M8DD_PAGE1_Y, NULL, NULL, NULL, 0 ) ) {
            m8d3d_feed_go();
            m8dd_card.known = 0;
            return( 0 );
        }
        m8d3d_feed_go();
        m8d3d_feed_finish();
        /* Page 0 too: it holds the last slow frame in the desktop's colour cube, whose black
         * is another colour in a program's own palette ([d3d] palette=1). */
        if( !m8d3d_replay( &all, 1, 0, 0, NULL, NULL, NULL, 0 ) ) {
            m8d3d_feed_go();
            m8dd_card.known = 0;
            return( 0 );
        }
        m8d3d_feed_go();
        m8d3d_feed_finish();
        m8dd_pages_on = 1;
        m8dd_page = 0;
        m8dd_page_boxes[0] = 0;
        m8dd_page_boxes[1] = 0;
    }
    h = !m8dd_page;
    if( !m8dd_ovl_upload( k ) ) {
        m8dd_pages_leave();
        return( 0 );
    }
    m8dd_page_wait();
    if( !m8d3d_replay( h ? m8dd_page1_box : m8dd_card_box, m8dd_page_boxes[h], 0, h ? M8DD_PAGE1_Y : 0,
                       m8dd_tri_v[k], m8dd_tri_i[k], m8dd_tri_g[k], m8dd_tri_n[k] ) ) {
        m8d3d_feed_go();
        m8dd_pages_leave();
        return( 0 );
    }
    extra = m8dd_ovl_queue( k, h ? M8DD_PAGE1_Y : 0, ovbox, M8DD_OVL_MAX );
    /* The show after the frame's last write, in the same queue; a marker then reads the blank
     * latch for m8dd_page_wait (m8dd_page_fed). */
    ((DWORD *)m8dd->gdi_lin)[4] = h;
    m8dd_page = h;
    m8d3d_q_add( M8DD_CRT_OFFSET_HI, h ? M8DD_PAGE1_HI : 0 );
    m8d3d_q_add( M8DD_SUBSYS, 0x0001 );
    m8d3d_q_add( 0, 0 );
    m8d3d_feed_go();
    m8dd_page_fed = 1;
    QueryPerformanceCounter( &t );
    m8dd_page_t = t.LowPart;
    m8dd_page_pending = 1;
    m8dd_note_boxes( k, h ? m8dd_page1_box : m8dd_card_box );
    m8dd_page_boxes[h] = m8dd_tri_n[k];
    /* The overlays' boxes too, for the next frame on this page to erase. */
    for( i = 0; i < extra && m8dd_page_boxes[h] < M8DD_TRIS_MAX; ++i ) {
        (h ? m8dd_page1_box : m8dd_card_box)[m8dd_page_boxes[h]++] = ovbox[i];
    }
    return( 1 );
}

/* A frame of only triangles on black, over a card that shows the same: nothing goes
 * through the 16-bit side, which costs a GetDC and a thunk. The last frame's boxes
 * are erased and the triangles drawn; the buffer's selection waits in the batch for
 * the next time RAM has to reach the card. */
static void m8dd_flip16_fast( int k )
{
    WORD    *e;

    if( m8dd_bl[0] != 0 && (e = m8dd_bl + 1 + 6 * (m8dd_bl[0] - 1))[0] == 2 ) {
        e[5] = (WORD)k;
    } else {
        m8dd_op( 2, NULL, (WORD)k );
    }
    /* Index 0 is black in fb16.c's palette. */
    /* The same triangles as the card shows: the frame is there already. */
    if( m8dd_ovl_n[k] != 0 || m8dd_tri_n[k] != m8dd_card_boxes ||
        memcmp( m8dd_tri_v[k], m8dd_card_v, m8dd_card_boxes * 6 * sizeof( short ) ) != 0 ||
        memcmp( m8dd_tri_i[k], m8dd_card_i, m8dd_card_boxes * sizeof( WORD ) ) != 0 ||
        memcmp( m8dd_tri_g[k], m8dd_card_g, m8dd_card_boxes * 3 * sizeof( DWORD ) ) != 0 ) {
        if( m8dd_pages_ok ) {
            if( !m8dd_page_frame( k ) ) {
                m8dd_front = k;
                return;
            }
        } else {
            m8d3d_replay( m8dd_card_box, m8dd_card_boxes, 0, 0, m8dd_tri_v[k], m8dd_tri_i[k], m8dd_tri_g[k], m8dd_tri_n[k] );
            m8d3d_feed_go();
            m8dd_note_boxes( k, m8dd_card_box );
        }
        m8dd_fp_stale = 1;
    }
    m8dd_card = m8dd_desc[k];
    m8dd_front = k;
}

/* C:\M8D3D.INI [diag] runs=1: at Flip, a buffer the program wrote by Lock is measured for how
 * many single-colour runs its rows hold, to price sending it as engine spans instead of pixels.
 * [122] frames measured, [123] runs, [124] rows, [125] rows of 4 runs or fewer, [126] ticks. */
static void m8dd_runs16( int k )
{
    static int  on = -1;
    DWORD       t0;
    int         y;

    if( on < 0 ) {
        on = (int)GetPrivateProfileInt( "diag", "runs", 0, "C:\\M8D3D.INI" );
    }
    if( !on || !m8dd_written[k] ) {
        return;
    }
    t0 = m8dd_ticks();
    for( y = 0; y < (int)m8dd->height; ++y ) {
        const WORD  *s = m8dd_at( k, 0, y );
        int         w = (int)m8dd->width;
        int         x;
        int         n = 1;

        for( x = 1; x < w; ++x ) {
            n += s[x] != s[x - 1];
        }
        m8d3d_stat[123] += n;
        m8d3d_stat[125] += n <= 4;
    }
    m8d3d_stat[124] += m8dd->height;
    ++m8d3d_stat[122];
    m8d3d_stat[126] += m8dd_ticks() - t0;
}

static DWORD m8dd_flip16( M8DD_FLIP *fd )
{
    int             k = m8dd_buf( fd->lpSurfTarg );
    M8DD_DESC       *t;
    int             i;
    LARGE_INTEGER   t0;
    LARGE_INTEGER   t1;
    LARGE_INTEGER   t2;

    if( k < 0 || m8dd_back == 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    QueryPerformanceCounter( &t0 );
    m8dd_tris_sort( k );
    m8dd_runs16( k );
    if( m8dd_lscan[k] ) {
        m8dd_lscan[k] = 0;
        if( m8dd_tri_n[k] != m8dd_lscan_tris[k] ) {
            ++m8d3d_stat[92];
            m8dd_desc[k].known = 0;
        } else if( !m8dd_lscan_make( k ) ) {
            ++m8d3d_stat[93];
            m8dd_desc[k].known = 0;
        } else {
            ++m8d3d_stat[91];
        }
    }
    m8dd_written[1 - k] = 0;
    m8dd_stale[1 - k] = 1;
    /* GDI drew on the card since the last Flip (a program's own window
     * repainted): the card is no longer as described. */
    if( m8dd->gdi_lin != 0 && *(DWORD *)m8dd->gdi_lin != m8dd_gdi_seen ) {
        m8dd_gdi_seen = *(DWORD *)m8dd->gdi_lin;
        m8dd_card.known = 0;
        ++m8d3d_flip_why[0];
    }
    t = &m8dd_desc[k];
    if( t->known && t->n == 0 && t->colour == 0 && m8dd_card.known && m8dd_card.n == 0 && m8dd_card.colour == 0 ) {
        m8dd_flip16_fast( k );
        QueryPerformanceCounter( &t2 );
        m8d3d_stat[12] += t2.LowPart - t0.LowPart;
        m8d3d_stat[14] += t2.LowPart - t0.LowPart;
        ++m8d3d_stat[15];
        fd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    ++m8d3d_flip_why[1];
    /* Not into RAM: as boxes they would be what the card shows, and the next Flip would be
     * slow for them too, every frame after. A slow Flip shows the frame without them. */
    if( m8dd_ovl_n[k] != 0 ) {
        m8dd_ovl_n[k] = 0;
    }
    m8d3d_flip_why[2] += !t->known;
    m8d3d_flip_why[3] += !m8dd_card.known;
    m8d3d_flip_why[4] += t->n != 0;
    m8d3d_flip_why[5] += t->colour != 0;
    m8dd_pages_leave();
    if( m8dd_fp_stale ) {
        m8dd_op( 5, NULL, 0 );
        m8dd_fp_stale = 0;
    }
    m8dd_op( 2, NULL, (WORD)k );
    if( t->known ) {
        if( m8dd_card.known && m8dd_card.colour == t->colour ) {
            for( i = 0; i < m8dd_card.n; ++i ) {
                m8dd_fill_outside( &m8dd_card.d[i], t, 0, t->colour );
            }
            for( i = 0; i < m8dd_card_boxes; ++i ) {
                m8dd_fill_outside( &m8dd_card_box[i], t, 0, t->colour );
            }
        } else {
            m8dd_op( 1, NULL, t->colour );
        }
        for( i = 0; i < t->n; ++i ) {
            m8dd_op( 0, &t->d[i], 0 );
        }
        m8dd_card = *t;
    } else {
        m8dd_op( 0, NULL, 0 );
        m8dd_card.known = 0;
    }
    m8dd_flush();
    QueryPerformanceCounter( &t1 );
    if( m8dd_tri_n[k] ) {
        m8d3d_replay( NULL, 0, 0, 0, m8dd_tri_v[k], m8dd_tri_i[k], m8dd_tri_g[k], m8dd_tri_n[k] );
        m8d3d_feed_go();
        m8d3d_feed_finish();
        m8dd_fp_stale = 1;
    }
    m8dd_note_boxes( k, m8dd_card_box );
    QueryPerformanceCounter( &t2 );
    m8d3d_stat[12] += t2.LowPart - t0.LowPart;
    m8d3d_stat[13] += t1.LowPart - t0.LowPart;
    m8d3d_stat[14] += t2.LowPart - t1.LowPart;
    ++m8d3d_stat[15];
    m8dd_front = k;
    fd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* At 8 bpp: the target page shown by one CRT_OFFSET write, which takes effect at the next frame
 * (M8PAGE). DDRAW then swaps the surfaces' memory. */
/* Page p of the flip chain when card rectangle c lies inside it, else -1. */
static int m8dd_dfr_page( const RECT *c )
{
    int p;
    int base;

    if( m8dd->fb16 || m8dd_flip8_back == NULL || m8dd->pitch != M8DD_DFR_COLS ) {
        return( -1 );
    }
    p = c->top >= M8DD_PAGE1_Y;
    base = p ? M8DD_PAGE1_Y : 0;
    if( c->left < 0 || c->right > M8DD_DFR_COLS || c->top < base || c->bottom > base + M8DD_DFR_ROWS ) {
        return( -1 );
    }
    return( p );
}

/* Engine fills of colour c over n card rectangles. */
static int m8dd_dfr_fills( const RECT *r, int n, BYTE c )
{
    BYTE    *hot = (BYTE *)m8dd->hot;
    int     ok;
    int     i;

    if( n == 0 ) {
        return( 1 );
    }
    hot[H_BUSY] = 1;
    ok = m8dd_plain( M8_MIX_FRGD_REPLACE );
    if( ok ) {
        outpw( M8_FRGD_COLOR, c );
    }
    for( i = 0; ok && i < n; ++i ) {
        ok = m8dd_rect( &r[i], 0, 0, 0 );
    }
    m8dd_forget( hot );
    hot[H_BUSY] = 0;
    return( ok );
}

#define M8_BKGD_MIX         0xB6E8
#define M8_DP_MONO_HOST     0x3251      /* extended path: a 1 bit takes FRGD_MIX, a 0 bit BKGD_MIX */

/* Colour fg over the 1 bits of a mask `wb` bytes a row, rows unpadded, MSB the leftmost pixel; 0
 * bits leave the card alone. As m8hw.c m8_mono (ATIM8's text path): the expansion is wb x 8
 * wide and the extended scissors cut it back to r; DP_CONFIG is written last, which flushes the
 * blit source FIFO. */
static int m8dd_mono( const RECT *r, int wb, const BYTE *bits, BYTE fg )
{
    DWORD   bytes = (DWORD)wb * (r->bottom - r->top);
    int     ok;

    if( !m8dd_idle() ) {
        return( 0 );
    }
    outpw( M8_EXT_SCISSOR_L, r->left );
    outpw( M8_EXT_SCISSOR_T, r->top );
    outpw( M8_EXT_SCISSOR_R, r->right - 1 );
    outpw( M8_EXT_SCISSOR_B, r->bottom - 1 );
    outpw( M8_WRT_MASK, 0x00FF );
    outpw( M8_RD_MASK, 0x00FF );
    outpw( M8_MULTIFUNC_CNTL, M8_MF_PIX_CNTL );
    outpw( M8_FRGD_MIX, M8_MIX_FRGD_REPLACE );
    outpw( M8_FRGD_COLOR, fg );
    outpw( M8_BKGD_MIX, M8_MIX_LEAVE );
    outpw( M8_DP_CONFIG, M8_DP_MONO_HOST );
    /* Eleven writes so far into a 16-deep FIFO that drops what overflows: let it drain before the
     * five that start the blit, or a lost DEST_Y_END sends the mask into BKGD_COLOR. */
    if( !m8dd_idle() ) {
        return( 0 );
    }
    outpw( M8_CUR_X, r->left );
    outpw( M8_DEST_X_START, r->left );
    outpw( M8_DEST_X_END, r->left + wb * 8 );
    outpw( M8_CUR_Y, r->top );
    outpw( M8_DEST_Y_END, r->bottom );
    m8dd_outsw( (const WORD *)bits, (unsigned)(bytes / 2) );
    if( bytes & 1 ) {
        outpw( M8_PIX_TRANS, bits[bytes - 1] );
    }
    ok = m8dd_idle();
    outpw( M8_EXT_SCISSOR_L, M8_EXT_SCISSOR_MIN );
    outpw( M8_EXT_SCISSOR_T, M8_EXT_SCISSOR_MIN );
    outpw( M8_EXT_SCISSOR_R, M8_EXT_SCISSOR_MAX );
    outpw( M8_EXT_SCISSOR_B, M8_EXT_SCISSOR_MAX );
    outpw( M8_DP_CONFIG, M8_DP_8514 );
    return( ok );
}

/* Card rectangle r from the shadow as the background colour bg filled by the engine and one 1-bit
 * mask per other colour, when that is fewer bus bytes than the pixels; 0 if not worth it (the
 * caller sends the pixels). A flat-shaded frame has few colours in a run: a cube's three faces
 * cost 3 bits a pixel, its outline-free text 1, against 8. */
#define M8DD_MASK_COLOURS   6
/* C:\M8D3D.INI [ddraw] masks, read when a flip chain is made. Off by default: built in C, a mask
 * costs more CPU than its bus saving (card 11-17: build 0.15 s, send 0.05 s, pixels 0.17 s a frame). */
static int m8dd_masks_on;
/* [96-103] 8 bpp page flush: ticks in all, ticks sending pixels, building masks, sending masks,
 * engine fills; runs sent as pixels, as masks; masks that failed. */
static DWORD m8dd_ticks( void )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return( t.LowPart );
}
/* VMM page-ins so far (System Monitor's counter), for [106]-[107]; 0 if unreadable. */
static DWORD m8dd_pageins( void )
{
    static HKEY h;
    DWORD       v = 0;
    DWORD       type;
    DWORD       size = sizeof( v );

    if( h == NULL ) {
        HKEY s;

        if( RegOpenKeyEx( HKEY_DYN_DATA, "PerfStats\\StartStat", 0, KEY_READ, &s ) == ERROR_SUCCESS ) {
            RegQueryValueEx( s, "VMM\\cPageIns", NULL, &type, (BYTE *)&v, &size );
            RegCloseKey( s );
        }
        if( RegOpenKeyEx( HKEY_DYN_DATA, "PerfStats\\StatData", 0, KEY_READ, &h ) != ERROR_SUCCESS ) {
            h = NULL;
            return( 0 );
        }
        size = sizeof( v );
    }
    RegQueryValueEx( h, "VMM\\cPageIns", NULL, &type, (BYTE *)&v, &size );
    return( v );
}

/* Bit (7 - i) of byte (j - 1) for colour slot j and pixel i of 8: slots 1-4 in m8dd_mlo, 5-6 in
 * m8dd_mhi, slot 7 (not seen yet) as m8dd_mhi's top bit. The cache writes through to a slow bus,
 * so the build keeps its bits in registers and stores one byte a colour per 8 pixels. */
static DWORD m8dd_mlo[8 * 8];
static DWORD m8dd_mhi[8 * 8];
#define M8DD_UNSEEN         7
#define M8DD_PX( i )        j = slot[s[i]]; lo |= m8dd_mlo[j * 8 + (i)]; hi |= m8dd_mhi[j * 8 + (i)]

/* [106] page-ins while building masks, [107] in whole flushes, [108] pixels the build scanned. */
static int m8dd_send_masks( const RECT *r, BYTE bg, int *ok )
{
    /* Mask k at mask + k * wb * h. Only the touched bytes are paged in. */
    static BYTE     mask[M8DD_MASK_COLOURS * (M8DD_DFR_COLS / 8) * M8DD_DFR_ROWS];
    BYTE            slot[256];
    BYTE            col[M8DD_MASK_COLOURS];
    int             w = r->right - r->left;
    int             h = r->bottom - r->top;
    int             wb = (w + 7) / 8;
    DWORD           wbh = (DWORD)wb * h;
    BYTE            *out = mask;
    int             n = 0;
    int             y;
    int             xb;
    int             i;
    int             k;
    unsigned        j;
    DWORD           lo;
    DWORD           hi;
    DWORD           t0;
    DWORD           pi;
    BYTE            *hot = (BYTE *)m8dd->hot;

    if( !m8dd_masks_on ) {
        return( 0 );
    }
    if( m8dd_mhi[M8DD_UNSEEN * 8] == 0 ) {
        for( j = 1; j < 8; ++j ) {
            for( i = 0; i < 8; ++i ) {
                if( j <= 4 ) {
                    m8dd_mlo[j * 8 + i] = (DWORD)(0x80 >> i) << (8 * (j - 1));
                } else if( j <= 6 ) {
                    m8dd_mhi[j * 8 + i] = (DWORD)(0x80 >> i) << (8 * (j - 5));
                } else {
                    m8dd_mhi[j * 8 + i] = 0x80000000UL;
                }
            }
        }
    }
    /* One pass: each pixel sets its bit in its colour's mask; slot 0 is bg. A group of 8 holding
     * a colour not seen yet gives it a slot, zeroes that mask so far, and is done again. */
    t0 = m8dd_ticks();
    pi = m8dd_pageins();
    m8d3d_stat[108] += (DWORD)w * h;
    memset( slot, M8DD_UNSEEN, sizeof( slot ) );
    slot[bg] = 0;
    for( y = r->top; y < r->bottom; ++y ) {
        const BYTE *s = (const BYTE *)((DWORD)m8dd_row( y ) + r->left);

        for( xb = 0; xb < wb; ++xb, s += 8, ++out ) {
            int e = w - xb * 8;

            for( ;; ) {
                lo = hi = 0;
                if( e >= 8 ) {
                    M8DD_PX( 0 ); M8DD_PX( 1 ); M8DD_PX( 2 ); M8DD_PX( 3 );
                    M8DD_PX( 4 ); M8DD_PX( 5 ); M8DD_PX( 6 ); M8DD_PX( 7 );
                } else {
                    for( i = 0; i < e; ++i ) {
                        M8DD_PX( i );
                    }
                }
                if( !(hi & 0x80000000UL) ) {
                    break;
                }
                for( i = 0; i < 8 && i < e; ++i ) {
                    if( slot[s[i]] == M8DD_UNSEEN ) {
                        if( n == M8DD_MASK_COLOURS ) {
                            m8d3d_stat[106] += m8dd_pageins() - pi;
                            m8d3d_stat[98] += m8dd_ticks() - t0;
                            return( 0 );
                        }
                        col[n] = s[i];
                        slot[s[i]] = (BYTE)++n;
                        memset( mask + (n - 1) * wbh, 0, (size_t)(out - mask) );
                    }
                }
            }
            {
                BYTE    *o = out;
                DWORD   v = lo;

                for( k = 0; k < n; ++k, o += wbh ) {
                    if( k == 4 ) {
                        v = hi;
                    }
                    *o = (BYTE)v;
                    v >>= 8;
                }
            }
        }
    }
    m8d3d_stat[106] += m8dd_pageins() - pi;
    m8d3d_stat[98] += m8dd_ticks() - t0;
    /* Each mask: a command set-up (~16 port writes) plus its bytes, against w bytes a row. */
    if( (DWORD)n * (wbh + 32) + 16 >= (DWORD)w * h ) {
        return( 0 );
    }
    *ok = m8dd_dfr_fills( r, 1, bg );
    ++m8d3d_stat[102];
    for( k = 0; *ok && k < n; ++k ) {
        t0 = m8dd_ticks();
        hot[H_BUSY] = 1;
        *ok = m8dd_mono( r, wb, mask + k * wbh, col[k] );
        m8d3d_stat[103] += !*ok;
        m8dd_forget( hot );
        hot[H_BUSY] = 0;
        m8d3d_stat[99] += m8dd_ticks() - t0;
        m8d3d_stat[75] += wbh;
    }
    return( 1 );
}

/* Card rectangle r from the shadow as a background fill of bg and one engine fill a row per run of
 * any other colour, when that costs less bus time than masks; 0 if not (the caller tries masks,
 * then pixels). A convex flat face is one span a row. Spans go colour by colour, three to a FIFO
 * check; the height register stays 0 across them. [109] spans sent, [110] ticks finding them,
 * [111] ticks sending them. */
#define M8DD_SPANS_MAX      2048
static int  m8dd_spans_on = 1;

static int m8dd_send_spans( const RECT *r, BYTE bg, int *ok )
{
    static WORD     sx0[M8DD_SPANS_MAX];
    static WORD     sx1[M8DD_SPANS_MAX];
    static WORD     sy[M8DD_SPANS_MAX];
    static BYTE     sk[M8DD_SPANS_MAX];
    BYTE            slot[256];
    BYTE            col[M8DD_MASK_COLOURS];
    int             w = r->right - r->left;
    int             h = r->bottom - r->top;
    int             wb = (w + 7) / 8;
    int             n = 0;
    int             ns = 0;
    int             y;
    int             k;
    int             i;
    DWORD           t0;
    BYTE            *hot = (BYTE *)m8dd->hot;

    if( !m8dd_spans_on ) {
        return( 0 );
    }
    t0 = m8dd_ticks();
    memset( slot, 0xFF, sizeof( slot ) );
    for( y = r->top; y < r->bottom; ++y ) {
        const BYTE *s = (const BYTE *)((DWORD)m8dd_row( y ));
        int         x = r->left;
        int         e = r->right;

        while( x < e ) {
            BYTE    v = s[x];
            int     x0 = x;

            while( ++x < e && s[x] == v ) {
            }
            if( v == bg ) {
                continue;
            }
            if( slot[v] == 0xFF ) {
                if( n == M8DD_MASK_COLOURS ) {
                    m8d3d_stat[110] += m8dd_ticks() - t0;
                    return( 0 );
                }
                col[n] = v;
                slot[v] = (BYTE)n++;
            }
            if( ns == M8DD_SPANS_MAX ) {
                m8d3d_stat[110] += m8dd_ticks() - t0;
                return( 0 );
            }
            sx0[ns] = (WORD)x0;
            sx1[ns] = (WORD)x;
            sy[ns] = (WORD)y;
            sk[ns++] = slot[v];
        }
    }
    m8d3d_stat[110] += m8dd_ticks() - t0;
    /* Bus time in tenths of a microsecond: a span ~4.3 port writes of 7.6 us; a mask its bytes at
     * 38 a byte (rep outsw) plus ~16 set-up writes. */
    if( (DWORD)ns * 330 + (DWORD)n * 80 >= (m8dd_masks_on ? (DWORD)n * ((DWORD)wb * h * 38 + 1200) :
                                               (DWORD)w * h * 38) ) {
        return( 0 );
    }
    *ok = m8dd_dfr_fills( r, 1, bg );
    t0 = m8dd_ticks();
    hot[H_BUSY] = 1;
    if( *ok ) {
        *ok = m8dd_plain( M8_MIX_FRGD_REPLACE );
    }
    if( *ok ) {
        outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | 0 );
    }
    for( k = 0; *ok && k < n; ++k ) {
        int batch = 0;

        outpw( M8_FRGD_COLOR, col[k] );
        for( i = 0; i < ns; ++i ) {
            if( sk[i] != k ) {
                continue;
            }
            if( batch == 0 ) {
                unsigned t;

                /* Room for three spans and a colour: 13 entries free. */
                for( t = 0; t < M8_WAIT_LIMIT && (inpw( M8_EXT_FIFO_STATUS ) & (0x8000 >> 13)); ++t ) {
                }
                if( t == M8_WAIT_LIMIT ) {
                    *ok = 0;
                    break;
                }
                batch = 3;
            }
            outpw( M8_CUR_X, sx0[i] );
            outpw( M8_CUR_Y, sy[i] );
            outpw( M8_MAJ_AXIS_PCNT, sx1[i] - sx0[i] - 1 );
            outpw( M8_CMD, M8_CMD_FILL );
            --batch;
        }
    }
    m8dd_forget( hot );
    hot[H_BUSY] = 0;
    m8d3d_stat[109] += ns;
    m8d3d_stat[111] += m8dd_ticks() - t0;
    return( 1 );
}

/* Page p's held-back clear onto the card. Rows whose hash matches the card's are left alone; each
 * run of changed rows goes as one transfer of the columns the frame drew there, and the columns
 * the card still shows from before become fills of the background colour. If anything else drew on
 * the card since its rows were recorded, the page is filled first, as the clear would have done. */
/* A row equal to the row above goes as an engine copy of it, after everything else: a frame shown
 * doubled (Doom 95's 320x200 at 640x400) crosses the bus once a row pair. 7 writes against 320.
 * [104] ticks in the epoch check, [105] in the row hashes, [128] rows copied from the row above. */
static int m8dd_dfr_flush( int p )
{
    static RECT clr[M8DD_DFR_ROWS];
    static DWORD rowh[M8DD_DFR_ROWS];
    static BYTE dup[M8DD_DFR_ROWS];
    int         ndup = 0;
    DWORD       pi;
    DWORD       t0;
    DWORD       e;
    BYTE        c = m8dd_dfr_c[p];
    int         base = p ? M8DD_PAGE1_Y : 0;
    int         nclr = 0;
    int         ok = 1;
    int         y = 0;
    DWORD       t_all;

    if( !m8dd_dfr_on[p] ) {
        return( 1 );
    }
    if( ((BYTE *)m8dd->hot)[H_HW_OFF] ) {
        return( 0 );
    }
    m8dd_dfr_on[p] = 0;
    ++m8d3d_stat[95];
    pi = m8dd_pageins();
    t_all = m8dd_ticks();
    e = m8dd_epoch();
    t0 = m8dd_ticks();
    m8d3d_stat[104] += t0 - t_all;
    if( !m8dd_card_known[p] || m8dd_card_bg[p] != c || m8dd_card_epoch[p] != e ) {
        static int  traced;
        RECT    all;
        BYTE    row[M8DD_DFR_COLS];
        DWORD   h;

        if( traced < 12 ) {
            ++traced;
            m8dd_trace( "dfr page %d whole: known %d bg %d/%d epoch %08lx/%08lx stat25 %lu gen %lu", p,
                        m8dd_card_known[p], m8dd_card_bg[p], c, m8dd_card_epoch[p], e,
                        m8d3d_stat[25], m8dd_card_gen );
        }

        all.left = 0;
        all.top = base;
        all.right = M8DD_DFR_COLS;
        all.bottom = base + M8DD_DFR_ROWS;
        if( !m8dd_dfr_fills( &all, 1, c ) ) {
            m8dd_card_known[p] = 0;
            return( 0 );
        }
        memset( row, c, sizeof( row ) );
        h = m8dd_row_hash( row, M8DD_DFR_COLS );
        for( y = 0; y < M8DD_DFR_ROWS; ++y ) {
            m8dd_card_sum[p][y] = h;
            m8dd_card_l[p][y] = 0;
            m8dd_card_r[p][y] = 0;
        }
        m8dd_card_bg[p] = c;
        y = 0;
    }
    t0 = m8dd_ticks();
    for( y = 0; y < M8DD_DFR_ROWS; ++y ) {
        rowh[y] = m8dd_row_hash( (const BYTE *)((DWORD)m8dd_row( base + y )), M8DD_DFR_COLS );
    }
    m8d3d_stat[105] += m8dd_ticks() - t0;
    dup[0] = 0;
    for( y = 1; y < M8DD_DFR_ROWS; ++y ) {
        dup[y] = rowh[y] == rowh[y - 1] && rowh[y] != m8dd_card_sum[p][y] &&
                 memcmp( (const void *)m8dd_row( base + y ), (const void *)m8dd_row( base + y - 1 ),
                         M8DD_DFR_COLS ) == 0;
        ndup += dup[y];
    }
    y = 0;
    while( ok && y < M8DD_DFR_ROWS ) {
        const BYTE  *s = (const BYTE *)((DWORD)m8dd_row( base + y ));
        DWORD       h = rowh[y];
        int         top = y;
        int         ul = M8DD_DFR_COLS;
        int         ur = 0;
        int         ol = M8DD_DFR_COLS;
        int         orr = 0;
        RECT        run;

        if( h == m8dd_card_sum[p][y] || dup[y] ) {
            ++y;
            continue;
        }
        do {
            int l;
            int r;

            for( l = 0; l < M8DD_DFR_COLS && s[l] == c; ++l ) {
            }
            for( r = M8DD_DFR_COLS; r > l && s[r - 1] == c; --r ) {
            }
            if( m8dd_card_l[p][y] < m8dd_card_r[p][y] ) {
                ol = ol < m8dd_card_l[p][y] ? ol : m8dd_card_l[p][y];
                orr = orr > m8dd_card_r[p][y] ? orr : m8dd_card_r[p][y];
            }
            if( l < r ) {
                ul = ul < l ? ul : l;
                ur = ur > r ? ur : r;
            } else {
                l = r = 0;
            }
            m8dd_card_sum[p][y] = h;
            m8dd_card_l[p][y] = (WORD)l;
            m8dd_card_r[p][y] = (WORD)r;
            if( ++y == M8DD_DFR_ROWS ) {
                break;
            }
            s = (const BYTE *)((DWORD)m8dd_row( base + y ));
            h = rowh[y];
        } while( h != m8dd_card_sum[p][y] && !dup[y] );
        run.top = base + top;
        run.bottom = base + y;
        if( ul < ur ) {
            run.left = ul & ~1;
            run.right = (ur + 1) & ~1;
            if( !m8dd_send_spans( &run, c, &ok ) && !m8dd_send_masks( &run, c, &ok ) ) {
                DWORD t0 = m8dd_ticks();

                m8d3d_stat[75] += (DWORD)(run.right - run.left) * (run.bottom - run.top);
                ok = m8dd_transfer( &run, 1 );
                m8d3d_stat[97] += m8dd_ticks() - t0;
                ++m8d3d_stat[101];
            }
        } else {
            run.left = run.right = 0;
        }
        /* What the card showed outside the new columns is background now. */
        if( ol < orr && nclr + 2 <= M8DD_DFR_ROWS ) {
            if( run.left >= run.right ) {
                SetRect( &clr[nclr++], ol, run.top, orr, run.bottom );
            } else {
                if( ol < run.left ) {
                    SetRect( &clr[nclr++], ol, run.top, orr < run.left ? orr : run.left, run.bottom );
                }
                if( orr > run.right ) {
                    SetRect( &clr[nclr++], ol > run.right ? ol : run.right, run.top, orr, run.bottom );
                }
            }
        } else if( ol < orr ) {
            ok = 0;
        }
    }
    if( ok ) {
        DWORD t0 = m8dd_ticks();

        ok = m8dd_dfr_fills( clr, nclr, c );
        m8d3d_stat[100] += m8dd_ticks() - t0;
    }
    /* Top down: the row above is final on the card, sent, filled or copied itself. */
    if( ok && ndup > 0 ) {
        BYTE    *hot = (BYTE *)m8dd->hot;

        hot[H_BUSY] = 1;
        ok = m8dd_plain( M8_MIX_VRAM_REPLACE );
        for( y = 1; ok && y < M8DD_DFR_ROWS; ++y ) {
            RECT    d;

            if( !dup[y] ) {
                continue;
            }
            SetRect( &d, 0, base + y, M8DD_DFR_COLS, base + y + 1 );
            ok = m8dd_rect( &d, 1, 0, base + y - 1 );
            m8dd_card_sum[p][y] = rowh[y];
            m8dd_card_l[p][y] = m8dd_card_l[p][y - 1];
            m8dd_card_r[p][y] = m8dd_card_r[p][y - 1];
        }
        m8dd_forget( hot );
        hot[H_BUSY] = 0;
        m8d3d_stat[128] += ndup;
    }
    m8dd_card_known[p] = ok;
    m8dd_shadow_clean[p] = ok;
    t0 = m8dd_ticks();
    m8dd_card_epoch[p] = m8dd_epoch();
    e = m8dd_ticks();
    m8d3d_stat[104] += e - t0;
    m8d3d_stat[96] += e - t_all;
    m8d3d_stat[107] += m8dd_pageins() - pi;
    return( ok );
}

static int m8dd_dfr_flush_all( void )
{
    int ok = m8dd_dfr_flush( 0 );

    return( m8dd_dfr_flush( 1 ) && ok );
}

static DWORD m8dd_flip8( M8DD_FLIP *fd )
{
    M8DD_SURF   s;

    if( m8dd_flip8_back == NULL || !m8dd_surf( fd->lpSurfTarg, &s ) ||
        (s.y != 0 && s.y != M8DD_PAGE1_Y) ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    ++m8d3d_stat[82];
    m8dd_dfr_flush( s.y != 0 );
    m8dd_flip8_page = s.y != 0;
    if( m8dd_flip8_traced < 5 ) {
        m8dd_trace( "flip8 to page %d", m8dd_flip8_page );
        ++m8dd_flip8_traced;
    }
    outpw( M8DD_CRT_OFFSET_HI, m8dd_flip8_page ? M8DD_PAGE1_HI : 0 );
    fd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

static int m8dd_ov_flip( M8DD_FLIP *fd );

DWORD __stdcall m8dd_flip( M8DD_FLIP *fd )
{
    m8d3d_feed_stop( 6 );
    if( !m8dd->fb16 ) {
        return( m8dd_flip8( fd ) );
    }
    if( m8dd_ov_flip( fd ) ) {
        return( DDHAL_DRIVER_HANDLED );
    }
    return( m8dd_flip16( fd ) );
}

/* At 16 bpp, a primary with one back buffer: the primary is the frame
 * buffer, the back buffer a second one fb16.c allocates. Anything else goes
 * back to DDRAW. */
static DWORD m8dd_create16( M8DD_CREATE *cd )
{
    BYTE    *lcl;
    BYTE    *gbl;
    DWORD   caps;
    DWORD   i;
    int     prim = -1;

    /* A Z buffer is memory a program can hold: depth comes from the sort at Flip, and the
     * card never reads this. Committed but untouched, it takes no physical RAM. */
    if( cd->dwSCnt == 1 && (*(DWORD *)((BYTE *)cd->lplpSList[0] + M8DD_LCL_CAPS) & DDSCAPS_ZBUFFER) ) {
        lcl = cd->lplpSList[0];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        i = (DWORD)*(WORD *)(gbl + M8DD_GBL_WIDTH) * 2;
        *(long *)(gbl + M8DD_GBL_PITCH) = (long)i;
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = (DWORD)VirtualAlloc( NULL, i * *(WORD *)(gbl + M8DD_GBL_HEIGHT),
                                                                 MEM_COMMIT, PAGE_READWRITE );
        if( *(DWORD *)(gbl + M8DD_GBL_VIDMEM) == 0 ) {
            cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
            return( DDHAL_DRIVER_HANDLED );
        }
        *(DWORD *)(lcl + M8DD_LCL_CAPS) |= DDSCAPS_VIDEOMEMORY;
        cd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    if( cd->dwSCnt != 2 || m8dd_back != 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( i = 0; i < 2; ++i ) {
        caps = *(DWORD *)((BYTE *)cd->lplpSList[i] + M8DD_LCL_CAPS);
        if( !(caps & DDSCAPS_FLIP) || (caps & DDSCAPS_SYSTEMMEMORY) ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( caps & DDSCAPS_PRIMARYSURFACE ) {
            prim = (int)i;
        }
    }
    if( prim < 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    m8dd_op( 3, NULL, 0 );
    m8dd_back = m8dd_flush();
    if( m8dd_back == 0 ) {
        cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
        return( DDHAL_DRIVER_HANDLED );
    }
    for( i = 0; i < 2; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = (int)i == prim ? m8dd->fb_lin : m8dd_back;
        *(long *)(gbl + M8DD_GBL_PITCH) = m8dd->pitch;
        *(DWORD *)(lcl + M8DD_LCL_CAPS) |= DDSCAPS_VIDEOMEMORY;
    }
    /* Both buffers start black, as described, not written: the frame
     * buffer still holds the desktop at the old mode's pitch, and a program
     * that only erases what it moved would keep it as its background. The
     * card is not touched from inside CreateSurface: the first Flip fills it. */
    m8dd_front = 0;
    m8dd_desc[0].known = 1;
    m8dd_desc[0].filled = 0;
    m8dd_desc[0].colour = 0;
    m8dd_desc[0].n = 0;
    m8dd_desc[1] = m8dd_desc[0];
    m8dd_tri_n[0] = 0;
    m8dd_tri_n[1] = 0;
    m8dd_card_boxes = 0;
    m8dd_fp_stale = 0;
    m8dd_card.known = 0;
    cd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* The back buffer goes: the frame buffer, put in RAM if it is described,
 * is shown again and sent whole, as the card may show either buffer. */
static int m8dd_destroy16( BYTE *gbl )
{
    if( m8dd_back == 0 || *(DWORD *)(gbl + M8DD_GBL_VIDMEM) != m8dd_back ) {
        return( 0 );
    }
    m8dd_pages_leave();
    m8dd_ready_all( 0 );
    m8dd_op( 2, NULL, 0 );
    m8dd_op( 5, NULL, 0 );
    m8dd_op( 0, NULL, 0 );
    m8dd_op( 4, NULL, 0 );
    m8dd_flush();
    m8dd_tri_n[0] = 0;
    m8dd_tri_n[1] = 0;
    m8dd_lscan[0] = 0;
    m8dd_lscan[1] = 0;
    m8dd_back = 0;
    m8dd_front = 0;
    m8dd_desc[0].known = 0;
    m8dd_desc[1].known = 0;
    m8dd_card.known = 0;
    *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
    return( 1 );
}

/* A system-memory surface in the primary's 8bpp format: its first byte,
 * pitch and size, or NULL. */
static BYTE *m8dd_sysmem( LPVOID lcl, long *pitch, int *w, int *h )
{
    BYTE    *gbl;

    if( lcl == NULL || !(*(DWORD *)((BYTE *)lcl + M8DD_LCL_CAPS) & DDSCAPS_SYSTEMMEMORY) ) {
        return( NULL );
    }
    gbl = *(BYTE **)((BYTE *)lcl + M8DD_LCL_GBL);
    if( gbl == NULL ) {
        return( NULL );
    }
    if( (*(DWORD *)((BYTE *)lcl + M8DD_LCL_FLAGS) & M8DD_HASPIXELFORMAT) &&
        (*(DWORD *)(gbl + M8DD_GBL_PF_BITS) != 8 ||
         !(*(DWORD *)(gbl + M8DD_GBL_PF_FLAGS) & DDPF_PALETTEINDEXED8)) ) {
        return( NULL );
    }
    *pitch = *(long *)(gbl + M8DD_GBL_PITCH);
    *w = *(WORD *)(gbl + M8DD_GBL_WIDTH);
    *h = *(WORD *)(gbl + M8DD_GBL_HEIGHT);
    return( (BYTE *)*(DWORD *)(gbl + M8DD_GBL_VIDMEM) );
}

/* One rectangle of a system-memory surface to the card as host data, from
 * the plain data path with a host mix. Host words carry two pixels, so the
 * blit starts and ends on even columns and the scissors cut it to `d`; a
 * column outside `d` is sent as 0, not read. */
static int m8dd_host_rect( const RECT *d, const BYTE *src, long pitch )
{
    static WORD row[M8_XROW_WORDS];
    int     x0 = d->left & ~1;
    int     words = (((d->right + 1) & ~1) - x0) / 2;
    int     h = d->bottom - d->top;
    int     y;
    int     i;
    int     c;
    const BYTE *s;

    if( d->right <= d->left || h <= 0 ) {
        return( 1 );
    }
    if( words > M8_XROW_WORDS || !m8dd_idle() ) {
        return( 0 );
    }
    outpw( M8_EXT_SCISSOR_L, d->left );
    outpw( M8_EXT_SCISSOR_R, d->right - 1 );
    outpw( M8_CUR_X, x0 );
    outpw( M8_CUR_Y, d->top );
    outpw( M8_MAJ_AXIS_PCNT, words * 2 - 1 );
    outpw( M8_MULTIFUNC_CNTL, M8_MF_MIN_AXIS | (h - 1) );
    outpw( M8_CMD, M8_CMD_HOST_WRITE );
    for( y = 0; y < h; ++y ) {
        /* `s` is the source pixel for column d->left. */
        s = src + y * pitch;
        if( !(d->left & 1) && !(d->right & 1) ) {
            m8dd_outsw( (const WORD *)s, words );
            continue;
        }
        for( i = 0; i < words; ++i ) {
            c = x0 + i * 2;
            row[i] = (WORD)((c >= d->left ? s[c - d->left] : 0) |
                            ((c + 1 < d->right ? s[c + 1 - d->left] : 0) << 8));
        }
        m8dd_outsw( row, words );
    }
    return( m8dd_idle() );
}

/* Textures in video memory, at 16 bpp: on the card at 8 bpp in 32x32 slots. At 640x480 in the
 * column beside page 0 (x 640-991, rows 0-287, 99 slots), above the HAL's stamps, which start
 * below them while any is held. At 320x240 (lores) that column is the scratch's, and pages and
 * overlays use x 0-319 only: x 320-639, rows 512-1023 (160 slots). The texels cross the bus once, at Unlock. The HAL's colour per
 * triangle reads an 8x8 summary kept in RAM; nothing reads a texture back, so Lock hands out
 * one shared buffer, and a second texture locked while it is held is refused. Not at 8 bpp:
 * there the column is the flip chain's scratch. */
#define M8DD_TEX_X          640
#define M8DD_TEX_COLS       11
#define M8DD_TEX_SIDE       32
#define M8DD_TEX_SLOTS_FULL (M8DD_TEX_COLS * 9)
#define M8DD_TEX_ROWS       (9 * M8DD_TEX_SIDE)
#define M8DD_TEX_LORES_X    320
#define M8DD_TEX_LORES_Y    512
#define M8DD_TEX_LORES_COLS 10
#define M8DD_TEX_SLOTS      (M8DD_TEX_LORES_COLS * 16)
#define M8DD_SUM            8

typedef struct {
    BYTE    *gbl;               /* NULL: free */
    int     w;
    int     h;
    int     is555;
    int     cx;                 /* its slot on the card */
    int     cy;
    WORD    sum[M8DD_SUM * M8DD_SUM];
} M8DD_TEX;

static M8DD_TEX m8dd_tex[M8DD_TEX_SLOTS];
static int      m8dd_tex_n;
static int      m8dd_tex_held = -1;
static int      m8dd_tex_ro;
static WORD     m8dd_tex_buf[M8DD_TEX_SIDE * M8DD_TEX_SIDE];
static BYTE     m8dd_tex_idx[M8DD_TEX_SIDE * M8DD_TEX_SIDE];
int             m8dd_tex_rows;  /* the column's rows the textures hold, for the stamps */

extern void m8d3d_stamps_forget( void );

static int m8dd_tex_of( const BYTE *gbl )
{
    int k;

    for( k = 0; gbl != NULL && k < M8DD_TEX_SLOTS; ++k ) {
        if( m8dd_tex[k].gbl == gbl ) {
            return( k );
        }
    }
    return( -1 );
}

static int m8dd_tex_of_lcl( LPVOID lcl )
{
    return( lcl == NULL ? -1 : m8dd_tex_of( *(BYTE **)((BYTE *)lcl + M8DD_LCL_GBL) ) );
}

/* For the HAL: a card texture's summary, its size and format, or NULL. */
const WORD *m8dd_tex_summary( LPVOID gbl, int *w, int *h, int *is555 )
{
    int k = m8dd_tex_of( (const BYTE *)gbl );

    if( k < 0 ) {
        return( NULL );
    }
    *w = m8dd_tex[k].w < M8DD_SUM ? m8dd_tex[k].w : M8DD_SUM;
    *h = m8dd_tex[k].h < M8DD_SUM ? m8dd_tex[k].h : M8DD_SUM;
    *is555 = 0;                 /* summaries are 5-6-5 */
    return( m8dd_tex[k].sum );
}

static WORD m8dd_565( WORD p, int is555 )
{
    return( is555 ? (WORD)(((p & 0x7FE0) << 1) | ((p & 0x0200) >> 4) | (p & 0x001F)) : p );
}

/* -1: not a texture this holds. A texture in video memory that does not fit gets
 * DDERR_OUTOFVIDEOMEMORY, and the program asks for fewer or smaller. */
static int m8dd_tex_create( M8DD_CREATE *cd )
{
    BYTE    *lcl = cd->lplpSList[0];
    BYTE    *gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
    DWORD   caps = *(DWORD *)(lcl + M8DD_LCL_CAPS);
    int     pf = (*(DWORD *)(lcl + M8DD_LCL_FLAGS) & M8DD_HASPIXELFORMAT) != 0;
    int     w = *(WORD *)(gbl + M8DD_GBL_WIDTH);
    int     h = *(WORD *)(gbl + M8DD_GBL_HEIGHT);
    int     lores = m8d3d_half_on();
    int     slots = lores ? M8DD_TEX_SLOTS : M8DD_TEX_SLOTS_FULL;
    int     k;

    if( cd->dwSCnt != 1 || !(caps & DDSCAPS_TEXTURE) || (caps & DDSCAPS_SYSTEMMEMORY) ) {
        return( -1 );
    }
    for( k = 0; k < slots && m8dd_tex[k].gbl != NULL; ++k ) {
    }
    if( k == slots || w < 1 || h < 1 || w > M8DD_TEX_SIDE ||
        h > M8DD_TEX_SIDE || (pf && *(DWORD *)(gbl + M8DD_GBL_PF_BITS) != 16) ) {
        cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_tex[k].gbl = gbl;
    m8dd_tex[k].cx = lores ? M8DD_TEX_LORES_X + (k % M8DD_TEX_LORES_COLS) * M8DD_TEX_SIDE :
                             M8DD_TEX_X + (k % M8DD_TEX_COLS) * M8DD_TEX_SIDE;
    m8dd_tex[k].cy = lores ? M8DD_TEX_LORES_Y + (k / M8DD_TEX_LORES_COLS) * M8DD_TEX_SIDE :
                             (k / M8DD_TEX_COLS) * M8DD_TEX_SIDE;
    m8dd_tex[k].w = w;
    m8dd_tex[k].h = h;
    m8dd_tex[k].is555 = pf && *(DWORD *)(gbl + M8DD_GBL_PF_GMASK) == 0x03E0;
    memset( m8dd_tex[k].sum, 0, sizeof( m8dd_tex[k].sum ) );
    *(long *)(gbl + M8DD_GBL_PITCH) = (long)w * 2;
    *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = (DWORD)m8dd_tex_buf;
    *(DWORD *)(lcl + M8DD_LCL_CAPS) |= DDSCAPS_VIDEOMEMORY;
    if( m8dd_tex_n++ == 0 && !lores ) {
        m8dd_tex_rows = M8DD_TEX_ROWS;
        m8d3d_stamps_forget();
    }
    ++m8d3d_stat[84];
    cd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

static int m8dd_tex_destroy( BYTE *gbl )
{
    int k = m8dd_tex_of( gbl );

    if( k < 0 ) {
        return( 0 );
    }
    m8dd_tex[k].gbl = NULL;
    if( m8dd_tex_held == k ) {
        m8dd_tex_held = -1;
    }
    if( --m8dd_tex_n == 0 && m8dd_tex_rows != 0 ) {
        m8dd_tex_rows = 0;
        m8d3d_stamps_forget();
    }
    *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
    return( 1 );
}

/* The buffer to the card at 8 bpp, as a flat triangle's colours, and its summary: the mean
 * of each block of texels. */
static int m8dd_tex_upload( int k )
{
    M8DD_TEX    *t = &m8dd_tex[k];
    BYTE        *hot = (BYTE *)m8dd->hot;
    int         sw = t->w < M8DD_SUM ? t->w : M8DD_SUM;
    int         sh = t->h < M8DD_SUM ? t->h : M8DD_SUM;
    int         bw = t->w / sw;
    int         bh = t->h / sh;
    int         x;
    int         y;
    int         ok = 0;
    RECT        r;

    for( y = 0; y < sh; ++y ) {
        for( x = 0; x < sw; ++x ) {
            DWORD   rs = 0;
            DWORD   gs = 0;
            DWORD   bs = 0;
            DWORD   n = (DWORD)bw * bh;
            int     i;
            int     j;

            for( j = 0; j < bh; ++j ) {
                for( i = 0; i < bw; ++i ) {
                    WORD p = m8dd_565( m8dd_tex_buf[(y * bh + j) * t->w + x * bw + i], t->is555 );

                    rs += p >> 11;
                    gs += (p >> 5) & 0x3F;
                    bs += p & 0x1F;
                }
            }
            /* The summary is read as 5-6-5 whatever the texture's own format. */
            t->sum[y * M8DD_SUM + x] = (WORD)((rs / n) << 11 | (gs / n) << 5 | (bs / n));
        }
    }
    for( y = 0; y < t->h * t->w; ++y ) {
        m8dd_tex_idx[y] = m8d3d_index565( m8dd_565( m8dd_tex_buf[y], t->is555 ) );
    }
    r.left = t->cx;
    r.top = t->cy;
    r.right = r.left + t->w;
    r.bottom = r.top + t->h;
    m8d3d_feed_stop( 7 );
    hot[H_BUSY] = 1;
    if( !hot[H_HW_OFF] && m8dd_plain( M8_MIX_HOST_REPLACE ) ) {
        ok = m8dd_host_rect( &r, m8dd_tex_idx, t->w );
    }
    m8dd_forget( hot );
    hot[H_BUSY] = 0;
    m8d3d_stat[85] += (DWORD)t->w * t->h;
    return( ok || hot[H_HW_OFF] );
}

/* -1: not a texture this holds. */
static int m8dd_tex_lock( M8DD_LOCK *ld )
{
    int k = m8dd_tex_of_lcl( ld->lpDDSurface );

    if( k < 0 ) {
        return( -1 );
    }
    if( m8dd_tex_held >= 0 && m8dd_tex_held != k ) {
        ld->ddRVal = DDERR_SURFACEBUSY;
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_tex_held = k;
    m8dd_tex_ro = (ld->dwFlags & DDLOCK_READONLY) != 0;
    ld->lpSurfData = (LPVOID)(ld->bHasRect ?
        (BYTE *)m8dd_tex_buf + ld->rArea.top * m8dd_tex[k].w * 2 + ld->rArea.left * 2 : (BYTE *)m8dd_tex_buf);
    ld->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* A texture's Load: a same-size copy of a system-memory texture of its format, whole, into
 * the buffer and on to the card as at Unlock. Other copies into or out of a texture are
 * DDERR_UNSUPPORTED: with system-to-video Blts claimed, DDRAW does not try its own. */
static DWORD m8dd_tex_blt( M8DD_BLT *bd )
{
    int         k = m8dd_tex_of_lcl( bd->lpDDDestSurface );
    const BYTE  *src;
    long        pitch;
    int         w;
    int         h;
    int         y;

    if( k < 0 || m8dd_tex_of_lcl( bd->lpDDSrcSurface ) >= 0 ||
        (bd->dwFlags & ~(DDBLT_ROP | DDBLT_WAIT | DDBLT_ASYNC)) || !(bd->dwFlags & DDBLT_ROP) ||
        bd->bltFX.dwROP != M8DD_SRCCOPY || bd->IsClipped ||
        (src = m8dd_sysmem16( bd->lpDDSrcSurface, &pitch, &w, &h )) == NULL ||
        w != m8dd_tex[k].w || h != m8dd_tex[k].h ||
        bd->rDest.left != 0 || bd->rDest.top != 0 || bd->rDest.right != w || bd->rDest.bottom != h ||
        bd->rSrc.left != 0 || bd->rSrc.top != 0 || bd->rSrc.right != w || bd->rSrc.bottom != h ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    if( m8dd_tex_held >= 0 ) {
        bd->ddRVal = DDERR_SURFACEBUSY;
        return( DDHAL_DRIVER_HANDLED );
    }
    for( y = 0; y < h; ++y ) {
        memcpy( m8dd_tex_buf + y * w, src + y * pitch, w * 2 );
    }
    bd->ddRVal = m8dd_tex_upload( k ) ? DD_OK : M8DD_DDERR_GENERIC;
    return( DDHAL_DRIVER_HANDLED );
}

static int m8dd_tex_unlock( M8DD_UNLOCK *ud )
{
    int k = m8dd_tex_of_lcl( ud->lpDDSurface );

    if( k < 0 ) {
        return( -1 );
    }
    ud->ddRVal = DD_OK;
    if( m8dd_tex_held == k ) {
        m8dd_tex_held = -1;
        if( !m8dd_tex_ro && !m8dd_tex_upload( k ) ) {
            ud->ddRVal = M8DD_DDERR_GENERIC;
        }
    }
    return( DDHAL_DRIVER_HANDLED );
}

/* Colour fills on a card surface and same-size SRCCOPY between card surfaces,
 * on the engine: only the commands cross the bus. Same-size SRCCOPY from a
 * system-memory surface, as host data: the pixels cross once, where DDRAW's
 * own path would read the whole destination back and write it again.
 * Anything else goes back to DDRAW, and so does a copy within one surface
 * clipped to more than one rectangle, as their order matters when they
 * overlap. */
DWORD __stdcall m8dd_blt( M8DD_BLT *bd )
{
    BYTE        *hot = (BYTE *)m8dd->hot;
    DWORD       other = bd->dwFlags & ~(DDBLT_COLORFILL | DDBLT_ROP | DDBLT_WAIT | DDBLT_ASYNC |
                                        DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE);
    DWORD       keyed = bd->dwFlags & (DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE);
    BYTE        key = 0;
    const RECTL *od = bd->IsClipped ? &bd->rOrigDest : &bd->rDest;
    const RECTL *os = bd->IsClipped ? &bd->rOrigSrc : &bd->rSrc;
    const RECTL *rl;
    M8DD_SURF   d;
    M8DD_SURF   s;
    BYTE        *src = NULL;
    long        pitch = 0;
    int         sw;
    int         sh;
    int         kind;                   /* 0 fill, 1 card to card, 2 host data */
    DWORD       count;
    DWORD       i;
    RECT        c;
    long        sx;
    long        sy;
    int         ok;
    int         synced = 0;
    int         was_clean[2];
    long        y;

    if( m8dd->fb16 ) {
        if( m8dd_tex_of_lcl( bd->lpDDDestSurface ) >= 0 || m8dd_tex_of_lcl( bd->lpDDSrcSurface ) >= 0 ) {
            return( m8dd_tex_blt( bd ) );
        }
        return( m8dd_blt16( bd ) );
    }
    m8d3d_feed_stop( 8 );
    was_clean[0] = m8dd_shadow_clean[0];
    was_clean[1] = m8dd_shadow_clean[1];
    m8dd_shadow_clean[0] = m8dd_shadow_clean[1] = 0;
    if( other != 0 || hot[H_HW_OFF] || !m8dd_surf( bd->lpDDDestSurface, &d ) ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    if( bd->dwFlags & DDBLT_COLORFILL ) {
        kind = 0;
    } else if( (bd->dwFlags & DDBLT_ROP) && bd->bltFX.dwROP == M8DD_SRCCOPY ) {
        if( m8dd_surf( bd->lpDDSrcSurface, &s ) ) {
            kind = 1;
            sw = s.w;
            sh = s.h;
        } else if( (src = m8dd_sysmem( bd->lpDDSrcSurface, &pitch, &sw, &sh )) != NULL ) {
            kind = 2;
        } else {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( os->right - os->left != od->right - od->left ||
            os->bottom - os->top != od->bottom - od->top ||
            os->left < 0 || os->top < 0 || os->right > sw || os->bottom > sh ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
    } else {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    /* A source colour key: one colour (not a range), card to card, between
     * two surfaces. */
    if( keyed ) {
        const DDCOLORKEY *ck = (bd->dwFlags & DDBLT_KEYSRCOVERRIDE) ? &bd->bltFX.ddckSrcColorkey :
            (const DDCOLORKEY *)((BYTE *)bd->lpDDSrcSurface + M8DD_LCL_CKSRCBLT);

        if( kind != 1 || bd->lpDDSrcSurface == bd->lpDDDestSurface ||
            ck->dwColorSpaceLowValue != ck->dwColorSpaceHighValue ||
            ck->dwColorSpaceLowValue > 0xFF ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        key = (BYTE)ck->dwColorSpaceLowValue;
    }
    if( bd->IsClipped ) {
        rl = (const RECTL *)bd->prDestRects;
        count = bd->dwRectCnt;
        if( kind == 1 && count > 1 && bd->lpDDSrcSurface == bd->lpDDDestSurface ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
    } else {
        rl = od;
        count = 1;
    }
    if( kind == 0 && count == 1 ) {
        synced = m8dd_epoch() == m8dd_sync_epoch;
    }
    /* A fill of a whole flip-chain page waits for Flip (m8dd_dfr_flush); anything else finds the
     * held pages on the card first. Not under Direct3D, which draws on the pages itself. */
    {
        int p = -1;

        if( kind == 0 && count == 1 ) {
            m8dd_to_card( &c, &rl[0], &d );
            p = m8dd_dfr_page( &c );
            if( p >= 0 && (c.left != 0 || c.right != M8DD_DFR_COLS || c.top != (p ? M8DD_PAGE1_Y : 0) ||
                           c.bottom != c.top + M8DD_DFR_ROWS || p == m8dd_flip8_page || m8d3d_live()) ) {
                p = -1;
            }
        }
        if( p < 0 ) {
            m8dd_dfr_flush_all();
        } else {
            BYTE    fc = (BYTE)bd->bltFX.dwFillColor;

            /* Clean since its flush, at the colour the flush measured against: only what that
             * flush found drawn needs wiping. 307 KB of stores is ~37 ms on this bus. */
            if( was_clean[p] && m8dd_card_known[p] && m8dd_card_bg[p] == fc &&
                m8dd_card_epoch[p] == m8dd_epoch() ) {
                for( y = 0; y < M8DD_DFR_ROWS; ++y ) {
                    if( m8dd_card_l[p][y] < m8dd_card_r[p][y] ) {
                        memset( (BYTE *)((DWORD)m8dd_row( c.top + y ) + m8dd_card_l[p][y]),
                                fc, m8dd_card_r[p][y] - m8dd_card_l[p][y] );
                    }
                }
                ++m8d3d_stat[120];
            } else {
                for( y = c.top; y < c.bottom; ++y ) {
                    memset( (BYTE *)((DWORD)m8dd_row( y ) + c.left), fc, c.right - c.left );
                }
                ++m8d3d_stat[121];
            }
            m8dd_shadow_clean[!p] = was_clean[!p];
            if( synced ) {
                UnionRect( &m8dd_synced, &m8dd_synced, &c );
            } else {
                m8dd_synced = c;
            }
            m8dd_sync_epoch = m8dd_epoch();
            m8dd_fill_r = c;
            m8dd_fill_c = (BYTE)bd->bltFX.dwFillColor;
            m8dd_fill_on = 1;
            m8dd_dfr_on[p] = 1;
            m8dd_dfr_c[p] = (BYTE)bd->bltFX.dwFillColor;
            bd->ddRVal = DD_OK;
            return( DDHAL_DRIVER_HANDLED );
        }
    }
    hot[H_BUSY] = 1;
    ok = m8dd_plain( kind == 0 ? M8_MIX_FRGD_REPLACE :
                     kind == 1 ? M8_MIX_VRAM_REPLACE : M8_MIX_HOST_REPLACE );
    if( ok && kind == 0 ) {
        outpw( M8_FRGD_COLOR, (WORD)(bd->bltFX.dwFillColor & 0xFF) );
    }
    for( i = 0; ok && i < count; ++i ) {
        m8dd_to_card( &c, &rl[i], &d );
        /* The source pixel for the card rectangle's top left. */
        sx = c.left - d.x - od->left + os->left;
        sy = c.top - d.y - od->top + os->top;
        if( c.right <= c.left || c.bottom <= c.top ) {
            continue;
        }
        if( kind != 0 && (sx < os->left || sy < os->top) ) {
            ok = 0;
        } else if( kind == 0 ) {
            ok = m8dd_rect( &c, 0, 0, 0 );
        } else if( kind == 1 && keyed ) {
            ok = m8dd_key_rect( &c, s.x + (int)sx, s.y + (int)sy, key );
        } else if( kind == 1 ) {
            ok = m8dd_rect( &c, 1, s.x + (int)sx, s.y + (int)sy );
        } else {
            ok = m8dd_host_rect( &c, src + sy * pitch + sx, pitch );
        }
    }
    m8dd_forget( hot );
    hot[H_BUSY] = 0;
    ++m8dd_card_gen;
    /* A fill's pixels are known without reading the card: the shadow gets them too, and stays
     * in step, so a Lock that follows (a program clearing its back buffer, then drawing into
     * it) reads nothing back. */
    if( ok && kind == 0 && count == 1 && c.right > c.left && c.bottom > c.top ) {
        for( y = c.top; y < c.bottom; ++y ) {
            memset( (BYTE *)((DWORD)m8dd_row( y ) + c.left),
                    (BYTE)bd->bltFX.dwFillColor, c.right - c.left );
        }
        if( synced ) {
            UnionRect( &m8dd_synced, &m8dd_synced, &c );
        } else {
            m8dd_synced = c;
        }
        m8dd_sync_epoch = m8dd_epoch();
        m8dd_fill_r = c;
        m8dd_fill_c = (BYTE)bd->bltFX.dwFillColor;
        m8dd_fill_on = 1;
    } else {
        m8dd_fill_on = 0;
    }
    bd->ddRVal = ok ? DD_OK : M8DD_DDERR_GENERIC;
    return( DDHAL_DRIVER_HANDLED );
}

/* The heap's rows are GDI's caches' until DirectDraw has a surface there:
 * the driver's escape (screen.c m8_dd_lend) clears them first. */
static int m8dd_lend( WORD on )
{
    HDC dc = m8dd_dc();
    int ok = 0;

    if( dc != NULL ) {
        ok = ExtEscape( dc, M8_ESC_DDLEND, sizeof( on ), (LPCSTR)&on, 0, NULL ) > 0;
    }
    return( ok );
}

/* Off-screen surfaces: rectangles in the heap rows, placed here rather than
 * by DDRAW from a heap. A candidate corner is the heap's, or right of or
 * below a placed surface; the lowest that fits is taken. */
#define M8DD_PLACED_MAX     32

typedef struct {
    BYTE    *gbl;                       /* 0: free */
    RECT    r;
} M8DD_PLACED;

static M8DD_PLACED  m8dd_placed[M8DD_PLACED_MAX];
static int          m8dd_placed_n;

static int m8dd_fits( int x, int y, int w, int h )
{
    int     k;
    RECT    *p;

    if( x + w > (int)m8dd->pitch || y + h > (int)(m8dd->heap_top + m8dd->heap_rows) ) {
        return( 0 );
    }
    /* With one shadow the second page's rows are the first page's in RAM: no surface there. */
    if( m8dd->oneshadow && y < 2 * M8DD_PAGE1_Y && y + h > M8DD_PAGE1_Y ) {
        return( 0 );
    }
    for( k = 0; k < M8DD_PLACED_MAX; ++k ) {
        p = &m8dd_placed[k].r;
        if( m8dd_placed[k].gbl != NULL &&
            x < p->right && p->left < x + w && y < p->bottom && p->top < y + h ) {
            return( 0 );
        }
    }
    return( 1 );
}

static int m8dd_place( int w, int h, RECT *out )
{
    int     cx[1 + 2 * M8DD_PLACED_MAX];
    int     cy[1 + 2 * M8DD_PLACED_MAX];
    int     n = 1;
    int     k;
    int     best = -1;
    RECT    *p;

    cx[0] = 0;
    cy[0] = m8dd->heap_top;
    if( m8dd->oneshadow && cy[0] >= M8DD_PAGE1_Y && cy[0] < 2 * M8DD_PAGE1_Y ) {
        cy[0] = 2 * M8DD_PAGE1_Y;
    }
    for( k = 0; k < M8DD_PLACED_MAX; ++k ) {
        if( m8dd_placed[k].gbl != NULL ) {
            p = &m8dd_placed[k].r;
            cx[n] = p->right;
            cy[n++] = p->top;
            cx[n] = p->left;
            cy[n++] = p->bottom;
        }
    }
    for( k = 0; k < n; ++k ) {
        if( m8dd_fits( cx[k], cy[k], w, h ) &&
            (best < 0 || cy[k] < cy[best] || (cy[k] == cy[best] && cx[k] < cx[best])) ) {
            best = k;
        }
    }
    if( best < 0 ) {
        return( 0 );
    }
    SetRect( out, cx[best], cy[best], cx[best] + w, cy[best] + h );
    return( 1 );
}

static void m8dd_unplace( BYTE *gbl )
{
    int k;

    for( k = 0; k < M8DD_PLACED_MAX; ++k ) {
        if( m8dd_placed[k].gbl == gbl ) {
            m8dd_placed[k].gbl = NULL;
            if( --m8dd_placed_n == 0 ) {
                m8dd_lend( 0 );
            }
            return;
        }
    }
}

/* At 8 bpp, a primary with one back buffer: the back buffer is the card's second page, from row
 * M8DD_PAGE1_Y, which CRT_OFFSET shows, so a mode of more rows has none. While the chain lives
 * the rows from there down are DirectDraw's whole, the string cache's too (m8_dd_lend 2). */
static DWORD m8dd_create8_flip( M8DD_CREATE *cd )
{
    BYTE    *lcl;
    BYTE    *gbl;
    DWORD   caps;
    DWORD   i;
    int     prim = -1;
    int     k;
    RECT    r;
    RECT    x;

    if( cd->dwSCnt != 2 || m8dd_flip8_back != NULL ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( i = 0; i < 2; ++i ) {
        caps = *(DWORD *)((BYTE *)cd->lplpSList[i] + M8DD_LCL_CAPS);
        if( !(caps & DDSCAPS_FLIP) || (caps & DDSCAPS_SYSTEMMEMORY) ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( caps & DDSCAPS_PRIMARYSURFACE ) {
            prim = (int)i;
        }
    }
    if( prim < 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    SetRect( &r, 0, M8DD_PAGE1_Y, (int)m8dd->width, M8DD_PAGE1_Y + (int)m8dd->height );
    for( k = 0; k < M8DD_PLACED_MAX; ++k ) {
        if( m8dd_placed[k].gbl != NULL && IntersectRect( &x, &r, &m8dd_placed[k].r ) ) {
            break;
        }
    }
    if( m8dd->height > M8DD_PAGE1_Y || k < M8DD_PLACED_MAX || m8dd_placed_n >= M8DD_PLACED_MAX ||
        !m8dd_lend( 2 ) ) {
        m8dd_trace( "flip8 chain refused: %dx%d pitch %d overlap %d placed %d", (int)m8dd->width,
                    (int)m8dd->height, (int)m8dd->pitch, k < M8DD_PLACED_MAX, m8dd_placed_n );
        cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_rowcheck = -1;
    m8d3d_stat[129] = m8dd->oneshadow;
    m8d3d_stat[130] = m8dd->shadow_size;
    for( k = 0; m8dd_placed[k].gbl != NULL; ++k ) {
    }
    for( i = 0; i < 2; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = (DWORD)m8dd_row( (int)i == prim ? 0 : M8DD_PAGE1_Y );
        *(long *)(gbl + M8DD_GBL_PITCH) = m8dd->pitch;
        *(DWORD *)(lcl + M8DD_LCL_CAPS) |= DDSCAPS_VIDEOMEMORY;
        if( (int)i != prim ) {
            m8dd_placed[k].gbl = gbl;
            m8dd_placed[k].r = r;
            ++m8dd_placed_n;
            m8dd_flip8_back = gbl;
        }
    }
    m8dd_flip8_rows = (DWORD)r.bottom;
    m8dd_flip8_page = 0;
    m8dd_flip8_traced = 0;
    m8dd_masks_on = (int)GetPrivateProfileInt( "ddraw", "masks", 0, "C:\\M8D3D.INI" );
    m8dd_spans_on = (int)GetPrivateProfileInt( "ddraw", "spans", 1, "C:\\M8D3D.INI" );
    m8dd_trace( "flip8 chain made: %dx%d pitch %d, back at row %d", (int)m8dd->width, (int)m8dd->height,
                (int)m8dd->pitch, M8DD_PAGE1_Y );
    cd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* m8d3d.c's way to the engine and the card's memory. */
int m8d3d_surface( LPVOID lcl, int *x, int *y, int *w, int *h )
{
    M8DD_SURF s;

    if( m8dd->fb16 ) {
        if( m8dd_buf( lcl ) < 0 ) {
            return( 0 );
        }
        *x = 0;
        *y = 0;
        *w = m8dd->width;
        *h = m8dd->height;
        return( 1 );
    }
    if( !m8dd_surf( lcl, &s ) ) {
        return( 0 );
    }
    *x = s.x;
    *y = s.y;
    *w = s.w;
    *h = s.h;
    return( 1 );
}

int m8d3d_fb16( void )
{
    return( m8dd->fb16 != 0 );
}

/* One fill on the path m8d3d_engine_begin set, in the colour the caller wrote. */
static int m8d3d_free;                  /* FIFO room known, m8d3d_room's */

int m8d3d_fill( const RECT *r )
{
    m8d3d_free = 0;
    return( m8dd_rect( r, 0, 0, 0 ) );
}

/* A triangle added to the description of the buffer `lcl` is, or 0 if there is
 * none to keep it. The shown buffer has no description worth keeping: its RAM
 * takes it, and the changed part is sent. */
int m8d3d_record( LPVOID lcl, const short *v, BYTE index, WORD colour, const DWORD *rgb, int depth )
{
    int     k = m8dd_buf( lcl );
    int     t;
    int     n;
    short   *p;
    RECT    r;

    /* Per triangle: nothing here may call out of this DLL, least of all USER. */
    if( k < 0 ) {
        ++m8d3d_stat[65];
        return( 0 );
    }
    if( k != m8dd_front ) {
        m8dd_fresh( k );
    }
    if( k == m8dd_front || !m8dd_desc[k].known ) {
        ++m8d3d_stat[k == m8dd_front ? 62 : 63];
        m8dd_tri_ram( k, v, colour );
        if( k == m8dd_front ) {
            m8dd_card.known = 0;
            r.left = 0;
            r.top = 0;
            r.right = m8dd->width;
            r.bottom = m8dd->height;
            m8dd_send( &r, 0 );
        }
        return( 1 );
    }
    /* A triangle after an overlay would be drawn under it: RAM keeps the order. */
    if( m8dd_tri_n[k] == M8DD_TRIS_MAX || m8dd_ovl_n[k] != 0 ) {
        m8dd_tris_to_ram( k );
    }
    n = m8dd_tri_n[k]++;
    p = &m8dd_tri_v[k][6 * n];
    for( t = 0; t < 6; ++t ) {
        p[t] = v[t];
    }
    m8dd_tri_i[k][n] = index;
    m8dd_tri_c[k][n] = colour;
    m8dd_tri_z[k][n] = (short)depth;
    if( depth >= 0 ) {
        m8dd_tri_sorted[k] = 0;
    }
    for( t = 0; t < 3; ++t ) {
        m8dd_tri_g[k][3 * n + t] = rgb[t];
    }
    return( 1 );
}

/* A rectangle no surface will take, held under `key`. At 16 bpp, the off-screen rows;
 * *h then says how many there are, which can be fewer than the target has. At 640x480
 * those rows are the second page's, so it is the column right of both pages, clear of
 * the cursor's corner at x 992: *w says how wide. */
int m8d3d_scratch( LPVOID key, int *w, int *h, int *x, int *y )
{
    RECT    r;
    int     k;

    if( m8dd->fb16 ) {
        if( m8dd->width == 640 && m8dd->height == 480 ) {
            if( !m8dd_lend( 2 ) ) {
                return( 0 );
            }
            m8dd_pages_ok = 1;
            m8dd_ovc_reset();
            *x = 640;
            *y = M8DD_PAGE1_Y;
            *w = 352;
            *h = 480;
            return( 1 );
        }
        if( !m8dd_lend( 1 ) ) {
            return( 0 );
        }
        *x = 0;
        *y = m8dd->scratch_top;
        *h = m8dd->scratch_rows;
        return( 1 );
    }
    /* With an 8 bpp flip chain, page 1 fills the heap's columns: the column beside the pages,
     * as at 16 bpp; x 992 on stays the cursor's. */
    if( m8dd_flip8_back != NULL ) {
        *x = 640;
        *y = M8DD_PAGE1_Y;
        *w = 352;
        *h = 480;
        return( 1 );
    }
    if( !m8dd->heap_rows || !m8dd_place( *w, *h, &r ) ) {
        return( 0 );
    }
    for( k = 0; k < M8DD_PLACED_MAX && m8dd_placed[k].gbl != NULL; ++k ) {
    }
    if( k == M8DD_PLACED_MAX || (m8dd_placed_n == 0 && !m8dd_lend( 1 )) ) {
        return( 0 );
    }
    m8dd_placed[k].gbl = (BYTE *)key;
    m8dd_placed[k].r = r;
    ++m8dd_placed_n;
    *x = r.left;
    *y = r.top;
    return( 1 );
}

void m8d3d_scratch_free( LPVOID key )
{
    m8d3d_feed_stop( 9 );
    if( m8dd->fb16 ) {
        m8dd_pages_leave();
        m8dd_pages_ok = 0;
        m8dd_ovc_reset();
        m8dd_lend( 0 );
        return;
    }
    m8dd_unplace( (BYTE *)key );
}

/* Room for n writes (1..15), as m8_fifo_need: bit 15 - n clear. */
/* A status read costs what a write does, and the FIFO only drains between our writes, so
 * room seen once is spent before looking again. A full FIFO can lock the card: whatever
 * writes the engine outside this count must zero it (m8d3d_fill, m8d3d_clear, engine_begin). */
int m8d3d_room( int n )
{
    unsigned    i;
    WORD        s;

    if( n <= m8d3d_free ) {
        m8d3d_free -= n;
        return( 1 );
    }
    ++m8d3d_stat[35];
    for( i = 0; i < M8_WAIT_LIMIT; ++i ) {
        s = inpw( M8_EXT_FIFO_STATUS );
        if( !(s & (0x8000 >> n)) ) {
            int f = n;

            m8d3d_stat[34] += i;

            while( f < 15 && !(s & (0x8000 >> (f + 1))) ) {
                ++f;
            }
            m8d3d_free = f - n;
            return( 1 );
        }
    }
    m8d3d_free = 0;
    return( 0 );
}

/* Up to `want` writes the FIFO takes now: one status read if no room is known, never a wait. */
int m8d3d_room_take( int want )
{
    int f = m8d3d_free;

    if( f == 0 ) {
        WORD s = inpw( M8_EXT_FIFO_STATUS );

        while( f < 15 && !(s & (0x8000 >> (f + 1))) ) {
            ++f;
        }
    }
    if( want > f ) {
        want = f;
    }
    m8d3d_free = f - want;
    return( want );
}

int m8d3d_engine_begin( void )
{
    BYTE *hot = (BYTE *)m8dd->hot;

    if( hot[H_HW_OFF] ) {
        return( 0 );
    }
    hot[H_BUSY] = 1;
    m8d3d_free = 0;
    if( !m8dd_plain( M8_MIX_FRGD_REPLACE ) ) {
        hot[H_BUSY] = 0;
        return( 0 );
    }
    return( 1 );
}

/* Black over a card rectangle, with the plain path back afterwards. No idle wait: the FIFO
 * runs in order, so a fill still reading the scratch finishes first. Triangles change only
 * these registers, not the scissors or PIX_CNTL. */
int m8d3d_clear( int l, int t, int r, int b )
{
    RECT c;

    if( !m8d3d_room( 5 ) ) {
        return( 0 );
    }
    outpw( M8_WRT_MASK, 0x00FF );
    outpw( M8_RD_MASK, 0x00FF );
    outpw( M8_DP_CONFIG, M8_DP_8514 );
    outpw( M8_FRGD_MIX, M8_MIX_FRGD_REPLACE );
    outpw( M8_FRGD_COLOR, 0 );
    m8d3d_free = 0;
    SetRect( &c, l, t, r, b );
    return( m8dd_rect( &c, 0, 0, 0 ) );
}

void m8d3d_engine_end( void )
{
    BYTE *hot = (BYTE *)m8dd->hot;

    m8dd_plain( M8_MIX_FRGD_REPLACE );
    m8dd_forget( hot );
    hot[H_BUSY] = 0;
}

/* An off-screen surface in the screen's 8bpp format goes in the heap rows;
 * the first one has GDI's caches leave them. A list holding the primary, or
 * anything else, goes back to DDRAW, which then puts it in system memory. */
/* Overlays at 16 bpp. The Mach8 has none: an overlay surface is RAM, and
 * fb16.c merges the visible buffer into every row it sends under the
 * destination (batch op 6), so the screen under it is never overwritten. */

/* DDHAL_UPDATEOVERLAYDATA and DDHAL_SETOVERLAYPOSITIONDATA (DDK ddrawi.h). */
typedef struct {
    LPVOID      lpDD;
    LPVOID      lpDDDestSurface;
    RECTL       rDest;
    LPVOID      lpDDSrcSurface;
    RECTL       rSrc;
    DWORD       dwFlags;
    DDOVERLAYFX overlayFX;
    HRESULT     ddRVal;
    LPVOID      UpdateOverlay;
} M8DD_UPDOV;

typedef struct {
    LPVOID  lpDD;
    LPVOID  lpDDSrcSurface;
    LPVOID  lpDDDestSurface;
    LONG    lXPos;
    LONG    lYPos;
    HRESULT ddRVal;
    LPVOID  SetOverlayPosition;
} M8DD_SETOVPOS;

#define M8DD_OV_MAX     8
static BYTE *m8dd_ov_gbl[M8DD_OV_MAX];

static int m8dd_ov_find( BYTE *gbl )
{
    int k;

    for( k = 0; k < M8DD_OV_MAX; ++k ) {
        if( m8dd_ov_gbl[k] == gbl ) {
            return( k );
        }
    }
    return( -1 );
}

/* fb16.c resends where the overlay was (`old`, if it was shown) and where it is. */
static void m8dd_ov_refresh( const RECT *old )
{
    RECT none = { 0, 0, 0, 0 };

    m8dd_op( 6, old != NULL ? old : &none, 0 );
    m8dd_flush();
}

static void m8dd_ov_old( RECT *r )
{
    r->left = m8dd->ov_dl;
    r->top = m8dd->ov_dt;
    r->right = m8dd->ov_dr;
    r->bottom = m8dd->ov_db;
}

/* 5-6-5 only, the screen's own format: 5-5-5 and YUV are refused, so a
 * program tries its next format. */
static DWORD m8dd_create_overlay( M8DD_CREATE *cd )
{
    BYTE    *lcl;
    BYTE    *gbl;
    DWORD   i;
    DWORD   pitch;
    DWORD   mem;
    int     k;

    for( i = 0; i < cd->dwSCnt; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        if( (*(DWORD *)(lcl + M8DD_LCL_FLAGS) & M8DD_HASPIXELFORMAT) &&
            (!(*(DWORD *)(gbl + M8DD_GBL_PF_FLAGS) & DDPF_RGB) || *(DWORD *)(gbl + M8DD_GBL_PF_BITS) != 16 ||
             *(DWORD *)(gbl + M8DD_GBL_PF_GMASK) != 0x07E0UL) ) {
            cd->ddRVal = DDERR_INVALIDPIXELFORMAT;
            return( DDHAL_DRIVER_HANDLED );
        }
    }
    for( i = 0; i < cd->dwSCnt; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        k = m8dd_ov_find( NULL );
        pitch = ((DWORD)*(WORD *)(gbl + M8DD_GBL_WIDTH) * 2 + 3) & ~3UL;
        mem = k < 0 ? 0 : (DWORD)VirtualAlloc( NULL, pitch * *(WORD *)(gbl + M8DD_GBL_HEIGHT),
                                               MEM_COMMIT, PAGE_READWRITE );
        if( mem == 0 ) {
            while( i-- > 0 ) {
                gbl = *(BYTE **)((BYTE *)cd->lplpSList[i] + M8DD_LCL_GBL);
                VirtualFree( (LPVOID)*(DWORD *)(gbl + M8DD_GBL_VIDMEM), 0, MEM_RELEASE );
                *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
                m8dd_ov_gbl[m8dd_ov_find( gbl )] = NULL;
            }
            cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
            return( DDHAL_DRIVER_HANDLED );
        }
        m8dd_ov_gbl[k] = gbl;
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = mem;
        *(long *)(gbl + M8DD_GBL_PITCH) = (long)pitch;
        *(DWORD *)(lcl + M8DD_LCL_CAPS) |= DDSCAPS_VIDEOMEMORY;
    }
    cd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

DWORD __stdcall m8dd_update_overlay( M8DD_UPDOV *u )
{
    BYTE    *lcl = u->lpDDSrcSurface;
    BYTE    *gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
    RECT    old;
    int     was = (int)m8dd->ov_on;

    if( !m8dd->fb16 || gbl == NULL || m8dd_ov_find( gbl ) < 0 ) {
        u->ddRVal = DDERR_UNSUPPORTED;
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_ov_old( &old );
    if( u->dwFlags & DDOVER_HIDE ) {
        m8dd->ov_on = 0;
    } else {
        if( u->dwFlags & DDOVER_SHOW ) {
            m8dd->ov_on = 1;
        }
        m8dd->ov_lin = *(DWORD *)(gbl + M8DD_GBL_VIDMEM);
        m8dd->ov_pitch = (DWORD)*(long *)(gbl + M8DD_GBL_PITCH);
        m8dd->ov_sl = u->rSrc.left;
        m8dd->ov_st = u->rSrc.top;
        m8dd->ov_sr = u->rSrc.right;
        m8dd->ov_sb = u->rSrc.bottom;
        m8dd->ov_dl = u->rDest.left;
        m8dd->ov_dt = u->rDest.top;
        m8dd->ov_dr = u->rDest.right;
        m8dd->ov_db = u->rDest.bottom;
        if( u->dwFlags & DDOVER_KEYSRCOVERRIDE ) {
            m8dd->ov_key = u->overlayFX.dckSrcColorkey.dwColorSpaceLowValue & 0xFFFF;
        } else if( u->dwFlags & DDOVER_KEYSRC ) {
            m8dd->ov_key = *(DWORD *)(lcl + M8DD_LCL_CKSRCOVL) & 0xFFFF;
        } else {
            m8dd->ov_key = 0x10000UL;
        }
    }
    m8dd_ov_refresh( was ? &old : NULL );
    u->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

DWORD __stdcall m8dd_set_overlay_position( M8DD_SETOVPOS *p )
{
    RECT    old;
    long    w = m8dd->ov_dr - m8dd->ov_dl;
    long    h = m8dd->ov_db - m8dd->ov_dt;

    if( !m8dd->fb16 ) {
        p->ddRVal = DDERR_UNSUPPORTED;
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_ov_old( &old );
    m8dd->ov_dl = p->lXPos;
    m8dd->ov_dt = p->lYPos;
    m8dd->ov_dr = p->lXPos + w;
    m8dd->ov_db = p->lYPos + h;
    if( m8dd->ov_on ) {
        m8dd_ov_refresh( &old );
    }
    p->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* A flip of the overlay's chain shows the target's buffer; DDRAW swaps the
 * buffers between the surfaces afterwards. */
static int m8dd_ov_flip( M8DD_FLIP *fd )
{
    BYTE    *cur = *(BYTE **)((BYTE *)fd->lpSurfCurr + M8DD_LCL_GBL);
    BYTE    *tgt = *(BYTE **)((BYTE *)fd->lpSurfTarg + M8DD_LCL_GBL);

    if( cur == NULL || tgt == NULL || m8dd_ov_find( cur ) < 0 || m8dd_ov_find( tgt ) < 0 ) {
        return( 0 );
    }
    if( m8dd->ov_on && m8dd->ov_lin == *(DWORD *)(cur + M8DD_GBL_VIDMEM) ) {
        m8dd->ov_lin = *(DWORD *)(tgt + M8DD_GBL_VIDMEM);
        m8dd_ov_refresh( NULL );
    }
    fd->ddRVal = DD_OK;
    return( 1 );
}

/* VGA mode's flip chain: the primary is A0000 (dd16.c's fpPrimary) and each
 * back buffer its own RAM, all called video memory so that DDRAW hands Flip to
 * m8dd_vga_flip; with a system-memory back buffer it emulates the flip and
 * A0000 never changes. Anything else is DDRAW's. */
#define M8DD_VGA_PRIMARY    0xA0000UL
#define M8DD_VGA_BACKS      3
static DWORD    m8dd_vga_back[M8DD_VGA_BACKS];
static int      m8dd_vga_destroy( BYTE *gbl );

static DWORD m8dd_vga_create( M8DD_CREATE *cd )
{
    BYTE    *lcl;
    BYTE    *gbl;
    DWORD   caps;
    DWORD   i;
    int     prim = -1;
    int     j;

    if( cd->dwSCnt < 2 || cd->dwSCnt > M8DD_VGA_BACKS + 1 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( i = 0; i < cd->dwSCnt; ++i ) {
        caps = *(DWORD *)((BYTE *)cd->lplpSList[i] + M8DD_LCL_CAPS);
        if( !(caps & DDSCAPS_FLIP) || (caps & DDSCAPS_SYSTEMMEMORY) ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( caps & DDSCAPS_PRIMARYSURFACE ) {
            prim = (int)i;
        }
    }
    if( prim < 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( i = 0; i < cd->dwSCnt; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        if( (int)i == prim ) {
            *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = M8DD_VGA_PRIMARY;
        } else {
            for( j = 0; j < M8DD_VGA_BACKS && m8dd_vga_back[j] != 0; ++j ) {
            }
            if( j == M8DD_VGA_BACKS ||
                (m8dd_vga_back[j] = (DWORD)VirtualAlloc( NULL, 320 * 200, MEM_COMMIT, PAGE_READWRITE )) == 0 ) {
                /* The chain fails whole: the back buffers it already has go. */
                while( i-- > 0 ) {
                    m8dd_vga_destroy( *(BYTE **)((BYTE *)cd->lplpSList[i] + M8DD_LCL_GBL) );
                }
                cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
                return( DDHAL_DRIVER_HANDLED );
            }
            *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = m8dd_vga_back[j];
        }
        *(long *)(gbl + M8DD_GBL_PITCH) = 320;
        *(DWORD *)(lcl + M8DD_LCL_CAPS) |= DDSCAPS_VIDEOMEMORY;
    }
    cd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* A VGA-mode back buffer goes; 1 if it was one. Flip may have left it holding
 * any of the chain's buffers, so it is found by address. */
static int m8dd_vga_destroy( BYTE *gbl )
{
    DWORD   f;
    int     j;

    if( gbl == NULL ) {
        return( 0 );
    }
    f = *(DWORD *)(gbl + M8DD_GBL_VIDMEM);
    for( j = 0; j < M8DD_VGA_BACKS; ++j ) {
        if( m8dd_vga_back[j] != 0 && m8dd_vga_back[j] == f ) {
            VirtualFree( (LPVOID)f, 0, MEM_RELEASE );
            m8dd_vga_back[j] = 0;
            *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
            return( 1 );
        }
    }
    return( 0 );
}

DWORD __stdcall m8dd_create_surface( M8DD_CREATE *cd )
{
    BYTE    *lcl;
    BYTE    *gbl;
    DWORD   i;
    DWORD   caps;
    int     k;
    RECT    r;

    /* No card surfaces while the VGA half is shown: they would sit on the 8514 half. */
    if( m8dd->vga ) {
        return( m8dd_vga_create( cd ) );
    }
    m8d3d_feed_stop( 10 );
    ++m8dd_card_gen;
    for( i = 0; i < cd->dwSCnt; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        m8dd_trace( "create %lu/%lu caps %08lx %dx%d (screen %dx%d fb16 %d)", i + 1, cd->dwSCnt,
                    *(DWORD *)(lcl + M8DD_LCL_CAPS), (int)*(WORD *)(gbl + M8DD_GBL_WIDTH),
                    (int)*(WORD *)(gbl + M8DD_GBL_HEIGHT), (int)m8dd->width, (int)m8dd->height, (int)m8dd->fb16 );
    }
    if( m8dd->fb16 && cd->dwSCnt > 0 &&
        (*(DWORD *)((BYTE *)cd->lplpSList[0] + M8DD_LCL_CAPS) & DDSCAPS_OVERLAY) ) {
        return( m8dd_create_overlay( cd ) );
    }
    if( m8dd->fb16 ) {
        if( (k = m8dd_tex_create( cd )) >= 0 ) {
            return( (DWORD)k );
        }
        return( m8dd_create16( cd ) );
    }
    for( i = 0; i < cd->dwSCnt; ++i ) {
        if( *(DWORD *)((BYTE *)cd->lplpSList[i] + M8DD_LCL_CAPS) & DDSCAPS_FLIP ) {
            return( m8dd_create8_flip( cd ) );
        }
    }
    if( m8dd->heap_rows == 0 || cd->dwSCnt == 0 ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    for( i = 0; i < cd->dwSCnt; ++i ) {
        lcl = cd->lplpSList[i];
        caps = *(DWORD *)(lcl + M8DD_LCL_CAPS);
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        if( (caps & (DDSCAPS_PRIMARYSURFACE | DDSCAPS_SYSTEMMEMORY | DDSCAPS_FLIP |
                     DDSCAPS_TEXTURE | DDSCAPS_ZBUFFER | DDSCAPS_OVERLAY)) ||
            ((*(DWORD *)(lcl + M8DD_LCL_FLAGS) & M8DD_HASPIXELFORMAT) &&
             (*(DWORD *)(gbl + M8DD_GBL_PF_BITS) != 8 ||
              !(*(DWORD *)(gbl + M8DD_GBL_PF_FLAGS) & DDPF_PALETTEINDEXED8))) ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
    }
    if( m8dd_placed_n + cd->dwSCnt > M8DD_PLACED_MAX ) {
        cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
        return( DDHAL_DRIVER_HANDLED );
    }
    if( m8dd_placed_n == 0 && !m8dd_lend( 1 ) ) {
        cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
        return( DDHAL_DRIVER_HANDLED );
    }
    for( i = 0; i < cd->dwSCnt; ++i ) {
        lcl = cd->lplpSList[i];
        gbl = *(BYTE **)(lcl + M8DD_LCL_GBL);
        if( !m8dd_place( *(WORD *)(gbl + M8DD_GBL_WIDTH), *(WORD *)(gbl + M8DD_GBL_HEIGHT), &r ) ) {
            while( i-- > 0 ) {
                m8dd_unplace( *(BYTE **)((BYTE *)cd->lplpSList[i] + M8DD_LCL_GBL) );
            }
            if( m8dd_placed_n == 0 ) {
                m8dd_lend( 0 );
            }
            cd->ddRVal = DDERR_OUTOFVIDEOMEMORY;
            return( DDHAL_DRIVER_HANDLED );
        }
        for( k = 0; m8dd_placed[k].gbl != NULL; ++k ) {
        }
        m8dd_placed[k].gbl = gbl;
        m8dd_placed[k].r = r;
        ++m8dd_placed_n;
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = (DWORD)m8dd_row( r.top ) + r.left;
        *(long *)(gbl + M8DD_GBL_PITCH) = m8dd->pitch;
    }
    cd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

static void m8dd_run_write( void );

DWORD __stdcall m8dd_destroy_surface( M8DD_DESTROY *dd )
{
    BYTE    *gbl;
    int     k;

    m8dd_run_write();
    m8d3d_feed_stop( 11 );
    for( k = 0; k < M8DD_HELD_MAX; ++k ) {
        if( m8dd_held[k].lcl == dd->lpDDSurface ) {
            m8dd_held[k].lcl = NULL;
        }
    }
    gbl = *(BYTE **)((BYTE *)dd->lpDDSurface + M8DD_LCL_GBL);
    if( m8dd_vga_destroy( gbl ) ) {
        dd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    m8dd_trace( "destroy caps %08lx", *(DWORD *)((BYTE *)dd->lpDDSurface + M8DD_LCL_CAPS) );
    if( m8dd->fb16 && gbl != NULL && (*(DWORD *)((BYTE *)dd->lpDDSurface + M8DD_LCL_CAPS) & DDSCAPS_ZBUFFER) ) {
        VirtualFree( (LPVOID)*(DWORD *)(gbl + M8DD_GBL_VIDMEM), 0, MEM_RELEASE );
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
        dd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    if( m8dd->fb16 && gbl != NULL && (k = m8dd_ov_find( gbl )) >= 0 ) {
        if( m8dd->ov_on && m8dd->ov_lin == *(DWORD *)(gbl + M8DD_GBL_VIDMEM) ) {
            RECT old;

            m8dd_ov_old( &old );
            m8dd->ov_on = 0;
            m8dd_ov_refresh( &old );
        }
        VirtualFree( (LPVOID)*(DWORD *)(gbl + M8DD_GBL_VIDMEM), 0, MEM_RELEASE );
        *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
        m8dd_ov_gbl[k] = NULL;
        dd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    if( m8dd->fb16 && m8dd_tex_destroy( gbl ) ) {
        dd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    if( m8dd->fb16 && gbl != NULL && m8dd_destroy16( gbl ) ) {
        dd->ddRVal = DD_OK;
        return( DDHAL_DRIVER_HANDLED );
    }
    /* The chain going: page 0 shown again, before the rows go back to GDI's caches. */
    if( !m8dd->fb16 && m8dd_flip8_back != NULL &&
        (gbl == m8dd_flip8_back || (*(DWORD *)((BYTE *)dd->lpDDSurface + M8DD_LCL_CAPS) & DDSCAPS_PRIMARYSURFACE)) ) {
        if( m8dd_flip8_page ) {
            outpw( M8DD_CRT_OFFSET_HI, 0 );
            m8dd_flip8_page = 0;
        }
        if( gbl == m8dd_flip8_back ) {
            m8dd_flip8_back = NULL;
            m8dd_flip8_rows = 0;
        }
        m8dd_dfr_on[0] = m8dd_dfr_on[1] = 0;
        m8dd_card_known[0] = m8dd_card_known[1] = 0;
    }
    for( k = 0; k < M8DD_PLACED_MAX; ++k ) {
        if( m8dd_placed[k].gbl == gbl ) {
            m8dd_unplace( gbl );
            *(DWORD *)(gbl + M8DD_GBL_VIDMEM) = 0;
            dd->ddRVal = DD_OK;
            return( DDHAL_DRIVER_HANDLED );
        }
    }
    return( DDHAL_DRIVER_NOTHANDLED );
}

DWORD __stdcall m8dd_destroy_driver( M8DD_DESTROYDRV *dd )
{
    int k;

    m8d3d_feed_close();

    if( m8dd_placed_n > 0 ) {
        for( k = 0; k < M8DD_PLACED_MAX; ++k ) {
            m8dd_placed[k].gbl = NULL;
        }
        m8dd_placed_n = 0;
        m8dd_lend( 0 );
    }
    return( DDHAL_DRIVER_NOTHANDLED );
}

BOOL WINAPI DllMain( HINSTANCE inst, DWORD reason, LPVOID reserved )
{
    if( reason == DLL_PROCESS_ATTACH ) {
        m8dd_inst = inst;
        DisableThreadLibraryCalls( inst );
    }
    if( reason == DLL_PROCESS_DETACH ) {
        m8dd_dc_forget();
    }
    return( TRUE );
}

/* A surface as plain memory: in VGA mode the primary is A0000 and every other
 * surface is in RAM, DirectDraw's system memory or m8dd_vga_create's back buffers. */
static BYTE *m8dd_mem( LPVOID lcl, long *pitch, int *w, int *h )
{
    BYTE    *gbl;

    if( lcl == NULL ) {
        return( NULL );
    }
    gbl = *(BYTE **)((BYTE *)lcl + M8DD_LCL_GBL);
    if( gbl == NULL || *(DWORD *)(gbl + M8DD_GBL_VIDMEM) == 0 ) {
        return( NULL );
    }
    *pitch = *(long *)(gbl + M8DD_GBL_PITCH);
    *w = *(WORD *)(gbl + M8DD_GBL_WIDTH);
    *h = *(WORD *)(gbl + M8DD_GBL_HEIGHT);
    return( (BYTE *)*(DWORD *)(gbl + M8DD_GBL_VIDMEM) );
}

/* A whole 320x200 frame to A0000. On the card a byte over the bus costs about
 * 1 us and a store to RAM about a quarter of that, so the record of what A0000
 * holds pays only where little changes: a frame that changed more than
 * M8DD_VGA_FULL of the screen sends the next frames whole, with no compare and
 * no record, and every M8DD_VGA_RETRY frames the record is made again to see
 * whether the picture has settled. */
#define M8DD_VGA_FULL       70          /* percent */
#define M8DD_VGA_RETRY      16
static int  m8dd_vga_whole;             /* frames left to send whole, without the record */

static void m8dd_vga_send( const BYTE *src )
{
    const DWORD *s = (const DWORD *)src;
    DWORD       *k = (DWORD *)m8dd->vga_sent;
    DWORD       *v = (DWORD *)M8DD_VGA_PRIMARY;
    const int   n = 320 * 200 / 4;
    int         i = 0;
    int         j;
    int         sent = 0;

    if( k == NULL || m8dd_vga_whole > 0 ) {
        if( m8dd_vga_whole > 0 ) {
            --m8dd_vga_whole;
        }
        memcpy( v, s, n * 4 );
        m8dd->vga_sent_ok = 0;
        return;
    }
    if( !m8dd->vga_sent_ok ) {
        memcpy( v, s, n * 4 );
        memcpy( k, s, n * 4 );
        m8dd->vga_sent_ok = 1;
        return;
    }
    while( i < n ) {
        if( s[i] == k[i] ) {
            ++i;
            continue;
        }
        /* A run, through gaps of up to two equal dwords: one copy, not three. */
        for( j = i + 1; j < n; ++j ) {
            if( s[j] == k[j] && (j + 1 >= n || s[j + 1] == k[j + 1]) &&
                (j + 2 >= n || s[j + 2] == k[j + 2]) ) {
                break;
            }
        }
        memcpy( v + i, s + i, (j - i) * 4 );
        memcpy( k + i, s + i, (j - i) * 4 );
        sent += j - i;
        i = j;
    }
    if( sent * 100 > n * M8DD_VGA_FULL ) {
        m8dd_vga_whole = M8DD_VGA_RETRY;
    }
}

/* VGA mode's Unlock: a program that drew on A0000 itself leaves the record behind. */
static DWORD m8dd_vga_unlock( M8DD_UNLOCK *ud )
{
    BYTE    *gbl = *(BYTE **)((BYTE *)ud->lpDDSurface + M8DD_LCL_GBL);

    if( gbl != NULL && *(DWORD *)(gbl + M8DD_GBL_VIDMEM) == M8DD_VGA_PRIMARY ) {
        m8dd->vga_sent_ok = 0;
    }
    return( DDHAL_DRIVER_NOTHANDLED );
}

/* VGA mode's Blt: DirectDraw answers DDERR_UNSUPPORTED rather than emulate a
 * Blt this HAL declines, so fills and unstretched SRCCOPY (one-colour source
 * key allowed) are done here in memory, at 8 bpp. */
static DWORD m8dd_vga_blt( M8DD_BLT *bd )
{
    DWORD       other = bd->dwFlags & ~(DDBLT_COLORFILL | DDBLT_ROP | DDBLT_WAIT | DDBLT_ASYNC |
                                        DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE);
    const RECTL *od = bd->IsClipped ? &bd->rOrigDest : &bd->rDest;
    const RECTL *os = bd->IsClipped ? &bd->rOrigSrc : &bd->rSrc;
    const RECTL *rl;
    DWORD       count;
    DWORD       i;
    BYTE        *dst;
    BYTE        *src = NULL;
    long        dp;
    long        sp = 0;
    int         dw;
    int         dh;
    int         sw;
    int         sh;
    int         keyed = 0;
    BYTE        key = 0;
    long        l;
    long        t;
    long        r;
    long        b;
    long        y;
    long        x;

    if( other != 0 || (dst = m8dd_mem( bd->lpDDDestSurface, &dp, &dw, &dh )) == NULL ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    if( !(bd->dwFlags & DDBLT_COLORFILL) ) {
        if( !(bd->dwFlags & DDBLT_ROP) || (bd->bltFX.dwROP >> 16) != 0xCC ||
            (src = m8dd_mem( bd->lpDDSrcSurface, &sp, &sw, &sh )) == NULL ||
            os->right - os->left != od->right - od->left || os->bottom - os->top != od->bottom - od->top ||
            os->left < 0 || os->top < 0 || os->right > sw || os->bottom > sh ) {
            return( DDHAL_DRIVER_NOTHANDLED );
        }
        if( bd->dwFlags & (DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE) ) {
            const DDCOLORKEY *ck = (bd->dwFlags & DDBLT_KEYSRCOVERRIDE) ? &bd->bltFX.ddckSrcColorkey :
                (const DDCOLORKEY *)((BYTE *)bd->lpDDSrcSurface + M8DD_LCL_CKSRCBLT);

            if( ck->dwColorSpaceLowValue != ck->dwColorSpaceHighValue || ck->dwColorSpaceLowValue > 0xFF ) {
                return( DDHAL_DRIVER_NOTHANDLED );
            }
            keyed = 1;
            key = (BYTE)ck->dwColorSpaceLowValue;
        }
    }
    if( bd->IsClipped ) {
        rl = (const RECTL *)bd->prDestRects;
        count = bd->dwRectCnt;
    } else {
        rl = od;
        count = 1;
    }
    for( i = 0; i < count; ++i ) {
        l = rl[i].left < 0 ? 0 : rl[i].left;
        t = rl[i].top < 0 ? 0 : rl[i].top;
        r = rl[i].right > dw ? dw : rl[i].right;
        b = rl[i].bottom > dh ? dh : rl[i].bottom;
        if( l >= r || t >= b ) {
            continue;
        }
        if( src == NULL ) {
            for( y = t; y < b; ++y ) {
                memset( dst + y * dp + l, (BYTE)bd->bltFX.dwFillColor, r - l );
            }
            continue;
        }
        {
            long    sx = os->left + (l - od->left);
            long    sy = os->top + (t - od->top);
            long    n = r - l;
            long    rows = b - t;
            long    k;

            /* Rows bottom up when the copy moves down within one surface. */
            for( k = 0; k < rows; ++k ) {
                long    row = (src == dst && sy < t) ? rows - 1 - k : k;
                BYTE    *dr = dst + (t + row) * dp + l;
                BYTE    *sr = src + (sy + row) * sp + sx;

                if( keyed ) {
                    for( x = 0; x < n; ++x ) {
                        if( sr[x] != key ) {
                            dr[x] = sr[x];
                        }
                    }
                } else {
                    memmove( dr, sr, n );
                }
            }
        }
    }
    if( (DWORD)dst == M8DD_VGA_PRIMARY ) {
        m8dd->vga_sent_ok = 0;
    }
    bd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* VGA mode's Flip: mode 13h has one page, so the target's frame is copied to
 * A0000 (m8dd_vga_send). DDRAW swaps the two surfaces' memory after a handled
 * Flip; they are swapped here first, so the primary stays A0000 and the
 * program goes on drawing in its own back buffer. */
static DWORD m8dd_vga_flip( M8DD_FLIP *fd )
{
    BYTE    *cg;
    BYTE    *tg;
    BYTE    *dst;
    BYTE    *src;
    long    dp;
    long    sp;
    int     dw;
    int     dh;
    int     sw;
    int     sh;
    int     y;
    DWORD   v;

    if( (dst = m8dd_mem( fd->lpSurfCurr, &dp, &dw, &dh )) == NULL ||
        (src = m8dd_mem( fd->lpSurfTarg, &sp, &sw, &sh )) == NULL || sw < dw || sh < dh ) {
        return( DDHAL_DRIVER_NOTHANDLED );
    }
    if( (DWORD)dst == M8DD_VGA_PRIMARY && dp == 320 && sp == 320 && dw == 320 && dh == 200 ) {
        m8dd_vga_send( src );
    } else {
        for( y = 0; y < dh; ++y ) {
            memcpy( dst + y * dp, src + y * sp, dw );
        }
        m8dd->vga_sent_ok = 0;
    }
    cg = *(BYTE **)((BYTE *)fd->lpSurfCurr + M8DD_LCL_GBL);
    tg = *(BYTE **)((BYTE *)fd->lpSurfTarg + M8DD_LCL_GBL);
    v = *(DWORD *)(cg + M8DD_GBL_VIDMEM);
    *(DWORD *)(cg + M8DD_GBL_VIDMEM) = *(DWORD *)(tg + M8DD_GBL_VIDMEM);
    *(DWORD *)(tg + M8DD_GBL_VIDMEM) = v;
    v = *(DWORD *)(cg + M8DD_GBL_PITCH);
    *(DWORD *)(cg + M8DD_GBL_PITCH) = *(DWORD *)(tg + M8DD_GBL_PITCH);
    *(DWORD *)(tg + M8DD_GBL_PITCH) = v;
    fd->ddRVal = DD_OK;
    return( DDHAL_DRIVER_HANDLED );
}

/* One run of a program, written to HKLM\Software\M8DD at every surface destroy, as SBDS writes its
 * "Stats": a frame rate for titles with no timer of their own. DirectDraw keeps the primary's create
 * and destroy to itself, so the program's surfaces going is the only end of a run the driver sees;
 * the next call after a write starts a new run. Unlock and Flip are timed apart: a title that draws
 * with Lock/Unlock may flip once for several frames. A gap over M8DD_RUN_PAUSE is a menu or load,
 * not a frame, so it is left out of the time. */
#define M8DD_RUN_PAUSE  3000

typedef struct {
    DWORD   n;                          /* calls */
    DWORD   last;                       /* GetTickCount at the last */
    DWORD   ms;                         /* time between calls, pauses left out */
    DWORD   gaps;                       /* intervals counted in ms */
    DWORD   gap;                        /* longest counted interval, ms */
    DWORD   slow;                       /* counted intervals of 100 ms or more */
    DWORD   paused;                     /* time left out, ms */
} M8DD_RUN_CLOCK;

static int              m8dd_run_ended;
static DWORD            m8dd_run_n[4];  /* Lock, Unlock, Blt, Flip calls */
static M8DD_RUN_CLOCK   m8dd_run_flip;
static M8DD_RUN_CLOCK   m8dd_run_unlock;
static int              m8dd_run_based; /* page-in and engine bases taken */
static DWORD            m8dd_run_pi;    /* page-ins at the first Unlock or Flip */
static DWORD            m8dd_run_sent;  /* engine writes sent then */

static void m8dd_run_tick( M8DD_RUN_CLOCK *c, DWORD now )
{
    DWORD d;

    if( c->n++ ) {
        d = now - c->last;
        if( d > M8DD_RUN_PAUSE ) {
            c->paused += d;
        } else {
            c->ms += d;
            ++c->gaps;
            if( d > c->gap ) {
                c->gap = d;
            }
            if( d >= 100 ) {
                ++c->slow;
            }
        }
    }
    c->last = now;
}

static void m8dd_run_note( int k )
{
    DWORD now;

    if( m8dd_run_ended ) {
        m8dd_run_ended = 0;
        memset( m8dd_run_n, 0, sizeof( m8dd_run_n ) );
        memset( &m8dd_run_flip, 0, sizeof( m8dd_run_flip ) );
        memset( &m8dd_run_unlock, 0, sizeof( m8dd_run_unlock ) );
        m8dd_run_based = 0;
    }
    ++m8dd_run_n[k];
    if( k != 1 && k != 3 ) {
        return;
    }
    now = GetTickCount();
    if( !m8dd_run_based ) {
        m8dd_run_based = 1;
        m8dd_run_pi = m8dd_pageins();
        m8dd_run_sent = m8d3d_stat[25];
    }
    m8dd_run_tick( k == 3 ? &m8dd_run_flip : &m8dd_run_unlock, now );
}

static DWORD m8dd_run_fps100( const M8DD_RUN_CLOCK *c )
{
    return( c->ms ? (DWORD)(c->gaps * 100000.0 / c->ms) : 0 );
}

static void m8dd_run_write( void )
{
    static const char * const name[] = {
        "Frames", "Ms", "Fps100", "Locks", "Unlocks", "Blts", "GapMaxMs", "Slow100Ms",
        "PageIns", "EngineWrites", "VgaMode", "PausedMs",
        "UnlockMs", "UnlockFps100", "UnlockGapMaxMs", "UnlockSlow100Ms", "UnlockPausedMs" };
    DWORD   v[17];
    HKEY    h;
    LONG    rc;
    int     i;

    if( !m8dd_run_ended ) {
        m8dd_trace( "run: locks %lu unlocks %lu blts %lu flips %lu", m8dd_run_n[0], m8dd_run_n[1],
                    m8dd_run_n[2], m8dd_run_n[3] );
    }
    if( m8dd_run_n[3] == 0 && m8dd_run_n[2] == 0 && m8dd_run_n[1] == 0 ) {
        return;
    }
    v[0] = m8dd_run_flip.n;
    v[1] = m8dd_run_flip.ms;
    v[2] = m8dd_run_fps100( &m8dd_run_flip );
    v[3] = m8dd_run_n[0];
    v[4] = m8dd_run_n[1];
    v[5] = m8dd_run_n[2];
    v[6] = m8dd_run_flip.gap;
    v[7] = m8dd_run_flip.slow;
    v[8] = m8dd_run_based ? m8dd_pageins() - m8dd_run_pi : 0;
    v[9] = m8dd_run_based ? m8d3d_stat[25] - m8dd_run_sent : 0;
    v[10] = m8dd->vga;
    v[11] = m8dd_run_flip.paused;
    v[12] = m8dd_run_unlock.ms;
    v[13] = m8dd_run_fps100( &m8dd_run_unlock );
    v[14] = m8dd_run_unlock.gap;
    v[15] = m8dd_run_unlock.slow;
    v[16] = m8dd_run_unlock.paused;
    rc = RegCreateKeyEx( HKEY_LOCAL_MACHINE, "Software\\M8DD", 0, NULL, 0, KEY_WRITE, NULL, &h, NULL );
    if( !m8dd_run_ended ) {
        m8dd_trace( "run: flip %lu ms fps x100 %lu, unlock %lu ms fps x100 %lu, registry %ld", v[1], v[2],
                    v[12], v[13], rc );
    }
    if( rc == ERROR_SUCCESS ) {
        for( i = 0; i < 17; ++i ) {
            RegSetValueEx( h, name[i], 0, REG_DWORD, (const BYTE *)&v[i], sizeof( DWORD ) );
        }
        RegCloseKey( h );
    }
    m8dd_run_ended = 1;
}

/* [112-115] page-ins inside Lock, Unlock, Blt, Flip; [116-119] ticks inside them: what is left of
 * a frame is the program's and DirectDraw's own. In VGA mode Lock is DirectDraw's own,
 * Unlock, Blt and Flip m8dd_vga_unlock, m8dd_vga_blt and m8dd_vga_flip. These leave H_BUSY alone on
 * purpose: SBDS deferring its mix around the CPU copy to A0000 costs it underruns, and the copy
 * gains little from the cache the deferral protects. */
#define M8DD_TIMED( name, fn, type, k )               \
    static DWORD __stdcall name( type *d )            \
    {                                                 \
        DWORD pi;                                     \
        DWORD t0;                                     \
        DWORD rc;                                     \
                                                      \
        m8dd_run_note( k );                           \
        if( m8dd->vga ) {                             \
            return( (k) == 2 ? m8dd_vga_blt( (M8DD_BLT *)d ) :                          \
                    (k) == 3 ? m8dd_vga_flip( (M8DD_FLIP *)d ) :                         \
                    (k) == 1 ? m8dd_vga_unlock( (M8DD_UNLOCK *)d ) : DDHAL_DRIVER_NOTHANDLED );\
        }                                             \
        pi = m8dd_pageins();                          \
        t0 = m8dd_ticks();                            \
        rc = fn( d );                                 \
                                                      \
        m8d3d_stat[116 + (k)] += m8dd_ticks() - t0;   \
        m8d3d_stat[112 + (k)] += m8dd_pageins() - pi; \
        return( rc );                                 \
    }
M8DD_TIMED( m8dd_lock_t, m8dd_lock, M8DD_LOCK, 0 )
M8DD_TIMED( m8dd_unlock_t, m8dd_unlock, M8DD_UNLOCK, 1 )
M8DD_TIMED( m8dd_blt_t, m8dd_blt, M8DD_BLT, 2 )
M8DD_TIMED( m8dd_flip_t, m8dd_flip, M8DD_FLIP, 3 )

/* SBDS.VXD, the DirectSound driver, puts its mixing off while hot[H_BUSY] is set, so the mixer (which
 * empties the cache) runs in the display's gaps. It needs the address; without SBDS this does nothing. */
static void m8dd_sbds_hand( void )
{
    HANDLE  h;
    DWORD   hot = m8dd->hot;
    DWORD   got = 0;

    if( hot == 0 ) {
        return;
    }
    h = CreateFileA( "\\\\.\\SBDS", 0, 0, NULL, 0, 0, NULL );
    if( h != INVALID_HANDLE_VALUE ) {
        DeviceIoControl( h, 1, &hot, 4, NULL, 0, &got, NULL );
        CloseHandle( h );
    }
}

DWORD __stdcall DriverInit( LPVOID context )
{
    if( context == NULL ) {
        return( 1 );
    }
    m8dd = context;
    m8dd_sbds_hand();
    m8dd->hInstance = (DWORD)m8dd_inst;
    m8dd->lock = (DWORD)m8dd_lock_t;
    m8dd->unlock = (DWORD)m8dd_unlock_t;
    m8dd->blt = (DWORD)m8dd_blt_t;
    m8dd->flip = (DWORD)m8dd_flip_t;
    m8dd->wait_vblank = (DWORD)m8dd_wait_vblank;
    m8d3d_init( &m8dd->d3d_global, &m8dd->d3d_callbacks, &m8dd->d3d_info );
    m8dd->create_surface = (DWORD)m8dd_create_surface;
    m8dd->destroy_surface = (DWORD)m8dd_destroy_surface;
    m8dd->destroy_driver = (DWORD)m8dd_destroy_driver;
    m8dd->update_overlay = (DWORD)m8dd_update_overlay;
    m8dd->set_overlay_position = (DWORD)m8dd_set_overlay_position;
    m8dd->marker = M8DD_MARKER;
    return( 1 );
}

/* For the feed in m8d3d.c. */
void *m8d3d_hot( void )
{
    return( (void *)m8dd->hot );
}

/* The FIFO was written behind m8d3d_room's back: what it knew of the room is gone. */
void m8d3d_room_forget( void )
{
    m8d3d_free = 0;
}

/* A DOS box took the screen while the feed ran: the card holds part of a frame. */
void m8d3d_feed_lost( void )
{
    BYTE *hot = (BYTE *)m8dd->hot;

    m8dd_forget( hot );
    hot[H_BUSY] = 0;
    m8dd_card.known = 0;
    m8dd_pages_on = 0;
    m8dd_page_pending = 0;
}

/* The engine is the feed's until the DLL's next entry. Busy 2, not 1: GDI's m8_enter sets 1 and
 * M8_LEAVE 0, so any 16-bit screen operation or cursor draw in between changes it, and the feed
 * stops rather than interleave its writes with the 16-bit driver's. */
void m8d3d_feed_hand( void )
{
    BYTE *hot = (BYTE *)m8dd->hot;

    m8dd_forget( hot );
    hot[H_BUSY] = 2;
}
