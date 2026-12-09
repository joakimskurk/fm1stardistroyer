/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* STOP and PANIC on the host with tests/scripts/stop1.txt. STOP stops SEQ A (its notes end at once: none sounds 20 ms
 * on) and leaves the loop playing, at its level and in time (its head 300 ms on as the clock goes); PLAY puts the
 * loop's start on the one (its head where the grid says, 300 ms on). Stopped, with HOLD holding a chord, the step
 * SELECT picks on SEQ sounds and ends (HOLD never keeps it), and the chord stays held. GLO + PLAY (PANIC): every voice
 * out, HOLD's chord let go, LOOP and the LOOPER off with its loop kept. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK st_poll
#include "stardistroyer.c"
static uint32_t seen, a_played, a_after, loop_stop, pk0, ln0, run_err, one_err, aud_on, hold_g, hold_ok, pan_ok,
                pan_g, pan_loud;
static char pan_msg[40];
static uint32_t st_gates(uint32_t src)          /* voices held now from src (4: any) */
{
    uint32_t i, g = 0;
    for (i = 0; i < eng.nvoices; i++) g += eng.voice[i].gate && (src > 3u || eng.voice[i].src == src);
    return g;
}
static uint32_t st_dist(uint32_t a, uint32_t b, uint32_t ln)   /* round the loop, either way */
{
    uint32_t d = ln ? (a + ln - b % ln) % ln : 0u;
    return d > ln / 2u ? ln - d : d;
}
static void st_poll(void)
{
    if (fm1_ms > 2800u && fm1_ms < 4500u && st_gates(SD_SRC_A)) a_played = 1;
    if (fm1_ms >= 4520u && fm1_ms < 6500u && st_gates(SD_SRC_A) + st_gates(SD_SRC_B)) a_after++;
    if (fm1_ms == 5000u && !(seen & 1u)) {      /* stopped half a second: the loop plays on */
        seen |= 1u; pk0 = eng.sp.pk; ln0 = eng.sp.pln;
        loop_stop = lp_on && eng.sp.pon && eng.sp.plev > 8000 && !eng.seq_run;
    }
    if (fm1_ms == 5300u && !(seen & 2u)) {      /* 300 ms on: its head 300 ms round, at x 1 */
        uint32_t want = (pk0 + 300u * 22050u / 1000u * 256u) % (ln0 ? ln0 : 1u);
        seen |= 2u;
        run_err = st_dist(eng.sp.pk, want, ln0);
        loop_stop = loop_stop && eng.sp.pon && eng.sp.plev > 8000;
    }
    if (fm1_ms == 6800u && !(seen & 4u)) {      /* PLAY at 6.5 s: its start on the one, the head where the grid is */
        uint32_t ln = eng.sp.pln;
        seen |= 4u;
        one_err = st_dist(eng.sp.pk, (eng.grid_q8 / 2u) % (ln ? ln : 1u), ln);
    }
    if (fm1_ms == 8250u && !(seen & 8u)) { seen |= 8u; aud_on = st_gates(SD_SRC_HAND); }   /* the step heard */
    if (fm1_ms == 8900u && !(seen & 16u)) {     /* AUD_MS on: the step gone, the chord still held */
        uint32_t i, ok = 1;
        seen |= 16u;
        hold_g = st_gates(SD_SRC_HAND);
        for (i = 0; i < eng.nvoices; i++)
            if (eng.voice[i].gate && eng.voice[i].src == SD_SRC_HAND && eng.voice[i].note != (uint32_t)((int32_t)KEY0 + 12 * (int8_t)set.oct)
                && eng.voice[i].note != (uint32_t)((int32_t)KEY0 + 12 * (int8_t)set.oct) + 4u) ok = 0;
        hold_ok = ok && eng.hand_latch && set.ahold;
    }
    if (fm1_ms == 9600u && !(seen & 32u)) {     /* PANIC at 9.05 s */
        uint32_t i;
        seen |= 32u;
        pan_g = st_gates(4u);
        for (i = 0; i < SD_VOICES; i++) pan_loud += !sd_voice_silent(&eng.voice[i]);
        pan_ok = !eng.seq_run && !lp_on && !lp_arm && lp_hold && !eng.hand_latch && !eng.arp_n && eng.sp.plev == 0;
        snprintf(pan_msg, sizeof pan_msg, "%s", msg_txt ? msg_txt : "");
    }
}
#define ST_CHECK(c, ...) do { if (!(c)) { printf("FAIL  STOP: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void st_check(void)
{
    uint32_t bad = 0;
    printf("stop1: SEQ A played %u, its voices after STOP %u ms; the loop on through STOP %u (its head %u off in 300 ms "
           "of %u), PLAY: %u off the one; the step heard %u, then %u held (the chord: %u); PANIC: %u held, %u sounding, "
           "%u, '%s'\n", a_played, a_after, loop_stop, run_err, ln0, one_err, aud_on, hold_g, hold_ok, pan_g, pan_loud,
           pan_ok, pan_msg);
    ST_CHECK(seen == 63u, "not every check point seen (%X)", seen);
    ST_CHECK(a_played && !a_after, "SEQ A played %u, its notes still held %u ms after STOP", a_played, a_after);
    ST_CHECK(loop_stop && ln0 && run_err < 40000u, "STOP: the loop on %u, its head %u off its time (of %u)", loop_stop,
             run_err, ln0);
    ST_CHECK(one_err < 40000u, "PLAY: the loop's head %u off the one", one_err);
    ST_CHECK(aud_on && hold_g == 2u && hold_ok, "HOLD and the step heard: %u sounding, then %u held (the chord %u)",
             aud_on, hold_g, hold_ok);
    ST_CHECK(!pan_g && !pan_loud && pan_ok && !strcmp(pan_msg, "PANIC: ALL QUIET"),
             "PANIC: %u held, %u sounding, the rest %u, said '%s'", pan_g, pan_loud, pan_ok, pan_msg);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    STOP stops the tracks only: the loop plays on in time, PLAY puts it on the one; HOLD never keeps a "
           "step heard; PANIC quiets all, HOLD's notes too, the looper off with its loop kept\n");
}
