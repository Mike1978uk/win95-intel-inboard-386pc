/* A pretend BlueSCSI for the emulator: answers the driver's commands from a small table, so that the
 * driver can be tested on a machine without one. Built by build.ps1 -Fake. */

static const struct { u8 parent, attr; u32 size, size_high; const char *name, *alias; } fake[] = {
    { 0, A_DIR, 0, 0, "", "" },
    { 0, 0, 3000, 0, "README.TXT", "README.TXT" },
    { 0, 0, 100000, 0, "A long file name, for testing.bin", "ALO~0002.BIN" },
    { 0, A_DIR, 0, 0, "Holiday pictures", "HOL~0003" },
    { 0, 0, 0x40000000, 1, "Five gigabytes.img", "FIV~0004.IMG" },
    { 0, 0x06 | A_DIR, 0, 0, "System Volume Information", "SYS~0005" },
    { 3, 0, 1000000, 0, "Beach at sunset.bmp", "BEA~0006.BMP" },
    { 3, A_DIR, 0, 0, "Second week", "SEC~0007" },
    { 7, 0, 5, 0, "NOTE.TXT", "NOTE.TXT" },
};
#define FAKES (sizeof fake / sizeof fake[0])
static u32 fake_pos[FAKES] = { 0 };

static int fake_same(const char *a, const char *b, u32 n)
{
    for (; n; n--, a++, b++) if (!*b || upper((u8)*a) != upper((u8)*b)) return 0;
    return !*b;
}

static void fake_add(u32 i, u32 next)
{
    struct answer *a = &w->got.a;
    struct entry *e = (struct entry *)(w->got.bytes + a->bytes);
    u32 n = 0, k;

    while (fake[i].name[n]) n++;
    e->len = (u16)((33 + n + 4) & ~3u);
    e->attr = fake[i].attr;
    e->name_len = (u8)n;
    e->size = fake[i].size;
    e->size_high = fake[i].size_high;
    e->time = 12 << 11;
    e->date = (2026 - 1980) << 9 | 12 << 5 | 29;
    e->next = next;
    memset(e->alias, 0, 13);
    for (k = 0; fake[i].alias[k] && k < 12; k++) e->alias[k] = fake[i].alias[k];
    memcpy(e->name, fake[i].name, n + 1);
    a->bytes = (u16)(a->bytes + e->len);
    a->count++;
}

static u16 fake_walk(int each, u32 *at)
{
    const char *p = w->ask.path;
    u32 i, n;

    for (*at = 0; *p; p += n) {
        p++;
        for (n = 0; p[n] && p[n] != '\\'; n++) ;
        for (i = 1; i < FAKES; i++)
            if (fake[i].parent == *at && (fake_same(p, fake[i].name, n) || fake_same(p, fake[i].alias, n))) break;
        if (i == FAKES) return p[n] ? E_PATH : E_FILE;
        *at = i;
        if (each) fake_add(i, 0);
    }
    return 0;
}

static u32 command(u8 what, u8 arg, u8 dir, void *buffer, u32 len)
{
    struct answer *a = &w->got.a;
    u32 i, at;

    if (what == 0x10) {
        static const struct slot one = { 1, 1, 1, 32, { 0 }, "PRETEND", 32768, 8000000, 0 };
        memset(slots, 0, sizeof slots);
        slots[0] = one;
        return 0;
    }
    if (what == 0x13) {
        for (i = 0; i < len; i++) ((u8 *)buffer)[i] = (u8)((fake_pos[arg] + i) * 7 + ((fake_pos[arg] + i) >> 8));
        fake_pos[arg] += len;
        return 0;
    }
    if (what == 0x12) return 0;
    (void)dir;
    memset(a, 0, 8);
    a->bytes = 8;
    if (w->ask.what == HF_SEEK) { fake_pos[w->ask.handle] = w->ask.arg; return 0; }
    if (w->ask.what == HF_CLOSE) return 0;
    a->error = fake_walk(w->ask.what == HF_NAMES, &at);
    if (a->error || w->ask.what == HF_NAMES) return 0;
    if (w->ask.what == HF_LIST) {       /* two at a time, so that a listing takes several requests */
        for (i = w->ask.arg ? w->ask.arg : 1; i < FAKES && a->count < 2; i++) if (fake[i].parent == at) fake_add(i, i + 1);
        a->last = i == FAKES;
        return 0;
    }
    fake_add(at, 0);
    a->handle = (u8)at;
    fake_pos[at] = 0;
    if (w->ask.what == HF_OPEN && (fake[at].attr & A_DIR || fake[at].size_high)) a->error = E_ACCESS;
    return 0;
}
