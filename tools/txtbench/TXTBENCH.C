/* TXTBENCH.EXE - time drawing through the display driver: text, on-card blits and fills (#41),
 * a bitmap from memory, a full-screen fill and a palette load.
 *
 * On the Mach8 a blit or a fill is one command to the card, while text the driver has not
 * cached crosses the 8-bit bus as pixels. Timing the three side by side, at Large and Small
 * Fonts, shows how much of Windows' drawing time is text and whether the font size matters.
 *
 *   TXTBENCH <label>     appends two lines to C:\TXTBENCH.TXT and exits; the second holds
 *                        the bitmap, long fill and palette tests
 *
 * A label holding "census" also writes C5h to port 80h before and after each test: the
 * IO_CENSUS bed build (86box_auto io.c) then logs its port counts and starts again, so
 * every second block of the log is one test, in the order shown on screen.
 *
 * Build (VC++ 4.2): cl /nologo /O2 /W3 TXTBENCH.C user32.lib gdi32.lib
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <conio.h>

#define W_WIDTH   600
#define W_HEIGHT  400
#define REPS_TEXT 40
#define REPS_BLIT 100
#define REPS_FILL 100
#define REPS_BITMAP 20
#define REPS_LONG   200
#define REPS_PAL    500

#define BMP_W     300
#define BMP_H     200
#define STRIP_H   20                /* the test number, below everything the tests draw */
#define PAL_N     236               /* 256 less the 20 static colours */
#define TESTS     8

static const char line_mixed[] = "The quick brown fox jumps over the lazy dog 0123456789 ABCDEFG";
static const char line_same[]  = "mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm";

static DWORD time_text(HDC dc, const char *s, HFONT font)
{
    DWORD t0;
    int i, y, len = (int) strlen(s);
    TEXTMETRIC tm;
    HFONT old = (HFONT) SelectObject(dc, font);

    if (!GetTextMetrics(dc, &tm) || tm.tmHeight < 1)
        tm.tmHeight = 16;           /* the row loop needs a step */
    GdiFlush();
    t0 = GetTickCount();
    for (i = 0; i < REPS_TEXT; i++) {
        for (y = 0; y + tm.tmHeight <= W_HEIGHT; y += tm.tmHeight)
            ExtTextOut(dc, 0, y, ETO_OPAQUE, NULL, s, len, NULL);
    }
    GdiFlush();
    t0 = GetTickCount() - t0;
    SelectObject(dc, old);
    return t0;
}

static DWORD time_blit(HDC dc)
{
    DWORD t0;
    int i;

    GdiFlush();
    t0 = GetTickCount();
    for (i = 0; i < REPS_BLIT; i++)
        BitBlt(dc, (i & 1) * 300, 200, 300, 200, dc, ((i + 1) & 1) * 300, 0, SRCCOPY);
    GdiFlush();
    return GetTickCount() - t0;
}

static DWORD time_fill(HDC dc)
{
    DWORD t0;
    int i;

    GdiFlush();
    t0 = GetTickCount();
    for (i = 0; i < REPS_FILL; i++)
        PatBlt(dc, 0, 0, W_WIDTH, W_HEIGHT, (i & 1) ? WHITENESS : BLACKNESS);
    GdiFlush();
    return GetTickCount() - t0;
}

static BYTE bmp_bits[BMP_W * BMP_H];
static struct { BITMAPINFOHEADER h; RGBQUAD pal[256]; } bmp;

/* No two neighbours alike, so no driver can send it as fills. */
static void make_bitmap(void)
{
    int x, y, i;

    bmp.h.biSize     = sizeof(bmp.h);
    bmp.h.biWidth    = BMP_W;
    bmp.h.biHeight   = BMP_H;
    bmp.h.biPlanes   = 1;
    bmp.h.biBitCount = 8;
    for (i = 0; i < 256; i++) {
        bmp.pal[i].rgbRed   = (BYTE) i;
        bmp.pal[i].rgbGreen = (BYTE) (i * 3);
        bmp.pal[i].rgbBlue  = (BYTE) (255 - i);
    }
    for (y = 0; y < BMP_H; y++)
        for (x = 0; x < BMP_W; x++)
            bmp_bits[y * BMP_W + x] = (BYTE) (x * 7 + y * 13 + (x * y >> 3));
}

