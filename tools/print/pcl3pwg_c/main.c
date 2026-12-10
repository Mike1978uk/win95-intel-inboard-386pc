/* Host test driver: feeds a PCL3 file to the converter in random-size chunks. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pcl3pwg.h"

static int sink(void *user, const uint8_t *buf, size_t len)
{
    return fwrite(buf, 1, len, (FILE *)user) == len ? 0 : 1;
}

/* Fixed generator so a failure reproduces. */
static uint32_t rnd(uint32_t *s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

int main(int argc, char **argv)
{
    unsigned dpi = 360, maxchunk = 700;
    uint32_t seed = 12345;
    pcl3pwg ctx;
    FILE *in, *out;
    size_t need;
    void *work;
    uint8_t buf[700];
    int i, rc = 0;

    if (argc < 3) {
        fprintf(stderr, "usage: %s IN.PRN OUT.pwg [--dpi 300|360] [--seed N] [--chunk MAX]\n", argv[0]);
        return 2;
    }
    for (i = 3; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--dpi")) dpi = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--seed")) seed = (uint32_t)atol(argv[i + 1]);
        else if (!strcmp(argv[i], "--chunk")) maxchunk = (unsigned)atoi(argv[i + 1]);
    }
    if (maxchunk < 1 || maxchunk > sizeof buf)
        maxchunk = sizeof buf;
    need = pcl3pwg_work_size(dpi);
    work = malloc(need + 8);
    in = fopen(argv[1], "rb");
    out = fopen(argv[2], "wb");
    if (!work || !in || !out || pcl3pwg_init(&ctx, work, need, dpi, sink, out)) {
        fprintf(stderr, "setup failed\n");
        return 2;
    }
    for (;;) {
        size_t want = 1 + rnd(&seed) % maxchunk, n = fread(buf, 1, want, in);
        if (!n)
            break;
        if (pcl3pwg_feed(&ctx, buf, n)) { rc = 1; break; }
    }
    if (pcl3pwg_finish(&ctx))
        rc = 1;
    fclose(out);
    printf("%s: struct %zu + work %zu = %zu bytes\n", argv[1], sizeof ctx, need, sizeof ctx + need);
    return rc;
}
