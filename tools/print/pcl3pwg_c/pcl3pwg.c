#include "pcl3pwg.h"

#include <string.h>

enum { S_IDLE, S_ESC, S_SKIP1, S_GRP, S_NUM, S_BLOB };
enum { D_CTRL, D_EXTOFF, D_EXTCNT, D_LIT, D_RUNV };

#define DELTA(m) ((m) == 3 || (m) == 9)

static uint32_t sadd(uint32_t a, uint32_t b)
{
    uint32_t s = a + b;
    return s < a ? UINT32_MAX : s;
}

/* ---- sizes ---- */

static uint32_t page_w(uint32_t dpi) { return (1050u * dpi + 63u) / 127u; }
static uint32_t page_h(uint32_t dpi) { return (1485u * dpi + 63u) / 127u; }

size_t pcl3pwg_work_size(unsigned out_dpi)
{
    uint32_t w, rb;
    if (out_dpi < 1 || out_dpi > 600)
        return 0;
    w = page_w(out_dpi);
    rb = (w + 7) / 8;
    return (size_t)((2u * w + 7u) & ~7u) + 2u * (((3u * rb) + 7u) & ~7u);
}

int pcl3pwg_init(pcl3pwg *c, void *work, size_t work_len, unsigned out_dpi,
                 pcl3pwg_out_fn out, void *user)
{
    size_t need = pcl3pwg_work_size(out_dpi);
    uint8_t *p = (uint8_t *)work;
    uint32_t w;

    if (!need || !work || work_len < need || ((uintptr_t)work & 7u) || !out)
        return -1;
    memset(c, 0, sizeof *c);
    memset(work, 0, need);
    w = page_w(out_dpi);
    c->outw = w;
    c->outh = page_h(out_dpi);
    c->out_dpi = out_dpi;
    c->rb = (w + 7) / 8;
    c->xmap = (uint16_t *)p;
    p += (2u * w + 7u) & ~7u;
    c->cur = p;
    p += (3u * c->rb + 7u) & ~7u;
    c->prev = p;
    c->out = out;
    c->user = user;
    c->nplanes = 1;
    c->dpi = 300;
    c->seed_reset_on_y = 1;
    return 0;
}

/* ---- output ---- */

static void flush_out(pcl3pwg *c)
{
    if (c->outn && !c->err)
        c->err = c->out(c->user, c->outbuf, c->outn);
    c->outn = 0;
}

static void wr(pcl3pwg *c, const uint8_t *b, uint32_t n)
{
    while (n) {
        uint32_t k = PCL3PWG_OUTBUF - c->outn;
        if (k > n)
            k = n;
        memcpy(c->outbuf + c->outn, b, k);
        c->outn += k;
        b += k;
        n -= k;
        if (c->outn == PCL3PWG_OUTBUF)
            flush_out(c);
    }
}

static void wr1(pcl3pwg *c, uint8_t b) { wr(c, &b, 1); }

/* PWG 5102.4 header, big-endian words at fixed offsets. */
static void write_header(pcl3pwg *c)
{
    struct { uint16_t off; uint32_t v; } f[24];
    unsigned nf = 0, i, o, n = 0;
    uint32_t w = c->outw, h = c->outh;
    uint8_t buf[64];

#define PUT(at, val) do { f[nf].off = (at); f[nf].v = (val); nf++; } while (0)
    PUT(276, c->out_dpi); PUT(280, c->out_dpi);
    PUT(340, 1);
    PUT(352, 595); PUT(356, 842);
    PUT(372, w); PUT(376, h);
    PUT(384, 8); PUT(388, 24); PUT(392, w * 3); PUT(396, 0); PUT(400, 19);
    PUT(420, 3);
    PUT(452, 1);
    PUT(456, 1); PUT(460, 1);
    PUT(464, 0); PUT(468, 0); PUT(472, w); PUT(476, h);
#undef PUT

    wr(c, (const uint8_t *)"RaS2", 4);
    for (o = 0; o < 1796; o++) {
        uint8_t b = 0;
        if (o < 9)
            b = (uint8_t)"PwgRaster"[o];
        else if (o >= 1732 && o < 1748)
            b = (uint8_t)"iso_a4_210x297mm"[o - 1732];
        else
            for (i = 0; i < nf; i++)
                if (o >= f[i].off && o < (unsigned)f[i].off + 4u)
                    b = (uint8_t)(f[i].v >> (8 * (3 - (o - f[i].off))));
        buf[n++] = b;
        if (n == sizeof buf) {
            wr(c, buf, n);
            n = 0;
        }
    }
    wr(c, buf, n);
}

