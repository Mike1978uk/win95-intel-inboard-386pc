/* Tests the firmware's reading of a printer's multicast DNS reply (patch 0093) on a Windows PC: a real
 * reply, every cut-off length of it, and 2,000,000 damaged copies. Each copy ends against a page that
 * faults, so reading one byte too many stops the test.
 *   python ..\find_printer.py -save reply.bin
 *   gcc -O1 -I <BlueSCSI-v2>/src/proxy mdns_test.c <BlueSCSI-v2>/src/proxy/mdns_answer.c -o mdns_test.exe
 *   mdns_test reply.bin          exit code 0 = passed */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "mdns_answer.h"

#define ID 0x5160           /* as sent by find_printer.py */

static uint8_t *edge(size_t n)
{
    static uint8_t *page;
    DWORD old;
    if (!page) {
        page = VirtualAlloc(0, 8192, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        VirtualProtect(page + 4096, 4096, PAGE_NOACCESS, &old);
    }
    return page + 4096 - n;
}

int main(int argc, char **argv)
{
    static uint8_t reply[2000];
    uint8_t q[64], *x;
    char name[40], cut[6];
    size_t n, i, m;
    unsigned readable = 0;
    long k;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;

    if (!f) { puts("usage: mdns_test reply.bin"); return 2; }
    n = fread(reply, 1, sizeof(reply), f);
    fclose(f);
    if (!mdns_answer(reply, n, ID, name, sizeof(name))) { puts("FAIL: the real reply was not understood"); return 1; }
    printf("%u bytes from \"%s\"\n", (unsigned)n, name);
    if (!mdns_answer(reply, n, ID, cut, sizeof(cut)) || strncmp(cut, name, 5) || strlen(cut) > 5) { puts("FAIL: long name not cut"); return 1; }
    if (mdns_answer(reply, n, 0x1234, name, sizeof(name))) { puts("FAIL: took an answer to another question"); return 1; }
    if (mdns_answer(q, mdns_question(q, sizeof(q), ID), ID, name, sizeof(name))) { puts("FAIL: took a question for an answer"); return 1; }
    for (i = 0; i < n; i++) { x = edge(i); memcpy(x, reply, i); mdns_answer(x, i, ID, name, sizeof(name)); }
    srand(5160);
    for (k = 0; k < 2000000; k++) {
        m = 12 + rand() % (n - 11);
        x = edge(m);
        memcpy(x, reply, m);
        for (i = rand() % 6 + 1; i--; ) x[rand() % m] = (uint8_t)rand();
        name[0] = 0;
        readable += mdns_answer(x, m, ID, name, sizeof(name));
        if (strlen(name) > 39) { puts("FAIL: name too long"); return 1; }
    }
    printf("PASS: 2000000 damaged replies, no fault (%u still readable)\n", readable);
    return 0;
}
