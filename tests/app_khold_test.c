/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* HOLD on the keys (2026-11-27) on the host with tests/scripts/khold1.txt: GLO + SEL switches HOLD (ARP's, one
 * switch) and not the voices; a key let go goes on while it is on, and is let go when it goes off; SEL alone still
 * the voices. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK kh_poll
#include "stardistroyer.c"
enum { KH_N = 5 };
static const uint32_t KH_AT[KH_N] = {1650, 1850, 2400, 2700, 2900};
static struct { uint32_t hold, ehold, mode, gates; char msg[40]; } kh[KH_N];
static void kh_poll(void)
{
    uint32_t i, v, g;
    for (i = 0; i < KH_N; i++)
        if (fm1_ms == KH_AT[i]) {
            for (g = 0, v = 0; v < eng.nvoices; v++) g += eng.voice[v].gate;
            kh[i].hold = set.ahold; kh[i].ehold = eng.arp_hold; kh[i].mode = set.mode; kh[i].gates = g;
            snprintf(kh[i].msg, sizeof kh[i].msg, "%s", msg_txt ? msg_txt : "");
        }
}
#define KH_CHECK(c, ...) do { if (!(c)) { printf("FAIL  KHOLD: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void kh_check(void)
{
    uint32_t bad = 0;
    KH_CHECK(!kh[0].hold && !kh[0].gates, "at the start: HOLD %u, %u voices on", kh[0].hold, kh[0].gates);
    KH_CHECK(kh[1].hold && kh[1].mode == kh[0].mode && !strcmp(kh[1].msg, "HOLD ON"),
             "GLO + SEL: HOLD %u, the voices %u -> %u, said '%s'", kh[1].hold, kh[0].mode, kh[1].mode, kh[1].msg);
    KH_CHECK(kh[2].ehold && kh[2].gates == 1u, "HOLD: the key let go, %u voices on (the engine's HOLD %u)", kh[2].gates,
             kh[2].ehold);
    KH_CHECK(!kh[3].hold && !kh[3].ehold && !kh[3].gates && !strcmp(kh[3].msg, "HOLD OFF"),
             "GLO + SEL again: HOLD %u, %u voices on, said '%s'", kh[3].hold, kh[3].gates, kh[3].msg);
    KH_CHECK(!kh[4].hold && kh[4].mode == (kh[0].mode + 1u) % SD_MODES, "SEL alone: the voices %u -> %u, HOLD %u",
             kh[0].mode, kh[4].mode, kh[4].hold);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    HOLD on GLO + SEL: a key let go goes on, off lets it go; SEL alone the voices\n");
}
