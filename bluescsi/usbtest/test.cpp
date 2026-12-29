// Runs usb_storage.cpp against a card image. Random file operations through the host's commands, checked against a
// model kept here; the image is checked by other tools afterwards (run.sh).
#define BLUESCSI_USB_HOST
#include "usb_storage.cpp"
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
using std::string; using std::vector;

ScsiDev scsiDev;
mutex_t __usb_mutex;
volatile uint32_t g_scsi_resets;
static uint64_t t_us;
static int fd; static uint32_t blocks;
static bool locked, plugged = true, quiet;
static long fail_after = -1;        // writes until one fails
static int fail_count;
static long n_reads, n_writes;
absolute_time_t get_absolute_time() { return t_us += 20; }
void logmsg(const char *s) { if (!quiet) printf("   log: %s\n", s); }
void usb_state_changed() {}
extern "C" int usb_dock_port_again(uint8_t) { return -1; }
bool tuh_control_xfer(tuh_xfer_t *) { return false; }
void tuh_task() {}
void hcd_edpt_clear_stall(uint8_t, uint8_t, uint8_t) {}
bool tuh_msc_mounted(uint8_t a) { return a == 1 && plugged; }
uint8_t tuh_msc_get_maxlun(uint8_t) { return 1; }
bool tuh_msc_abort(uint8_t, uint8_t *, uint8_t *, uint8_t *) { return false; }
bool tuh_msc_scsi_command(uint8_t a, const msc_cbw_t *w, void *d, tuh_msc_complete_cb_t cb, uintptr_t)
{
    msc_csw_t s = {}; const uint8_t *c = w->command; uint8_t *p = (uint8_t *)d;
    if (!plugged) return false;
    if (c[0] == 0x25) { uint32_t l = blocks - 1; uint8_t b[8] = { uint8_t(l>>24), uint8_t(l>>16), uint8_t(l>>8), uint8_t(l), 0, 0, 2, 0 }; memcpy(p, b, 8); }
    else if (c[0] == 0x1A) { memset(p, 0, w->total_bytes); p[2] = locked ? 0x80 : 0; }
    else if (c[0] == 0x28 || c[0] == 0x2A)
    {
        uint32_t at = be32(c + 2), n = c[7] << 8 | c[8]; bool out = c[0] == 0x2A;
        assert(n * 512 == w->total_bytes && at + n <= blocks && (w->dir ? !out : out));
        if (out && locked) { printf("WRITE TO A LOCKED CARD\n"); abort(); }
        (out ? n_writes : n_reads)++;
        if (out && fail_after >= 0 && fail_after-- == 0) { if (--fail_count > 0) fail_after = 0; s.status = 1; }
        else { ssize_t k = out ? pwrite(fd, d, n * 512, (off_t)at * 512) : pread(fd, d, n * 512, (off_t)at * 512); assert(k == (ssize_t)n * 512); }
    }
    else if (c[0]) s.status = 1;
    tuh_msc_complete_data_t cd = { w, &s, d, 0 };
    cb(a, &cd);
    return true;
}

static uint8_t ans[2048];
static uint32_t stamp = (2026u - 1980) << 25 | 12 << 21 | 29 << 16 | 12 << 11 | 34 << 5 | 7;
static int req(int what, int how, int attr, uint32_t arg, const string &path, const string &to = "")
{
    uint8_t *b = scsiDev.data; b[0] = what; b[1] = 0; b[2] = how; b[3] = attr; put32(b + 4, arg);
    size_t n = path.size() + 1; memcpy(b + 8, path.c_str(), n);
    if (what == HF_RENAME) { memcpy(b + 8 + n, to.c_str(), to.size() + 1); n += to.size() + 1; }
    int r = usb_fs_do(b, 8 + n);
    if (r) return -1;
    assert(usb_fs_answer(ans, 2048) == 2048);
    return le16(ans);
}
static void idle(int n) { while (n--) { t_us += 1000; usb_storage_poll(); } }

typedef vector<uint8_t> Bytes;
struct Node { bool dir; Bytes data; uint8_t attr; uint32_t time; };
static string upper(string s) { for (auto &c : s) c = up(c); return s; }
struct Less { bool operator()(const string &a, const string &b) const { return upper(a) < upper(b); } };
static std::map<string, Node, Less> model;
struct Open { int h; string path; uint32_t at; bool write, touched, ro; };
static vector<Open> opens;
static unsigned rnd() { static uint64_t x; if (!x) x = 88172645463325252ull ^ (uint64_t)atoi(getenv("SEED") ? getenv("SEED") : "1") * 0x9E3779B97F4A7C15ull; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x >> 16; }
static string last_op;
#define CHECK(c, ...) do { if (!(c)) { printf("FAILED line %d: %s | op: %s | ", __LINE__, #c, last_op.c_str()); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)