static DWORD time_bitmap(HDC dc)
{
    DWORD t0;
    int i;

    GdiFlush();
    t0 = GetTickCount();
    for (i = 0; i < REPS_BITMAP; i++)
        SetDIBitsToDevice(dc, (i & 1) * BMP_W, 0, BMP_W, BMP_H, 0, 0, 0, BMP_H,
                          bmp_bits, (BITMAPINFO *) &bmp, DIB_RGB_COLORS);
    GdiFlush();
    return GetTickCount() - t0;
}

static DWORD time_long_fill(HDC dc, int w, int h)
{
    DWORD t0;
    int i;
    HBRUSH red  = CreateSolidBrush(RGB(128, 0, 0));
    HBRUSH blue = CreateSolidBrush(RGB(0, 0, 128));
    HBRUSH old  = (HBRUSH) SelectObject(dc, red);

    GdiFlush();
    t0 = GetTickCount();
    for (i = 0; i < REPS_LONG; i++) {
        SelectObject(dc, (i & 1) ? blue : red);
        PatBlt(dc, 0, 0, w, h, PATCOPY);
    }
    GdiFlush();
    t0 = GetTickCount() - t0;
    SelectObject(dc, old);
    DeleteObject(red);
    DeleteObject(blue);
    return t0;
}

/* AnimatePalette goes to the driver's SetPalette with no repaint, so this is the palette
 * load alone. *entries is 0 and nothing is timed on a screen without a palette. */
static DWORD time_palette(HDC dc, int *entries)
{
    static struct { WORD version, n; PALETTEENTRY e[PAL_N]; } lp;
    static PALETTEENTRY set[2][PAL_N];
    HPALETTE pal, old;
    DWORD t0;
    int i, k;

    *entries = 0;
    if (!(GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE))
        return 0;
    for (k = 0; k < 2; k++)
        for (i = 0; i < PAL_N; i++) {
            set[k][i].peRed   = (BYTE) (k ? 255 - i : i);
            set[k][i].peGreen = (BYTE) (i * 5);
            set[k][i].peBlue  = (BYTE) (k ? i : 255 - i);
            set[k][i].peFlags = PC_RESERVED;
        }
    lp.version = 0x300;
    lp.n       = PAL_N;
    memcpy(lp.e, set[0], sizeof(lp.e));
    pal = CreatePalette((LOGPALETTE *) &lp);
    if (!pal)
        return 0;
    old = SelectPalette(dc, pal, FALSE);
    *entries = (int) RealizePalette(dc);

    GdiFlush();
    t0 = GetTickCount();
    for (i = 0; i < REPS_PAL; i++)
        AnimatePalette(pal, 0, PAL_N, set[(i + 1) & 1]);
    GdiFlush();
    t0 = GetTickCount() - t0;

    SelectPalette(dc, old, FALSE);
    DeleteObject(pal);
    RealizePalette(dc);
    return t0;
}

static HWND strip;
static int  census;

static void mark(void)
{
    GdiFlush();
    if (census)
        _outp(0x80, 0xC5);
}

/* The test's number on screen, then the census mark: the label's own drawing stays
 * outside the test's block. */