static unsigned code_at(const uint8_t *r, uint32_t rb, uint32_t x)
{
    unsigned s = 7u - (x & 7u), i = x >> 3;
    return ((r[i] >> s) & 1u) | (((r[rb + i] >> s) & 1u) << 1) |
           (((r[2 * rb + i] >> s) & 1u) << 2);
}

/* Same-colour run starting at x, whole row width w. */
static uint32_t run_len(const uint8_t *r, uint32_t rb, uint32_t w, uint32_t x,
                        unsigned code)
{
    uint32_t n = x;
    while (n < w) {
        if (!(n & 7u) && n + 8 <= w && (code == 0 || code == 7)) {
            uint8_t v = code ? 0xFF : 0x00;
            uint32_t i = n >> 3;
            if (r[i] == v && r[rb + i] == v && r[2 * rb + i] == v) {
                n += 8;
                continue;
            }
        }
        if (code_at(r, rb, n) != code)
            break;
        n++;
    }
    return n - x;
}

static void px_bytes(unsigned code, uint8_t *o)
{
    o[0] = (code & 1u) ? 0 : 255;
    o[1] = (code & 2u) ? 0 : 255;
    o[2] = (code & 4u) ? 0 : 255;
}

static void flush_lit(pcl3pwg *c, uint8_t *lit, unsigned *n)
{
    if (*n) {
        wr1(c, (uint8_t)((257u - *n / 3u) & 0xFFu));
        wr(c, lit, *n);
        *n = 0;
    }
}

/* PackBits-style line: runs capped at 128, literals at 128, no merging
 * of a run remainder into literals. */
static void enc_line(pcl3pwg *c, const uint8_t *r)
{
    uint8_t lit[128 * 3], px[3];
    unsigned nlit = 0;
    uint32_t x = 0;

    while (x < c->outw) {
        unsigned code = code_at(r, c->rb, x);
        uint32_t n = run_len(r, c->rb, c->outw, x, code);
        px_bytes(code, px);
        x += n;
        if (n == 1) {
            memcpy(lit + nlit, px, 3);
            nlit += 3;
            if (nlit == sizeof lit)
                flush_lit(c, lit, &nlit);
            continue;
        }
        flush_lit(c, lit, &nlit);
        while (n) {
            uint32_t k = n > 128 ? 128 : n;
            wr1(c, (uint8_t)(k - 1));
            wr(c, px, 3);
            n -= k;
        }
    }
    flush_lit(c, lit, &nlit);
}

static void flush_group(pcl3pwg *c)
{
    if (!c->hdr_done) {
        c->hdr_done = 1;
        write_header(c);
    }
    wr1(c, (uint8_t)(c->rep - 1));
    enc_line(c, c->prev);
}

/* Emit n copies of the row in cur; adjacent identical rows share one
 * repeat count of up to 256, as the reference does. */
static void emit_rows(pcl3pwg *c, uint32_t n)
{
    uint32_t sz = 3u * c->rb;
    if (!n)
        return;
    if (!c->have_prev || c->rep >= 256 || memcmp(c->cur, c->prev, sz)) {
        if (c->have_prev)
            flush_group(c);
        memcpy(c->prev, c->cur, sz);
        c->have_prev = 1;
        c->rep = 0;
    }
    while (n) {
        uint32_t k;
        if (c->rep == 256) {
            flush_group(c);
            c->rep = 0;
        }
        k = 256 - c->rep;
        if (k > n)
            k = n;
        c->rep += k;
        n -= k;
    }
}

/* ---- geometry ---- */

static void y_step(pcl3pwg *c)
{
    c->oy++;
    c->ycur = (int32_t)c->yacc;
    c->yacc += c->ya;
}

/* Pillow's NEAREST resize accumulates a floating-point step from half a
 * pixel; exact integer rounding picks other source rows on ties. */
static void lock_geometry(pcl3pwg *c)
{
    uint32_t x;
    double a, xx;
    if (c->geo)
        return;
    c->geo = 1;
    if (c->dpi < 1 || c->dpi > 1200)
        c->dpi = 300;
    c->pw = page_w((uint32_t)c->dpi);
    c->ph = page_h((uint32_t)c->dpi);
    a = (double)c->pw / (double)c->outw;
    xx = a * 0.5;
    for (x = 0; x < c->outw; x++) {
        c->xmap[x] = (uint16_t)(int32_t)xx;
        xx += a;
    }
    c->ya = (double)c->ph / (double)c->outh;
    c->yacc = c->ya * 0.5;
    c->oy = (uint32_t)-1;
    y_step(c);
}