static string parent(const string &p) { return p.substr(0, p.rfind('\\')); }
static bool in_use(const string &p) { for (auto &o : opens) if (!strcasecmp(o.path.c_str(), p.c_str())) return true; return false; }
static bool has_children(const string &p) { string k = upper(p) + "\\"; for (auto &e : model) if (upper(e.first).compare(0, k.size(), k) == 0) return true; return false; }
static bool open_under(const string &p) { string k = upper(p) + "\\"; for (auto &o : opens) if (upper(o.path).compare(0, k.size(), k) == 0) return true; return false; }
static string new_name()
{
    static const char *n[] = { "A", "readme.txt", "Long file name with spaces.document", "x.y.z", "HELLO.C", "lower", "Mixed Case.TxT", "semi;colon,plus+eq=.dat", "[brackets].ini",
        "a rather longer name that needs several folder entries to be stored in full, one hundred and more letters of it.text" };
    string s = n[rnd() % 10]; if (rnd() % 3) s = std::to_string(rnd() % 40) + s; return s;
}
static string pick_dir() { vector<string> d = { "" }; for (auto &e : model) if (e.second.dir) d.push_back(e.first); return d[rnd() % d.size()]; }
static string pick(bool dir) { vector<string> d; for (auto &e : model) if (e.second.dir == dir) d.push_back(e.first); return d.empty() ? "" : d[rnd() % d.size()]; }
static uint32_t limit = 400000;

static void read_all(const string &p, const Bytes &want)
{
    int e = req(HF_OPEN, 1, 0, 0, p); CHECK(!e, "open %s: %d", p.c_str(), e);
    int h = ans[4]; CHECK(le32(ans + 12) == want.size(), "%s size %u want %zu", p.c_str(), le32(ans + 12), want.size());
    static uint8_t buf[16384];
    for (size_t at = 0; at < want.size(); )
    {
        size_t n = std::min<size_t>(want.size() - at, (1 + rnd() % 127) * 128);
        CHECK(usb_fs_read(h, buf, (n + 127) & ~127) >= 0, "read %s at %zu", p.c_str(), at);
        CHECK(!memcmp(buf, want.data() + at, n), "%s differs near %zu of %zu", p.c_str(), at, want.size());
        at += n; if (n % 128) break;
    }
    e = req(HF_CLOSE, h, 0, 0, ""); CHECK(!e, "close %d", e);
}
static void list_dir(const string &dir)
{
    std::map<string, uint8_t, Less> got; uint32_t from = 0;
    for (;;)
    {
        int e = req(HF_LIST, 0, 0, from, dir); CHECK(!e, "list '%s': %d", dir.c_str(), e);
        int n = le16(ans + 6); const uint8_t *p = ans + 8;
        for (; n--; p += le16(p)) { string nm((char *)p + 33); CHECK(!got.count(nm), "twice: %s", nm.c_str()); got[nm] = p[2]; from = le32(p + 16); 
            auto it = model.find(dir + "\\" + nm); CHECK(it != model.end(), "unexpected %s\\%s", dir.c_str(), nm.c_str());
            CHECK(it->first.substr(dir.size() + 1) == nm, "case: %s want %s", nm.c_str(), it->first.c_str());
            if (!it->second.dir && !in_use(it->first)) { CHECK(le32(p + 4) == it->second.data.size(), "%s size", nm.c_str()); CHECK((p[2] & 7) == (it->second.attr & 7), "%s attr %x want %x", nm.c_str(), p[2], it->second.attr);
                CHECK((le16(p + 12) | (uint32_t)le16(p + 14) << 16) == it->second.time, "%s time %08x want %08x", nm.c_str(), le16(p + 12) | (uint32_t)le16(p + 14) << 16, it->second.time); } }
        if (ans[5] & 1) break;
    }
    size_t want = 0; for (auto &e : model) if (!strcasecmp(parent(e.first).c_str(), dir.c_str())) want++;
    CHECK(got.size() == want, "'%s' has %zu names, want %zu", dir.c_str(), got.size(), want);
}
static void full_check(bool data) { list_dir(""); for (auto &e : model) if (e.second.dir) list_dir(e.first); else if (data && !in_use(e.first)) read_all(e.first, e.second.data); }

