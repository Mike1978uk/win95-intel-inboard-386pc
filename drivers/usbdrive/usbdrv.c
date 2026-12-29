/* USBDRV: the cards in a USB reader on the BlueSCSI, as Windows 95 drives.
 *
 * The BlueSCSI reads the card and finds the files; this driver passes on what Windows asks and
 * keeps nothing about the card but its name and size. Files cross the bus only when they are read or written.
 * The commands are described in the firmware's usb_storage.cpp and go through
 * DAYNAIOS. All memory but this file's own is held only while a card has a letter.
 *
 * It registers with IFSMgr as a network file system, the only kind that needs no disk
 * underneath. The request structures follow Microsoft's Windows 95 DDK (IFS.H); how to
 * use them was learnt from MiSTerFS (MIT) and NP2kai's hostdrv9x (modified BSD).
 */

#include "usbdrv.h"

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned long      u32;
typedef unsigned long long u64;

/* INT 20h and a service number; bit 15 makes it a jump, so the caller's arguments
 * and return address are used as they are. */
#define STR2(x) #x
#define STR(x)  STR2(x)
#define SERVICE(type, name, number, args) \
    asm(".text\n_" #name ":\n\tint $0x20\n\t.long " STR(number) " + 0x8000\n"); \
    type name args

SERVICE(u32, IFSMgr_RegisterNet, 0x400002, (void *connect, u32 version, u32 net));
SERVICE(u32, IFSMgr_Get_DOSTime, 0x400007, (void));
SERVICE(u32, IFSMgr_UseAdd, 0x40002A, (void *ir, u32 provider, void *info));
SERVICE(u32, IFSMgr_UseDel, 0x40002B, (void *ir, u32 provider, void *info));
SERVICE(u64, IFSMgr_DosToWin32Time, 0x400039, (u32 dostime));
SERVICE(u32, IFSMgr_MetaMatch, 0x40003D, (const u16 *pattern, const u16 *name, u32 how));

#define NET_ID          0x00550000      /* no other driver here uses it */
#define IFSMGR_VERSION  0x22

enum {
    E_FUNCTION = 1, E_FILE = 2, E_PATH = 3, E_ACCESS = 5, E_HANDLE = 6, E_MEMORY = 8, E_MORE = 18,
    E_NOT_READY = 21, E_SEEK = 25, E_SHARE = 32, E_NOT_SUPPORTED = 50, E_NETPATH = 53, E_DEVTYPE = 66, E_EXISTS = 80,
    E_PARAMETER = 87, E_FULL = 112,
    E_AGAIN = 0xF0          /* the BlueSCSI has done part of it and wants the same request again */
};

#define A_READONLY  0x01
#define A_LABEL     0x08
#define A_DIR       0x10
#define A_ARCHIVE   0x20

#define WILDCARDS   0x80000000          /* in ioreq.length */
#define KEEP_CASE   0x10000000          /* aux2 is the last name of the path as it was typed */

struct ioreq {
    u32 length;             /* 00 also attributes */
    u8  flags, user;        /* 04 */
    u16 sfn;                /* 06 */
    u32 pid;                /* 08 */
    u16 *path;              /* 0C */
    void *aux1;             /* 10 function table or second path */
    void *data;             /* 14 */
    u16 options, error;     /* 18 */
    u32 rh, fh;             /* 1C */
    u32 pos;                /* 24 also size */
    u32 aux2;               /* 28 DOS time, free clusters, a name */
    u32 aux3, pev;          /* 2C */
    u32 fsd[16];            /* 34 */
};
_Static_assert(__builtin_offsetof(struct ioreq, fsd) == 0x34, "ioreq layout");

typedef int handler(struct ioreq *);

struct misc    { u16 version; u8 revision, count; handler *fn[8]; };
struct handles { handler *read, *write; const struct misc *misc; };
struct volume  { u16 version; u8 revision, count; handler *fn[15]; };

#pragma pack(push, 1)
struct use_info {
    char local[9]; u8 pad;
    const char *remote, *password;
    u16 status, type, refcount, usecount, res_type, flags;
    u8  rest[0x34 - 0x1E];
};
struct netuse { void *data; u32 force, flags, reserved; };
struct find_data {
    u32 attr; u64 created, accessed, written; u32 size_high, size_low, reserved[2];
    u16 name[260], alias[14];
};
struct file_info {
    u32 attr; u64 created, accessed, written; u32 serial, size_high, size_low, links, index_high, index_low;
};
struct search {
    u8 drive, pattern[11], include; u16 next, id, spare, ifsmgr;
    u8 attr; u16 time, date; u32 bytes; char name[13];
};
struct dioc { u32 internal1, vm, internal2, code; void *in; u32 in_len; void *out; u32 out_len, *returned; };
#pragma pack(pop)
_Static_assert(sizeof(struct search) == 43, "DOS search block");

/* ---- services with register arguments (USBDRV.ASM) ------------------------ */

void *heap_get(u32 bytes);              /* locked, zeroed */
void  heap_free(void *);
u32   sem_create(u32 tokens);
void  sem_wait(u32 sem);
void  sem_signal(u32 sem);
void  hold_thread(void);                /* it cannot be ended until free_thread */
void  free_thread(void);
u32   ticks(void);                      /* 1193 a millisecond */
u32   ios_api(void);                    /* DAYNAIOS's table, or 0 */
const u8 *ios_next(u32 api, const u8 *dcb);
int   is_blue(const u8 *dcb);           /* its INQUIRY vendor is "Dayna" */
u32   ios_open(u32 api, const u8 *dcb);
void  ios_close(u32 api, const u8 *dcb);
u32   ios_submit(u32 api, void *req);

struct dnreq {
    const u8 *dcb; u8 cdblen, dir; u16 ior; u32 len, timeout; u8 cdb[16];
    void *buffer; void (*callback)(struct dnreq *); u32 user; u8 srb, scsi; u16 pad; u32 xfer, own;
};
_Static_assert(sizeof(struct dnreq) == 56, "DNREQ");

/* ---- small things --------------------------------------------------------- */

void *memcpy(void *to, const void *from, unsigned n)
{
    void *d = to;
    asm volatile("rep movsl; movl %3, %%ecx; andl $3, %%ecx; rep movsb"
                 : "+D"(d), "+S"(from), "+&c"((unsigned){ n >> 2 }) : "r"(n) : "memory");
    return to;
}

void *memset(void *to, int value, unsigned n)
{
    void *d = to;
    asm volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(value) : "memory");
    return to;
}

