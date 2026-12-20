/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The app on the host: a block the brake held back (faked at 2.09 s) puts CORE OVERLOAD over the picture for 3 s, and
 * says what eases it most (the start's patch: SPACE on, MONO); it goes again after. Run by tests/run_tests.sh */
#include <unistd.h>
#define SD_FAKE_OVERLOAD 2090
#define HOST_POLL_HOOK ovl_poll
#include "stardistroyer.c"
static uint32_t on_at, off_at, n_at;
static const char *fix;
static void ovl_poll(void)
{
    if (ovl_on() && !on_at) { on_at = fm1_ms; n_at = ovl_n; fix = ovl_fix(); }
    if (on_at && !ovl_on() && !off_at) off_at = fm1_ms;
}
__attribute__((destructor)) static void ovl_check(void)
{
    const char *want = eng.mode_on == SD_MODE_POLY ? "SEL: DUO OR MONO COOLS IT" :
                       fx_on(SD_FX_SPACE) ? "COOL IT: SPACE OFF (EDIT)" : 0;
    if (!on_at || on_at > 3100u || n_at != 1u || !off_at || off_at - on_at < OVL_MS - 50u || off_at - on_at > OVL_MS + 50u ||
        !fix || (want && strcmp(fix, want))) {
        printf("FAIL  CORE OVERLOAD: on at %u ms (by 3.1 s), its count %u (1), off %u ms after (3000), what eases it "
               "\"%s\" (\"%s\")\n", on_at, n_at, off_at - on_at, fix ? fix : "-", want ? want : "-");
        fflush(stdout);
        _exit(1);
    }
    printf("ok    CORE OVERLOAD: a held block shows it %u ms, \"%s\"\n", off_at - on_at, fix);
}