static int32_t x_offset(const pcl3pwg *c)
{
    int64_t num = c->x0m < 0 ? -c->x0m : c->x0m;
    int64_t den = 720000, q, r;
    num *= c->dpi;
    q = num / den;
    r = num % den;
    if (2 * r > den || (2 * r == den && (q & 1)))
        q++;
    if (q > 0x3FFFFFFF)
        q = 0x3FFFFFFF;
    return c->x0m < 0 ? (int32_t)-q : (int32_t)q;
}

static void render_row(pcl3pwg *c)
{
    uint32_t sz = 3u * c->rb, ox;
    int32_t xo = x_offset(c), nvis;
    int mono = c->nplanes == 1;
    const uint8_t *p0 = c->planes[0], *p1 = c->planes[1], *p2 = c->planes[2];
    uint8_t *d0 = c->cur, *d1 = c->cur + c->rb, *d2 = c->cur + 2u * c->rb;

    memset(c->cur, 0, sz);
    nvis = (int32_t)c->pw - xo;
    if (nvis > PCL3PWG_MAXW * 8)
        nvis = PCL3PWG_MAXW * 8;
    for (ox = 0; ox < c->outw; ox++) {
        int32_t i = (int32_t)c->xmap[ox] - xo;
        uint8_t m, code = 0;
        uint32_t b;
        if (i < 0 || i >= nvis)
            continue;
        b = (uint32_t)i >> 3;
        m = (uint8_t)(0x80u >> (i & 7));
        if (mono) {
            if (p0[b] & m)
                code = 7;
        } else {
            code = (uint8_t)(((p0[b] & m) ? 1 : 0) | ((p1[b] & m) ? 2 : 0) |
                             ((p2[b] & m) ? 4 : 0));
        }
        if (code) {
            uint8_t om = (uint8_t)(0x80u >> (ox & 7));
            uint32_t ob = ox >> 3;
            if (code & 1) d0[ob] |= om;
            if (code & 2) d1[ob] |= om;
            if (code & 4) d2[ob] |= om;
        }
    }
}

/* Rows come in increasing y. Output rows whose source row never arrived are
 * white; a source row that is already passed draws nothing. */
static void source_row(pcl3pwg *c, int32_t y)
{
    uint32_t n = 0;
    lock_geometry(c);
    while (c->oy < c->outh && c->ycur < y) {
        n++;
        y_step(c);
    }
    if (n) {
        memset(c->cur, 0, 3u * c->rb);
        emit_rows(c, n);
    }
    n = 0;
    while (c->oy < c->outh && c->ycur == y) {
        n++;
        y_step(c);
    }
    if (n) {
        render_row(c);
        emit_rows(c, n);
    }
}

/* ---- row decoder ---- */

static void put_b(pcl3pwg *c, uint8_t b)
{
    if (c->dpos < PCL3PWG_MAXW)
        c->seed[c->dpos] = b;
    c->dpos = sadd(c->dpos, 1);
}

static void fill_b(pcl3pwg *c, uint8_t b, uint32_t n)
{
    uint32_t end = sadd(c->dpos, n), i;
    for (i = c->dpos; i < end && i < PCL3PWG_MAXW; i++)
        c->seed[i] = b;
    c->dpos = end;
}

