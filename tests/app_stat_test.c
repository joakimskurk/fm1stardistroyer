/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* Two things the video of SINGULARITY played by hand showed (2026-12-05). The status line: the arp's HOLD ran into the
 * mode in POLY ("HOLIPOLY"); now the mode gives way where both cannot fit (POLY's four boxes say it), and stays where
 * they can (DUO, HOLD off). A greyed knob's message (RADAR OFF: EDIT TURNS IT ON) stayed after EDIT turned RADAR on;
 * now it goes once its why is gone. On the host with tests/scripts/stat1.txt. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK st_poll
#include "stardistroyer.c"
enum { ST_POLY_HOLD, ST_DUO_HOLD, ST_POLY, ST_N };
static struct { int32_t r0, r1, ice_in_hold, ice_between; } st[ST_N];
static uint32_t st_said, st_gone, st_on;
static char st_msg[40];
static uint32_t st_red(uint16_t px)            /* (the canvas holds the LCD's byte order; the text's edges blended) */
{
    uint32_t c = swap16(px), r = c >> 11, g = c >> 5 & 63u, b = c & 31u;
    return r >= 20u && g < 24u && b < 14u;
}
static uint32_t st_ice(uint16_t px)             /* (C_ICE's core, not C_ICE_D's) */
{
    uint32_t c = swap16(px), r = c >> 11, g = c >> 5 & 63u, b = c & 31u;
    return r >= 20u && g >= 48u && b >= 24u;
}
static void st_draw(uint32_t mode, uint32_t hold)
{
    uint32_t k, x, y, idx = mode == SD_MODE_DUO ? ST_DUO_HOLD : hold ? ST_POLY_HOLD : ST_POLY;
    uint32_t boxes = mode == SD_MODE_POLY ? 4u : 2u, bx = 236u - 12u * boxes;
    set.ahold = (uint8_t)hold; set.bpm = 120; set.oct = (uint8_t)-2;
    eng.mode_on = (uint8_t)mode;
    for (k = 0; k < SD_SRCS; k++) eng.quota[k] = 0;
    eng.quota[SD_SRC_HAND] = (uint8_t)boxes;
    draw_status();
    st[idx].r0 = 999; st[idx].r1 = -1;
    for (y = 0; y < 18u; y++)
        for (x = 20; x < 240u; x++)
            if (st_red(cv_px[y * 240u + x])) {
                if ((int32_t)x < st[idx].r0) st[idx].r0 = (int32_t)x;
                if ((int32_t)x > st[idx].r1) st[idx].r1 = (int32_t)x;
            }
    for (y = 0; y < 18u; y++)
        for (x = 20; x < bx; x++)
            if (st_ice(cv_px[y * 240u + x])) {
                if ((int32_t)x >= st[idx].r0 - 2 && (int32_t)x <= st[idx].r1 + 2) st[idx].ice_in_hold++;
                if ((int32_t)x > (hold ? st[idx].r1 + 2 : 130)) st[idx].ice_between++;
            }
}
static void st_poll(void)
{
    if (fm1_ms == 3000) {
        uint8_t ah = set.ahold, bpm = set.bpm, oct = set.oct, mo = eng.mode_on, q[SD_SRCS];
        memcpy(q, (const void *)eng.quota, sizeof q);
        st_draw(SD_MODE_POLY, 1); st_draw(SD_MODE_DUO, 1); st_draw(SD_MODE_POLY, 0);
        set.ahold = ah; set.bpm = bpm; set.oct = oct; eng.mode_on = mo;
        memcpy((void *)eng.quota, q, sizeof q);
    }
    if (fm1_ms == 4600) { st_said = msg_txt == kn_said; snprintf(st_msg, sizeof st_msg, "%s", msg_txt ? msg_txt : ""); }
    if (fm1_ms == 4950) { st_on = SD_TUR_ON(&pat) != 0; st_gone = msg_txt != kn_said; }
}
#define ST_CHECK(c, ...) do { if (!(c)) { printf("FAIL  STATUS: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void st_check(void)
{
    uint32_t bad = 0;
    ST_CHECK(st[ST_POLY_HOLD].r1 >= 0 && !st[ST_POLY_HOLD].ice_in_hold,
             "POLY with HOLD, 120 BPM OCT-2: HOLD drawn (%d..%d) and nothing over it (%d pixels)", st[ST_POLY_HOLD].r0,
             st[ST_POLY_HOLD].r1, st[ST_POLY_HOLD].ice_in_hold);
    ST_CHECK(st[ST_DUO_HOLD].r1 >= 0 && !st[ST_DUO_HOLD].ice_in_hold && st[ST_DUO_HOLD].ice_between,
             "DUO with HOLD: HOLD clear (%d pixels over it) and DUO still written (%d pixels)", st[ST_DUO_HOLD].ice_in_hold,
             st[ST_DUO_HOLD].ice_between);
    ST_CHECK(st[ST_POLY].r1 < 0 && st[ST_POLY].ice_between, "POLY without HOLD: no HOLD (%d), POLY written (%d pixels)",
             st[ST_POLY].r1, st[ST_POLY].ice_between);
    ST_CHECK(st_said && !strncmp(st_msg, "RADAR OFF", 9), "K1 on RADAR off: its why said ('%s')", st_msg);
    ST_CHECK(st_on && st_gone, "EDIT: RADAR on (%u) and the message gone (%u)", st_on, st_gone);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    STATUS: HOLD and the mode never overlap (POLY gives way, DUO kept); RADAR OFF's message goes with EDIT\n");
}