static void close_one(size_t i)
{
    Open o = opens[i]; stamp += 1; if ((stamp & 31) > 29) stamp &= ~31u;
    int e = req(HF_CLOSE, o.h, 0, o.touched ? stamp : 0, ""); CHECK(!e, "close %d", e);
    if (o.touched) model[o.path].time = stamp;
    if (o.ro) model[o.path].attr |= 1;
    opens.erase(opens.begin() + i);
}
static void step()
{
    char msg[700]; int op = rnd() % 100; int e;
    if (rnd() % 20 == 0) idle(rnd() % 40);
    if (op < 22 || opens.empty())      // open or create
    {
        string p = rnd() % 3 && model.size() ? pick(false) : pick_dir() + "\\" + new_name(); if (p.empty() || p.size() > 250) return;
        int how = "\x91\x92\x90\x81\x82\x01"[rnd() % 6] & 0xFF; if (how == 1) how = 1;
        snprintf(msg, sizeof msg, "open %02x %s", how, p.c_str()); last_op = msg;
        auto it = model.find(p); bool there = it != model.end(); int want = 0;
        int as = 0; for (auto &o : opens) if (!strcasecmp(o.path.c_str(), p.c_str())) as = std::max(as, o.write ? 2 : 1);
        if (there && !(how & 3)) want = DE_EXISTS; else if (there && it->second.dir) want = DE_ACCESS;
        else if (there && (as == 2 || (as && (how & 0x82)))) want = DE_SHARE;
        else if (there && (it->second.attr & 1) && (how & 0x82)) want = DE_ACCESS; else if (!there && !(how & 0x10)) want = DE_FILE;
        if (!want && opens.size() >= 14) return;
        int at = rnd() % 5 ? 0 : 1; e = req(HF_OPEN, how, at, stamp, p); CHECK(e == want, "got %d want %d", e, want); if (e) return;
        CHECK(ans[5] == (!there ? 2 : how & 2 ? 3 : 1), "result %d", ans[5]);
        if (!there) { it = model.emplace(p, Node{ false, {}, 0, stamp }).first; }
        if (there && (how & 2)) { it->second.data.clear(); }
        opens.push_back({ ans[4], it->first, 0, (how & 0x82) != 0, false, false });
        if (there && (how & 2)) it->second.time = le16(ans + 8 + 12) | (uint32_t)le16(ans + 8 + 14) << 16;
    }
    else if (op < 60)
    {
        Open &o = opens[rnd() % opens.size()]; Bytes &d = model[o.path].data;
        if (rnd() % 3 == 0)
        {
            uint32_t to = rnd() % 4 && d.size() ? rnd() % (d.size() + 1) : rnd() % limit;
            if (!o.write && to > d.size()) return;
            snprintf(msg, sizeof msg, "seek %u of %zu %s", to, d.size(), o.path.c_str()); last_op = msg;
            int n = 0; while ((e = req(HF_SEEK, o.h, 0, to, "")) == DE_AGAIN) n++; CHECK(!e, "seek %d", e);
            if (to > d.size()) { d.resize(to); o.touched = true; } o.at = to;
        }
        if (o.write)
        {
            uint32_t n = rnd() % 3 ? 1 + rnd() % 3000 : 1 + rnd() % 16384; if (rnd() % 4 == 0) n = 512 * (1 + rnd() % 32); if (o.at + n > limit) return;
            static uint8_t b[16384]; for (uint32_t i = 0; i < n; i++) b[i] = rnd();
            snprintf(msg, sizeof msg, "write %u at %u of %zu %s", n, o.at, d.size(), o.path.c_str()); last_op = msg;
            e = usb_fs_write(o.h, b, n); if (e) req(HF_WHY, 0, 0, 0, ""); CHECK(!e, "write: %d", le16(ans));
            if (o.at + n > d.size()) d.resize(o.at + n); memcpy(d.data() + o.at, b, n); o.at += n; o.touched = true;
        }
        else if (o.at < d.size())
        {
            static uint8_t b[16384]; uint32_t n = std::min<size_t>(128 * (1 + rnd() % 128), d.size() - o.at);
            snprintf(msg, sizeof msg, "read %u at %u of %zu %s", n, o.at, d.size(), o.path.c_str()); last_op = msg;
            CHECK(usb_fs_read(o.h, b, (n + 127) & ~127) >= 0, "read"); CHECK(!memcmp(b, d.data() + o.at, n), "data"); o.at = std::min<size_t>(d.size(), o.at + ((n + 127) & ~127));
        }
    }
    else if (op < 65)
    {
        Open &o = opens[rnd() % opens.size()]; if (!o.write) return; Bytes &d = model[o.path].data; uint32_t to = rnd() % 5 ? rnd() % (d.size() + 1) : rnd() % limit;
        snprintf(msg, sizeof msg, "size %u from %zu %s", to, d.size(), o.path.c_str()); last_op = msg;
        while ((e = req(HF_SIZE, o.h, 0, to, "")) == DE_AGAIN); CHECK(!e, "size %d", e); d.resize(to); o.touched = true;
        CHECK(!req(HF_SEEK, o.h, 0, 0, ""), "seek"); o.at = 0;
    }
    else if (op < 67) { Open &o = opens[rnd() % opens.size()]; last_op = "commit"; CHECK(!req(HF_COMMIT, o.h, 0, 0, ""), "commit"); }
    else if (op < 78) { last_op = "close"; close_one(rnd() % opens.size()); }
    else if (op < 83)
    {
        string p = pick_dir() + "\\" + new_name(); if (std::count(p.begin(), p.end(), '\\') > 4 || p.size() > 250) return; last_op = "mkdir " + p; bool there = model.count(p);
        e = req(HF_MKDIR, 0, 0, stamp, p); CHECK(e == (there ? DE_ACCESS : 0), "%d", e); if (!e) model[p] = Node{ true, {}, 0x10, stamp };
    }
    else if (op < 86)
    {
        string p = pick(true); if (p.empty()) return; last_op = "rmdir " + p; e = req(HF_RMDIR, 0, 0, 0, p);
        CHECK(e == (has_children(p) ? DE_ACCESS : 0), "%d", e); if (!e) model.erase(p);
    }
    else if (op < 91)
    {
        string p = pick(false); if (p.empty()) return; last_op = "delete " + p; e = req(HF_DELETE, 0, 0, 0, p);
        CHECK(e == (in_use(p) ? DE_SHARE : model[p].attr & 1 ? DE_ACCESS : 0), "%d", e); if (!e) model.erase(p);
    }
    else if (op < 97)
    {
        string p = pick(rnd() % 4 == 0); if (p.empty() || open_under(p)) return;
        string to = rnd() % 4 == 0 ? parent(p) + "\\" + (rnd() % 2 ? upper(p.substr(p.rfind('\\') + 1)) : p.substr(p.rfind('\\') + 1)) : pick_dir() + "\\" + new_name();
        if (std::count(to.begin(), to.end(), '\\') > 5) return;
        { size_t most = 0; for (auto &x : model) if (upper(x.first).compare(0, p.size(), upper(p)) == 0) most = std::max(most, x.first.size() - p.size()); if (to.size() + most > 250) return; }
        last_op = "rename " + p + " to " + to; bool dir = model[p].dir, same_one = !strcasecmp(p.c_str(), to.c_str());
        bool inside = dir && upper(to).compare(0, p.size() + 1, upper(p) + "\\") == 0;
        int want = in_use(p) ? DE_SHARE : inside ? DE_ACCESS : model.count(to) && !same_one ? DE_ACCESS : 0;
        e = req(HF_RENAME, 0, 0, 0, p, to); CHECK(e == want, "%d want %d", e, want); if (e) return;
        std::map<string, Node, Less> n; string k = upper(p) + "\\";
        for (auto &x : model) { if (!strcasecmp(x.first.c_str(), p.c_str())) n[to] = x.second; else if (dir && upper(x.first).compare(0, k.size(), k) == 0) n[to + x.first.substr(p.size())] = x.second; else n[x.first] = x.second; }
        model.swap(n);
    }
    else
    {
        string p = pick(false); if (p.empty()) return; int a = rnd() % 8; int as = 0; for (auto &o : opens) if (!strcasecmp(o.path.c_str(), p.c_str())) as = std::max(as, o.write ? 2 : 1);
        last_op = "attrib " + p; e = req(HF_ATTR, 0, a, 0, p); CHECK(e == (as == 2 ? DE_SHARE : 0), "%d", e); if (e) return; model[p].attr = a;
        if (!as) { uint32_t w = stamp - (rnd() % 100) * 0x10000 % 0x200000; e = req(HF_TIME, 0, 0, stamp, p); CHECK(!e, "time %d", e); model[p].time = stamp; (void)w; }
    }
}
static uint32_t slots_free() { static uint8_t b[128]; usb_fs_slots(b, 128); return le32(b + 28); }
static void manifest(const char *out)
{
    FILE *f = fopen(out, "w"); for (auto &e : model) { uint32_t c = 2166136261u; for (uint8_t b : e.second.data) c = (c ^ b) * 16777619u; string p = e.first; std::replace(p.begin(), p.end(), '\\', '/'); fprintf(f, "%s\t%c\t%zu\t%08x\n", p.c_str(), e.second.dir ? 'd' : 'f', e.second.data.size(), c); } fclose(f);
}
int main(int argc, char **argv)
{
    string mode = argv[2]; int steps = atoi(argv[3]); if (getenv("LIMIT")) limit = atoi(getenv("LIMIT")); quiet = getenv("LOG") == NULL;
    fd = open(argv[1], O_RDWR); struct stat st; assert(fd >= 0 && !fstat(fd, &st)); blocks = st.st_size / 512; locked = mode == "locked";
    for (int i = 0; i < READERS; i++) s_readers[i].first = -1;
    idle(20000); assert(s_m[0] && s_m[0]->type); last_op = "start";
    if (!s_m[0]->counted) idle(200000); CHECK(s_m[0]->counted, "not counted");
    if (mode == "locked")
    {
        CHECK(req(HF_OPEN, 0x91, 0, stamp, "\\NEW") == DE_ACCESS, "create"); CHECK(req(HF_MKDIR, 0, 0, stamp, "\\ND") == DE_ACCESS, "mkdir"); uint8_t b[128]; usb_fs_slots(b, 128); CHECK(b[1] & 1, "flag"); printf("locked: ok\n"); return 0;
    }
    if (mode == "full")     // until the card is full, then delete all
    {
        uint32_t before = slots_free(); static uint8_t b[16384]; int files = 0, e = 0;
        for (; files < 4000 && !e; files++)
        {
            string p = "\\F" + std::to_string(files); e = req(HF_OPEN, 0x91, 0, stamp, p); if (e) { CHECK(e == DE_FULL || e == DE_ACCESS, "%d", e); break; } int h = ans[4]; Bytes d;
            for (int i = 0; i < 400 && !e; i++) { for (auto &x : b) x = rnd(); if (usb_fs_write(h, b, sizeof b)) { req(HF_WHY, 0, 0, 0, ""); e = le16(ans); CHECK(e == DE_FULL, "%d", e); } else d.insert(d.end(), b, b + sizeof b); }
            CHECK(!req(HF_STAT, 0, 0, 0, p), "stat"); uint32_t size = le32(ans + 12); CHECK(!req(HF_CLOSE, h, 0, stamp, ""), "close");
            req(HF_STAT, 0, 0, 0, p); size = le32(ans + 12); CHECK(size >= d.size(), "size"); (void)size; if (e) { req(HF_DELETE, 0, 0, 0, p); break; } model[p] = Node{ false, d, 0, stamp };
        }
        printf("full after %d files, free %u of %u\n", files, slots_free(), before); full_check(true);
        for (auto &x : model) CHECK(!req(HF_DELETE, 0, 0, 0, x.first), "delete"); model.clear(); printf("free again %u of %u\n", slots_free(), before); CHECK(slots_free() + 40 >= before, "lost"); manifest(argv[4]); return 0;
    }
    if (mode == "fail")     // a write that fails for good: an error, no more writes, reading goes on
    {
        for (int i = 0; i < steps; i++) step(); while (opens.size()) close_one(0);
        string p = pick(false); fail_after = rnd() % 12; fail_count = 3; int e = req(HF_OPEN, 0x92, 0, stamp, "\\Broken.bin"); int h = ans[4]; static uint8_t b[16384]; bool said = e != 0;
        for (int i = 0; i < 20 && !e; i++) if (usb_fs_write(h, b, sizeof b)) said = true; if (!e && req(HF_CLOSE, h, 0, stamp, "")) said = true;
        CHECK(said, "the failure was not told"); CHECK(req(HF_MKDIR, 0, 0, stamp, "\\ND") == DE_ACCESS, "still writes"); long w = n_writes; read_all(p, model[p].data); CHECK(w == n_writes, "wrote"); printf("fail: ok\n"); return 0;
    }
    for (int i = 0; i < steps; i++) { step(); if (i % 500 == 499) full_check(false); }
    last_op = "end"; full_check(false); while (opens.size()) close_one(0); full_check(true);
    uint32_t f = slots_free(); s_m[0]->counted = false; s_m[0]->free = s_m[0]->count_at = 0; idle(200000); uint32_t t = slots_free();
    printf("%d steps, %zu names, free kept %u counted %u, %ld reads %ld writes\n", steps, model.size(), f, t, n_reads, n_writes);
    CHECK(f - t < 200 || t - f < 200, "free count drifted");
    // Pull the card and put it in again: what is there must come from the card itself
    plugged = false; tuh_msc_umount_cb(1); idle(100); plugged = true; idle(20000); assert(s_m[0] && s_m[0]->type); full_check(true); manifest(argv[4]); return 0;
}