static void dec_byte(pcl3pwg *c, uint8_t b)
{
    switch (c->mode) {
    case 0:
        put_b(c, b);
        break;
    case 1:
        if (c->dstate == D_CTRL) {
            c->dcnt = (uint32_t)b + 1;
            c->dstate = D_RUNV;
        } else {
            fill_b(c, b, c->dcnt);
            c->dstate = D_CTRL;
        }
        break;
    case 2:
        switch (c->dstate) {
        case D_CTRL:
            if (b < 128) {
                c->dcnt = (uint32_t)b + 1;
                c->dstate = D_LIT;
            } else if (b > 128) {
                c->dcnt = 257u - b;
                c->dstate = D_RUNV;
            }
            break;
        case D_LIT:
            put_b(c, b);
            if (--c->dcnt == 0)
                c->dstate = D_CTRL;
            break;
        default:
            fill_b(c, b, c->dcnt);
            c->dstate = D_CTRL;
            break;
        }
        break;
    case 3:
        switch (c->dstate) {
        case D_CTRL:
            c->dcnt = (uint32_t)(b >> 5) + 1;
            if ((b & 31) == 31) {
                c->doff = 31;
                c->dstate = D_EXTOFF;
            } else {
                c->dpos = sadd(c->dpos, b & 31u);
                c->dstate = D_LIT;
            }
            break;
        case D_EXTOFF:
            c->doff = sadd(c->doff, b);
            if (b != 255) {
                c->dpos = sadd(c->dpos, c->doff);
                c->dstate = D_LIT;
            }
            break;
        default:
            put_b(c, b);
            if (--c->dcnt == 0)
                c->dstate = D_CTRL;
            break;
        }
        break;
    case 9: {
        /* Offset field is 2 bits (runs) or 4 bits (literals), count 5 or 3;
         * the all-ones value means extension bytes follow. */
        uint32_t omax, cmax;
        switch (c->dstate) {
        case D_CTRL:
            c->drun = (b & 0x80) != 0;
            if (c->drun) {
                c->doff = (b >> 5) & 3u;
                c->dcnt = b & 31u;
            } else {
                c->doff = (b >> 3) & 15u;
                c->dcnt = b & 7u;
            }
            omax = c->drun ? 3u : 15u;
            cmax = c->drun ? 31u : 7u;
            if (c->doff == omax)
                c->dstate = D_EXTOFF;
            else if (c->dcnt == cmax)
                c->dstate = D_EXTCNT;
            else
                goto hdr_done;
            break;
        case D_EXTOFF:
            c->doff = sadd(c->doff, b);
            if (b != 255) {
                cmax = c->drun ? 31u : 7u;
                if (c->dcnt == cmax)
                    c->dstate = D_EXTCNT;
                else
                    goto hdr_done;
            }
            break;
        case D_EXTCNT:
            c->dcnt = sadd(c->dcnt, b);
            if (b != 255)
                goto hdr_done;
            break;
        case D_LIT:
            put_b(c, b);
            if (--c->dcnt == 0)
                c->dstate = D_CTRL;
            break;
        default:
            fill_b(c, b, c->dcnt);
            c->dstate = D_CTRL;
            break;
        }
        break;
    hdr_done:
        c->dcnt = sadd(c->dcnt, c->drun ? 2u : 1u);
        c->dpos = sadd(c->dpos, c->doff);
        c->dstate = c->drun ? D_RUNV : D_LIT;
        break;
    }
    default:
        break;
    }
}

static void plane_begin(pcl3pwg *c)
{
    if (!DELTA(c->mode))
        memset(c->seed, 0, sizeof c->seed);
    c->dstate = D_CTRL;
    c->dpos = c->dcnt = c->doff = 0;
}

static void plane_end(pcl3pwg *c, int is_w)
{
    if (c->np < 3)
        memcpy(c->planes[c->np], c->seed, PCL3PWG_MAXW);
    if (c->np < 255)
        c->np++;
    if (is_w) {
        source_row(c, c->y);
        if (c->y < INT32_MAX)
            c->y++;
        c->np = 0;
        memset(c->planes, 0, sizeof c->planes);
    }
}

/* ---- command parser ---- */

static void parse_num(const pcl3pwg *c, int32_t *ival, int64_t *milli)
{
    unsigned i = 0, k = 0;
    int neg = 0;
    int64_t ip = 0, fm = 0;

    if (i < c->numlen && (c->numbuf[i] == '+' || c->numbuf[i] == '-'))
        neg = c->numbuf[i++] == '-';
    for (; i < c->numlen && c->numbuf[i] >= '0' && c->numbuf[i] <= '9'; i++)
        if (ip < 1000000000000LL)
            ip = ip * 10 + (c->numbuf[i] - '0');
    if (i < c->numlen && c->numbuf[i] == '.') {
        for (i++; i < c->numlen && c->numbuf[i] >= '0' && c->numbuf[i] <= '9'; i++)
            if (k < 3) {
                fm = fm * 10 + (c->numbuf[i] - '0');
                k++;
            }
        for (; k < 3; k++)
            fm *= 10;
    }
    *milli = ip * 1000 + fm;
    if (neg)
        *milli = -*milli;
    if (ip > INT32_MAX)
        ip = INT32_MAX;
    *ival = neg ? -(int32_t)ip : (int32_t)ip;
}

static int is_lower(uint8_t ch)
{
    /* Python str.islower on a Latin-1 character */
    return (ch >= 'a' && ch <= 'z') || ch == 0xAA || ch == 0xB5 || ch == 0xBA ||
           (ch >= 0xDF && ch != 0xF7);
}

