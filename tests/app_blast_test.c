/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The app on the host with tests/scripts/bl1.txt: BLAST, ARP's third page. A knob turned while it is off: no hit.
 * EDIT turns it on, ALGORITHM its six layers round, K1 its TUNE, HIT's RING and SCATTER, SEND's DIST (into the
 * engine); FIRE 1/4 strikes each quarter while it plays; GLO + a white key a step on or off (and picked), GLO's keys
 * play no synth; STEP's knobs the picked step's VEL, PITCH, ROLL, SELECT another, its PROB: with FIRE STEPS they strike
 * it so (step 5 an accent, 7 semitones up, twice; step 1 never). TRACK's LENGTH 5: step 5 each five 16ths, a key past it
 * refused, SELECT inside it; DIV 1/8: each five eighths. A start with the bytes
 * a record had before NOISE had its page (each of the four kinds): its sound, steps and their values as they were, its
 * debris NOISE linked to it; with none saved: its first sound, FIRE STEPS, off; a byte out of range its first. Run by tests/run_tests.sh */
#include <unistd.h>
#define HOST_POLL_HOOK blast_poll
#include "stardistroyer.c"
static uint32_t lays, n_q = 0xFFFFu, n_st = 0xFFFFu, c0, c1, glo_voice, off_hits = 0xFFFFu, c_off, acc5, tn5, hit1, c2, n_len = 0xFFFFu, n_div = 0xFFFFu,
                off5;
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
    if (fm1_ms > 9850u && fm1_ms < 16000u && eng.bl.cnt != seen && eng.bl.step != 4u) off5++;
    if (fm1_ms == 9790u) c2 = eng.bl.cnt;
    if (fm1_ms == 13790u) { n_len = (uint16_t)(eng.bl.cnt - c2); }
    if (fm1_ms == 13900u) c2 = eng.bl.cnt;
    if (fm1_ms == 15990u) n_div = (uint16_t)(eng.bl.cnt - c2);
    seen = eng.bl.cnt;
}
__attribute__((destructor)) static void blast_check(void)
{
    uint32_t st = bl_steps(), ok_fix = 1, k;
    {                                           /* a start: its bytes from before NOISE, each kind; out of range; none */
        __typeof__(set) keep = set;
        int16_t *x = set.old.dkit.d[1].v;       /* (HIT, SEND, FOLLOW, where they were) */
        uint8_t *vel = (uint8_t *)set.old.dmore.x, *prob = (uint8_t *)set.old.dkit.d[2].v, *roll = (uint8_t *)set.old.dkit.d[3].v;
        int8_t *pit = (int8_t *)set.old.dmore.x + 16;
        uint32_t m;
        for (m = BL_MARK1; m <= BL_MARK4; m++) {   /* a kick made then: 46 Hz up 3, DECAY 70, step 3 an ACCENT, step 7
                                                   on (its values set where the record had them), HIT, SEND, FOLLOW */
            memset(&set.old, 0, sizeof set.old);
            for (k = 0; k < 8u; k++) set.old.dkit.d[0].v[k] = SD_BL_DEF[k];
            set.old.dkit.d[0].v[0] = 33; set.old.dkit.d[0].v[1] = 70;
            set.old.dkit.d[0].v[SD_BL_PUNCH] = 48;   /* (its top then) */
            set.old.dkit.d[0].level = 88; set.old.dkit.d[0].pan = -20; set.old.dkit.duck = 45;
            x[SD_BI_NOISE] = 40; x[SD_BI_COLOR] = 70; x[SD_BI_RING] = 55; x[SD_BI_SCATTER] = 30; x[SD_BI_DIST] = 25;
            x[SD_BIS] = SD_BW_ROOTB;
            for (k = 0; k < 16u; k++) { vel[k] = SD_BL_VN; prob[k] = 100; roll[k] = 1; pit[k] = 0; }
            vel[6] = 40; prob[6] = 7; roll[6] = 3; pit[6] = -5;
            set.old.dpat.s[0][0] = 2u << 4; set.old.dpat.s[0][1] = 1u << 4;
            set.bl_on = 1; set.bl_fire = SD_BF_8;
            bl_fix(m);
            ok_fix = ok_fix && set.bl_on && set.bl_fire == SD_BF_8 && set.bl.v[0] == 33 && set.bl.v[1] == 70 &&
                     set.bl.v[SD_BL_PUNCH] == SD_BL_MAX[SD_BL_PUNCH] && set.bl.pan == -20 && set.bl.duck == 45u &&
                     set.bl.level == (m == BL_MARK1 ? SD_BL_LEVEL0 : 88u) && bl_steps() == (1u << 4 | 1u << 12) &&
                     set.bl_mark == BL_MARK;
            ok_fix = ok_fix && set.bl.st[2].vel == (m > BL_MARK2 ? (uint32_t)SD_BL_VN : 100u) &&
                     set.bl.st[6].vel == (m > BL_MARK2 ? 40u : (uint32_t)SD_BL_VN) &&
                     set.bl.st[6].prob == (m > BL_MARK2 ? 7u : 100u) && set.bl.st[6].roll == (m > BL_MARK2 ? 2u : 0u) &&
                     set.bl.st[6].pit == (m > BL_MARK2 ? 7u : 12u) && set.bl.follow == (m > BL_MARK2 ? SD_BW_ROOTB : SD_BW_OFF);
            ok_fix = ok_fix && set.bl.x[SD_BI_RING] == (m == BL_MARK4 ? 55u : 0u) && set.bl.x[SD_BI_DIST] == (m > BL_MARK1 ? 25u : 0u);
            if (m == BL_MARK1) ok_fix = ok_fix && !set.bl.non && set.bl.nfire == SD_NF_STEPS;   /* (no debris then) */
            else ok_fix = ok_fix && set.bl.non && !set.bl.nfire && set.bl.x[SD_BI_NOISE] == 40u &&
                          set.bl.x[SD_BI_COLOR] == 70u && set.bl.nlen == SD_NL_DEF + 4u;   /* (linked, as it was) */
            if (!ok_fix) { printf("FAIL  BLAST: a record saved with the mark %02x read wrong\n", m); break; }
        }
        {                                       /* no debris in the record, a patch that brings it in by MOD: linked */
            static SdPatch q;
            memset(&set.old, 0, sizeof set.old);
            for (k = 0; k < 8u; k++) set.old.dkit.d[0].v[k] = SD_BL_DEF[k];
            bl_fix(BL_MARK4);
            ns_old_mod(&q);
            ok_fix = ok_fix && !set.bl.non;
            q.mod[3].src = SD_MS_LFO1; q.mod[3].dst = SD_MD_BNOISE;
            ns_old_mod(&q);
            ok_fix = ok_fix && set.bl.non && !set.bl.nfire && !set.bl.x[SD_BI_NOISE] && set.bl.nlen == SD_NL_DEF;
        }
        set = keep;                             /* today's, a byte out of range: that one its first */
        set.bl.div = 14; set.bl.ndiv = 13; set.bl.nln = 6;
        set.bl.v[0] = 99; set.bl.x[SD_BI_RING] = 200; set.bl.st[5].pit = 30; set.bl.ns[5].len = 0; set.bl_fire = 9;
        bl_fix(BL_MARK);
        ok_fix = ok_fix && set.bl.v[0] == SD_BL_DEF[0] && set.bl.x[SD_BI_RING] == SD_BI_DEF[SD_BI_RING] &&
                 set.bl.st[5].pit == 12u && set.bl.ns[5].len == 32u && !set.bl_fire && bl_steps() == st && set.bl_on &&
                 set.bl.div == 2u && set.bl.ndiv == 2u && bl_len(0) == 5u && bl_len(1) == 7u;
        bl_fix(BL_MARK5);                       /* (saved before TRACK: the rest kept, 16 16ths) */
        ok_fix = ok_fix && set.bl_mark == BL_MARK && bl_steps() == st && set.bl.st[4].pit == 19u && bl_len(0) == 16u &&
                 bl_len(1) == 16u && set.bl.div == 2u && set.bl.ndiv == 2u;
        bl_fix(0);                              /* none saved */
        ok_fix = ok_fix && !set.bl_on && !bl_steps() && set.bl.level == SD_BL_LEVEL0 && !set.bl.non && set.bl.nfire == SD_NF_STEPS &&
                 bl_len(0) == 16u && set.bl.div == 2u;
        set = keep;
    }
    const uint8_t *x = set.bl.x;
    uint32_t ok_x = x[SD_BI_RING] > 0 && x[SD_BI_RING] <= 100 && x[SD_BI_SCATTER] > 0 && x[SD_BI_DIST] > 0 &&
                    !x[SD_BI_RSEND] && eng.bl.x[SD_BI_RING] == x[SD_BI_RING] && eng.bl.x[SD_BI_DIST] == x[SD_BI_DIST];
    if (page != PAGE_BLAST || !set.bl_on || !eng.bl.on || lays != 63u || pg_lay[PAGE_BLAST] != LB_SOUND || !ok_x ||
        set.bl.v[SD_BL_TUNE] != SD_BL_DEF[SD_BL_TUNE] + 3 || set.bl_fire != SD_BF_STEPS || n_q < 4u || n_q > 5u ||
        st != (1u | 1u << 8) || set.bl.st[4].vel != 100u || set.bl.st[4].pit != 19u || set.bl.st[4].roll != 1u || set.bl.st[0].prob ||
        n_st < 3u || n_st > 5u || acc5 < 3u || tn5 < 3u || hit1 || off_hits || glo_voice || !ok_fix ||
        set.bl_mark != BL_MARK || n_len < 12u || n_len > 14u || n_div < 2u || n_div > 4u || off5 || bl_len(0) != 5u ||
        set.bl.div != 4u || eng.bl.rlen[0] != 5u || eng.bl.rdiv[0] != 5u || bl_at(0) > 4u) {
        printf("FAIL  BLAST: page %u, on %u/%u, layers seen %x (want 3f), the last %u (BODY), RING %d SCATTER %d DIST %d "
               "(%u), TUNE %d (want %d), FIRE %u (STEPS), hits at 1/4 in 2 s %u (4..5), the steps %08x (1 and 5 on), "
               "step 5 VEL %u PITCH %d ROLL %u, step 1 PROB %u, hits from them in 4 s %u (3..5: step 5 twice a bar), "
               "accents %u at +7 %u (3..), step 1's %u (0), hits while off %u, a GLO key played the synth %u, the "
               "start's fix %u, the mark %02x; LENGTH %u (5) %u hits in 4 s (12..14), DIV %u (4) %u in 2 s (2..4), off "
               "step 5 %u\n", page, set.bl_on, eng.bl.on, lays, pg_lay[PAGE_BLAST], x[SD_BI_RING],
               x[SD_BI_SCATTER], x[SD_BI_DIST], ok_x, set.bl.v[SD_BL_TUNE], SD_BL_DEF[SD_BL_TUNE] + 3,
               set.bl_fire, n_q, st, set.bl.st[4].vel, set.bl.st[4].pit - 12, set.bl.st[4].roll + 1u, set.bl.st[0].prob, n_st, acc5, tn5, hit1, off_hits,
               glo_voice, ok_fix, set.bl_mark, bl_len(0), n_len, set.bl.div, n_div, off5);
        fflush(stdout);
        _exit(1);
    }
    printf("ok    BLAST: silent while off, EDIT, its six layers round, TUNE, RING %d SCATTER %d DIST %d; 1/4 strikes each "
           "quarter (%u in 2 s), GLO + keys its steps, STEP's VEL PITCH ROLL PROB as they strike (%u in 4 s, %u accented "
           "at +7); LENGTH 5 (%u) and DIV 1/8 (%u); a start's old bytes made its own\n", x[SD_BI_RING], x[SD_BI_SCATTER],
           x[SD_BI_DIST], n_q, n_st, acc5, n_len, n_div);
}