void ud_init(void);

static u32 upper(u32 c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

#ifdef TRACE        /* the last requests, for UDTEST trace */
static struct ud_trace trace[UD_TRACE] = { { 0 } };
static u32 traced = 0, blue_ticks = 0, blue_calls = 0, trace_blue = 0, trace_calls = 0;
static char trace_name[28] = { 0 };
static void note(const struct ioreq *ir, u32 error, u32 from)
{
    struct ud_trace *t = &trace[traced++ % UD_TRACE];
    u32 i;

    t->from = from;
    t->error = error;
    t->ended = ticks();
    t->blue = blue_ticks - trace_blue;
    t->calls = blue_calls - trace_calls;
    trace_blue = blue_ticks;
    trace_calls = blue_calls;
    t->flags = (u32)ir->flags | (u32)ir->options << 16;
    t->length = ir->length;
    for (i = 0; i < sizeof t->name; i++) t->name[i] = trace_name[i];
    trace_name[0] = 0;
}
__attribute__((noinline))
#endif
static int done(struct ioreq *ir, u32 error)
{
#ifdef TRACE
    note(ir, error, (u32)ud_init - (u32)__builtin_return_address(0));
#endif
    ir->error = (u16)error;
    return (int)error;
}

static void widen(u16 *to, const char *from)
{
    while ((*to++ = (u8)*from++)) ;
}

/* ---- the BlueSCSI ---------------------------------------------------------- */

#define ASK_PATH    260
#define ANSWER      2048
#define PIECE       16384               /* the most DAYNAIOS moves at once */
#define PIECE_SMALL 4096                /* a page: what Windows reads of a program at a time */

enum { HF_STAT = 1, HF_OPEN, HF_CLOSE, HF_SEEK, HF_LIST, HF_NAMES,
       HF_WHY, HF_SIZE, HF_DELETE, HF_MKDIR, HF_RMDIR, HF_RENAME, HF_ATTR, HF_TIME, HF_COMMIT };

struct slot { u8 state, flags; u16 cards; u8 fat, pad[3]; char name[12]; u32 cluster, clusters, free; };
_Static_assert(sizeof(struct slot) == 32, "slot");

struct entry { u16 len; u8 attr, name_len; u32 size, size_high; u16 time, date; u32 next; char alias[13], name[1]; };
struct answer { u16 error, bytes; u8 handle, last; u16 count; struct entry first; };
_Static_assert(__builtin_offsetof(struct entry, name) == 33, "entry");

/* Held while a card has a letter */
struct work {
    struct { u8 what, slot, handle, attr; u32 arg; char path[2 * ASK_PATH + 8]; } ask;    /* two paths for a rename */
    union { u8 bytes[ANSWER]; struct answer a; } got;
    u32 got_id;                         /* the search whose folder is in `got`, or 0 */
    u32 got_from;
    u16 wide[260];
    const struct file *piece_of;        /* whose bytes are in `piece` */
    u32 piece_at, piece_len;
    u8  piece[PIECE];
};
static struct work *w = 0;

static u32 api = 0, gate = 0, finished = 0, id_last = 0;
static const u8 *dcb = 0;
static struct dnreq req = { 0 };
static struct slot slots[UD_SLOTS] = { { 0 } };

#ifdef FAKE
static u32  open_blue(void)  { return 0; }
static void close_blue(void) { }
#else
static u32  open_blue(void)  { return ios_open(api, dcb); }
static void close_blue(void) { ios_close(api, dcb); }
#endif

#ifdef FAKE
#include "fake.c"
#else
static void command_done(struct dnreq *r) { (void)r; sem_signal(finished); }

/* One command, waited for. All of these run behind `gate`. */
static u32 command(u8 what, u8 arg, u8 dir, void *buffer, u32 len)
{
    memset(&req, 0, sizeof req);
    req.dcb = dcb;
    req.cdblen = 6;
    req.dir = dir;
    req.len = len;
    req.timeout = dir == 2 ? 30 : 10;       /* a card may tidy itself before it takes a write */
    /* T130X takes a blocked DaynaPORT read in block mode, a vendor opcode a byte at a time */
    req.cdb[0] = dir == 1 ? 0x08 : what == 0x14 ? 0x0A : 0x1C;
    req.cdb[5] = req.cdb[0] == 0x1C ? 0 : 0x20;
    req.cdb[1] = what;
    req.cdb[2] = arg;
    req.cdb[3] = (u8)(len >> 8);
    req.cdb[4] = (u8)len;
    req.buffer = buffer;
    req.callback = command_done;
#ifdef TRACE
    blue_calls++;
    blue_ticks -= ticks();
#endif
    if (ios_submit(api, &req)) return E_NOT_READY;
    sem_wait(finished);
#ifdef TRACE
    blue_ticks += ticks();
#endif
    return req.scsi || (req.srb & 0x3F) != 1 ? E_NOT_READY : 0;
}
#endif

/* w->ask.attr is for one request */
static u32 request(u8 what, u8 slot, u8 handle, u32 arg, u32 path_len)
{
    u32 e;

    w->ask.what = what;
    w->ask.slot = slot;
    w->ask.handle = handle;
    w->ask.arg = arg;
    w->ask.path[path_len] = 0;
    w->got_id = 0;
    e = command(0x61, 0, 2, &w->ask, 9 + path_len);
    w->ask.attr = 0;
    if (!e) e = command(0x12, 0, 1, &w->got, ANSWER);
    if (e) return e;
    /* A handle the BlueSCSI does not know belonged to a card that has been taken out */
    return w->got.a.error == E_HANDLE ? E_NOT_READY : w->got.a.error;
}

/* A program that is ended while it holds the gate would leave the drive shut for everyone */
static void lock(void)   { hold_thread(); sem_wait(gate); }
static void unlock(void) { sem_signal(gate); free_thread(); }

static int enter(void)
{
    if (!gate) return 0;
    lock();
    if (w) return 1;
    unlock();
    return 0;
}
#ifdef TRACE
__attribute__((always_inline)) inline
#endif
static int leave(struct ioreq *ir, u32 error)
{
    unlock();
    return done(ir, error);
}

/* The path as the BlueSCSI wants it. Returns its length, or -1 for a name no card can show.
 * IFSMgr's form: total length, offset of the last name, then each name behind its length. */
static int ask_path_at(char *to, const u16 *path, int skip_last)
{
    u32 pos, i;
    int n = 0;

    for (pos = 4; pos < path[0];) {
        const u16 *e = (const u16 *)((const u8 *)path + pos);
        if (e[0] < 2) return -1;
        if (skip_last && pos + e[0] >= path[0]) break;
        if (n + e[0] / 2u >= ASK_PATH) return -1;
        to[n++] = '\\';
        for (i = 1; i < e[0] / 2u; i++) {
            if (e[i] < 0x20 || e[i] > 0x7E) return -1;
            to[n++] = (char)e[i];
        }
        pos += e[0];
    }
#ifdef TRACE
    for (i = 0; i < sizeof trace_name - 1 && i < (u32)n; i++) trace_name[i] = w->ask.path[i];
    trace_name[i] = 0;
#endif
    return n;
}

static int ask_path(const u16 *path, int skip_last) { return ask_path_at(w->ask.path, path, skip_last); }

/* Puts the name as it was typed at the end of a path of n characters: IFSMgr gives the path in capitals */
static void as_typed(const struct ioreq *ir, char *path, int n)
{
    const u16 *name = (const u16 *)ir->aux2;
    int len = 0, i;

    if (!(ir->length & KEEP_CASE) || !name) return;
    while (name[len]) len++;
    if (len >= n || path[n - len - 1] != '\\') return;
    for (i = 0; i < len; i++) if (name[i] < 0x20 || name[i] > 0x7E || upper(name[i]) != upper((u8)path[n - len + i])) return;
    for (i = 0; i < len; i++) path[n - len + i] = (char)name[i];
}

static u32 stamp_of(const struct entry *e) { return (u32)e->date << 16 | e->time; }
/* Windows 95 shows only the low half of a size, so 5 GB would read as 1 GB. */
static u32 shown(const struct entry *e) { return e->size_high ? 0xFFFFFFFF : e->size; }

/* ---- open files ------------------------------------------------------------- */

struct file {
    u8  slot, handle, attr, write, touched;
    u32 size, real;                     /* as programs see it, and on the card: filled up when it is needed or closed, */
                                        /* because Windows sets the size of a copy before it writes it */
    u32 stamp, at, expect;              /* at: the BlueSCSI's place in it */
    char *protect;                      /* the path of a new file that is to be read-only once it is closed */
};

static int fs_ok(struct ioreq *ir) { return done(ir, 0); }
static int fs_no(struct ioreq *ir) { return done(ir, E_FUNCTION); }

/* Brings the bytes at `pos` into the piece: a full one when the file is read from start to end */
static u32 fetch(struct file *f, u32 pos, u32 wanted)
{
    u32 from = pos & ~511u, e;
    u32 len = pos == f->expect || wanted > PIECE_SMALL ? PIECE : PIECE_SMALL;

    if (len > f->real - from) len = f->real - from;
    w->piece_of = 0;
    if (from != f->at) {
        e = request(HF_SEEK, f->slot, f->handle, from, 0);
        if (e) return e;
        f->at = from;
    }
    e = command(0x13, f->handle, 1, w->piece, (len + 511) & ~511u);
    if (e) { f->at = 0xFFFFFFFF; return e; }
    f->at = from + len;
    w->piece_of = f;
    w->piece_at = from;
    w->piece_len = len;
    return 0;
}

static int fs_read(struct ioreq *ir)
{
    struct file *f = (struct file *)ir->fh;
    u32 left = ir->length, pos = ir->pos, e = 0, i;
    u8 *to = ir->data;

    if (pos >= f->size) left = 0;
    else if (left > f->size - pos) left = f->size - pos;
    /* Bring the program's memory in first: it may be paged from this same drive, which needs the gate */
    for (i = 0; i < left; i += 4096) asm volatile("lock; orb $0, %0" : "+m"(to[i]));
    if (left) asm volatile("lock; orb $0, %0" : "+m"(to[left - 1]));
    if (!enter()) return done(ir, E_NOT_READY);
    while (left) {
        u32 n;
        if (pos >= f->real) {           /* not on the card yet */
            memset(to, 0, left);
            pos += left;
            break;
        }
        if (w->piece_of != f || pos < w->piece_at || pos >= w->piece_at + w->piece_len) {
            e = fetch(f, pos, left);
            if (e) break;
        }
        n = w->piece_at + w->piece_len - pos;
        if (n > left) n = left;
        memcpy(to, w->piece + (pos - w->piece_at), n);
        to += n;
        pos += n;
        left -= n;
    }
    f->expect = pos;
    if (e) return leave(ir, e);
    ir->length = pos - ir->pos;
    ir->pos = pos;
    return leave(ir, 0);
}

/* After an error the BlueSCSI says what went wrong and how much of the file is on the card */
static u32 why(struct file *f, u32 e)
{
    u32 told = request(HF_WHY, f->slot, f->handle, 0, 0);

    f->at = 0xFFFFFFFF;
    if (w->got.a.bytes < 12) return e;
    memcpy(&f->real, w->got.bytes + 8, 4);
    if (f->size < f->real) f->size = f->real;
    return e ? e : told ? told : E_NOT_READY;
}

/* Fills the file up to a place, or sets its size there */
static u32 move_end(struct file *f, u8 how, u32 to)
{
    u32 e;

    do e = request(how, f->slot, f->handle, to, 0); while (e == E_AGAIN);
    if (e) return why(f, e);
    f->at = how == HF_SEEK ? to : 0xFFFFFFFF;
    if (how == HF_SIZE || to > f->real) f->real = to;
    return 0;
}

static u64 free_bytes(const struct slot *c) { return (u64)c->cluster * (c->free > c->clusters ? c->clusters : c->free); }
static u32 look(void);

static int fs_write(struct ioreq *ir)
{
    struct file *f = (struct file *)ir->fh;
    u32 left = ir->length, pos = ir->pos, e = 0, i;
    const u8 *from = ir->data;

    if (!f->write) return done(ir, E_ACCESS);
    if (pos + left < pos) return done(ir, E_FULL);
    /* Bring the program's memory in first: it may be paged from this same drive, which needs the gate */
    for (i = 0; i < left; i += 4096) (void)*(volatile const u8 *)&from[i];
    if (left) (void)*(volatile const u8 *)&from[left - 1];
    if (!enter()) return done(ir, E_NOT_READY);
    w->piece_of = 0;
    f->touched = 1;
    if (!left) {                        /* the file ends here */
        if (pos < f->real) e = move_end(f, HF_SIZE, pos);
        else if (pos > f->size && pos - f->real > 0x10000) {
            e = look();
            if (!e && free_bytes(&slots[f->slot]) < pos - f->real) e = E_FULL;
        }
        if (!e) f->size = pos;
        return leave(ir, e);
    }
    if (pos != f->at) e = move_end(f, HF_SEEK, pos);
    while (left && !e) {
        u32 n = left > PIECE ? PIECE : left;
        memcpy(w->piece, from, n);
        if (command(0x14, f->handle, 2, w->piece, n)) { e = why(f, 0); break; }
        from += n;
        pos += n;
        left -= n;
        f->at = pos;
        if (pos > f->real) f->real = pos;
        if (pos > f->size) f->size = pos;
    }
    if (e) return leave(ir, e);
    ir->length = pos - ir->pos;
    ir->pos = pos;
    return leave(ir, 0);
}

static int fs_commit(struct ioreq *ir)
{
    const struct file *f = (const struct file *)ir->fh;

    if (!f->write) return done(ir, 0);
    if (!enter()) return done(ir, E_NOT_READY);
    return leave(ir, request(HF_COMMIT, f->slot, f->handle, 0, 0));
}

static int fs_seek(struct ioreq *ir)
{
    const struct file *f = (const struct file *)ir->fh;

    if (ir->flags == 2) {
        if ((long)ir->pos < 0 && 0 - ir->pos > f->size) return done(ir, E_SEEK);
        ir->pos += f->size;
    }
    return done(ir, 0);
}

static int fs_close(struct ioreq *ir)
{
    struct file *f = (struct file *)ir->fh;
    u32 e = 0, closed;

    if (ir->flags != 2) return done(ir, 0);     /* 2: the last user of the handle is gone */
    if (enter()) {
        if (w->piece_of == f) w->piece_of = 0;
        if (f->size > f->real) e = move_end(f, HF_SIZE, f->size);
        closed = request(HF_CLOSE, f->slot, f->handle, !f->touched ? 0 : f->stamp ? f->stamp : IFSMgr_Get_DOSTime(), 0);
        if (!e && f->write) e = closed;
        if (f->protect) {
            u32 n;
            for (n = 0; f->protect[n]; n++) w->ask.path[n] = f->protect[n];
            w->ask.attr = f->attr | A_READONLY;
            request(HF_ATTR, f->slot, 0, 0, n);
        }
        unlock();
    }
    if (f->protect) heap_free(f->protect);
    heap_free(f);
    return done(ir, e);
}

static int fs_times(struct ioreq *ir)
{
    struct file *f = (struct file *)ir->fh;

    if (ir->flags & 1) {                /* the times of creation and last use are not kept */
        if (!f->write) return done(ir, E_ACCESS);
        if (ir->flags == 1) { f->stamp = ir->aux2; f->touched = 1; }
        return done(ir, 0);
    }
    ir->aux2 = ir->flags ? 0 : f->stamp ? f->stamp : IFSMgr_Get_DOSTime();
    ir->options = 0;
    return done(ir, 0);
}

static int fs_enum(struct ioreq *ir)
{
    const struct file *f = (const struct file *)ir->fh;
    struct file_info *out = ir->data;

    if (ir->flags) return done(ir, ir->flags == 4 ? 0 : E_FUNCTION);
    memset(out, 0, sizeof *out);
    out->attr = f->attr;
    out->written = IFSMgr_DosToWin32Time(f->stamp);
    out->size_low = f->size;
    out->links = 1;
    out->index_low = ir->fh;
    return done(ir, 0);
}

static const struct misc    file_misc = { 0x030A, 0x10, 8, { fs_seek, fs_close, fs_commit, fs_ok, fs_times, fs_no, fs_no, fs_enum } };
static const struct handles file_table = { fs_read, fs_write, &file_misc };

static int fs_open(struct ioreq *ir)
{
    u32 access = ir->flags & 3, how = ir->options & 0x13, e;     /* the BlueSCSI's bits are IFSMgr's */
    struct file *f;
    int n;

    if ((ir->length & 0xFF) == A_LABEL) return done(ir, E_ACCESS);
    if (access == 1 || access == 2) how |= 0x80;
    f = heap_get(sizeof *f);
    if (!f) return done(ir, E_MEMORY);
    if (!enter()) { heap_free(f); return done(ir, E_NOT_READY); }
    n = ask_path(ir->path, 0);
    if (n < 0) e = how & 0x10 ? E_ACCESS : E_FILE;
    else {
        as_typed(ir, w->ask.path, n);
        w->ask.attr = (u8)(ir->length & 0x27);
        e = request(HF_OPEN, (u8)(ir->rh - 1), (u8)how, IFSMgr_Get_DOSTime(), n);
    }
    if (e) { heap_free(f); return leave(ir, e); }
    f->slot = (u8)(ir->rh - 1);
    f->handle = w->got.a.handle;
    f->attr = w->got.a.first.attr;
    f->size = f->real = w->got.a.first.size;
    f->write = (how & 0x82) != 0;
    f->touched = w->got.a.last == 3;
    if (!f->touched) f->stamp = stamp_of(&w->got.a.first);
    if (w->got.a.last == 2 && ir->length & A_READONLY && (f->protect = heap_get(n + 1)) != 0) memcpy(f->protect, w->ask.path, n);
    ir->fh = (u32)f;
    ir->options = w->got.a.last;        /* opened, created or replaced */
    ir->pos = f->size;
    ir->length = f->attr;
    ir->aux2 = f->stamp;
    *(struct handles *)ir->aux1 = file_table;
    return leave(ir, 0);
}

/* ---- searches ---------------------------------------------------------------- */

/* Places in a DOS search after "." and after ".." */
#define DOTS_ONE  0xFFFEu
#define DOTS_DONE 0xFFFFu

struct find {
    u32 id, attr, at;                   /* at: the place in the folder to go on from */
    u8  slot, long_names, one, no_dot, ended;   /* one: a name without wildcards */
    u8  dots;                           /* of "." and "..", how many are still to come */
    u16 dir_len;
    u16 pattern[1];                     /* 0-terminated, and behind it the folder */
};

static char *folder_of(struct find *s)
{
    u16 *p = s->pattern;
    while (*p++) ;
    return (char *)p;
}

/* A name or a pattern as DOS compares them: eight letters and three, padded with blanks */
static void dos_form(char form[11], const u16 *wide, const char *name)
{
    u32 i, n = 0, end = 8, c;

    for (i = 0; i < 11; i++) form[i] = ' ';
    while ((c = wide ? *wide++ : (u8)*name++) != 0) {
        if (c == '.') { n = 8; end = 11; }
        else if (c == '*') while (n < end) form[n++] = '?';
        else if (n < end) form[n++] = (char)upper(c);
    }
}

static int dos_match(const u16 *pattern, const char *alias)
{
    char p[11], a[11];
    u32 i;

    dos_form(p, pattern, 0);
    dos_form(a, 0, alias);
    for (i = 0; i < 11; i++) if (p[i] != '?' && p[i] != a[i]) return 0;
    return 1;
}

static int fits(const struct find *s, const struct entry *e)
{
    u32 must = s->attr >> 8 & 0x3F;

    if (e->attr & ~s->attr & 0x1E) return 0;            /* hidden, system, directory only on request */
    if ((must & e->attr) != must) return 0;
    if (s->one || !s->pattern[0]) return 1;
    if (!s->long_names) return dos_match(s->pattern, e->alias);
    if (s->no_dot) {
        const char *c;
        for (c = e->name; *c; c++) if (*c == '.') return 0;
    }
    widen(w->wide, e->alias);
    if (IFSMgr_MetaMatch(s->pattern, w->wide, 3)) return 1;
    widen(w->wide, e->name);
    return IFSMgr_MetaMatch(s->pattern, w->wide, 3) != 0;
}

/* A folder starts with "." and "..", which the BlueSCSI leaves out. DELTREE takes a folder without them for a
 * damaged one. */
static const struct entry *dot(struct find *s)
{
    static u32 room[10] = { 0 };        /* an entry and its name */
    struct entry *e = (struct entry *)room;
    char *name = (char *)room + __builtin_offsetof(struct entry, name);

    memset(room, 0, sizeof room);
    e->attr = A_DIR;
    e->date = 0x21;                     /* 1 January 1980 */
    name[0] = e->alias[0] = '.';
    if (s->dots == 1) name[1] = e->alias[1] = '.';
    s->dots--;
    e->next = s->dots ? DOTS_ONE : DOTS_DONE;
    return e;
}

/* The next entry that fits, in `got` or a dot; or an error */
static u32 find_next(struct find *s, const struct entry **found)
{
    if (s->ended) return E_MORE;
    for (;;) {
        const struct entry *e;
        u32 i, place, error;

        if (w->got_id != s->id || w->got_from > s->at) {
            memcpy(w->ask.path, folder_of(s), s->dir_len);
            error = request(s->one ? HF_STAT : HF_LIST, s->slot, 0, s->one ? 0 : s->at, s->dir_len);
            if (error) return error;
            w->got_id = s->id;
            w->got_from = s->at;
        }
        while (s->dots) if (fits(s, e = dot(s))) { *found = e; return 0; }
        place = w->got_from;
        e = &w->got.a.first;
        for (i = 0; i < w->got.a.count; i++, place = e->next, e = (const struct entry *)((const u8 *)e + e->len)) {
            if (place < s->at) continue;
            s->at = e->next;
            if (s->one) s->ended = 1;
            if (fits(s, e)) { *found = e; return 0; }
        }
        if (s->one || w->got.a.last) { s->ended = 1; return E_MORE; }
        w->got_id = 0;
    }
}

/* A search on the request's path. The caller holds the gate. */
static u32 find_new(struct ioreq *ir, int long_names, struct find **made)
{
    const u16 *last = (const u16 *)((const u8 *)ir->path + ir->path[1]);
    u32 chars = ir->path[0] > 4 && last[0] >= 2 ? last[0] / 2u - 1 : 0, i;  /* DOS may name the root alone */
    struct find *s;
    int n, one = long_names;            /* DOS patterns come padded with '?' */

    for (i = 1; i <= chars; i++)
        if (last[i] == '*' || last[i] == '?' || last[i] == '<' || last[i] == '>' || last[i] == '"') one = 0;
    n = ask_path(ir->path, !one);
    if (n < 0) return one ? E_FILE : E_PATH;
    s = heap_get(sizeof *s + 2 * chars + n + 1);
    if (!s) return E_MEMORY;
    if (!++id_last) id_last = 1;
    s->id = id_last;
    s->attr = ir->length;
    s->slot = (u8)(ir->rh - 1);
    s->long_names = (u8)long_names;
    s->one = (u8)one;
    memcpy(s->pattern, last + 1, 2 * chars);
    if (long_names && chars > 1 && s->pattern[chars - 1] == '.') {      /* "*.": names with no dot */
        s->pattern[chars - 1] = 0;
        s->no_dot = 1;
    }
    memcpy(folder_of(s), w->ask.path, n);
    s->dir_len = (u16)n;
    s->dots = !one && n > 1 ? 2 : 0;
    *made = s;
    return 0;
}

static void give(struct ioreq *ir, const struct entry *e)
{
    struct find_data *out = ir->data;

    memset(out, 0, sizeof *out);
    out->attr = e->attr;
    out->written = IFSMgr_DosToWin32Time(stamp_of(e));
    out->size_low = shown(e);
    widen(out->name, e->name);
    widen(out->alias, e->alias);
}

static int fs_findnext(struct ioreq *ir)
{
    const struct entry *e;
    u32 error;

    if (!enter()) return done(ir, E_NOT_READY);
    error = find_next((struct find *)ir->fh, &e);
    if (!error) give(ir, e);
    return leave(ir, error);
}

static int fs_findclose(struct ioreq *ir)
{
    heap_free((void *)ir->fh);
    return done(ir, 0);
}

static const struct misc    find_misc = { 0x030A, 0x10, 8, { fs_no, fs_findclose, fs_no, fs_no, fs_no, fs_no, fs_no, fs_no } };
static const struct handles find_table = { fs_findnext, fs_no, &find_misc };

static int fs_findopen(struct ioreq *ir)
{
    const struct entry *e;
    struct find *s = 0;
    u32 error;

    if ((ir->length & 0xFF) == A_LABEL || ir->path[0] <= 4) return done(ir, E_FILE);
    if (!enter()) return done(ir, E_NOT_READY);
    error = find_new(ir, (ir->length & 0x14000000) != 0, &s);
    if (!error) error = find_next(s, &e);
    if (error) {
        if (s) heap_free(s);
        return leave(ir, error == E_MORE ? E_FILE : error);
    }
    give(ir, e);
    ir->fh = (u32)s;
    *(struct handles *)ir->aux1 = find_table;
    return leave(ir, 0);
}

/* DOS searches are never closed, so the last few are kept and the oldest makes room.
 * The place reached is in the program's own search block. */
#define DOS_FINDS 4
static struct find *dos_find[DOS_FINDS] = { 0 };

static int fs_search(struct ioreq *ir)
{
    struct search *s = ir->data;
    const struct entry *e;
    struct find *f = 0;
    u32 error, i;

    if (!ir->flags && (ir->length & 0xFF) == A_LABEL) {
        const struct slot *c = &slots[ir->rh - 1];
        if (!c->name[0]) return done(ir, E_MORE);
        s->attr = A_LABEL;
        s->time = s->date = s->id = 0;
        s->bytes = 0;
        memset(s->name, 0, 13);
        for (i = 0; i < 11 && c->name[i]; i++) s->name[i + (i > 7)] = c->name[i];
        if (i > 8) s->name[8] = '.';
        return done(ir, 0);
    }
    if (!enter()) return done(ir, E_NOT_READY);
    if (ir->flags) {
        for (i = 0; i < DOS_FINDS; i++)
            if (dos_find[i] && s->id && (u16)dos_find[i]->id == s->id) f = dos_find[i];
        if (!f) return leave(ir, E_MORE);
        f->dots = s->next == DOTS_ONE;
        f->at = s->next >= DOTS_ONE ? 0 : s->next;
        f->ended = 0;
    } else {
        error = find_new(ir, 0, &f);
        if (error) return leave(ir, error);
        if (!(u16)f->id) f->id = ++id_last;     /* the block has room for 16 bits */
        i = (f->id) % DOS_FINDS;
        if (dos_find[i]) heap_free(dos_find[i]);
        dos_find[i] = f;
    }
    error = find_next(f, &e);
    if (!error && e->len && e->next >= DOTS_ONE) error = E_MORE;
    if (error) return leave(ir, error == E_FILE ? E_MORE : error);
    s->next = (u16)e->next;
    s->id = (u16)f->id;
    s->attr = e->attr;
    s->time = e->time;
    s->date = e->date;
    s->bytes = shown(e);
    memcpy(s->name, e->alias, 13);
    return leave(ir, 0);
}

/* ---- names --------------------------------------------------------------------- */

/* Every file a pattern fits: DEL *.TXT is one request */
static u32 delete_all(struct ioreq *ir)
{
    const struct entry *e;
    struct find *s = 0;
    u32 error, any = 0, i, n;

    error = find_new(ir, (ir->length & 0x14000000) != 0, &s);
    if (error) return error;
    s->attr &= ~A_DIR;
    while (!(error = find_next(s, &e))) {
        char alias[13];
        memcpy(alias, e->alias, 13);
        n = s->dir_len;
        memcpy(w->ask.path, folder_of(s), n);
        w->ask.path[n++] = '\\';
        for (i = 0; alias[i]; i++) w->ask.path[n++] = alias[i];
        error = request(HF_DELETE, s->slot, 0, 0, n);
        if (error) break;
        any = 1;
    }
    heap_free(s);
    return error != E_MORE ? error : any ? 0 : E_FILE;
}

static int fs_delete(struct ioreq *ir)
{
    int n;

    if (!enter()) return done(ir, E_NOT_READY);
    if (ir->length & WILDCARDS) return leave(ir, delete_all(ir));
    n = ask_path(ir->path, 0);
    return leave(ir, n < 0 ? E_FILE : request(HF_DELETE, (u8)(ir->rh - 1), 0, 0, n));
}

static int fs_rename(struct ioreq *ir)
{
    char *second;
    int n, m;

    if (ir->length & WILDCARDS) return done(ir, E_ACCESS);
    if (!enter()) return done(ir, E_NOT_READY);
    n = ask_path(ir->path, 0);
    if (n < 0) return leave(ir, E_FILE);
    w->ask.path[n++] = 0;
    second = w->ask.path + n;
    m = ask_path_at(second, ir->aux1, 0);
    if (m <= 0) return leave(ir, E_ACCESS);
    as_typed(ir, second, m);
    return leave(ir, request(HF_RENAME, (u8)(ir->rh - 1), 0, 0, n + m));
}

static int fs_dir(struct ioreq *ir)
{
    const struct entry *e;
    u16 *out;
    u32 i, k, last = 4, error;
    int n;

    if (ir->flags > 4) return done(ir, E_FUNCTION);
    if (!enter()) return done(ir, E_NOT_READY);
    n = ask_path(ir->path, 0);
    if (ir->flags < 2) {
        if (n <= 0) return leave(ir, ir->flags ? E_PATH : E_ACCESS);
        as_typed(ir, w->ask.path, n);
        error = request(ir->flags ? HF_RMDIR : HF_MKDIR, (u8)(ir->rh - 1), 0, IFSMgr_Get_DOSTime(), n);
        return leave(ir, error == E_FILE ? E_PATH : error);
    }
    if (n == 0 && ir->flags == 2) return leave(ir, 0);
    error = n < 0 ? E_PATH : request(ir->flags == 2 ? HF_STAT : HF_NAMES, (u8)(ir->rh - 1), 0, 0, n);
    if (ir->flags == 2) return leave(ir, !error && !(w->got.a.first.attr & A_DIR) ? E_PATH : error == E_FILE ? E_PATH : error);
    if (error) {
        /* The long-name form may not fail: hand the path back as it came. */
        if (ir->flags == 3 || error == E_NOT_READY) return leave(ir, error);
        if (ir->aux1 != ir->path) memcpy(ir->aux1, ir->path, ir->path[0] + 2);
        return leave(ir, 0);
    }
    out = (u16 *)ir->aux1 + 2;
    e = &w->got.a.first;
    for (i = 0; i < w->got.a.count; i++, e = (const struct entry *)((const u8 *)e + e->len)) {
        const char *name = ir->flags == 3 ? e->alias : e->name;
        last = (u8 *)out - (u8 *)ir->aux1;
        for (k = 0; name[k]; k++) out[k + 1] = (u8)name[k];
        out[0] = (u16)(2 + 2 * k);
        out += k + 1;
    }
    *out = 0;
    ((u16 *)ir->aux1)[0] = (u16)((u8 *)out - (u8 *)ir->aux1);
    ((u16 *)ir->aux1)[1] = (u16)last;
    return leave(ir, 0);
}

static int fs_attrib(struct ioreq *ir)
{
    const struct entry *e;
    u32 error;
    int n;

    if (ir->flags == 5 || ir->flags == 7) return done(ir, 0);   /* last use and creation: not kept */
    if (!enter()) return done(ir, E_NOT_READY);
    n = ask_path(ir->path, 0);
    if (ir->flags & 1) {
        if (n < 0) return leave(ir, E_FILE);
        w->ask.attr = (u8)(ir->length & 0x27);
        return leave(ir, request(ir->flags == 1 ? HF_ATTR : HF_TIME, (u8)(ir->rh - 1), 0, ir->aux2, n));
    }
    error = n < 0 ? E_FILE : request(HF_STAT, (u8)(ir->rh - 1), 0, 0, n);
    if (error) return leave(ir, error);
    e = &w->got.a.first;
    switch (ir->flags) {
    case 0: ir->length = !n ? A_DIR : e->attr; break;   /* a card's root has no entry */
    case 2: ir->pos = shown(e); break;
    default: ir->aux2 = ir->flags == 4 ? stamp_of(e) : 0; ir->options = 0; break;
    }
    return leave(ir, 0);
}

/* ---- the drive -------------------------------------------------------------------- */

/* "\\USBCARD\SLOT1": the digit is the slot. */
#define SERVER_BYTES 18
#define SHARE_BYTES  12
static const u16 resource_path[] = {
    4 + SERVER_BYTES + SHARE_BYTES, 4 + SERVER_BYTES,
    SERVER_BYTES, '\\','U','S','B','C','A','R','D',
    SHARE_BYTES, 'S','L','O','T','1',
    0
};
#define DIGIT (sizeof resource_path / 2 - 2)
static u32 resource[UD_SLOTS] = { 0 };

/* Windows 95 multiplies these in 32 bits and shows no more than 2 GB of any drive. The BlueSCSI counts
 * the free space of a new card while the bus is idle; until it knows, all of the card is free. */
static int fs_space(struct ioreq *ir)
{
    const struct slot *c = &slots[ir->rh - 1];
    u64 kb;
    u32 e, room;

    if (!enter()) return done(ir, E_NOT_READY);
    e = look();
    if (!e && c->state != 1) e = E_NOT_READY;
    if (e) return leave(ir, e);
    kb = (u64)(c->cluster >> 9) * c->clusters >> 1;
    room = free_bytes(c) >> 15 >= 65535 ? 65535 : (u32)(free_bytes(c) >> 15);
    ir->length = 512;
    ir->options = 64;
    ir->pos = kb >= 65535u * 32 ? 65535 : (u32)kb / 32;
    ir->aux2 = room < ir->pos ? room : ir->pos;
    ir->data = 0;
    return leave(ir, 0);
}

static int fs_query(struct ioreq *ir)
{
    if (ir->options == 2) {
        if (ir->data && ir->length >= 4) memcpy(ir->data, "FAT", 4);
        ir->length = 260 << 16 | 255;
        ir->options = 0x4002;           /* long names, case kept */
        ir->pos = 0;
        return done(ir, 0);
    }
    if (ir->options > 2) return done(ir, E_FUNCTION);
    if (ir->path) {
        memcpy(ir->path, resource_path, sizeof resource_path);
        ir->path[DIGIT] = (u16)('0' + ir->rh);
    }
    ir->fh = resource[ir->rh - 1];
    if (ir->options == 1) { ir->flags = 1; ir->options = 0; }
    return done(ir, 0);
}

/* The last card gives everything back. The caller holds the gate. */
static void give_back(void)
{
    u32 i;

    for (i = 0; i < UD_SLOTS; i++) if (resource[i]) return;
    for (i = 0; i < DOS_FINDS; i++) if (dos_find[i]) { heap_free(dos_find[i]); dos_find[i] = 0; }
    if (!w) return;
    heap_free(w);
    w = 0;
    close_blue();
}

static int fs_disconnect(struct ioreq *ir)
{
    lock();
    resource[ir->rh - 1] = 0;
    give_back();
    return leave(ir, 0);
}

static const struct volume volume_table = { 0x030A, 0x10, 15, {
    fs_delete, fs_dir, fs_attrib, fs_ok, fs_space, fs_open, fs_rename, fs_search, fs_query,
    fs_disconnect, fs_no, fs_no, fs_no, fs_findopen, fs_no } };

/* IFSMgr offers every network name it does not know to every network file system. */
static int fs_connect(struct ioreq *ir)
{
    u32 i, slot;

    for (i = 2; i < DIGIT; i++)
        if (upper(ir->path[i]) != resource_path[i]) return done(ir, E_NETPATH);
    slot = ir->path[DIGIT] - '1';
    if (slot >= UD_SLOTS) return done(ir, E_NETPATH);
    if (ir->flags > 1) return done(ir, E_DEVTYPE);
    if (ir->path[0] > resource_path[0] && !(ir->options & 1)) return done(ir, E_PARAMETER);
    if (!w || slots[slot].state != 1) return done(ir, E_NOT_READY);
    if (!resource[slot]) resource[slot] = ir->fh;
    ir->length = 2;                     /* names used up: server and share */
    ir->flags = 1;
    ir->rh = slot + 1;
    ir->fh = resource[slot];
    *(const struct volume **)&ir->aux1 = &volume_table;
    return done(ir, 0);
}

/* ---- start, and requests from programs ----------------------------------------------- */

static u32 provider = 0xFFFFFFFF;

void ud_init(void)
{
    if (provider == 0xFFFFFFFF) provider = IFSMgr_RegisterNet(fs_connect, IFSMGR_VERSION, NET_ID);
}

/* Opens the BlueSCSI: DAYNAIOS's device whose vendor is "Dayna" */
static u32 reach(void)
{
    if (!gate) gate = sem_create(1);
    if (!finished) finished = sem_create(0);
    if (!gate || !finished) return E_MEMORY;
#ifdef FAKE
    return 0;
#endif
    if (!api) api = ios_api();
    if (!api) return E_NOT_SUPPORTED;
    if (!dcb)
        do dcb = ios_next(api, dcb); while (dcb && !is_blue(dcb));
    return dcb ? 0 : E_NOT_READY;
}

/* Reads the slots. The caller holds the gate; without a card in use the device is opened for this alone. */
static u32 look(void)
{
    u32 e, was_open = w != 0;

    if (!was_open && open_blue()) return E_NOT_READY;
    e = command(0x10, 0, 1, slots, sizeof slots);
    if (!was_open) close_blue();
    return e;
}

u32 ud_ioctl(struct dioc *d)
{
    const u32 *in = d->in;
    static struct use_info use = { { 0 } };
    static struct netuse net = { 0 };
    static char letter[3] = { 0 };
    static char remote[] = "\\\\USBCARD\\SLOT1";
    u32 e;

    switch (d->code) {
    case 0:                     /* CreateFile */
    case 0xFFFFFFFF:            /* CloseHandle */
        return 0;
    case UD_IOCTL_SLOTS:
        if (d->out_len < sizeof slots) return E_PARAMETER;
        e = reach();
        if (e) return e;
        lock();
        e = look();
        unlock();
        if (e) return e;
        memcpy(d->out, slots, sizeof slots);
        if (d->returned) *d->returned = sizeof slots;
        return 0;
    case UD_IOCTL_ATTACH:
        if (d->in_len < 8 || in[0] > 25 || in[1] >= UD_SLOTS) return E_PARAMETER;
        if (provider == 0xFFFFFFFF) return E_NOT_SUPPORTED;
        e = reach();
        if (e) return e;
        lock();
        e = look();
        if (!e && slots[in[1]].state != 1) e = E_NOT_READY;
        if (!e && !w) {
            w = heap_get(sizeof *w);
            if (!w) e = E_MEMORY;
            else if (open_blue()) { heap_free(w); w = 0; e = E_NOT_READY; }
        }
        unlock();
        if (e) return e;
        memset(&use, 0, sizeof use);
        use.local[0] = (char)('A' + in[0]);
        use.local[1] = ':';
        remote[sizeof remote - 2] = (char)('1' + in[1]);
        use.remote = remote;
        use.res_type = 1;
        net.data = &use;
        net.force = 0;
        net.flags = 0;
        net.reserved = 0xFF;
        e = IFSMgr_UseAdd(0, provider, &net);
        if (e) { lock(); give_back(); unlock(); }
        return e;
#ifdef TRACE
    case UD_IOCTL_TRACE:
        if (d->out_len < sizeof trace + 4) return E_PARAMETER;
        memcpy(d->out, &traced, 4);
        memcpy((u8 *)d->out + 4, trace, sizeof trace);
        traced = 0;
        return 0;
#endif
    case UD_IOCTL_DETACH:
        if (d->in_len < 8 || in[0] > 25 || in[1] > 3) return E_PARAMETER;
        letter[0] = (char)('A' + in[0]);
        letter[1] = ':';
        net.data = letter;
        net.force = in[1];
        net.flags = 0;
        net.reserved = 0xFF;
        return IFSMgr_UseDel(0, provider, &net);
    }
    return E_NOT_SUPPORTED;
}
