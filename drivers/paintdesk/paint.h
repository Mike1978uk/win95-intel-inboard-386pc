#ifndef PAINT_H
#define PAINT_H
#include <windows.h>

enum { PAT_LATTICE, PAT_PLAIN, PAT_CLOUDS, PAT_CUBES, PAT_BRICKS, PAT_TILES, PAT_WEAVE, PAT_DIAMONDS, PAT_WAVES, PAT_STRIPES,
       PAT_DOTS, PAT_PENROSE, PAT_JULIA, PAT_TRIANGLES, PATTERNS };
enum { TEXT_NONE, TEXT_SMALL, TEXT_LARGE };

typedef struct {
    int      pattern, scale, text;      /* scale: 0 small, 1 medium, 2 large */
    char     title[64], sub[96], face[LF_FACESIZE];
    COLORREF top, bottom, line, title_top, title_bottom, title_right, outline, sub_rgb;
} PAINT_SET;

typedef struct {
    int      w, h, bits;                /* bits: 8, or 4 for a 16-colour screen */
    int      colours, row;              /* row: bytes from one line to the next, top line first */
    RGBQUAD  rgb[256];
    BYTE    *pix;
    HBITMAP  bmp;
} PICTURE;

/* The part of the screen the picture has to cover: without text it repeats sideways, so a narrow
 * piece of the screen's height is enough. */
void pd_size( const PAINT_SET *s, int scr_w, int scr_h, int *w, int *h );

/* Draws a w by h piece of a screen scr_w by scr_h. FALSE: no memory. */
BOOL pd_draw( const PAINT_SET *s, int w, int h, int scr_w, int scr_h, int bits, PICTURE *p );
void pd_free( PICTURE *p );
#endif
