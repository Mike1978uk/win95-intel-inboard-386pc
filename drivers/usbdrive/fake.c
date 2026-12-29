/* A pretend BlueSCSI for the emulator: answers the driver's commands from files kept in memory, so that the
 * driver can be tested on a machine without one. Built by build.ps1 -Fake. */

#define FAKES 96
struct fake { u8 used, parent, attr, open; u32 size, size_high, stamp, pos, room; u8 *data; char name[128]; };   /* data 0: made up from the place */
static struct fake *fake = 0;
static u32 fake_said = 0;

static void fake_add_file(u32 i, u8 parent, u8 attr, u32 size, u32 high, const char *name)
{
    struct fake *f = &fake[i];
    u32 n;

    memset(f, 0, sizeof *f);
    f->used = 1; f->parent = parent; f->attr = attr; f->size = size; f->size_high = high;
    f->stamp = ((2026u - 1980) << 9 | 12 << 5 | 29) << 16 | 12 << 11;
    for (n = 0; name[n] && n < 127; n++) f->name[n] = name[n];
}

static void fake_start(void)
{
    if (fake) return;
    fake = heap_get(FAKES * sizeof *fake);
    fake_add_file(0, 0, A_DIR, 0, 0, "");
    fake_add_file(1, 0, 0, 3000, 0, "README.TXT");
    fake_add_file(2, 0, 0, 100000, 0, "A long file name, for testing.bin");
    fake_add_file(3, 0, A_DIR, 0, 0, "Holiday pictures");
    fake_add_file(4, 0, 0, 0x40000000, 1, "Five gigabytes.img");
    fake_add_file(5, 0, 0x06 | A_DIR, 0, 0, "System Volume Information");
    fake_add_file(6, 3, 0, 1000000, 0, "Beach at sunset.bmp");
    fake_add_file(7, 3, A_DIR, 0, 0, "Second week");
    fake_add_file(8, 7, 0, 5, 0, "NOTE.TXT");
}

static int fake_same(const char *a, const char *b, u32 n)
{
    for (; n; n--, a++, b++) if (!*b || upper((u8)*a) != upper((u8)*b)) return 0;
    return !*b;
}

/* As the firmware does it: the name itself if it is 8.3, else three letters and the place */
static void fake_alias(u32 i, char out[13])
{
    static const char hex[] = "0123456789ABCDEF";
    const char *s = fake[i].name;
    u32 n, dot = 0, dots = 0, k = 0, bad = 0;

    for (n = 0; s[n]; n++) {
        if (s[n] == '.') { dot = n; dots++; }
        else if (s[n] == ' ' || s[n] == ',' || s[n] == '+' || s[n] == ';' || s[n] == '=' || s[n] == '[' || s[n] == ']') bad = 1;
    }
    memset(out, 0, 13);
    if (!dots) dot = n;
    if (!bad && dots < 2 && dot && dot <= 8 && n <= dot + 4) { for (k = 0; k < n; k++) out[k] = (char)upper((u8)s[k]); return; }
    for (n = 0; n < dot && k < 3; n++) if (s[n] > ' ' && s[n] != ',' && s[n] != '.' && s[n] != '+' && s[n] != '[' && s[n] != ';') out[k++] = (char)upper((u8)s[n]);
    out[k++] = '~'; out[k++] = '0'; out[k++] = '0'; out[k++] = hex[i >> 4]; out[k++] = hex[i & 15];
    if (dots) for (n = 0, out[k++] = '.'; n < 3 && s[dot + 1 + n]; n++) out[k++] = (char)upper((u8)s[dot + 1 + n]);
}