static void blob_end(pcl3pwg *c)
{
    if (c->blob_plane)
        plane_end(c, c->blob_w);
    c->st = c->blob_lower ? S_NUM : S_IDLE;
    c->numlen = 0;
}

static void run_cmd(pcl3pwg *c, uint8_t ch)
{
    int32_t v;
    int64_t m;
    uint8_t U = (ch >= 'a' && ch <= 'z') ? (uint8_t)(ch - 32) : ch;
    uint8_t pc = c->pc, g = c->grp;
    int blobkey = (pc == '*' && (g == 'b' || g == 'o' || g == 'v')) ||
                  (pc == '(' && g == 's') || (pc == ')' && g == 's') ||
                  (pc == '&' && g == 'p');

    parse_num(c, &v, &m);
    c->numlen = 0;
    if ((U == 'W' || U == 'V') && blobkey) {
        c->blob_plane = (pc == '*' && g == 'b');
        c->blob_w = U == 'W';
        c->blob_lower = is_lower(ch);
        c->blob_left = v > 0 ? (uint32_t)v : 0;
        if (c->blob_plane)
            plane_begin(c);
        if (c->blob_left == 0)
            blob_end(c);
        else
            c->st = S_BLOB;
        return;
    }
    if (pc == '*' && g == 'b' && U == 'M') {
        c->mode = v;
    } else if (pc == '*' && g == 'b' && U == 'Y') {
        int64_t y = (int64_t)c->y + v;
        c->y = y > INT32_MAX ? INT32_MAX : y < INT32_MIN ? INT32_MIN : (int32_t)y;
        if (c->seed_reset_on_y)
            memset(c->seed, 0, sizeof c->seed);
    } else if (pc == '*' && g == 'r' && U == 'U') {
        c->nplanes = v < 0 ? -v : v;
        memset(c->seed, 0, sizeof c->seed);
    } else if (pc == '*' && g == 'r' && U == 'A') {
        memset(c->seed, 0, sizeof c->seed);
    } else if (pc == '*' && g == 't' && U == 'R') {
        c->dpi = v;
    } else if (pc == '&' && g == 'a' && U == 'H') {
        c->x0m = m;
    }
    c->st = is_lower(ch) ? S_NUM : S_IDLE;
}

int pcl3pwg_feed(pcl3pwg *c, const uint8_t *buf, size_t len)
{
    size_t i = 0;
    while (i < len && !c->err) {
        uint8_t b = buf[i];
        switch (c->st) {
        case S_IDLE:
            if (b == 0x1B)
                c->st = S_ESC;
            i++;
            break;
        case S_ESC:
            if (b == '*' || b == '&' || b == '(' || b == ')') {
                c->pc = b;
                c->st = S_GRP;
            } else {
                /* ESC ? <byte> carries a parameter byte; others stand alone */
                c->st = b == '?' ? S_SKIP1 : S_IDLE;
            }
            i++;
            break;
        case S_SKIP1:
            c->st = S_IDLE;
            i++;
            break;
        case S_GRP:
            c->grp = b;
            c->numlen = 0;
            c->st = S_NUM;
            i++;
            break;
        case S_NUM:
            i++;
            if (b == 0x1B) {
                /* A combined command may end at the next ESC instead of an uppercase
                 * letter (the 500C driver chains text rows as *b#w...#w) */
                c->st = S_ESC;
            } else if (b == '+' || b == '-' || b == '.' || (b >= '0' && b <= '9')) {
                if (c->numlen < sizeof c->numbuf)
                    c->numbuf[c->numlen++] = (char)b;
            } else {
                run_cmd(c, b);
            }
            break;
        default: { /* S_BLOB */
            size_t k = len - i;
            if (k > c->blob_left)
                k = c->blob_left;
            if (c->blob_plane) {
                size_t j;
                for (j = 0; j < k; j++)
                    dec_byte(c, buf[i + j]);
            }
            i += k;
            c->blob_left -= (uint32_t)k;
            if (c->blob_left == 0)
                blob_end(c);
            break;
        }
        }
    }
    return c->err;
}

int pcl3pwg_finish(pcl3pwg *c)
{
    if (c->st == S_BLOB)
        blob_end(c);
    lock_geometry(c);
    if (c->oy < c->outh) {
        memset(c->cur, 0, 3u * c->rb);
        emit_rows(c, c->outh - c->oy);
        c->oy = c->outh;
    }
    if (c->have_prev)
        flush_group(c);
    else if (!c->hdr_done) {
        c->hdr_done = 1;
        write_header(c);
    }
    c->have_prev = 0;
    flush_out(c);
    return c->err;
}
