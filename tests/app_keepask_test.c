/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* REC on ARP: KEEP into an empty SEQ track by itself, else asked which (2026-12-04, the user: KEEP wrote over a
 * sequence long in the making; "auto into an empty SEQ, else a choice"). On the host with tests/scripts/keep1.txt:
 * REC with B empty keeps in B at once; with both full it asks (draw_keep, SEQ A picked), OCT- says no and leaves the
 * octave; ALGO picks B without moving the layer; the bar REC heard is held while asked (other keys meanwhile); REC
 * again keeps in B, OCT+ in A, UNDO with the one before. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK ka_poll
#include "stardistroyer.c"
enum { KA_N = 7 };
static const uint32_t KA_AT[KA_N] = {3900, 4300, 5200, 5700, 6300, 7200, 7900};
static struct { uint32_t asked, to, frz, lay, oct; SdPattern a, b; char msg[40]; } ka[KA_N];
static uint8_t ka_nt[2][SD_PSTEPS], ka_vl[2][SD_PSTEPS];
static void ka_poll(void)
{
    uint32_t i;
    if (fm1_ms == 6050 || fm1_ms == 6950)
        (void)sd_arp_keep(&eng, sd_arp_keep_len(set.adiv % SD_SDIVS), ka_nt[fm1_ms > 6500u], ka_vl[fm1_ms > 6500u]);
    for (i = 0; i < KA_N; i++)
        if (fm1_ms == KA_AT[i]) {
            ka[i].asked = keep_ask_at != 0; ka[i].to = keep_to; ka[i].frz = eng.arp_hfrz; ka[i].lay = lay();
            ka[i].oct = set.oct;
            ka[i].a = eng.t[0].pat; ka[i].b = eng.t[1].pat;
            snprintf(ka[i].msg, sizeof ka[i].msg, "%s", msg_txt ? msg_txt : "");
        }
}
static uint32_t same(const SdPattern *x, const SdPattern *y) { return !memcmp(x, y, sizeof *x); }
#define KA_CHECK(c, ...) do { if (!(c)) { printf("FAIL  KEEP: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void ka_check(void)
{
    uint32_t bad = 0;
    KA_CHECK(!ka[1].asked && same(&ka[1].a, &ka[0].a) && !same(&ka[1].b, &ka[0].b) && !strncmp(ka[1].msg, "KEPT IN SEQ B", 13),
             "B empty: straight into B (asked %u, A as it was %u, B new %u, said '%s')", ka[1].asked,
             same(&ka[1].a, &ka[0].a), !same(&ka[1].b, &ka[0].b), ka[1].msg);
    KA_CHECK(ka[2].asked && ka[2].to == 0u && ka[2].frz && same(&ka[2].a, &ka[1].a) && same(&ka[2].b, &ka[1].b),
             "both with notes: asked %u, SEQ A picked %u, ring held %u, A and B as they were %u", ka[2].asked,
             ka[2].to == 0u, ka[2].frz, same(&ka[2].a, &ka[1].a) && same(&ka[2].b, &ka[1].b));
    KA_CHECK(!ka[3].asked && !ka[3].frz && ka[3].oct == ka[2].oct && same(&ka[3].a, &ka[1].a) && same(&ka[3].b, &ka[1].b),
             "OCT-: no (asked %u, ring held %u, octave moved %u, A and B as they were %u)", ka[3].asked, ka[3].frz,
             ka[3].oct != ka[2].oct, same(&ka[3].a, &ka[1].a) && same(&ka[3].b, &ka[1].b));
    KA_CHECK(ka[4].asked && ka[4].to == 1u && ka[4].lay == ka[3].lay, "ALGO picks SEQ B (asked %u, B %u, layer kept %u)",
             ka[4].asked, ka[4].to == 1u, ka[4].lay == ka[3].lay);
    KA_CHECK(!memcmp(ka_nt[0], ka_nt[1], sizeof ka_nt[0]) && !memcmp(ka_vl[0], ka_vl[1], sizeof ka_vl[0]),
             "asked: the bar REC heard held, other keys meanwhile");
    KA_CHECK(!ka[5].asked && !ka[5].frz && same(&ka[5].a, &ka[1].a) && seq_has_undo && !strncmp(ka[5].msg, "KEPT IN SEQ B", 13),
             "REC again: kept in B (asked %u, ring held %u, A as it was %u, said '%s')", ka[5].asked, ka[5].frz,
             same(&ka[5].a, &ka[1].a), ka[5].msg);
    KA_CHECK(!ka[6].asked && !same(&ka[6].a, &ka[1].a) && ka[6].oct == ka[2].oct && !strncmp(ka[6].msg, "KEPT IN SEQ A", 13),
             "OCT+: kept in A (A new %u, octave moved %u, said '%s')", !same(&ka[6].a, &ka[1].a), ka[6].oct != ka[2].oct,
             ka[6].msg);
    KA_CHECK(seq_has_undo && same(&seq_undo, &ka[1].a), "UNDO has SEQ A before the keep");
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    KEEP: an empty track by itself; both with notes asked (OCT- no, ALGO picks, REC or OCT+ keeps, the bar held)\n");
}
