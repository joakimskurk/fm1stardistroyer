/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The hint over RADAR's picture (2026-12-04, the user on 0.5-beta: "OFF: EDIT TURNS IT ON" on the RADAR page
 * flickers): the picture's foot and the hint were sent one after the other every frame, so the hint's row showed the
 * one, then the other. On the host with tests/scripts/flick1.txt (the RADAR page, RADAR off): while nothing changes
 * the hint's row holds still, and what it shows is the hint. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_BLIT_HOOK fl_blit
#include "stardistroyer.c"
static uint32_t fl_blits, fl_changes, fl_last;
static uint32_t fl_row_hash(void)
{
    uint32_t h = 2166136261u, i;
    for (i = Y_HINT * 240u; i < (Y_HINT + 16u) * 240u; i++) h = (h ^ fb[i]) * 16777619u;
    return h;
}
static void fl_blit(uint32_t y, uint32_t h)
{
    uint32_t r;
    if (fm1_ms < 5000u || fm1_ms > 6000u || y + h <= Y_HINT || y >= Y_HINT + 16u) return;
    fl_blits++;
    r = fl_row_hash();
    if (fl_last && r != fl_last) fl_changes++;
    fl_last = r;
}
__attribute__((destructor)) static void fl_check(void)
{
    uint32_t bad = 0, i, same = 1, ink = 0;
    if (!(page == 4u && dmod == DMOD_TUR && !SD_TUR_ON(&pat))) { printf("FAIL  FLICK: not on RADAR, off\n"); _exit(1); }
    draw_hint();                                /* (the hint as it is now, in the canvas: is it what the row shows?) */
    for (i = 0; i < 240u * 16u; i++) {
        uint16_t c = (uint16_t)(cv_px[i] >> 8 | cv_px[i] << 8);
        same &= fb[Y_HINT * 240u + i] == c;
        ink += c != C_BG;
    }
    if (fl_changes) { printf("FAIL  FLICK: the hint's row changed %u times in a second, nothing else did (%u blits)\n", fl_changes, fl_blits); bad = 1; }
    if (!same || !ink) { printf("FAIL  FLICK: the hint's row is not the hint (%s)\n", ink ? "another picture" : "the hint blank"); bad = 1; }
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    RADAR off: the hint over the picture's foot holds still (%u blits of its row in a second)\n", fl_blits);
}
