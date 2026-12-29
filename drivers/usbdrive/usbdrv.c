/* USBDRV: a read-only Windows 95 drive whose files come from outside the PC.
 * This build answers from a fixed table, to learn what Windows asks of such a drive
 * and whether a letter can come and go while it runs.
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
SERVICE(void *, IFSMgr_GetHeap, 0x40000D, (u32 bytes));
SERVICE(void, IFSMgr_RetHeap, 0x40000E, (void *));
SERVICE(u32, IFSMgr_UseAdd, 0x40002A, (void *ir, u32 provider, void *info));
SERVICE(u32, IFSMgr_UseDel, 0x40002B, (void *ir, u32 provider, void *info));
SERVICE(u64, IFSMgr_DosToWin32Time, 0x400039, (u32 dostime));
SERVICE(u32, IFSMgr_MetaMatch, 0x40003D, (const u16 *pattern, const u16 *name, u32 how));

#define NET_ID          0x00550000      /* no other driver here uses it */
#define IFSMGR_VERSION  0x22

enum {
    E_FUNCTION = 1, E_FILE = 2, E_PATH = 3, E_ACCESS = 5, E_MEMORY = 8, E_MORE = 18,
    E_NOT_READY = 21, E_SEEK = 25, E_NOT_SUPPORTED = 50, E_NETPATH = 53, E_DEVTYPE = 66, E_PARAMETER = 87
};

#define A_READONLY  0x01
#define A_LABEL     0x08
#define A_DIR       0x10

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
    u32 aux2;               /* 28 DOS time, free clusters */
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
    u8 drive, pattern[11], include; u16 next, dir, spare, ifsmgr;
    u8 attr; u16 time, date; u32 bytes; char name[13];
};
struct dioc { u32 internal1, vm, internal2, code; void *in; u32 in_len; void *out; u32 out_len, *returned; };
#pragma pack(pop)
_Static_assert(sizeof(struct search) == 43, "DOS search block");

/* ---- the pretend card ---------------------------------------------------- */

extern const u8 test_exe[], test_exe_end[];
asm(".data\n.globl _test_exe, _test_exe_end\n_test_exe:\n\t.incbin \"UDTEST.EXE\"\n_test_exe_end:\n\t.byte 0\n");

struct entry { int parent; u8 attr; u32 size, size_high; const char *name, *alias; const u8 *bytes; };

static const char readme[] = "This file comes from USBDRV.VXD, not from a disk.\r\n";

#define ROOT    0
#define PATTERN 0       /* no bytes: contents are made from the position */
#define EXE     5
static struct entry card[] = {
    { -1, A_DIR,      0,                 0, "",                                   "",             PATTERN },
    { 0,  A_READONLY, sizeof readme - 1, 0, "README.TXT",                         "README.TXT",   (const u8 *)readme },
    { 0,  A_READONLY, 100000,            0, "A long file name, for testing.bin",  "ALONGF~1.BIN", PATTERN },
    { 0,  A_DIR,      0,                 0, "Holiday pictures",                   "HOLIDA~1",     PATTERN },
    { 0,  A_READONLY, 0x40000000,        1, "Five gigabytes.img",                 "FIVEGI~1.IMG", PATTERN },
    { 0,  A_READONLY, 0,                 0, "UDTEST.EXE",                         "UDTEST.EXE",   PATTERN },
    { 3,  A_READONLY, 1000000,           0, "Beach at sunset.bmp",                "BEACHA~1.BMP", PATTERN },
};
#define ENTRIES ((int)(sizeof card / sizeof card[0]))
#define STAMP   (((2026 - 1980) << 9 | 12 << 5 | 29) << 16 | 12 << 11)

/* ---- small things --------------------------------------------------------- */

static struct ud_log record = { 0 };
static u32  provider = 0xFFFFFFFF, resource = 0, ready = 1;
static u32  clusters = 65000, clusters_free = 30000;

