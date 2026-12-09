/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The engines' switches on the host with tests/scripts/sw1.txt: EDIT the only switch, the knobs setting an engine while
 * it is off. GRAVITY (no delay, no plate): TIME off, drawn as it starts (SYNC 1/4D) while the patch stays as loaded;
 * EDIT on TIME: SYNC, PING-PONG, 1/4D, FDBK, TONE, heard. SPACE: R-LEVEL turned up, still off, and said; SIZE and DECAY
 * turned while off, then EDIT: on, with what was turned, the engine playing that patch. Then every factory patch and
 * INIT loaded (sw_fix: an engine at level 0 off, a level ready) against the same bytes loaded as they were: the same
 * sound, sample for sample, and what was at 0 off, the rest on. Run by tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK sw_poll
#include "stardistroyer.c"
enum { SW_N = 7 };
static const uint32_t SW_AT[SW_N] = {2000, 2450, 2650, 2750, 3050, 3450, 3700};
static struct {
    uint32_t page, on_t, on_s, fx_eng, mode, time, fb, dtone, dlvl, size, decay, rlvl, ed, heard;
    uint16_t e_time, e_size;
    char k1[12], msg[40];
} sw[SW_N];
static void sw_poll(void)
{
    uint32_t i;
    for (i = 0; i < SW_N; i++)
        if (fm1_ms == SW_AT[i]) {
            sw[i].page = page; sw[i].on_t = fx_on(SD_FX_TIME); sw[i].on_s = fx_on(SD_FX_SPACE);
            sw[i].fx_eng = eng.patch_in.fx_off; sw[i].mode = pat.s_mode; sw[i].time = pat.s_time; sw[i].fb = pat.s_fb;
            sw[i].dtone = pat.s_dtone; sw[i].dlvl = pat.s_dlevel; sw[i].size = pat.s_size; sw[i].decay = pat.s_decay;
            sw[i].rlvl = pat.s_rlevel; sw[i].ed = pat_edited(); sw[i].heard = !memcmp(&eng.patch_in, &pat, sizeof pat);
            sw[i].e_time = eng.patch_in.s_time; sw[i].e_size = eng.patch_in.s_size;
            snprintf(sw[i].k1, sizeof sw[i].k1, "%s", kn[0].v);
            snprintf(sw[i].msg, sizeof sw[i].msg, "%s", msg_txt ? msg_txt : "");
        }
}
/* the factory's sound, each patch as its bytes were loaded (the switches by level) and as sw_fix loads it */
static SdEngine se;
static SdSpaceMem ssm;
#define SW_N (1378u * SD_SUB)                   /* a second in whole sub-blocks: a part block would write past the end */
static int32_t ra[2u * SW_N], rb[2u * SW_N];
static void sw_render(const SdPatch *p, int32_t *o, uint32_t n)
{
    static const uint8_t NT[4] = {45, 52, 57, 64};
    uint32_t f, k = 0;
    memset(&se, 0, sizeof se);
    sd_engine_init(&se);
    memset(&ssm, 0, sizeof ssm);
    se.sm = &ssm;
    sd_engine_patch(&se, p);
    for (f = 0; f < n; f += SD_SUB) {
        if (f % 8800u == 0u) { if (k) sd_engine_note(&se, NT[(k - 1u) & 3u], 0); if (k < 4u) sd_engine_note(&se, NT[k & 3u], 100); k++; }
        memset(o + 2u * f, 0, 2u * SD_SUB * sizeof *o);
        sd_engine_render(&se, o + 2u * f, SD_SUB);
    }
}
#define SW_CHECK(c, ...) do { if (!(c)) { printf("FAIL  SWITCH: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void sw_check(void)
{
    uint32_t bad = 0, i, n = SW_N;
    const uint16_t q14 = (uint16_t)(10u * 65536u / 12u + 100u);   /* (1/4D) */
    SW_CHECK(!sw[0].on_t && !sw[0].on_s && !sw[0].time && !sw[0].size && !sw[0].ed && (sw[0].fx_eng & (SD_FX_TIME | SD_FX_SPACE)) ==
             (SD_FX_TIME | SD_FX_SPACE) && sw[0].dlvl && sw[0].rlvl,
             "GRAVITY loaded: TIME %u SPACE %u (off), TIME %u SIZE %u (unset), changed %u, levels ready %u %u", sw[0].on_t, sw[0].on_s,
             sw[0].time, sw[0].size, sw[0].ed, sw[0].dlvl, sw[0].rlvl);
    SW_CHECK(sw[1].page == PAGE_TIME && !sw[1].on_t && !strcmp(sw[1].k1, "1/4D") && !sw[1].time && !sw[1].ed && !sw[1].e_time,
             "TIME off, never set: TIME shown '%s' (1/4D), the patch's %u and the engine's %u still 0, changed %u", sw[1].k1,
             sw[1].time, sw[1].e_time, sw[1].ed);
    SW_CHECK(sw[2].on_t && (sw[2].mode & 3u) == 3u && sw[2].time == q14 && sw[2].fb == 30000u && sw[2].dtone == 26000u &&
             sw[2].dlvl == RDY_DLVL && sw[2].heard && !(sw[2].fx_eng & SD_FX_TIME),
             "EDIT on TIME: on %u, MODE %x (SYNC PING), TIME %u (%u), FDBK %u, TONE %u, D-LEVEL %u, heard %u", sw[2].on_t, sw[2].mode,
             sw[2].time, q14, sw[2].fb, sw[2].dtone, sw[2].dlvl, sw[2].heard);
    SW_CHECK(sw[3].page == 3u && !sw[3].on_s && sw[3].e_size == 0u, "FX: SPACE, off (%u), the engine's SIZE %u", sw[3].on_s,
             sw[3].e_size);
    SW_CHECK(!sw[4].on_s && sw[4].rlvl > RDY_RLVL && (sw[4].fx_eng & SD_FX_SPACE) && sw[4].heard &&
             !strcmp(sw[4].msg, "SPACE OFF: EDIT TURNS IT ON") && sw[4].size == 60000u,
             "R-LEVEL +10 on SPACE off: on %u, R-LEVEL %u, the engine's switch %x, said '%s', SIZE from %u", sw[4].on_s, sw[4].rlvl,
             sw[4].fx_eng, sw[4].msg, sw[4].size);
    SW_CHECK(!sw[5].on_s && sw[5].size < 60000u && sw[5].decay > 52000u && (sw[5].fx_eng & SD_FX_SPACE),
             "SIZE and DECAY turned while off: SIZE %u DECAY %u, on %u", sw[5].size, sw[5].decay, sw[5].on_s);
    SW_CHECK(sw[6].on_s && sw[6].size == sw[5].size && sw[6].decay == sw[5].decay && sw[6].rlvl == sw[4].rlvl && sw[6].heard &&
             !(sw[6].fx_eng & SD_FX_SPACE), "EDIT on SPACE: on %u, SIZE %u DECAY %u R-LEVEL %u as turned, heard %u", sw[6].on_s,
             sw[6].size, sw[6].decay, sw[6].rlvl, sw[6].heard);
    for (i = 0; i <= SD_PATCHES; i++) {         /* (SD_PATCHES: INIT) */
        SdPatch a = i < SD_PATCHES ? SD_PATCH[i] : SD_PATCH_SINE, b;
        uint32_t k, d = 0, offs, want = 0;
        tur_slot(&a); sd_patch_levels(&a); sd_patch_macros(&a);   /* (as patch_fix before sw_fix) */
        if (a.f_type == SD_FT_OFF && !a.f_cut && !a.f_res && !a.f_env && !a.f_vel && !a.f_key) { a.f_type = SD_FT_LP12; a.f_cut = SD_FCUT_OPEN; }
        if (i < SD_PATCHES) patch_load(i, &b);
        else { b = SD_PATCH_SINE; patch_fix(&b); }
        want = (a.r_mix ? 0u : SD_FX_REACTOR) | (a.d_mix ? 0u : SD_FX_DISTROY) | (a.s_rlevel ? 0u : SD_FX_SPACE) |
               (a.s_dlevel ? 0u : SD_FX_TIME) | (a.sub_lvl ? 0u : SD_FX_SUB) | (a.f_type ? 0u : SD_FX_FILTER) | a.fx_off;
        offs = b.fx_off & 63u;
        sw_render(&a, ra, n);
        sw_render(&b, rb, n);
        for (k = 0; k < 2u * n; k++) d += ra[k] != rb[k];
        SW_CHECK(!d && offs == want && (b.lv & LV_SW) && b.r_mix && b.d_mix && b.s_rlevel && b.s_dlevel && b.sub_lvl && b.f_type,
                 "%s loaded: %u samples differ, off %02x (want %02x), levels ready %u %u %u %u %u, TYPE %u",
                 i < SD_PATCHES ? SD_PATCH_NAME[i] : "INIT", d, offs, want, b.r_mix, b.d_mix, b.s_rlevel, b.s_dlevel, b.sub_lvl, b.f_type);
    }
    {                                           /* a patch saved so (LV_SW): on at level 0 stays on */
        SdPatch p = SD_PATCH[SD_P_GRAVITY];
        p.lv |= LV_SW; p.s_dlevel = 0;
        patch_fix(&p);
        SW_CHECK(!(p.fx_off & SD_FX_TIME) && !p.s_dlevel, "a save with TIME on at 0: off %02x, D-LEVEL %u", p.fx_off, p.s_dlevel);
    }
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    the switches: EDIT turns TIME on SYNC 1/4D with feedback, R-LEVEL leaves SPACE off, its knobs set it while "
           "off and EDIT plays them; every factory patch and INIT sound as they did, at level 0 off\n");
}
