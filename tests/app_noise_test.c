/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The app on the host with tests/scripts/ns1.txt: NOISE, ARP's fourth page. A knob turned while it is off: no hit. EDIT
 * turns it on; GLO + a white key a step of its own on (and picked, and heard); STEP's knobs the step's VEL, DECAY, COLOR
 * and ROLL, into the engine; it plays its steps with BLAST off (step 5 twice); FIRE 1/8 strikes the eighths; LINK with
 * BLAST off nothing, with BLAST at each 1/4 the kick's own (no hit of its own voice); off, the kick alone; TRACK its own LENGTH and DIV. Its settings
 * in the settings' bytes: read back as they were. MOD's list names its three. Run by tests/run_tests.sh */
#include <unistd.h>
#define HOST_POLL_HOOK noise_poll
#include "stardistroyer.c"
static uint32_t off_hits = 0xFFFFu, set_hits, n_st = 0xFFFFu, at5, at13, other, n_8 = 0xFFFFu, n_lk = 0xFFFFu, k_lk, lk_no, off_no, c0, kc;
static uint8_t s13_len, s13_col;
static uint32_t since(uint32_t *c) { uint32_t n = (uint16_t)(eng.bl.ncnt - *c); *c = eng.bl.ncnt; return n; }
static void noise_poll(void)
{
    static uint16_t seen;
    if (fm1_ms == 2040u) c0 = eng.bl.ncnt;
    if (fm1_ms == 2290u) off_hits = since(&c0);
    if (fm1_ms == 3350u) set_hits = since(&c0);
    if (fm1_ms == 3390u) c0 = eng.bl.ncnt;
    if (fm1_ms == 7390u) n_st = since(&c0);
    if (fm1_ms > 3400u && fm1_ms < 7390u && eng.bl.ncnt != seen) {
        uint32_t s = eng.bl.nstep;
        if (s == 4u) at5++; else if (s == 12u) { at13++; s13_len = eng.bl.nix; s13_col = eng.bl.ncl; } else if (s != 2u) other++;
    }
    seen = eng.bl.ncnt;
    if (fm1_ms == 7650u) c0 = eng.bl.ncnt;
    if (fm1_ms == 9650u) n_8 = since(&c0);
    if (fm1_ms == 9750u) c0 = eng.bl.ncnt;
    if (fm1_ms == 11300u) { n_lk = since(&c0); kc = eng.bl.cnt; }   /* (linked, BLAST off, then on: no voice of its own) */
    if (fm1_ms > 11300u && fm1_ms < 13290u && eng.bl.no && !eng.bl.nown) lk_no = 1;   /* (the kick's debris) */
    if (fm1_ms == 13290u) { k_lk = (uint16_t)(eng.bl.cnt - kc); n_lk += since(&c0); }
    if (fm1_ms > 13450u && fm1_ms < 13890u && eng.bl.live && eng.bl.no) off_no = 1;
}
__attribute__((destructor)) static void noise_check(void)
{
    uint32_t ok_set, ok_eng, k, dst = 0;
    const SetBl *b = &set.bl;
    ok_set = b->nlen == NS_LEN0 + 4u && b->ns[2].on && b->ns[4].on && b->ns[12].on && b->ns[12].vel == 100u &&
             b->ns[12].len == 52u && b->ns[12].col == -40 && b->ns[4].roll == 1u && b->ns[4].vel == SD_BL_VN && !b->nfire && !b->non &&
             bl_len(1) == 12u && b->ndiv == 4u && bl_len(0) == 16u && b->div == 2u;
    ok_eng = eng.bl.nst == (1u << 2 | 1u << 4 | 1u << 12) && eng.bl.nvel[12] == 100u && eng.bl.nsl[12] == 20 &&
             eng.bl.nsc[12] == -40 && eng.bl.nroll == 1u << 8 && !eng.bl.nfire && !eng.bl.non &&
             eng.bl.rlen[1] == 12u && eng.bl.rdiv[1] == 5u && eng.bl.rlen[0] == 16u && eng.bl.rdiv[0] == 3u;
    {                                           /* kept: the settings' bytes, a start */
        __typeof__(set) keep = set;
        bl_fix(BL_MARK);
        ok_set = ok_set && !memcmp(&keep, &set, sizeof set);
        set = keep;
    }
    for (k = 0; k < SD_MDSTS; k++)
        dst += (k == SD_MD_NLEN && !strcmp(DST_NAME[k], "N DECAY")) || (k == SD_MD_NCOL && !strcmp(DST_NAME[k], "N COLOR")) ||
               (k == SD_MD_BNOISE && !strcmp(DST_NAME[k], "N LEVEL"));
    if (page != PAGE_NOISE || off_hits || set_hits < 3u || n_st < 7u || n_st > 9u || at5 != 4u || at13 != 2u || other ||
        s13_len != NS_LEN0 + 24u || s13_col != NS_COLOR0 - 40u || n_8 < 7u || n_8 > 9u || n_lk || k_lk < 4u || k_lk > 5u ||
        !lk_no || off_no || !ok_set || !ok_eng || dst != 3u) {
        printf("FAIL  NOISE: page %u; hits off %u (0), set %u (3..); its steps in 4 s %u (8), on 5 %u (4), on 13 %u (2: "
               "DECAY %u, COLOR %u), elsewhere %u; 1/8 in 2 s %u (8); linked %u of its own (0), %u kicks (4..5), their "
               "debris %u (1), off %u (0); the settings %u, the engine %u, MOD's names %u (3)\n", page, off_hits, set_hits,
               n_st, at5, at13, s13_len, s13_col, other, n_8, n_lk, k_lk, lk_no, off_no, ok_set, ok_eng, dst);
        fflush(stdout);
        _exit(1);
    }
    printf("ok    NOISE: silent while off, GLO + keys its steps (heard), VEL DECAY COLOR ROLL a step's own; without the "
           "kick %u hits in 4 s, 1/8 %u in 2 s; LINK the kick's debris, and nothing without it\n", n_st, n_8);
}
