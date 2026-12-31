/* SELCHK: does a display mode change free selectors that belong to other programs?
 *
 * Holds a block of selectors while another program changes the screen's colour depth and
 * back, draws in between, then checks each selector it still owns. KERNEL's FreeSelector
 * frees one selector for every 64 KB of the limit, so a display driver that frees a
 * selector with a large limit takes its neighbours too.
 *
 *   SELCHK rounds program [arguments]
 *
 * The program must be a DirectDraw one (M8DDMODE.EXE): Windows 95 changes the depth
 * without a restart only for DirectDraw. Result in C:\WINDOWS\TEMP\SELCHK.TXT: PASS, FAIL,
 * or INVALID if the depth did not change and come back. GPL-3.0-or-later.
 */
#include <windows.h>
#include <i86.h>
#include <toolhelp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N       1500
#define GAP     3           /* every GAPth is given back, for the driver to pick up */
#define TAG     0x00100000UL

static WORD sel[N];

/* Access rights of a selector, 0 if it is free. */
static WORD rights( WORD s );
#pragma aux rights = ".386" "lar ax,ax" "jz ok" "xor ax,ax" "ok:" parm [ax] value [ax];

static int still_ours( int i )
{
    return( (rights( sel[i] ) & 0x9000) == 0x9000 &&
            GetSelectorBase( sel[i] ) == TAG + (DWORD)i * 16 );
}

static void draw( void )
{
    HDC     dc = GetDC( NULL );
    HBRUSH  b = CreateHatchBrush( HS_DIAGCROSS, RGB( 200, 40, 40 ) );
    HGDIOBJ old = SelectObject( dc, b );
    int     i;
    BITMAPINFOHEADER    bi;
    static BYTE         bits[64 * 3 * 8];

    for( i = 0; i < 6; ++i ) {
        Ellipse( dc, 20 + i * 45, 300, 100 + i * 45, 475 );
        /* full width at the foot of the screen: the largest offsets a driver can need */
        Ellipse( dc, 0, 380, 640, 479 );
        PatBlt( dc, 0, 400 + i, 640, 70, 0x00FA0089UL );
        TextOut( dc, 10 + i * 30, 440, "selector check", 14 );
        GetPixel( dc, 600, 470 );
    }
    /* A stretch with the brush and the screen in it: no engine does that, so the driver has to
     * hand the DIB Engine a buffer standing in for the foot of the screen. */
    memset( &bi, 0, sizeof( bi ) );
    bi.biSize = sizeof( bi );
    bi.biWidth = 64;
    bi.biHeight = 8;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    memset( bits, 0x5A, sizeof( bits ) );
    StretchDIBits( dc, 0, 400, 640, 75, 0, 0, 64, 8, bits, (BITMAPINFO FAR *)&bi, DIB_RGB_COLORS,
                   0x00B8074AUL );
    SelectObject( dc, old );
    DeleteObject( b );
    ReleaseDC( NULL, dc );
}

static void settle( DWORD ms )
{
    DWORD   t = GetTickCount();
    MSG     m;

    while( GetTickCount() - t < ms ) {
        while( PeekMessage( &m, NULL, 0, 0, PM_REMOVE ) ) {
            TranslateMessage( &m );
            DispatchMessage( &m );
        }
        Yield();
    }
}

static int depth( void )
{
    HDC dc = GetDC( NULL );
    int n = GetDeviceCaps( dc, BITSPIXEL );

    ReleaseDC( NULL, dc );
    return( n );
}

#define MAXF    16

static DWORD base_of( WORD s )
{
    return( (rights( s ) & 0x9000) == 0x9000 ? GetSelectorBase( s ) : 0UL );
}

/* The Mach8 driver's own strip selectors, from its data segment. The offsets are the build's:
 * the pushes in m8_screen_done (m8disp.map gives its address). */
static WORD own_at[3] = { 0x92C8, 0x928C, 0x9406 };
static WORD own[3];
static DWORD own_limit[3];
static DWORD own_next[3][MAXF];