void *memcpy(void *to, const void *from, unsigned n)
{
    void *d = to;
    asm volatile("rep movsb" : "+D"(d), "+S"(from), "+c"(n) : : "memory");
    return to;
}

void *memset(void *to, int value, unsigned n)
{
    void *d = to;
    asm volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(value) : "memory");
    return to;
}

static u32 upper(u32 c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static struct ud_rec *note(char op, const struct ioreq *ir, const u16 *path)
{
    struct ud_rec *r = &record.rec[record.count++ % UD_RECORDS];
    u32 pos, n = 0;

    memset(r, 0, sizeof *r);
    r->op = op;
    r->flags = ir->flags;
    r->options = ir->options;
    r->length = ir->length;
    r->pos = ir->pos;
    if (path)
        for (pos = 4; pos < path[0] && n < sizeof r->path - 1;) {
            const u16 *e = (const u16 *)((const u8 *)path + pos);
            u32 i;
            if (e[0] < 2) break;
            r->path[n++] = '\\';
            for (i = 1; i < e[0] / 2u && n < sizeof r->path - 1; i++) r->path[n++] = (char)e[i];
            pos += e[0];
        }
    return r;
}

static int done(struct ud_rec *r, struct ioreq *ir, u32 error)
{
    r->error = (u16)error;
    ir->error = (u16)error;
    return (int)error;
}

/* ---- paths ----------------------------------------------------------------- */

/* "\\USBCARD\CARD" as IFSMgr writes it: total length, offset of the last name, names. */
#define SERVER_BYTES 18
#define SHARE_BYTES  10
static const u16 resource_path[] = {
    4 + SERVER_BYTES + SHARE_BYTES, 4 + SERVER_BYTES,
    SERVER_BYTES, '\\','U','S','B','C','A','R','D',
    SHARE_BYTES, 'C','A','R','D',
    0
};

static int same(const u16 *element, const char *name)
{
    u32 i, chars = element[0] / 2u - 1;

    for (i = 0; i < chars; i++)
        if (!name[i] || upper(element[i + 1]) != upper((u8)name[i])) return 0;
    return !name[chars];
}

/* Walks all names, or all but the last. Returns the entry, or minus a DOS error. */
static int walk(const u16 *path, int skip_last)
{
    int at = ROOT, i;
    u32 pos;

    for (pos = 4; pos < path[0];) {
        const u16 *e = (const u16 *)((const u8 *)path + pos);
        int last = pos + e[0] >= path[0];

        if (e[0] < 2) return -E_PATH;
        if (last && skip_last) break;
        for (i = 1; i < ENTRIES; i++)
            if (card[i].parent == at && (same(e, card[i].name) || same(e, card[i].alias))) break;
        if (i == ENTRIES) return last ? -E_FILE : -E_PATH;
        if (!last && !(card[i].attr & A_DIR)) return -E_PATH;
        at = i;
        pos += e[0];
    }
    return at;
}

static void widen(u16 *to, const char *from)
{
    while ((*to++ = (u8)*from++)) ;
}

/* Next entry of `dir` from number `i` that fits the last name of `path`, or 0. */
static int match(int dir, int i, const u16 *path, u32 attr, int long_names)
{
    const u16 *pattern = (const u16 *)((const u8 *)path + path[1]) + 1;
    u32 must = attr >> 8 & 0x3F;
    u16 name[64];

    for (; i < ENTRIES; i++) {
        if (card[i].parent != dir) continue;
        if (card[i].attr & ~attr & 0x1E) continue;      /* hidden, system, directory only on request */
        if ((must & card[i].attr) != must) continue;
        if (path[0] <= 4) return i;
        widen(name, long_names ? card[i].name : card[i].alias);
        if (IFSMgr_MetaMatch(pattern, name, long_names ? 3 : 0)) return i;
        if (long_names) {
            widen(name, card[i].alias);
            if (IFSMgr_MetaMatch(pattern, name, 3)) return i;
        }
    }
    return 0;
}

/* ---- open files ------------------------------------------------------------ */

/* A file handle is the entry number plus 1; a search handle is its own small record. */
struct find { int dir, next, long_names; u32 attr; u16 path[1]; };

static int fs_ok(struct ioreq *ir)      { return done(note('+', ir, 0), ir, 0); }
static int fs_no(struct ioreq *ir)      { return done(note('-', ir, 0), ir, E_FUNCTION); }
/* Not "write protected" (19): DOS turns that into Abort, Retry, Fail and stops a script. */
static int fs_protect(struct ioreq *ir) { return done(note('w', ir, 0), ir, E_ACCESS); }

static int fs_read(struct ioreq *ir)
{
    struct ud_rec *r = note('R', ir, 0);
    const struct entry *f = &card[ir->fh - 1];
    u32 i, n = ir->length;

    if (!ready) return done(r, ir, E_NOT_READY);
    if (ir->pos >= f->size && !f->size_high) n = 0;
    else if (!f->size_high && n > f->size - ir->pos) n = f->size - ir->pos;
    if (f->bytes) memcpy(ir->data, f->bytes + ir->pos, n);
    else for (i = 0; i < n; i++) ((u8 *)ir->data)[i] = (u8)((ir->pos + i) * 7 + ((ir->pos + i) >> 8));
    ir->length = n;
    ir->pos += n;
    return done(r, ir, 0);
}

static int fs_seek(struct ioreq *ir)
{
    struct ud_rec *r = note('K', ir, 0);
    const struct entry *f = &card[ir->fh - 1];

    if (ir->flags == 2) {
        if ((long)ir->pos < 0 && 0 - ir->pos > f->size) return done(r, ir, E_SEEK);
        ir->pos += f->size;
    }
    return done(r, ir, 0);
}

static int fs_close(struct ioreq *ir) { return done(note('C', ir, 0), ir, 0); }

static int fs_times(struct ioreq *ir)
{
    struct ud_rec *r = note('T', ir, 0);

    if (ir->flags & 1) return done(r, ir, E_ACCESS);
    ir->aux2 = ir->flags == 0 ? STAMP : 0;
    ir->options = 0;
    return done(r, ir, 0);
}

static int fs_enum(struct ioreq *ir)
{
    struct ud_rec *r = note('E', ir, 0);
    const struct entry *f = &card[ir->fh - 1];
    struct file_info *out = ir->data;

    if (ir->flags == 0) {
        memset(out, 0, sizeof *out);
        out->attr = f->attr;
        out->written = IFSMgr_DosToWin32Time(STAMP);
        out->size_low = f->size;
        out->links = 1;
        out->index_low = ir->fh;
        return done(r, ir, 0);
    }
    return done(r, ir, ir->flags == 4 ? 0 : E_FUNCTION);
}

static const struct misc    file_misc = { 0x030A, 0x10, 8, { fs_seek, fs_close, fs_ok, fs_ok, fs_times, fs_no, fs_no, fs_enum } };
static const struct handles file_table = { fs_read, fs_protect, &file_misc };

static int fs_open(struct ioreq *ir)
{
    struct ud_rec *r = note('O', ir, ir->path);
    u32 action = ir->options & 0xFF, access = ir->flags & 3;
    int f;

    if (!ready) return done(r, ir, E_NOT_READY);
    if ((ir->length & 0xFF) == A_LABEL) return done(r, ir, E_ACCESS);
    f = walk(ir->path, 0);
    if (f < 0) return done(r, ir, f == -E_FILE && action & 0x10 ? E_ACCESS : (u32)-f);
    if (card[f].attr & A_DIR) return done(r, ir, E_ACCESS);
    if (access == 1 || access == 2 || action & 2 || !(action & 1)) return done(r, ir, E_ACCESS);
    if (card[f].size_high) return done(r, ir, E_ACCESS);

    ir->fh = f + 1;
    ir->options = 1;
    ir->pos = card[f].size;
    ir->length = card[f].attr;
    ir->aux2 = STAMP;
    *(struct handles *)ir->aux1 = file_table;
    return done(r, ir, 0);
}

/* ---- searches --------------------------------------------------------------- */

/* Windows 95 shows only the low half of a size, so 5 GB would read as 1 GB. */
static u32 shown(int i) { return card[i].size_high ? 0xFFFFFFFF : card[i].size; }

static void give(struct ioreq *ir, int i)
{
    struct find_data *out = ir->data;

    memset(out, 0, sizeof *out);
    out->attr = card[i].attr;
    out->written = IFSMgr_DosToWin32Time(STAMP);
    out->size_low = shown(i);
    widen(out->name, card[i].name);
    if (card[i].name != card[i].alias) widen(out->alias, card[i].alias);
}

static int fs_findnext(struct ioreq *ir)
{
    struct ud_rec *r = note('N', ir, 0);
    struct find *s = (struct find *)ir->fh;
    int i;

    if (!ready) return done(r, ir, E_NOT_READY);
    i = match(s->dir, s->next, s->path, s->attr, s->long_names);
    if (!i) return done(r, ir, E_MORE);
    s->next = i + 1;
    give(ir, i);
    return done(r, ir, 0);
}

static int fs_findclose(struct ioreq *ir)
{
    IFSMgr_RetHeap((void *)ir->fh);
    return done(note('c', ir, 0), ir, 0);
}

static const struct misc    find_misc = { 0x030A, 0x10, 8, { fs_no, fs_findclose, fs_no, fs_no, fs_no, fs_no, fs_no, fs_no } };
static const struct handles find_table = { fs_findnext, fs_no, &find_misc };

static int fs_findopen(struct ioreq *ir)
{
    struct ud_rec *r = note('F', ir, ir->path);
    struct find *s;
    int dir, i, long_names;
    u32 n;

    if (!ready) return done(r, ir, E_NOT_READY);
    if ((ir->length & 0xFF) == A_LABEL || ir->path[0] <= 4) return done(r, ir, E_FILE);
    dir = walk(ir->path, 1);
    if (dir < 0) return done(r, ir, E_PATH);
    long_names = (ir->length & 0x14000000) != 0;
    i = match(dir, 1, ir->path, ir->length, long_names);
    if (!i) return done(r, ir, E_FILE);
    /* Only the pattern is kept, as a path of one name. */
    n = ir->path[0] - ir->path[1];
    s = IFSMgr_GetHeap(sizeof *s + 4 + n);
    if (!s) return done(r, ir, E_MEMORY);
    s->long_names = long_names;
    s->dir = dir;
    s->next = i + 1;
    s->attr = ir->length;
    s->path[0] = (u16)(4 + n);
    s->path[1] = 4;
    memcpy(s->path + 2, (const u8 *)ir->path + ir->path[1], n);
    *(u16 *)((u8 *)s->path + 4 + n) = 0;
    give(ir, i);
    ir->fh = (u32)s;
    *(struct handles *)ir->aux1 = find_table;
    return done(r, ir, 0);
}

/* DOS searches: the place reached is kept in the program's own search block. */
static int fs_search(struct ioreq *ir)
{
    struct ud_rec *r = note('S', ir, ir->path);
    struct search *s = ir->data;
    int dir, i, from = 1;

    if (!ready) return done(r, ir, E_NOT_READY);
    if (ir->flags) {
        dir = s->dir;
        from = s->next;
    } else {
        if ((ir->length & 0xFF) == A_LABEL) {
            static const char label[13] = "USB CARD";
            s->attr = A_LABEL;
            s->time = 0;
            s->date = STAMP >> 16;
            s->bytes = 0;
            s->next = ENTRIES;
            s->dir = 0;
            memcpy(s->name, label, 13);
            return done(r, ir, 0);
        }
        s->include = (u8)ir->length;
        dir = walk(ir->path, 1);
        if (dir < 0) return done(r, ir, E_PATH);
    }
    i = match(dir, from, ir->path, ir->flags ? s->include : ir->length, 0);
    if (!i) return done(r, ir, E_MORE);
    s->next = i + 1;
    s->dir = dir;
    s->attr = card[i].attr;
    s->time = (u16)STAMP;
    s->date = STAMP >> 16;
    s->bytes = shown(i);
    memset(s->name, 0, 13);
    for (i = s->next - 1, from = 0; card[i].alias[from]; from++) s->name[from] = card[i].alias[from];
    return done(r, ir, 0);
}

/* ---- names ------------------------------------------------------------------- */

static int fs_dir(struct ioreq *ir)
{
    struct ud_rec *r = note('D', ir, ir->path);
    int at, i, depth, chain[8];
    u16 *out;
    u32 last = 4;

    if (!ready) return done(r, ir, E_NOT_READY);
    if (ir->flags < 2) return done(r, ir, E_ACCESS);
    if (ir->flags > 4) return done(r, ir, E_FUNCTION);
    at = walk(ir->path, 0);
    if (ir->flags == 2) return done(r, ir, at >= 0 && card[at].attr & A_DIR ? 0 : E_PATH);
    if (at < 0) {
        /* The long-name form may not fail: hand the path back as it came. */
        if (ir->flags == 3) return done(r, ir, (u32)-at);
        if (ir->aux1 != ir->path) memcpy(ir->aux1, ir->path, ir->path[0] + 2);
        return done(r, ir, 0);
    }
    for (depth = 0; at != ROOT; at = card[at].parent) chain[depth++] = at;
    out = (u16 *)ir->aux1 + 2;
    while (depth--) {
        const char *name = ir->flags == 3 ? card[chain[depth]].alias : card[chain[depth]].name;
        last = (u8 *)out - (u8 *)ir->aux1;
        for (i = 0; name[i]; i++) out[i + 1] = (u8)name[i];
        out[0] = (u16)(2 + 2 * i);
        out += i + 1;
    }
    *out = 0;
    ((u16 *)ir->aux1)[0] = (u16)((u8 *)out - (u8 *)ir->aux1);
    ((u16 *)ir->aux1)[1] = (u16)last;
    return done(r, ir, 0);
}

static int fs_attrib(struct ioreq *ir)
{
    struct ud_rec *r = note('A', ir, ir->path);
    int f;

    if (!ready) return done(r, ir, E_NOT_READY);
    if (ir->flags & 1) return done(r, ir, E_ACCESS);
    f = walk(ir->path, 0);
    if (f < 0) return done(r, ir, (u32)-f);
    switch (ir->flags) {
    case 0: ir->length = card[f].attr; break;
    case 2: ir->pos = shown(f); break;
    default: ir->aux2 = ir->flags == 4 ? STAMP : 0; ir->options = 0; break;
    }
    return done(r, ir, 0);
}

static int fs_change(struct ioreq *ir) { return done(note('X', ir, ir->path), ir, E_ACCESS); }

/* ---- the drive ----------------------------------------------------------------- */

static int fs_space(struct ioreq *ir)
{
    struct ud_rec *r = note('I', ir, 0);

    if (!ready) return done(r, ir, E_NOT_READY);
    ir->length = 512;
    ir->options = 64;
    ir->pos = clusters;
    ir->aux2 = clusters_free;
    ir->data = 0;
    return done(r, ir, 0);
}

static int fs_query(struct ioreq *ir)
{
    struct ud_rec *r = note('Q', ir, 0);

    if (ir->options == 2) {
        if (ir->data && ir->length >= 4) memcpy(ir->data, "FAT", 4);
        ir->length = 260 << 16 | 255;
        ir->options = 0x4002;           /* long names, case kept */
        ir->pos = 0;
        return done(r, ir, 0);
    }
    if (ir->options > 2) return done(r, ir, E_FUNCTION);
    if (ir->path) memcpy(ir->path, resource_path, sizeof resource_path);
    ir->fh = resource;
    if (ir->options == 1) { ir->flags = 1; ir->options = 0; }
    return done(r, ir, 0);
}

static int fs_disconnect(struct ioreq *ir)
{
    resource = 0;
    return done(note('d', ir, 0), ir, 0);
}

static const struct volume volume_table = { 0x030A, 0x10, 15, {
    fs_change, fs_dir, fs_attrib, fs_ok, fs_space, fs_open, fs_change, fs_search, fs_query,
    fs_disconnect, fs_no, fs_no, fs_no, fs_findopen, fs_no } };

/* IFSMgr offers every network name it does not know to every network file system. */
static int fs_connect(struct ioreq *ir)
{
    struct ud_rec *r = note('U', ir, ir->path);
    u32 i;

    for (i = 2; i < sizeof resource_path / 2 - 1; i++)
        if (upper(ir->path[i]) != resource_path[i]) return done(r, ir, E_NETPATH);
    if (ir->flags > 1) return done(r, ir, E_DEVTYPE);
    if (ir->path[0] > resource_path[0] && !(ir->options & 1)) return done(r, ir, E_PARAMETER);
    if (!ready) return done(r, ir, E_NOT_READY);
    if (!resource) resource = ir->fh;
    ir->length = 2;                     /* names used up: server and share */
    ir->flags = 1;
    ir->rh = 1;
    ir->fh = resource;
    *(const struct volume **)&ir->aux1 = &volume_table;
    return done(r, ir, 0);
}

/* ---- start and requests from UDTEST -------------------------------------------- */

void ud_init(void)
{
    if (provider != 0xFFFFFFFF) return;
    card[EXE].bytes = test_exe;
    card[EXE].size = (u32)(test_exe_end - test_exe);
    provider = IFSMgr_RegisterNet(fs_connect, IFSMGR_VERSION, NET_ID);
    record.net_id = provider;
}

u32 ud_ioctl(struct dioc *d)
{
    const u32 *in = d->in;
    static struct use_info use = { { 0 } };
    static struct netuse net = { 0 };
    static char letter[3] = { 0 };

    switch (d->code) {
    case 0:                     /* CreateFile */
    case 0xFFFFFFFF:            /* CloseHandle */
        return 0;
    case UD_IOCTL_LOG:
        if (d->out_len < sizeof record) return E_PARAMETER;
        memcpy(d->out, &record, sizeof record);
        if (d->returned) *d->returned = sizeof record;
        record.count = 0;
        return 0;
    case UD_IOCTL_ATTACH:
        if (d->in_len < 4 || in[0] > 25) return E_PARAMETER;
        if (provider == 0xFFFFFFFF) return E_NOT_SUPPORTED;
        memset(&use, 0, sizeof use);
        use.local[0] = (char)('A' + in[0]);
        use.local[1] = ':';
        use.remote = "\\\\USBCARD\\CARD";
        use.res_type = 1;
        net.data = &use;
        net.force = 0;
        net.flags = 0;
        net.reserved = 0xFF;
        return IFSMgr_UseAdd(0, provider, &net);
    case UD_IOCTL_DETACH:
        if (d->in_len < 8 || in[0] > 25 || in[1] > 3) return E_PARAMETER;
        letter[0] = (char)('A' + in[0]);
        letter[1] = ':';
        net.data = letter;
        net.force = in[1];
        net.flags = 0;
        net.reserved = 0xFF;
        return IFSMgr_UseDel(0, provider, &net);
    case UD_IOCTL_READY:
        if (d->in_len < 4) return E_PARAMETER;
        ready = in[0];
        return 0;
    case UD_IOCTL_SPACE:
        if (d->in_len < 8) return E_PARAMETER;
        clusters = in[0];
        clusters_free = in[1];
        return 0;
    }
    return E_NOT_SUPPORTED;
}
