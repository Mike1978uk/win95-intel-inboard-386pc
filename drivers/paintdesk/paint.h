#ifndef PAINT_H
#define PAINT_H
#include <windows.h>

typedef struct {
    char     title[64], sub[96], face[LF_FACESIZE];
    COLORREF top, bottom, line, title_top, title_bottom, title_right, outline, sub_rgb;
    int      strip;         /* rows finished at a time in memory; 0 draws straight on the screen */
} PAINT_SET;

extern PAINT_SET pd_set;

/* Reads every setting; one that is missing keeps its default. ini is a full path. */
void     pd_load( const char *ini );

/* Draws what goes on top of the background, in the window's own coordinates. */
typedef void (*PAINT_OVER)( HDC dc );

/* Paints the background over the DC's clip box, then over. (ox, oy) is the DC's origin on the screen,
 * so a window that does not start at the screen's corner still shows the same picture. over may be
 * NULL; it is called once for each strip, so what it draws reaches the screen with its background. */
void     pd_paint( HDC dc, int ox, int oy, PAINT_OVER over );

/* The palette the last paint used, or NULL above 256 colours. */
HPALETTE pd_palette( void );
void     pd_free( void );
#endif
