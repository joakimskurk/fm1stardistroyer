/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The chopped loop's picture on the host with tests/scripts/ch1.txt: a loop taken, CHOP 4/16 with RADAR on. While
 * RADAR's steps move the head's START, the tape's scale, the loop's own START and the frame's ends stay as they were,
 * and the piece it plays stays inside the frame: the picture stands, the piece moves in it. CH_PHASE=2: the same with
 * RADAR in a MOD slot of the player's instead (SOURCE RADAR, DEST L-START, 6/16 either way, OFFSET 0), START at 8/16.
 * Run by tests/run_tests.sh */
#include <stdlib.h>
#include <unistd.h>
#define HOST_POLL_HOOK chop_poll
#include "stardistroyer.c"
static uint32_t ch_n, ch_starts, ch_moved, ch_out, ch_last = ~0u, ch_spc, ch_dk, ch_near, ch_far, ch_bad, ch_page, ch_ph;
static void chop_poll(void)
{
    if (fm1_ms == 1u) ch_ph = getenv("CH_PHASE") ? (uint32_t)atoi(getenv("CH_PHASE")) : 1u;
    if (ch_ph == 2u && fm1_ms == 7300u) {      /* CHOP's slot out, RADAR to START in a slot of its own */
        uint32_t k = chop_slot();
        if (k < SD_MODS) { pat.mod[k].src = SD_MS_TUR; pat.mod[k].amt = (int16_t)(6 * 32767 / 64); pat.mod_off[k] = 0; }
        lp_start = 8u * 192u;
        push_pat();
    }
    if (fm1_ms < 8000u || fm1_ms % 20u) return;
    if (page != PAGE_LOOP || !eng.sp.pon) { ch_page++; return; }
    if (eng.sp.pd != ch_last) { ch_starts += ch_last != ~0u; ch_last = eng.sp.pd; }
    if (!ch_n) { ch_spc = lp_cspc; ch_dk = eng.lp_dk; ch_near = lp_near; ch_far = lp_far; }
    else if (lp_cspc != ch_spc || eng.lp_dk != ch_dk || lp_near != ch_near || lp_far != ch_far) ch_moved++;
    if (lp_near != lp_near_est || lp_far != lp_far_est) ch_out++;   /* (the piece went past what the slots reach) */
    if (!SD_TUR_ON(&pat) || !chop_n() || (ch_ph == 2u && (lp_start != 8u * 192u || pat.mod_off[chop_slot()]))) ch_bad++;
    ch_n++;
}
__attribute__((destructor)) static void chop_check(void)
{
    if (ch_page || ch_bad || ch_n < 100u || ch_starts < 4u || ch_moved || ch_out) {
        printf("FAIL  the chopped loop's picture (%s): %u looks (%u off the looping LOOPER page, %u not as set up), the "
               "head's START moved %u times, the picture %u times, past the frame %u (scale %u, START %u, the frame "
               "%u .. %u at first)\n", ch_ph == 2u ? "RADAR in a slot" : "CHOP", ch_n, ch_page, ch_bad, ch_starts,
               ch_moved, ch_out, ch_spc, ch_dk, ch_near, ch_far);
        fflush(stdout);
        _exit(1);
    }
    printf("ok    the chopped loop's picture (%s): the head's START moved %u times in %u looks, inside the frame; the "
           "scale, START and frame stood\n", ch_ph == 2u ? "RADAR in a slot" : "CHOP", ch_starts, ch_n);
}
