/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The app on the host with tests/scripts/bl1.txt: BLAST, ARP's third page. A knob turned while it is off: no hit.
 * EDIT turns it on, ALGORITHM its six layers round, K1 its TUNE, HIT's NOISE and SCATTER, SEND's DIST (into the
 * engine); FIRE 1/4 strikes each quarter while it plays; GLO + a white key a step on or off (and picked), GLO's keys
 * play no synth; STEP's knobs the picked step's VEL, PITCH, ROLL, SELECT another, its PROB: with FIRE STEPS they strike
 * it so (step 5 an accent, 7 semitones up, twice; step 1 never). A start with its bytes from before it (or out of
 * range): its first sound, FIRE STEPS, a RADAR step on; saved before HIT and SEND: theirs at their first; saved before
 * the steps' values: an ACCENT a step at VEL 100, the others 78 %. Run by tests/run_tests.sh */
#include <unistd.h>
#define HOST_POLL_HOOK blast_poll
#include "stardistroyer.c"
static uint32_t lays, n_q = 0xFFFFu, n_st = 0xFFFFu, c0, c1, glo_voice, off_hits = 0xFFFFu, c_off, acc5, tn5, hit1;
static void blast_poll(void)
{
    static uint16_t seen;
    if (page == PAGE_BLAST) lays |= 1u << pg_lay[PAGE_BLAST];
    if (fm1_ms == 1940u) c_off = eng.bl.cnt;
    if (fm1_ms == 2090u) off_hits = (uint16_t)(eng.bl.cnt - c_off);
    if (fm1_ms == 2600u) c0 = eng.bl.cnt;
    if (fm1_ms == 4600u) n_q = (uint16_t)(eng.bl.cnt - c0);
    if (fm1_ms == 5300u) c1 = eng.bl.cnt;
    if (fm1_ms == 9300u) n_st = (uint16_t)(eng.bl.cnt - c1);
    if (fm1_ms > 4850u && fm1_ms < 5050u && eng.hand_n) glo_voice = 1;   /* (GLO's keys: no synth note) */
    if (fm1_ms > 5300u && fm1_ms < 9300u && eng.bl.cnt != seen) {   /* (each hit: its step, accent, pitch) */
        if (eng.bl.step == 4u) { acc5 += eng.bl.acc; tn5 += eng.bl.tn == 7; }
        if (eng.bl.step == 0u) hit1++;
    }
    seen = eng.bl.cnt;
}
__attribute__((destructor)) static void blast_check(void)
{
    uint32_t st = bl_steps(), ok_fix;
    {                                           /* a start: its bytes from before it, or out of range */
        __typeof__(set) keep = set;
        set.dkit.d[0].v[0] = 99;
        set.bl_fire = 9;
        set.dpat.s[0][1] = 3u;                  /* (step 4 RADAR, as the drums had it) */
        bl_fix(0);
        ok_fix = set.dkit.d[0].v[0] == SD_BL_DEF[0] && set.dkit.d[0].level == SD_BL_LEVEL0 && set.bl_fire == 0u &&
                 SD_BL_STEP(bl_steps(), 4) == 1u;
        set.bl_on = 1;
        bl_fix(1);
        ok_fix = ok_fix && !set.bl_on && !bl_steps();
        set.dkit.d[1].v[SD_BI_RING] = 300;      /* (out of range: its first) */
        set.dkit.d[1].v[SD_BI_NOISE] = 40;
        bl_fix(0);
        ok_fix = ok_fix && set.dkit.d[1].v[SD_BI_RING] == SD_BI_DEF[SD_BI_RING] && set.dkit.d[1].v[SD_BI_NOISE] == 40;
        set.dkit.d[1].v[SD_BI_COLOR] = 7;       /* (saved before HIT: the old drums' bytes) */
        set.bl_on = 1;
        bl_fix(2);
        ok_fix = ok_fix && set.dkit.d[1].v[SD_BI_COLOR] == SD_BI_DEF[SD_BI_COLOR] && !set.dkit.d[1].v[SD_BI_NOISE] &&
                 set.bl_on;
        bl_steps_put(SD_BL_SET(SD_BL_SET(0u, 2, 2u), 6, 1u));   /* (saved before the steps' values: 3 an ACCENT) */
        BL_SVEL[2] = 0; BL_SPRB[6] = 7; BL_SROL[6] = 9;
        bl_fix(3);
        ok_fix = ok_fix && SD_BL_STEP(bl_steps(), 2) == 1u && BL_SVEL[2] == 100u && BL_SVEL[6] == SD_BL_VN &&
                 BL_SPRB[6] == 100u && BL_SROL[6] == 1u && !BL_SPIT[6];
        set.dkit.d[1].v[SD_BI_RING] = 55;       /* (saved before RING: TAIL's byte; the rest kept) */
        BL_SVEL[2] = 40; BL_FOLLOW = SD_BW_ROOTB;
        bl_fix(4);
        ok_fix = ok_fix && !set.dkit.d[1].v[SD_BI_RING] && BL_SVEL[2] == 40u && BL_FOLLOW == SD_BW_ROOTB &&
                 set.dkit.d[1].v[SD_BI_NOISE] == 0;
        set = keep;
    }
    const int16_t *x = set.dkit.d[1].v;
    uint32_t ok_x = x[SD_BI_NOISE] > 0 && x[SD_BI_NOISE] <= 100 && x[SD_BI_SCATTER] > 0 && x[SD_BI_DIST] > 0 &&
                    !x[SD_BI_RING] && eng.bl.x[SD_BI_NOISE] == x[SD_BI_NOISE] && eng.bl.x[SD_BI_DIST] == x[SD_BI_DIST];
    if (page != PAGE_BLAST || !set.bl_on || !eng.bl.on || lays != 63u || pg_lay[PAGE_BLAST] != LB_SOUND || !ok_x ||
        set.dkit.d[0].v[SD_BL_TUNE] != SD_BL_DEF[SD_BL_TUNE] + 3 || set.bl_fire != SD_BF_STEPS || n_q < 4u || n_q > 5u ||
        st != (1u | 1u << 8) || BL_SVEL[4] != 100u || BL_SPIT[4] != 7 || BL_SROL[4] != 2u || BL_SPRB[0] ||
        n_st < 3u || n_st > 5u || acc5 < 3u || tn5 < 3u || hit1 || off_hits || glo_voice || !ok_fix ||
        set.bl_mark != BL_MARK) {
        printf("FAIL  BLAST: page %u, on %u/%u, layers seen %x (want 3f), the last %u (BLAST), NOISE %d SCATTER %d DIST %d "
               "(%u), TUNE %d (want %d), FIRE %u (STEPS), hits at 1/4 in 2 s %u (4..5), the steps %08x (1 and 5 on), "
               "step 5 VEL %u PITCH %d ROLL %u, step 1 PROB %u, hits from them in 4 s %u (3..5: step 5 twice a bar), "
               "accents %u at +7 %u (3..), step 1's %u (0), hits while off %u, a GLO key played the synth %u, the "
               "start's fix %u, the mark %02x\n", page, set.bl_on, eng.bl.on, lays, pg_lay[PAGE_BLAST], x[SD_BI_NOISE],
               x[SD_BI_SCATTER], x[SD_BI_DIST], ok_x, set.dkit.d[0].v[SD_BL_TUNE], SD_BL_DEF[SD_BL_TUNE] + 3,
               set.bl_fire, n_q, st, BL_SVEL[4], BL_SPIT[4], BL_SROL[4], BL_SPRB[0], n_st, acc5, tn5, hit1, off_hits,
               glo_voice, ok_fix, set.bl_mark);
        fflush(stdout);
        _exit(1);
    }
    printf("ok    BLAST: silent while off, EDIT, its six layers round, TUNE, NOISE %d SCATTER %d DIST %d; 1/4 strikes each "
           "quarter (%u in 2 s), GLO + keys its steps, STEP's VEL PITCH ROLL PROB as they strike (%u in 4 s, %u accented "
           "at +7); a start's old bytes made its own\n", x[SD_BI_NOISE], x[SD_BI_SCATTER], x[SD_BI_DIST], n_q, n_st, acc5);
}