static void fake_add(u32 i, u32 next)
{
    struct answer *a = &w->got.a;
    struct entry *e = (struct entry *)(w->got.bytes + a->bytes);
    u32 n = 0;

    while (fake[i].name[n]) n++;
    e->len = (u16)((33 + n + 4) & ~3u);
    e->attr = fake[i].attr;
    e->name_len = (u8)n;
    e->size = fake[i].size;
    e->size_high = fake[i].size_high;
    e->time = (u16)fake[i].stamp;
    e->date = (u16)(fake[i].stamp >> 16);
    e->next = next;
    fake_alias(i, e->alias);
    memcpy(e->name, fake[i].name, n + 1);
    a->bytes = (u16)(a->bytes + e->len);
    a->count++;
}

/* *at: what the path names, or with E_FILE its folder; *last: the last name */
static u16 fake_walk(const char *p, int each, u32 *at, const char **last)
{
    u32 i, n;
    char alias[13];

    for (*at = 0, *last = p; *p; p += n) {
        *last = ++p;
        for (n = 0; p[n] && p[n] != '\\'; n++) ;
        for (i = 1; i < FAKES; i++) {
            if (!fake[i].used || fake[i].parent != *at) continue;
            fake_alias(i, alias);
            if (fake_same(p, fake[i].name, n) || fake_same(p, alias, n)) break;
        }
        if (i == FAKES) return p[n] ? E_PATH : E_FILE;
        *at = i;
        if (each) fake_add(i, 0);
    }
    return 0;
}

/* 0 or E_FULL: 512 KB is this card's largest file that was written */
static u32 fake_room(struct fake *f, u32 size)
{
    u8 *now;
    u32 i, more = (size + 0xFFFF) & ~0xFFFFu;

    if (size > 0x80000) return E_FULL;
    if (f->data && size <= f->room) return 0;
    if (!more) more = 0x10000;
    now = heap_get(more);
    if (!now) return E_FULL;
    for (i = 0; i < f->size && i < more; i++) now[i] = f->data ? f->data[i] : (u8)(i * 7 + (i >> 8));
    if (f->data) heap_free(f->data);
    f->data = now;
    f->room = more;
    return 0;
}

static u32 fake_size(struct fake *f, u32 size)
{
    u32 e = fake_room(f, size);
    if (e) return e;
    if (size > f->size) memset(f->data + f->size, 0, size - f->size);
    f->size = size;
    return 0;
}

static u32 fake_change(const char *path)
{
    u8 what = w->ask.what, how = w->ask.handle;
    u32 at, to, i, e;
    const char *last;

    e = fake_walk(path, 0, &at, &last);
    if (what == HF_MKDIR || (what == HF_OPEN && e == E_FILE && how & 0x10)) {
        if (e != E_FILE) return e ? e : E_ACCESS;
        for (i = 1; i < FAKES && fake[i].used; i++) ;
        if (i == FAKES) return E_FULL;
        fake_add_file(i, (u8)at, what == HF_MKDIR ? A_DIR : A_ARCHIVE | (w->ask.attr & 6), 0, 0, last);
        fake[i].stamp = w->ask.arg;
        if (what == HF_MKDIR) return 0;
        fake_room(&fake[i], 0);
        fake_add(i, 0);
        fake[i].open = 2;
        w->got.a.handle = (u8)i;
        w->got.a.last = 2;
        return 0;
    }
    if (e || !at) return e ? e : E_ACCESS;
    if (what == HF_OPEN) {
        if (!(how & 3)) return E_EXISTS;
        if (fake[at].attr & A_DIR || fake[at].size_high) return E_ACCESS;
        if (fake[at].open == 2 || (fake[at].open && how & 0x82)) return E_SHARE;
        if (how & 0x82 && fake[at].attr & A_READONLY) return E_ACCESS;
        if (how & 2) { fake_room(&fake[at], 0); fake[at].size = 0; }
        fake_add(at, 0);
        fake[at].open = how & 0x82 ? 2 : 1;
        fake[at].pos = 0;
        w->got.a.handle = (u8)at;
        w->got.a.last = how & 2 ? 3 : 1;
        return 0;
    }
    if (what == HF_TIME) { fake[at].stamp = w->ask.arg; return 0; }
    if (what == HF_ATTR) { fake[at].attr = (fake[at].attr & A_DIR) | (w->ask.attr & 0x27); return 0; }
    if (fake[at].open) return E_SHARE;
    if (what == HF_RENAME) {
        const char *second = path;
        while (*second++) ;
        e = fake_walk(second, 0, &to, &last);
        if (!e && to != at) return E_ACCESS;
        if (e && e != E_FILE) return e;
        if (!e) to = fake[at].parent;
        for (i = to; i; i = fake[i].parent) if (i == at) return E_ACCESS;
        fake[at].parent = (u8)to;
        for (i = 0; last[i] && i < 127; i++) fake[at].name[i] = last[i];
        fake[at].name[i] = 0;
        return 0;
    }
    if (what == HF_RMDIR) {
        if (!(fake[at].attr & A_DIR)) return E_PATH;
        for (i = 1; i < FAKES; i++) if (fake[i].used && fake[i].parent == at) return E_ACCESS;
    } else if (fake[at].attr & (A_DIR | A_READONLY)) return E_ACCESS;
    if (fake[at].data) heap_free(fake[at].data);
    memset(&fake[at], 0, sizeof fake[at]);
    return 0;
}