static void start(int n, const char *name)
{
    char text[64];
    RECT r;
    HDC dc;

    if (strip) {
        dc = GetDC(strip);
        GetClientRect(strip, &r);
        sprintf(text, "TXTBENCH test %d of %d: %s", n, TESTS, name);
        ExtTextOut(dc, 4, 2, ETO_OPAQUE, &r, text, strlen(text), NULL);
        ReleaseDC(strip, dc);
    }
    mark();
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASS wc;
    HWND wnd, full;
    HDC dc, full_dc;
    FILE *f;
    DWORD sys_mixed, sys_same, fix_mixed, blit, fill;
    DWORD bitmap, long_fill = 0, palette = 0;
    int dpi, cx, cy, bpp, pal_entries = 0;

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc   = DefWindowProc;
    wc.hInstance     = inst;
    wc.hbrBackground = (HBRUSH) GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = "TxtBench";
    RegisterClass(&wc);
    wnd = CreateWindow("TxtBench", "TXTBENCH", WS_POPUP | WS_VISIBLE, 0, 0, W_WIDTH, W_HEIGHT,
                       NULL, NULL, inst, NULL);
    UpdateWindow(wnd);
    dc = GetDC(wnd);
    census = strstr(cmd, "census") != NULL;
    make_bitmap();
    strip = CreateWindowEx(WS_EX_TOPMOST, "TxtBench", "", WS_POPUP | WS_VISIBLE, 0,
                           GetSystemMetrics(SM_CYSCREEN) - STRIP_H,
                           GetSystemMetrics(SM_CXSCREEN), STRIP_H, NULL, NULL, inst, NULL);
    if (strip)
        UpdateWindow(strip);

    start(1, "text, system font");
    sys_mixed = time_text(dc, line_mixed, (HFONT) GetStockObject(SYSTEM_FONT));
    mark();
    start(2, "text, all m");
    sys_same  = time_text(dc, line_same, (HFONT) GetStockObject(SYSTEM_FONT));
    mark();
    start(3, "text, fixed font");
    fix_mixed = time_text(dc, line_mixed, (HFONT) GetStockObject(ANSI_FIXED_FONT));
    mark();
    start(4, "blit");
    blit      = time_blit(dc);
    mark();
    start(5, "fill");
    fill      = time_fill(dc);
    mark();
    start(6, "bitmap from memory");
    bitmap    = time_bitmap(dc);
    mark();

    dpi = GetDeviceCaps(dc, LOGPIXELSY);
    cx  = GetDeviceCaps(dc, HORZRES);
    cy  = GetDeviceCaps(dc, VERTRES);
    bpp = GetDeviceCaps(dc, BITSPIXEL) * GetDeviceCaps(dc, PLANES);
    ReleaseDC(wnd, dc);
    DestroyWindow(wnd);

    full = CreateWindow("TxtBench", "TXTBENCH", WS_POPUP | WS_VISIBLE, 0, 0, cx, cy - STRIP_H,
                        NULL, NULL, inst, NULL);
    if (full) {
        SetForegroundWindow(full);
        UpdateWindow(full);
        full_dc = GetDC(full);
        start(7, "long fill");
        long_fill = time_long_fill(full_dc, cx, cy - STRIP_H);
        mark();
        start(8, "palette load");
        palette = time_palette(full_dc, &pal_entries);
        mark();
        ReleaseDC(full, full_dc);
        DestroyWindow(full);
    }
    if (strip)
        DestroyWindow(strip);
    if (pal_entries)
        InvalidateRect(NULL, NULL, TRUE);       /* repaint in the desktop's own palette */

    f = fopen("C:\\TXTBENCH.TXT", "a");
    if (f) {
        fprintf(f, "%s %dx%dx%d dpi=%d text_sys=%lu text_sys_same=%lu text_fixed=%lu blit=%lu fill=%lu ms\n",
                cmd[0] ? cmd : "-", cx, cy, bpp, dpi, sys_mixed, sys_same, fix_mixed, blit, fill);
        fprintf(f, "%s d1 bitmap=%lu longfill=%lu palette=%lu pal_entries=%d ms\n",
                cmd[0] ? cmd : "-", bitmap, long_fill, palette, pal_entries);
        fclose(f);
    }
    return 0;
}
