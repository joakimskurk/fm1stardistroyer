/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* A pattern not saved is never lost to a load or the song. On the host with tests/scripts/nsv1.txt: P01 saved (E4s),
 * a song of two steps of P01 on SEQ A; SEQ A's pattern edited (not saved). PRESETS on SEQ over it: asked (OCT- no:
 * as it was, the octave not moved); asked again, OCT+: loaded, the one before on UNDO (said); UNDO gives it back.
 * EDIT on ORBIT: asked to save first; OCT+: into P02 (the first empty), ORBIT on. PLAY: the song loads P01 over the
 * saved one (nothing said); edited again while it plays, the song's next load keeps it on UNDO (said). Run by
 * tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK nsv_poll
#include "stardistroyer.c"
enum { NV_N = 9 };
static const uint32_t NV_AT[NV_N] = {2100, 2300, 2500, 3280, 3400, 3900, 4100, 4500, 7400};
static struct { uint32_t asked, trk, what, oct, undo, utrk, on, used, a0, u0, p1; char msg[40]; } nv[NV_N];
static void nsv_poll(void)
{
    uint32_t i;
    if (fm1_ms == 1600) {                       /* P01: E4s; the song: two steps of P01 on SEQ A, a loop each */
        sd_pattern_default(&useq.p[0]);
        for (i = 0; i < SD_PSTEPS; i++) { useq.p[0].step[i].note = 64; useq.p[0].step[i].type = SD_ST_NOTE; }
        useq.used = 1; eng.pats_used = 1;
        orbp.on = 0; orbp.len = 2; orbp.loops[0] = orbp.loops[1] = 1; orbp.pat[0][0] = orbp.pat[0][1] = 1;
        orb_push();
    }
    if (fm1_ms == 1650 || fm1_ms == 5000) {     /* SEQ A edited (a step's note) */
        seqp.step[0].note = (uint8_t)(fm1_ms == 1650 ? 70 : 72);
        seq_push();
    }
    if (fm1_ms == 3250) seq_back();             /* UNDO (TOOLS' K2) */
    for (i = 0; i < NV_N; i++)
        if (fm1_ms == NV_AT[i]) {
            nv[i].asked = nsv_at != 0; nv[i].trk = nsv_trk; nv[i].what = nsv_do; nv[i].oct = set.oct;
            nv[i].undo = seq_has_undo; nv[i].utrk = seq_undo_trk; nv[i].on = orbp.on; nv[i].used = useq.used;
            nv[i].a0 = (seq_trk ? seq_other : seqp).step[0].note; nv[i].u0 = seq_undo.step[0].note;
            nv[i].p1 = useq.p[1].step[0].note;
            snprintf(nv[i].msg, sizeof nv[i].msg, "%s", msg_txt && fm1_ms - msg_at < 3000u ? msg_txt : "");
        }
}
#define NV_CHECK(c, ...) do { if (!(c)) { printf("FAIL  NOT SAVED: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void nsv_check(void)
{
    uint32_t bad = 0;
    NV_CHECK(nv[0].asked && nv[0].what == NSV_LOAD && nv[0].trk == 1u && nv[0].a0 == 70u,
             "PRESETS over SEQ A edited: asked %u (load %u, A %u), A as it was %u", nv[0].asked, nv[0].what == NSV_LOAD,
             nv[0].trk == 1u, nv[0].a0 == 70u);
    NV_CHECK(!nv[1].asked && nv[1].a0 == 70u && nv[1].oct == nv[0].oct, "OCT-: no (asked %u, A as it was %u, octave moved %u)",
             nv[1].asked, nv[1].a0 == 70u, nv[1].oct != nv[0].oct);
    NV_CHECK(!nv[2].asked && nv[2].a0 != 70u && nv[2].undo && nv[2].u0 == 70u && nv[2].utrk == 0u && nv[2].oct == nv[0].oct &&
             !strcmp(nv[2].msg, "SEQ A NOT SAVED: ON UNDO"),
             "OCT+: loaded %u, yours on UNDO %u (A's %u), octave moved %u, said '%s'", nv[2].a0 != 70u, nv[2].undo && nv[2].u0 == 70u,
             nv[2].utrk == 0u, nv[2].oct != nv[0].oct, nv[2].msg);
    NV_CHECK(nv[3].a0 == 70u, "UNDO: yours back (step 1 %u)", nv[3].a0);
    NV_CHECK(nv[4].asked && nv[4].what == NSV_ORB && nv[4].trk == 1u && !nv[4].on,
             "EDIT on ORBIT: asked %u (ORBIT's %u, A %u), ORBIT still off %u", nv[4].asked, nv[4].what == NSV_ORB,
             nv[4].trk == 1u, !nv[4].on);
    NV_CHECK(!nv[5].asked && nv[5].on && nv[5].used == 3u && nv[5].p1 == 70u && !strcmp(nv[5].msg, "SEQ A SAVED: P02"),
             "OCT+: saved into P02 %u (used %x), ORBIT on %u, said '%s'", nv[5].p1 == 70u, nv[5].used, nv[5].on, nv[5].msg);
    NV_CHECK(nv[6].on && nv[6].a0 == 70u, "ORBIT on, PLAY not yet: SEQ A as it was (%u)", nv[6].a0);
    NV_CHECK(nv[7].a0 == 64u && strncmp(nv[7].msg, "SEQ A NOT SAVED", 15),
             "PLAY: the song loads P01 over the saved one (step 1 %u), nothing said ('%s')", nv[7].a0, nv[7].msg);
    NV_CHECK(nv[8].a0 == 64u && nv[8].undo && nv[8].u0 == 72u && nv[8].utrk == 0u && !strcmp(nv[8].msg, "SEQ A NOT SAVED: ON UNDO"),
             "the song's next load over yours edited: P01 %u, yours on UNDO %u, said '%s'", nv[8].a0 == 64u,
             nv[8].undo && nv[8].u0 == 72u, nv[8].msg);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    NOT SAVED: PRESETS asks (OCT- no, OCT+ loads, yours on UNDO); ORBIT asks to save first (OCT+: P02); "
           "the song's load over yours keeps it on UNDO\n");
}
