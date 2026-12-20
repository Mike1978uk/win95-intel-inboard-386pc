/* SHOT: save the screen as a 24-bit BMP, for machines where the remote agent's own screenshot
 * fails: its helper is killed after 7.5 s, and a full 800x600x16 read-back through the Mach8
 * driver takes longer (16 s on the 5160). Uses only GDI: BitBlt from the screen DC
 * into a DIB section, so the picture is what the display driver reads back.
 *
 *   SHOT [fg] [file]         default C:\SHOT.BMP; fg = only the foreground window (a dialog),
 *                            far quicker than the whole screen at 16 bpp
 *   SHOT [fg] time           no file: the exit code is the read-back's milliseconds (a 1.4 MB
 *                            write to the 5160's disk takes several seconds by itself)
 *
 * No C runtime: retail Win95 has no MSVCRT.DLL. Imports KERNEL32, USER32 and GDI32 only.
 * Build (MSYS2 mingw32):
 *   gcc -Os -march=i386 -mno-sse -ffreestanding -fno-builtin -fno-stack-protector -nostdlib \
 *       -o SHOT.EXE shot.c -Wl,--entry=_entry,--subsystem,windows:4.0 -lkernel32 -luser32 -lgdi32 -lgcc
 * -march=i386: the 486BL3 has no CMOV. */
#include <windows.h>

/* No C runtime, so no memset for the compiler to call. */
static void zero( void *p, DWORD n )
{
    volatile BYTE *b = (volatile BYTE *)p;

    while( n-- ) *b++ = 0;
}

void entry( void )
{
    const char          *c = GetCommandLineA();
    const char          *name = "C:\\SHOT.BMP";
    int                 x = 0;
    int                 y = 0;
    int                 w = GetSystemMetrics( SM_CXSCREEN );
    int                 h = GetSystemMetrics( SM_CYSCREEN );
    DWORD               row;
    RECT                rc;
    BITMAPINFO          bi;
    BITMAPFILEHEADER    fh;
    HDC                 scr;
    HDC                 mem;
    HBITMAP             bmp;
    void                *bits;
    HANDLE              f;
    DWORD               n;
    UINT                code = 1;
    DWORD               t0;

    /* The argument, if any, follows the program name (quoted or not). */
    if( *c == '"' ) {
        for( ++c; *c && *c != '"'; ++c );
        if( *c ) ++c;
    } else {
        for( ; *c && *c != ' '; ++c );
    }
    for( ; *c == ' '; ++c );
    if( c[0] == 'f' && c[1] == 'g' && (c[2] == ' ' || c[2] == '\0') ) {
        for( c += 2; *c == ' '; ++c );
        if( GetForegroundWindow() != NULL && GetWindowRect( GetForegroundWindow(), &rc ) ) {
            x = rc.left < 0 ? 0 : rc.left;
            y = rc.top < 0 ? 0 : rc.top;
            w = (rc.right < w ? rc.right : w) - x;
            h = (rc.bottom < h ? rc.bottom : h) - y;
        }
    }
    if( *c ) {
        name = c;
    }
    row = ((DWORD)w * 3 + 3) & ~3UL;
    zero( &bi, sizeof( bi ) );
    bi.bmiHeader.biSize = sizeof( bi.bmiHeader );
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 24;
    bi.bmiHeader.biCompression = BI_RGB;
    scr = GetDC( NULL );
    mem = CreateCompatibleDC( scr );
    bmp = CreateDIBSection( scr, &bi, DIB_RGB_COLORS, &bits, NULL, 0 );
    if( mem != NULL && bmp != NULL ) {
        SelectObject( mem, bmp );
        t0 = GetTickCount();
        BitBlt( mem, 0, 0, w, h, scr, x, y, SRCCOPY );
        GdiFlush();
        if( lstrcmpA( name, "time" ) == 0 ) {
            DeleteObject( bmp );
            DeleteDC( mem );
            ReleaseDC( NULL, scr );
            ExitProcess( GetTickCount() - t0 );
        }
        zero( &fh, sizeof( fh ) );
        fh.bfType = 0x4D42;
        fh.bfOffBits = sizeof( fh ) + sizeof( bi.bmiHeader );
        fh.bfSize = fh.bfOffBits + row * (DWORD)h;
        f = CreateFileA( name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
        if( f != INVALID_HANDLE_VALUE ) {
            WriteFile( f, &fh, sizeof( fh ), &n, NULL );
            WriteFile( f, &bi.bmiHeader, sizeof( bi.bmiHeader ), &n, NULL );
            WriteFile( f, bits, row * (DWORD)h, &n, NULL );
            CloseHandle( f );
            code = 0;
        }
    }
    if( bmp != NULL ) DeleteObject( bmp );
    if( mem != NULL ) DeleteDC( mem );
    ReleaseDC( NULL, scr );
    ExitProcess( code );
}
