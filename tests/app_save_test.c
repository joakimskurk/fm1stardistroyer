/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The app on the host (tests/host.c through stardistroyer.c), then a look at what the script left: SAVE and PRESETS
 * while the sequencer plays (tests/scripts/sv1.txt, sv2.txt: PLAY, SEQ A, SAVE twice: P01; PRESETS +1, EDIT: P02).
 * Saving and loading patterns are seamless, at the next one: SAVE never stops it, and the flash is written at once,
 * playing or not; P02 comes in at the one. sv1 ends playing, sv2 stops first: P01 in the flash either way, P02
 * taken. Run by tests/run_tests.sh */
#include <unistd.h>
#include "stardistroyer.c"
__attribute__((destructor)) static void save_check(void)
{
    uint32_t in_flash = host_slot[1][0] && !memcmp(host_slot[1] + 4, &useq, USEQ_HALF);
    uint32_t ok = (useq.used & 1u) && set.pattern == 1u && !eng.t[0].pat_wait && !eng.orb_wait;
    ok = ok && !save_pending && in_flash;
    if (!ok) {
        printf("FAIL  SAVE and PRESETS while it plays: playing %u, P01 saved %u, waits to be written %u, in the flash "
               "%u, pattern P%02u, waiting %u %u\n", eng.seq_run, useq.used & 1u, save_pending, in_flash,
               set.pattern + 1u, eng.t[0].pat_wait, eng.orb_wait);
        _exit(1);
    }
    printf(eng.seq_run ? "ok    SAVE while it plays: P01 in the flash at once, it plays on; P02 in at the one\n"
                       : "ok    SAVE while it plays: P01 in the flash, PLAY stopped after; P02 in at the one\n");
}
