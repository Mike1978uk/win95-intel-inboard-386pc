/* Streaming PCL3 (HP DeskJet 500C, compression modes 0-3 and 9) to PWG raster.
 * Port of tools/print/pcl3_to_pwg.py, which stays the reference. No heap, no
 * stdio, no OS calls: the caller supplies the work buffer. */
#ifndef PCL3PWG_H
#define PCL3PWG_H

#include <stddef.h>
#include <stdint.h>

/* Bytes per plane row the printer model holds; A4 at 300 dpi needs 310. */
#define PCL3PWG_MAXW   512
#define PCL3PWG_OUTBUF 512

/* Return non-zero to abort; feed/finish then return that error. */
typedef int (*pcl3pwg_out_fn)(void *user, const uint8_t *buf, size_t len);

typedef struct pcl3pwg {
    pcl3pwg_out_fn out;
    void *user;
    int err;

    /* In the work buffer */
    uint16_t *xmap;
    uint8_t *cur, *prev;
    uint32_t rb;

    /* Output page, fixed by out_dpi */
    uint32_t outw, outh, out_dpi;
    uint32_t oy;

    /* Job state */
    int32_t mode, nplanes, dpi, y;
    int64_t x0m;               /* decipoints * 1000 */
    uint8_t seed_reset_on_y;

    /* Parser */
    uint8_t st, pc, grp;
    uint8_t numlen;
    char numbuf[24];
    uint8_t blob_plane, blob_w, blob_lower;
    uint32_t blob_left;

    /* Row decoder */
    uint8_t dstate, drun, dval;
    uint32_t dpos, dcnt, doff;

    /* Current source row */
    uint8_t np;
    uint8_t geo;
    uint32_t pw, ph;
    double ya, yacc;
    int32_t ycur;

    /* PWG writer */
    uint8_t have_prev, hdr_done;
    uint32_t rep;
    uint32_t outn;

    uint8_t seed[PCL3PWG_MAXW];
    uint8_t planes[3][PCL3PWG_MAXW];
    uint8_t outbuf[PCL3PWG_OUTBUF];
} pcl3pwg;

/* Work buffer bytes needed for an output page at out_dpi (1..600). 0 if invalid. */
size_t pcl3pwg_work_size(unsigned out_dpi);

/* work must be 8-byte aligned. Returns 0, or -1 on bad arguments. */
int pcl3pwg_init(pcl3pwg *c, void *work, size_t work_len, unsigned out_dpi,
                 pcl3pwg_out_fn out, void *user);

int pcl3pwg_feed(pcl3pwg *c, const uint8_t *buf, size_t len);

/* Flushes the rest of the page as white rows. */
int pcl3pwg_finish(pcl3pwg *c);

#endif