static void find_own( FILE *f )
{
    GLOBALENTRY g;
    WORD        ds;
    int         i, j;

    memset( &g, 0, sizeof( g ) );
    g.dwSize = sizeof( g );
    if( !GlobalEntryModule( &g, GetModuleHandle( "DISPLAY" ), 3 ) ) {
        fprintf( f, "  driver's data segment not found\n" );
        return;
    }
    ds = (WORD)g.hBlock | 7;
    for( i = 0; i < 3; ++i ) {
        own[i] = *(WORD FAR *)MK_FP( ds, own_at[i] );
        own_limit[i] = own[i] ? GetSelectorLimit( own[i] ) : 0;
        fprintf( f, "  driver %d: selector %04X limit %lu, next in use:", i, own[i], own_limit[i] );
        for( j = 0; j < MAXF; ++j ) {
            own_next[i][j] = own[i] ? base_of( (WORD)(own[i] + 8 * (j + 1)) ) : 0;
            fprintf( f, " %d", own_next[i][j] != 0 );
        }
        fprintf( f, "\n" );
    }
    fflush( f );
}

/* Only selectors after ours that the raised limit would take, and that no-one else freed. */
static int own_taken( FILE *f )
{
    int i, j, gone, all = 0;

    for( i = 0; i < 3; ++i ) {
        gone = 0;
        for( j = 0; j < MAXF && j < (int)(own_limit[i] >> 16); ++j ) {
            gone += own_next[i][j] != 0 && base_of( (WORD)(own[i] + 8 * (j + 1)) ) != own_next[i][j];
        }
        fprintf( f, "  driver %d: selector %04X now %s, %d after it gone\n", i, own[i],
                 own[i] && base_of( own[i] ) ? "in use" : "free", gone );
        all += gone;
    }
    return( all );
}

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show )
{
    int         rounds = atoi( cmd );
    FILE        *f = fopen( "C:\\WINDOWS\\TEMP\\SELCHK.TXT", "w" );
    HINSTANCE   child;
    DWORD       t;
    int         i, k, lost, was, changed, total = 0, valid = 1;

    if( f == NULL ) {
        return( 2 );
    }
    while( *cmd == ' ' || (*cmd >= '0' && *cmd <= '9') ) {
        ++cmd;
    }
    was = depth();
    for( k = 0; k < rounds; ++k ) {
        for( i = 0; i < N; ++i ) {
            sel[i] = AllocSelector( FP_SEG( (void FAR *)sel ) );
            if( sel[i] == 0 ) {
                fprintf( f, "out of selectors at %d\n", i );
                fclose( f );
                return( 2 );
            }
            SetSelectorBase( sel[i], TAG + (DWORD)i * 16 );
            SetSelectorLimit( sel[i], 15 );
        }
        for( i = GAP; i < N; i += GAP ) {
            FreeSelector( sel[i] );
            sel[i] = 0;
        }
        child = WinExec( cmd, SW_SHOW );
        changed = 0;
        t = GetTickCount();
        while( (UINT)child >= 32 && GetModuleUsage( child ) > 0 && GetTickCount() - t < 120000UL ) {
            settle( 200 );
            if( depth() != was ) {
                ++changed;
                if( changed <= 3 ) {
                    draw();
                }
                if( changed <= 3 ) {
                    find_own( f );
                }
                if( changed == 3 ) {
                    fprintf( f, "drawn 3 times\n" );
                    fflush( f );
                }
            } else if( changed ) {
                break;
            }
        }
        settle( 3000 );
        own_taken( f );
        lost = 0;
        for( i = 0; i < N; ++i ) {
            if( sel[i] != 0 && !still_ours( i ) ) {
                if( lost < 12 ) fprintf( f, "  lost %04X (number %d): rights %04X\n", sel[i], i, rights( sel[i] ) );
                ++lost;
            }
        }
        fprintf( f, "round %d: program %u, depth %d, seen changed %d times, now %d, %d selectors lost\n",
                 k + 1, (UINT)child, was, changed, depth(), lost );
        fflush( f );
        total += lost;
        valid = valid && changed && depth() == was;
        for( i = 0; i < N; ++i ) {
            if( sel[i] != 0 && still_ours( i ) ) {
                FreeSelector( sel[i] );
            }
        }
    }
    fprintf( f, "%s: %d lost\n", total ? "FAIL" : valid ? "PASS" : "INVALID, the depth did not change and come back", total );
    fclose( f );
    return( total != 0 );
}
