/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* SETUP's RESYNC on the host. tests/scripts/rs1.txt: none saved, MASTER; MORE's K1 steps OFF, MASTER .. 8 BAR, no
 * wrap, the engine with it; kept in the flash; the demo plays with OFF (a fresh engine's), and after it the setting is
 * the engine's again. With -DRS_OLD and tests/scripts/rs2.txt: a settings record from before RESYNC (its pad byte 0,
 * CLICK PLAY and MASTER B in it) loads whole, RESYNC at its default, MASTER. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK rs_poll
#include "stardistroyer.c"
#ifdef RS_OLD
__attribute__((constructor)) static void rs_old_record(void)   /* the record as saved before RESYNC */
{
    __typeof__(set) s = set;
    s.click = 2; s.master = 1; s.resync = 0;
    host_save(host_set, SECTOR_MAX, &s, sizeof s, "settings", 0);
}
enum { RS_N = 1 };
static const uint32_t RS_AT[RS_N] = {2000};
#else
enum { RS_N = 9 };
static const uint32_t RS_AT[RS_N] = {1950, 2200, 2400, 2600, 2800, 3000, 5400, 8000, 9900};
#endif
static struct { uint32_t set, eng, lay, saved, demo; char nm[8], v[8]; } rs[RS_N];
static void rs_poll(void)
{
    uint32_t i;
    for (i = 0; i < RS_N; i++)
        if (fm1_ms == RS_AT[i]) {
            __typeof__(set) s;
            rs[i].set = set.resync; rs[i].eng = eng.rs_mode; rs[i].lay = lay(); rs[i].demo = demo_st;
            rs[i].saved = settings_load(&s, sizeof s) ? 0xFFu : s.resync;
            if (page == PAGE_SETUP && !demo_st) {
                knobs_of();
                snprintf(rs[i].nm, sizeof rs[i].nm, "%s", kn[0].nm ? kn[0].nm : "-");
                snprintf(rs[i].v, sizeof rs[i].v, "%s", kn[0].v);
            }
        }
}
#define RS_CHECK(c, ...) do { if (!(c)) { printf("FAIL  RESYNC: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void rs_check(void)
{
    uint32_t bad = 0;
#ifdef RS_OLD
    RS_CHECK(rs[0].set == 1u + SD_RS_MASTER && rs[0].eng == SD_RS_MASTER && set.click == 2u && set.master == 1u,
             "a record from before it: RESYNC %u (engine %u), CLICK %u, MASTER %u (want MASTER, PLAY, B)", rs[0].set,
             rs[0].eng, set.click, set.master);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    SETUP's RESYNC: a settings record from before it loads whole (CLICK, MASTER kept), RESYNC MASTER\n");
#else
    static const uint8_t WANT[6] = {SD_RS_MASTER, SD_RS_OFF, SD_RS_MASTER, SD_RS_OFF, SD_RS_BAR8, SD_RS_MASTER};
    uint32_t i;
    for (i = 0; i < 6u; i++)
        RS_CHECK(rs[i].set == 1u + WANT[i] && rs[i].eng == WANT[i] && rs[i].lay == LU_MORE && !strcmp(rs[i].nm, "RESYNC") &&
                 !strcmp(rs[i].v, RSY_NAME[WANT[i]]),
                 "at %u ms: %u (engine %u, layer %u, K1 %s %s), want %s", RS_AT[i], rs[i].set, rs[i].eng, rs[i].lay,
                 rs[i].nm, rs[i].v, RSY_NAME[WANT[i]]);
    RS_CHECK(rs[6].saved == 1u + SD_RS_MASTER, "kept: the flash has %u (want MASTER, %u)", rs[6].saved, 1u + SD_RS_MASTER);
    RS_CHECK(rs[7].demo == DEMO_PLAY && rs[7].eng == SD_RS_OFF && rs[7].set == 1u + SD_RS_MASTER,
             "the demo: state %u, the engine's RESYNC %u (want OFF), the setting %u", rs[7].demo, rs[7].eng, rs[7].set);
    RS_CHECK(!rs[8].demo && rs[8].eng == SD_RS_MASTER, "after the demo: state %u, the engine's RESYNC %u (want MASTER)",
             rs[8].demo, rs[8].eng);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    SETUP's RESYNC: MASTER at first, MORE's K1 OFF .. 8 BAR (no wrap), kept; the demo plays with OFF\n");
#endif
}