static u32 command(u8 what, u8 arg, u8 dir, void *buffer, u32 len)
{
    struct answer *a = &w->got.a;
    struct fake *f;
    const char *last;
    u32 i, at, to;

    (void)dir;
    fake_start();
    if (what == 0x10) {
        static const struct slot one = { 1, 0, 1, 32, { 0 }, "PRETEND", 32768, 8000000, 5000 };
        memset(slots, 0, sizeof slots);
        slots[0] = one;
        return 0;
    }
    f = &fake[arg];
    if (what == 0x13) {
        for (i = 0; i < len; i++, f->pos++) ((u8 *)buffer)[i] = f->pos >= f->size ? 0 : f->data ? f->data[f->pos] : (u8)(f->pos * 7 + (f->pos >> 8));
        if (f->pos > f->size) f->pos = f->size;
        return 0;
    }
    if (what == 0x14) {
        to = f->pos + len > f->size ? f->pos + len : f->size;
        fake_said = f->open != 2 ? E_ACCESS : fake_room(f, to);
        if (fake_said) return E_NOT_READY;
        memcpy(f->data + f->pos, buffer, len);
        f->pos += len;
        f->size = to;
        return 0;
    }
    if (what == 0x12) return 0;
    memset(a, 0, 8);
    a->bytes = 8;
    f = &fake[w->ask.handle];
    to = w->ask.arg;
    switch (w->ask.what) {
    case HF_WHY:
        memcpy(w->got.bytes + 8, &f->size, 4);
        a->bytes = 12;
        a->error = (u16)fake_said;
        return 0;
    case HF_SEEK:
    case HF_SIZE:                       /* 64 KB of filling at a time */
        if (to > f->size && to - f->size > 65536) a->error = (u16)fake_size(f, f->size + 65536), a->error = a->error ? a->error : E_AGAIN;
        else if (to > f->size || w->ask.what == HF_SIZE) a->error = (u16)fake_size(f, to);
        f->pos = to;
        return 0;
    case HF_CLOSE:
        f->open = 0;
        if (to) f->stamp = to;
        return 0;
    case HF_COMMIT:
        return 0;
    case HF_STAT: case HF_NAMES: case HF_LIST:
        a->error = fake_walk(w->ask.path, w->ask.what == HF_NAMES, &at, &last);
        if (a->error || w->ask.what == HF_NAMES) return 0;
        if (w->ask.what == HF_STAT) { fake_add(at, 0); return 0; }
        /* two at a time, so that a listing takes several requests */
        for (i = to ? to : 1; i < FAKES && a->count < 2; i++) if (fake[i].used && fake[i].parent == at) fake_add(i, i + 1);
        a->last = i == FAKES;
        return 0;
    }
    a->error = (u16)fake_change(w->ask.path);
    return 0;
}
