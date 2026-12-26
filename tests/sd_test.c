/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Joakim (joakimskurk) */
/* The sound engine's contract (firmware/src/sd_engine.h), on this computer. tests/run_sd.sh runs it.
 *   - silence costs nothing and is silence
 *   - the render does not depend on how the frames are cut into calls (sub-blocks continue across calls)
 *   - a step starts within one sub-block (32 frames, 0.73 ms) of its exact time, at any tempo
 *   - no clicks: a note on, a note off, a step never jump further than the sine itself
 * V1, the operator (Sound Plan §3.1-3.4, §6 V1):
 *   - the table's sine is the sine; warp 0 and fold 0 leave it alone
 *   - warp: sine at 0, saw-like at 0.5, pulse-like at 1, and the waveform moves in small even steps across the whole
 *     range, the hand-over at 0.5 included (no crossfade, no jump)
 *   - fold: the spec's four regions, by folds per half-cycle; continuous too
 *   - extremes: everything at max, any note: no overflow, the output stays under the level
 *   - envelopes: attack and release take their times
 * V2, the bank (§3.3):
 *   - warp passes its anchors: sine 0, triangle 20, saw 40, pulse 99, with no seam at the hand-overs
 *   - PM is the formula cos(phi + beta cos(phi)), beta up to 4 pi (level x ENV2 x XM)
 *   - the roles route left to right (S the next one, P the nearest carrier)
 *   - every algorithm, all at max: no overflow, under the carriers' levels
 *   - the audio never takes a half-written patch
 * R1, the Reactor: MIX 0 is no Reactor at all; each filter peaks where it is set (VBP at 0 dB, BP6 louder as
 * it rings, BP12 steeper); POS between stages in log pitch, SLEW 0 jumps, SLEW glides; the stage clock's modes; at
 * every maximum nothing overflows
 * R2: KP rings at its pitch (within 5 cents) and longer with RES; AP1 and AP2 are flat at RES 0 and notch at RES
 * max, left and right apart; a comb that has rung out rests
 * R3: every model within 3 dB of the dry voice (the make-up); small signals clean, DRIVE and RES saturate in the
 * loops; the level law's anchors */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SD_CENSUS 1                            /* the ceilings counted (test_headroom); the sound the same */
#include "sd_engine.h"
#define SD_LPDIV(d) ((uint16_t)((d) * 65536u / SD_LP_NDIV + 100u))   /* the looper's LENGTH at division d (as the app sets it) */
#include "sd_gen.h"
#include "../tools/sd_loud.h"
#include "../tools/sd_demo_patches.h"            /* the set before the collection: the engine's tests on VOWEL,
                                                   CHORDS, SPLIT, COMET and ORBITAL */

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define N (SD_FS * 4u)
static int32_t a[2u * N], b[2u * N];
static SdEngine e1, e2;

/* GLASS and BELL as V2 made them, the plain test sounds (out of the bank for sounding like classic FM). GLASS: four
 * carriers on harmonics 1 2 3 4, no FM, AFTER -> XM and WHEEL
 * -> WARP and nothing else; BELL: two FM stacks, 7 on 2 and 5 on 1, its FM falling away, in a room */
#define C_ SD_ROLE_C
#define S_ SD_ROLE_S
static const SdPatch T_GLASS = {
    .bank = SD_SAME(BK_GLASS), SD_CORNER_A,
    .e1_a = 20, .e1_d = 80, .e1_s = 90, .e1_r = 60, .e2_a = 20, .e2_d = 20, .e2_s = 127, .e2_r = 45,
    .mod = {{SD_MS_AFTER, SD_MD_XM, 9929}, {SD_MS_WHEEL, SD_MD_WARP, 13239}}, .mac4 = SD_M4_AIR};
static const SdPatch T_BELL = {
    .bank = SD_SAME(BK_BELL), SD_CORNER_A, .xm = 40000,
    .e1_a = 0, .e1_d = 110, .e1_s = 0, .e1_r = 90, .e2_a = 0, .e2_d = 85, .e2_s = 0, .e2_r = 80,
    .s_size = 52000, .s_decay = 46000, .s_rtone = 42000, .s_rlevel = 14000};
#undef C_
#undef S_

static void run(SdEngine *e, int32_t *out, uint32_t frames, uint32_t chunk)
{
    uint32_t done = 0;
    memset(out, 0, frames * 2u * sizeof *out);
    while (done < frames) {
        uint32_t n = frames - done < chunk ? frames - done : chunk;
        sd_engine_render(e, out + 2u * done, n);
        done += n;
    }
}

#if SD_DRUMS
/* The drums (sd_drums.h, 2026-11-19): the default kit's beat sounds on the grid, the same in any chunks; every value
 * at its ends, the accents, the levels and the pans at theirs, the matrix's moves on the macros and the level square
 * at full both ways: no overflow (UBSan's run), never past full scale; VOLUME ducks the synth under the kick */
static int16_t dr_ob[2][2u * SD_DR_BATCH * SD_SUB];   /* (the batches' sound: the app's memory on the FM-1) */
static void dr_setup(SdEngine *e, const SdPatch *p)
{
    sd_engine_init(e);
    e->dr.ob = dr_ob[e == &e2];
    if (p) sd_engine_patch(e, p);
    e->dr.on = 1;
    e->seq_run = 1;
}
static void test_drums(void)
{
    static const uint32_t CH[] = {1, 7, 33, 256};
    uint32_t c, i, d, k, side;
    int32_t pk = 0;
    double en = 0;
    dr_setup(&e1, 0);
    run(&e1, a, N, 256);
    for (i = 0; i < 2u * N; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; en += (double)a[i] * a[i]; }
    CHECK(pk > 8000 && pk <= 32767, "the drums: the default beat's peak %d (want 8000 .. 32767)", pk);
    CHECK(e1.dr.kenv >= 0 && e1.dr.senv >= 0, "the drums: KICK, SNARE as sources %d %d", e1.dr.kenv, e1.dr.senv);
    for (c = 0; c < sizeof CH / sizeof CH[0]; c++) {   /* (the steps on sub-blocks: any chunks the same) */
        dr_setup(&e2, 0);
        run(&e2, b, N, CH[c]);
        for (i = 0; i < 2u * N && a[i] == b[i]; i++) {}
        CHECK(i == 2u * N, "the drums in chunks of %u: frame %u differs", CH[c], i / 2u);
    }
    for (side = 0; side < 2u; side++) {         /* every value at its top, then its bottom; accents, the matrix full */
        SdPatch p = SD_PATCH[0];
        p.mod[0].src = SD_MS_LFO1; p.mod[0].dst = SD_MD_KBOOM; p.mod[0].amt = 32767;
        p.mod[1].src = SD_MS_LFO1; p.mod[1].dst = SD_MD_SNSIZE; p.mod[1].amt = -32767;
        p.mod[2].src = SD_MS_LFO1; p.mod[2].dst = SD_MD_HAIR; p.mod[2].amt = 32767;
        p.mod[3].src = SD_MS_LFO1; p.mod[3].dst = SD_MD_CCROWD; p.mod[3].amt = -32767;
        p.mod[4].src = SD_MS_LFO1; p.mod[4].dst = SD_MD_DRLVL; p.mod[4].amt = 32767;
        p.lfo_shape[0] = SD_LS_SQR; p.lfo_rate[0] = 30000;
        dr_setup(&e1, &p);
        for (d = 0; d < SD_DRS; d++) {
            for (k = 0; k < 8u; k++) e1.dr.kit.d[d].v[k] = side ? SD_DR_MIN[d][k] : SD_DR_MAX[d][k];
            e1.dr.kit.d[d].level = 100;
            e1.dr.kit.d[d].pan = (int8_t)(d & 1u ? -60 : 60);
            for (k = 0; k < SD_DR_STEPS; k++) sd_dr_step_set(&e1.dr.pat, d, k, k & 1u ? SD_DS_ACC : SD_DS_ON);
        }
        e1.dr.kit.accent = 100;
        run(&e1, a, N, 256);
        for (pk = 0, i = 0; i < 2u * N; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; }
        CHECK(pk <= 32767 && pk > 1000, "the drums at their %s: the peak %d", side ? "bottoms" : "tops", pk);
    }
    {                                           /* VOLUME: KICK at -100 % ducks a held note under each kick */
        SdPatch p = SD_PATCH[0];
        double du = 0, nd = 0;
        uint32_t n = SD_FS * 2u;
        p.fx_off = 0xFFu;
        for (side = 0; side < 2u; side++) {
            if (side) { p.mod[0].src = SD_MS_KICK; p.mod[0].dst = SD_MD_VOL; p.mod[0].amt = -32767; }
            dr_setup(side ? &e2 : &e1, &p);
            for (d = 0; d < SD_DRS; d++) for (k = 0; k < SD_DR_STEPS; k++)
                sd_dr_step_set(side ? &e2.dr.pat : &e1.dr.pat, d, k, d == SD_DR_KICK && (k & 3u) == 0u ? SD_DS_ON : SD_DS_OFF);
            (side ? &e2 : &e1)->dr.kit.d[SD_DR_KICK].level = 0;   /* (the kick unheard: the synth alone) */
            sd_engine_note(side ? &e2 : &e1, 57, 110);
            run(side ? &e2 : &e1, side ? b : a, n, 256);
        }
        for (i = SD_FS; i < n; i++) { nd += (double)a[2u * i] * a[2u * i]; du += (double)b[2u * i] * b[2u * i]; }
        CHECK(nd > 1e9 && du < nd * 0.7, "VOLUME: the duck %.2f of the synth's energy (want under 0.7)", nd > 0 ? du / nd : 0.0);
    }
    {                                           /* DUCK (MIX's, 2026-11-19): the same without a slot; 0 leaves it be */
        SdPatch p = SD_PATCH[0];
        double du = 0, nd = 0;
        uint32_t n = SD_FS * 2u;
        p.fx_off = 0xFFu;
        for (side = 0; side < 2u; side++) {
            SdEngine *e = side ? &e2 : &e1;
            dr_setup(e, &p);
            for (d = 0; d < SD_DRS; d++) for (k = 0; k < SD_DR_STEPS; k++)
                sd_dr_step_set(&e->dr.pat, d, k, d == SD_DR_KICK && (k & 3u) == 0u ? SD_DS_ON : SD_DS_OFF);
            e->dr.kit.d[SD_DR_KICK].level = 0;
            e->dr.kit.duck = side ? 100u : 0u;
            sd_engine_note(e, 57, 110);
            run(e, side ? b : a, n, 256);
        }
        for (i = SD_FS; i < n; i++) { nd += (double)a[2u * i] * a[2u * i]; du += (double)b[2u * i] * b[2u * i]; }
        CHECK(nd > 1e9 && du < nd * 0.7, "DUCK: %.2f of the synth's energy (want under 0.7)", nd > 0 ? du / nd : 0.0);
    }
    {                                           /* DUCK's depth and length (too shallow when it
                                                   followed the kick's envelope, -12 dB at 100 %): 50 % about
                                                   -12 dB at each kick, under -6 dB a fifth of the time */
        uint32_t t, lo = 32768, under = 0, n = 0;
        dr_setup(&e1, 0);
        for (d = 0; d < SD_DRS; d++) for (k = 0; k < SD_DR_STEPS; k++)
            sd_dr_step_set(&e1.dr.pat, d, k, d == SD_DR_KICK && (k & 3u) == 0u ? SD_DS_ON : SD_DS_OFF);
        e1.dr.kit.duck = 50u;
        for (t = 0; t < 2u * SD_FS / SD_SUB; t++) {
            sd_engine_render(&e1, a, SD_SUB);
            if (t < SD_FS / SD_SUB) continue;
            if ((uint32_t)e1.vol_g1 < lo) lo = (uint32_t)e1.vol_g1;
            under += e1.vol_g1 < 16423;         /* (-6 dB) */
            n++;
        }
        CHECK(lo > 7000u && lo < 9500u, "DUCK 50 %%: down to %u of 32768 at a kick (want about -12 dB, 8192)", lo);
        CHECK(under * 100u > n * 15u, "DUCK 50 %%: under -6 dB %u %% of the time (want over 15 %%: a pump)", under * 100u / (n ? n : 1u));
    }
    {                                           /* the fourth's engines (2026-11-20): each sounds, inside full scale,
                                                   at its values as chosen and at both ends (UBSan's run) */
        uint32_t pc;
        for (pc = 0; pc < SD_PCS; pc++)
            for (side = 0; side < 3u; side++) {
                dr_setup(&e1, 0);
                e1.dr.perc = (uint8_t)pc;
                for (k = 0; k < 8u; k++)
                    e1.dr.kit.d[SD_DR_CLAP].v[k] = side == 2u ? SD_PC_DEF[pc][k] : side ? SD_PC_MIN[pc][k] : SD_PC_MAX[pc][k];
                e1.dr.kit.d[SD_DR_CLAP].level = 100;
                for (d = 0; d < SD_DRS; d++) for (k = 0; k < SD_DR_STEPS; k++)
                    sd_dr_step_set(&e1.dr.pat, d, k, d == SD_DR_CLAP && (k & 3u) == 0u ? (k & 4u ? SD_DS_ACC : SD_DS_ON) : SD_DS_OFF);
                e1.dr.mod[5] = side == 1u ? -32767 : 32767;   /* (PERC TUNE at both ends too) */
                run(&e1, a, SD_FS, 256);
                for (pk = 0, i = 0; i < 2u * SD_FS; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; }
                CHECK(pk > 300 && pk <= 32767, "the drums' %s at its %s: the peak %d", SD_PC_NAME[pc],
                      side == 2u ? "values" : side ? "bottoms" : "tops", pk);
            }
    }
    {                                           /* MORE (2026-11-20): ROLL x4 four hits in its step, PROB 25 % about a
                                                   quarter of them, MUTE none */
        uint32_t hits[3] = {0, 0, 0}, blk, n = SD_FS * 8u / 256u, t;
        for (t = 0; t < 3u; t++) {
            dr_setup(&e1, 0);
            for (d = 0; d < SD_DRS; d++) for (k = 0; k < SD_DR_STEPS; k++)
                sd_dr_step_set(&e1.dr.pat, d, k, d == SD_DR_HAT && (t == 1u || k == 0u) ? SD_DS_ON : SD_DS_OFF);
            if (t == 0u) sd_dr_more_set(&e1.dr.more, SD_DR_HAT, 0, 3, 0);
            if (t == 1u) for (k = 0; k < SD_DR_STEPS; k++) sd_dr_more_set(&e1.dr.more, SD_DR_HAT, k, 0, 3);
            if (t == 2u) e1.dr.mute = 1u << SD_DR_HAT;
            for (blk = 0; blk < n; blk++) {
                sd_engine_render(&e1, a, 256);
                for (k = 0; k < SD_DR_BATCH; k++) hits[t] += e1.dr.hj[k] >> SD_DR_HAT & 1u;
            }
        }
        {
            uint32_t bars = SD_FS * 8u / (16u * (e1.seq_len_q8 >> 8));
            CHECK(hits[0] >= 4u * (bars ? bars : 1u) - 4u && hits[0] <= 4u * (bars + 1u), "ROLL x4: %u hits in %u bars (want 4 a bar)", hits[0], bars);
            CHECK(hits[1] * 8u > 16u * bars && hits[1] * 8u < 16u * bars * 4u, "PROB 25 %%: %u of %u steps", hits[1], 16u * bars);
            CHECK(hits[2] == 0u, "MUTE: %u hits", hits[2]);
        }
    }
    {   /* HOME's macros apart (2026-11-23): a patch from before, MACRO 4 as AIR (then DROWN) at an amount, is sample
           for sample the same amount on AIR (DROWN) now; and DARK at full moves the sound */
        uint32_t n = SD_FS / 2u, kind, same = 1, moved = 0;
        for (kind = SD_M4_AIR; kind <= SD_M4_DROWN; kind++)
            for (side = 0; side < 2u; side++) {
                SdEngine *e = side ? &e2 : &e1;
                SdPatch q = SD_PATCH[0];
                q.lv = (uint8_t)(q.lv & ~4u);
                if (!side) { q.mac4 = (uint8_t)kind; q.mac[3] = 40000u; }
                else {
                    q.lv |= 4u; q.mac4 = SD_M4_BODY; q.mac[3] = 0;
                    if (kind == SD_M4_AIR) q.mac_air = sd_mac8(40000u); else q.mac_drown = sd_mac8(40000u);
                }
                sd_engine_init(e);
                sd_engine_patch(e, &q);
                sd_engine_note(e, 57, 110);
                run(e, side ? b : a, n, 256);
                if (side) for (i = 0; i < 2u * n; i++) same &= a[i] == b[i];
            }
        sd_engine_init(&e1); sd_engine_patch(&e1, &SD_PATCH[0]); e1.filt = 65535u; sd_engine_note(&e1, 57, 110);
        run(&e1, a, n, 256);
        sd_engine_init(&e2); sd_engine_patch(&e2, &SD_PATCH[0]); sd_engine_note(&e2, 57, 110); run(&e2, b, n, 256);
        for (i = 0; i < 2u * n; i++) moved |= a[i] != b[i];
        CHECK(same && moved, "MACROS: an old MACRO 4 as AIR and DROWN where it was (%u); DARK at full moves (%u)", same, moved);
    }
    (void)en;
}
#endif

#if !SD_DRUMS
/* BLAST (sd_blast.h): its kick on the master's grid. Its steps heard at their 16ths, the same in any chunks; FIRE's
 * others counted; every value at its ends with the matrix full both ways and PAN at both ends: no overflow (UBSan's
 * run), never past full scale, never one side alone; off or stopped: nothing; BLAST as a source ducks a held note
 * (VOLUME at -100 %), DUCK the same without a slot; an ENV's TRIG on its hits; B TUNE in the key */
static void bl_setup(SdEngine *e, const SdPatch *p, uint32_t fire, uint32_t steps)
{
    SdPattern em;
    sd_engine_init(e);
    if (p) sd_engine_patch(e, p);
    sd_pattern_empty(&em);                      /* (SEQ A empty: it plays, the synth silent; BLAST alone) */
    if (fire != SD_BF_SEQA) sd_engine_pattern(e, &em);
    e->bpm = 120;
    e->bl.on = 1;
    e->bl.fire = (uint8_t)fire;
    e->bl.steps = steps;
    e->seq_run = 1;
}
static uint32_t bl_quarters(void)               /* the steps: a hit each quarter, the one accented */
{
    uint32_t s = 0, k;
    for (k = 0; k < 16u; k += 4u) s = SD_BL_SET(s, k, k ? 1u : 2u);
    return s;
}
static void test_blast(void)
{
    static const uint32_t CH[] = {1, 7, 33, 256};
    uint32_t c, i, k, side, n;
    int32_t pk = 0, pl, pr;
    SdPatch q = SD_PATCH[0];
    q.fx_off = 0xFFu;                           /* (the synth's engines off: BLAST alone, no note played) */
    bl_setup(&e1, &q, SD_BF_STEPS, bl_quarters());
    run(&e1, a, N, 256);
    for (i = 0; i < 2u * N; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; }
    CHECK(pk > 8000 && pk <= 32767, "BLAST: a quarter's peak %d (want 8000 .. 32767)", pk);
    CHECK(e1.bl.cnt == 8u, "BLAST: 4 s at 120 BPM, a hit each quarter: %u (want 8)", e1.bl.cnt);
    bl_setup(&e2, &q, SD_BF_STEPS, bl_quarters());   /* (each hit at its quarter: 22050 frames apart, to a sub-block) */
    for (n = 0, i = 0, k = 0; i < N; i += SD_SUB) {
        run(&e2, b, SD_SUB, SD_SUB);
        if (e2.bl.cnt == k) continue;
        k = e2.bl.cnt;
        n += i % (SD_FS / 2u) >= SD_SUB;
    }
    CHECK(n == 0u && k == 8u, "BLAST: %u of %u hits off their quarter", n, k);
    for (c = 0; c < sizeof CH / sizeof CH[0]; c++) {
        bl_setup(&e2, &q, SD_BF_STEPS, bl_quarters());
        run(&e2, b, N, CH[c]);
        for (i = 0; i < 2u * N && a[i] == b[i]; i++) {}
        CHECK(i == 2u * N, "BLAST in chunks of %u: frame %u differs", CH[c], i / 2u);
    }
    bl_setup(&e1, &q, SD_BF_STEPS, bl_quarters());   /* off, or stopped: silent */
    e1.bl.on = 0;
    run(&e1, a, SD_FS, 256);
    for (pk = 0, i = 0; i < 2u * SD_FS; i++) pk |= a[i];
    CHECK(!pk && !e1.bl.cnt, "BLAST off: silent (%d, %u hits)", pk, e1.bl.cnt);
    bl_setup(&e1, &q, SD_BF_STEPS, 0);          /* on, no steps: silent too */
    run(&e1, a, SD_FS, 256);
    for (pk = 0, i = 0; i < 2u * SD_FS; i++) pk |= a[i];
    CHECK(!pk && !e1.bl.cnt, "BLAST without steps: silent (%d, %u hits)", pk, e1.bl.cnt);
    bl_setup(&e1, &q, SD_BF_STEPS, bl_quarters());
    e1.seq_run = 0;
    run(&e1, a, SD_FS, 256);
    CHECK(!e1.bl.cnt, "BLAST stopped: no hit (%u)", e1.bl.cnt);
    {                                           /* FIRE's others, 2 s at 120 BPM */
        static const uint32_t F[] = {SD_BF_4, SD_BF_8, SD_BF_SEQA, SD_BF_SEQB}, W[] = {4, 8, 0, 0};
        for (k = 0; k < 4u; k++) {
            bl_setup(&e1, &q, F[k], 0);
            run(&e1, a, 2u * SD_FS, 256);
            if (k < 2u) CHECK(e1.bl.cnt == W[k], "BLAST FIRE %s: %u hits in 2 s (want %u)", k ? "1/8" : "1/4", e1.bl.cnt, W[k]);
            else if (k == 2u) CHECK(e1.bl.cnt >= 4u, "BLAST FIRE SEQ A: %u hits on its notes in 2 s (want some)", e1.bl.cnt);
            else CHECK(e1.bl.cnt == 0u, "BLAST FIRE SEQ B: %u hits (B empty: none)", e1.bl.cnt);
        }
        {                                       /* RADAR: a hit on each of its 1s */
            SdPatch r = q;
            uint32_t ones = 0, last;
            r.tur_set = 0x80u; r.tur_ld = 5u;
            bl_setup(&e1, &r, SD_BF_RADAR, 0);
            for (i = 0, last = e1.tur_count; i < 2u * SD_FS; i += SD_SUB) {
                run(&e1, a, SD_SUB, SD_SUB);
                if (e1.tur_count != last) { last = e1.tur_count; ones += e1.tur_reg & 1u; }
            }
            CHECK(ones > 2u && (e1.bl.cnt == ones || e1.bl.cnt + 1u == ones || e1.bl.cnt == ones + 1u),
                  "BLAST FIRE RADAR: %u hits, %u ones", e1.bl.cnt, ones);
        }
    }
    for (side = 0; side < 2u; side++) {         /* every value at its top, then its bottom; the matrix full; PAN */
        SdPatch p = q;
        uint32_t s = 0;
        p.mod[0].src = SD_MS_LFO1; p.mod[0].dst = SD_MD_BBOOM; p.mod[0].amt = 32767;
        p.mod[1].src = SD_MS_LFO1; p.mod[1].dst = SD_MD_BDECAY; p.mod[1].amt = -32767;
        p.mod[2].src = SD_MS_LFO1; p.mod[2].dst = SD_MD_BPUNCH; p.mod[2].amt = 32767;
        p.mod[3].src = SD_MS_LFO1; p.mod[3].dst = SD_MD_BDRIVE; p.mod[3].amt = -32767;
        p.mod[4].src = SD_MS_LFO1; p.mod[4].dst = SD_MD_BLVL; p.mod[4].amt = 32767;
        p.mod[5].src = SD_MS_LFO1; p.mod[5].dst = SD_MD_BTUNE; p.mod[5].amt = 32767;
        p.mod[6].src = SD_MS_LFO1; p.mod[6].dst = SD_MD_BSWEEP; p.mod[6].amt = 32767;
        p.lfo_shape[0] = SD_LS_SQR; p.lfo_rate[0] = 30000;
        for (k = 0; k < 16u; k++) s = SD_BL_SET(s, k, k & 1u ? 2u : 1u);
        bl_setup(&e1, &p, SD_BF_STEPS, s);
        for (k = 0; k < 8u; k++) e1.bl.v[k] = side ? SD_BL_MIN[k] : SD_BL_MAX[k];
        e1.bl.level = 100;
        e1.bl.pan = (int8_t)(side ? -99 : 99);
        run(&e1, a, N, 256);
        for (pk = pl = pr = 0, i = 0; i < N; i++) {
            int32_t l = a[2u * i] < 0 ? -a[2u * i] : a[2u * i], r = a[2u * i + 1u] < 0 ? -a[2u * i + 1u] : a[2u * i + 1u];
            if (l > pk) pk = l;
            if (r > pk) pk = r;
            if (l > pl) pl = l;
            if (r > pr) pr = r;
        }
        CHECK(pk <= 32767 && pk > 1000, "BLAST at its %s: the peak %d", side ? "bottoms" : "tops", pk);
        CHECK(side ? pl > pr * 2 && pr * 6 > pl : pr > pl * 2 && pl * 6 > pr,
              "BLAST PAN %s: L %d R %d (the near side whole, the far a quarter, never gone)", side ? "L99" : "R99", pl, pr);
    }
    {                                           /* BLAST as a source: VOLUME at -100 % ducks a held note; DUCK alike */
        SdPatch p = SD_PATCH[0];
        double nd = 0, du = 0, dk = 0;
        uint32_t len = SD_FS * 2u;
        p.fx_off = 0xFFu;
        for (side = 0; side < 3u; side++) {
            SdEngine *e = side == 1u ? &e2 : &e1;
            int32_t *o = side == 1u ? b : a;
            if (side == 1u) { p.mod[0].src = SD_MS_KICK; p.mod[0].dst = SD_MD_VOL; p.mod[0].amt = -32767; }
            if (side == 2u) p.mod[0].src = 0;
            bl_setup(e, &p, SD_BF_STEPS, bl_quarters());
            e->t[0].mute = 1;                   /* (SEQ A OFF: the key's note held, A keeping time) */
            e->bl.level = 0;                    /* (BLAST unheard: the synth alone) */
            if (side == 2u) e->bl.duck = 100;
            sd_engine_note(e, 57, 110);
            run(e, o, len, 256);
            for (i = SD_FS; i < len; i++) {
                double v = (double)o[2u * i] * o[2u * i];
                if (side == 0u) nd += v; else if (side == 1u) du += v; else dk += v;
            }
        }
        CHECK(nd > 1e9 && du < nd * 0.8, "BLAST to VOLUME at -100 %%: a held note ducked to %.2f of its energy (want under "
              "0.8: its envelope, short)",
              nd > 0 ? du / nd : 0.0);
        CHECK(nd > 1e9 && dk < nd * 0.7, "BLAST's DUCK 100: %.2f of the synth's energy (want under 0.7)", nd > 0 ? dk / nd : 0.0);
    }
    {                                           /* an ENV's TRIG on its hits: ENV 1 restarts at each, held */
        SdPatch p = T_GLASS;
        uint32_t f, n1 = 0, was = 1, hits = 0, last;
        p.lv |= 4u | SD_LV_EB;                  /* (ENV 1: BLAST) */
        p.e1_a = 40; p.e1_d = 30; p.e1_s = 30;
        bl_setup(&e1, &p, SD_BF_8, 0);
        e1.t[0].mute = 1;
        e1.bl.level = 0;
        sd_engine_note(&e1, 60, 100);
        for (f = 0, last = 0; f < 2u * SD_FS; f += SD_SUB) {
            const SdVoice *v = &e1.voice[e1.m_last];
            run(&e1, a, SD_SUB, SD_SUB);
            if (f < SD_FS / 4u) { was = v->env1.stage == SD_ENV_ATTACK; last = e1.bl.cnt; continue; }
            if (v->env1.stage == SD_ENV_ATTACK && !was) n1++;
            hits += e1.bl.cnt != last;
            last = e1.bl.cnt;
            was = v->env1.stage == SD_ENV_ATTACK;
        }
        CHECK(hits >= 6u && n1 >= hits - 1u && n1 <= hits + 1u, "ENV 1's TRIG BLAST: %u restarts for %u hits", n1, hits);
        CHECK(e1.bl.pumpq == 0 || e1.bl.fol > 0, "PUMP: its source from its follower (%d)", e1.bl.pumpq);
        {                                       /* PUMP: up at each hit (~2 ms), let go over ~190 ms */
            int32_t top = 0, low = 32767;
            for (f = 0; f < SD_FS / 2u; f += SD_SUB) {
                run(&e1, a, SD_SUB, SD_SUB);
                if (e1.bl.pumpq > top) top = e1.bl.pumpq;
                if (e1.bl.pumpq < low) low = e1.bl.pumpq;
            }
            CHECK(top >= 32000 && low < top / 2, "PUMP at 1/8: up to %d, down to %d between (want full, then under half)",
                  top, low);
        }
    }
    {                                           /* B TUNE: whole semitones in the master key (C minor: no E, no A) */
        SdPatch p = q;
        SdPattern pt;
        uint32_t bad = 0, seen = 0, t;
        sd_pattern_default(&pt);
        pt.scale = SD_SC_MINOR; pt.root = SD_ROOT_SET | 0u;
        p.mod[0].src = SD_MS_LFO1; p.mod[0].dst = SD_MD_BTUNE; p.mod[0].amt = 32767;
        p.lfo_rate[0] = 9000;
        bl_setup(&e1, &p, SD_BF_8, 0);
        sd_engine_pattern(&e1, &pt);
        e1.bl.v[SD_BL_TUNE] = 36;               /* (C) */
        for (i = 0, t = 0; i < 4u * SD_FS; i += SD_SUB) {
            run(&e1, a, SD_SUB, SD_SUB);
            if (!e1.bl.hit) continue;
            t = (uint32_t)(36 + e1.bl.tn) % 12u;
            seen |= 1u << t;
            bad += t == 4u || t == 9u || t == 1u || t == 6u || t == 11u;
        }
        CHECK(!bad && (seen & ~1u), "B TUNE in C minor: %u hits out of the key, notes seen %03x", bad, seen);
    }
}

/* BLAST's IMPACT and SEND: SCATTER 0 every hit the same, 100 each its own angle and point (an accent straight); NOISE
 * and COLOR's brightness; RING a ring at the hit, short, and still at rest after; the sends 0 the dry alone, sample for sample, each
 * send heard in its engine (DIST waking DISTROY, D-SEND and R-SEND a tail after the kick is gone); every value at its
 * top with every send through a patch with its engines on: no overflow (UBSan's run), never past full scale */
static double bl_energy(const int32_t *x, uint32_t from, uint32_t to, int hi)   /* (hi: the first difference's) */
{
    double s = 0;
    uint32_t i;
    for (i = from; i < to; i++) {
        double v = hi ? (double)x[2u * i] - x[2u * i - 2u] : (double)x[2u * i];
        s += v * v;
    }
    return s;
}
static SdSpaceMem bl_sm;
static void bl_one(SdEngine *e, const SdPatch *p)  /* one hit, nothing else playing (SPACE's memory: the plate, or
                                                   the room with bl_room) */
{
    static uint8_t bl_room;
    memset(&bl_sm, 0, sizeof bl_sm);
    sd_engine_init(e);
    e->sm = &bl_sm;
    e->sp_room = bl_room;
    bl_room ^= 1u;
    if (p) sd_engine_patch(e, p);
    e->bl.req = SD_BL_VN;
}
/* each step its own: VEL (its envelope's top), PITCH (B TUNE's note over TUNE), ROLL (its hits over its 16th, evenly),
   PROB (a step at 0 never, at 50 about half); FOLLOW: ROOT A, ROOT B a track's transpose (to the nearest, within a
   tritone); DUCK with DIST: the kick's own way into DISTROY never ducked, the synth's dipped there */
static void test_blast_steps(void)
{
    SdPatch q = SD_PATCH[0], fx = SD_PATCH[0];
    uint32_t i, k, n, at[8], st[8], ac[8], hits1 = 0;
    int32_t ev[8], tn[8];
    q.fx_off = 0xFFu;
    bl_setup(&e1, &q, SD_BF_STEPS, SD_BL_SET(SD_BL_SET(0u, 0, 1u), 4, 1u));
    e1.bl.svel[0] = 40; e1.bl.srol[0] = 3;
    e1.bl.svel[4] = 100; e1.bl.spit[4] = 5;
    for (n = 0, i = 0; i < 2u * SD_FS && n < 8u; i += SD_SUB) {   /* (a bar) */
        run(&e1, a, SD_SUB, SD_SUB);
        if (e1.bl.hit) { at[n] = i; st[n] = e1.bl.step; ac[n] = e1.bl.acc; ev[n] = e1.bl.env; tn[n] = e1.bl.tn; n++; }
    }
    {
        uint32_t q16 = SD_FS / 8u, d1 = at[1] - at[0], d2 = at[2] - at[1];   /* (a 16th at 120: 6000 frames) */
        CHECK(n == 4u && st[0] == 0u && st[1] == 0u && st[2] == 0u && st[3] == 4u, "STEP: ROLL 3 on step 1, then step 5: "
              "%u hits (steps %u %u %u %u)", n, st[0], st[1], st[2], st[3]);
        CHECK(d1 + SD_SUB >= q16 / 3u && d1 <= q16 / 3u + SD_SUB && d2 + SD_SUB >= q16 / 3u && d2 <= q16 / 3u + SD_SUB,
              "ROLL 3: its hits %u and %u frames apart (a 16th's third: %u)", d1, d2, q16 / 3u);
        CHECK(!ac[0] && ac[3] && ev[0] * 2 < ev[3] && ev[0] * 3 > ev[3], "VEL: 40 %% under 100 %% (%d, %d), 100 an accent",
              ev[0], ev[3]);
        CHECK(tn[0] == 0 && tn[3] == 5, "PITCH: step 5 at +5 (%d), step 1 at TUNE (%d)", tn[3], tn[0]);
    }
    for (k = 0; k < 2u; k++) {                  /* PROB: 0 (missed always), 50 */
        bl_setup(&e1, &q, SD_BF_STEPS, SD_BL_SET(0u, 0, 1u));
        e1.bl.smiss[0] = (uint8_t)(k ? 50u : 100u);
        for (i = 0; i < 4u; i++) run(&e1, a, 4u * SD_FS, 256);   /* (8 bars, 4 s at a time) */
        if (!k) CHECK(e1.bl.cnt == 0u, "PROB 0: %u hits in 8 bars", e1.bl.cnt);
        else hits1 = e1.bl.cnt;
    }
    CHECK(hits1 >= 2u && hits1 <= 6u, "PROB 50: %u hits in 8 bars (2..6)", hits1);
    {                                           /* FOLLOW: the kick on the track's root (its key as it plays now) or
                                                   its note, in tune: whole semitones, nearest TUNE, whatever BOOM and
                                                   SCATTER do; OFF: TUNE as it is */
        static const struct { uint8_t f; int8_t xa, xb; uint8_t ra, rb; } F[] = {
            {SD_BW_OFF, 5, 0, 0, 0}, {SD_BW_ROOTA, 5, 0, 0, 0}, {SD_BW_ROOTA, 7, 0, 2, 0}, {SD_BW_ROOTA, -14, 0, 9, 0},
            {SD_BW_ROOTB, 5, 3, 0, 4}, {SD_BW_ROOTB, 0, 12, 0, 11}, {SD_BW_NOTEA, 3, 0, 5, 0}, {SD_BW_NOTEB, 0, -2, 0, 7}};
        for (k = 0; k < sizeof F / sizeof F[0]; k++) {
            uint32_t tr = (F[k].f - 1u) & 1u, want, got;
            bl_setup(&e1, &q, SD_BF_4, 0);
            e1.bl.follow = F[k].f;
            e1.bl.v[SD_BL_BOOM] = 80;           /* (BOOM and SCATTER up: they leave a followed note) */
            e1.bl.x[SD_BI_SCATTER] = 100;
            e1.t[0].pat.root = (uint8_t)(SD_ROOT_SET | F[k].ra);   /* (each track its own key) */
            e1.t[1].pat.root = (uint8_t)(SD_ROOT_SET | F[k].rb);
            e1.t[0].xpose = e1.t[0].xpose_next = F[k].xa;   /* (GLO + a key's transpose, as the main loop sets it) */
            e1.t[1].xpose = e1.t[1].xpose_next = F[k].xb;
            for (i = 0; i < SD_FS / 4u && !e1.bl.hit; i += SD_SUB) run(&e1, a, SD_SUB, SD_SUB);
            got = (uint32_t)e1.bl.bc;
            want = !F[k].f ? (uint32_t)e1.bl.v[SD_BL_TUNE] :
                   F[k].f >= SD_BW_NOTEA ? e1.t[tr].seq_note[0] : sd_seq_xn(&e1, &e1.t[tr], sd_pat_key(&e1.t[tr].pat));
            if (!F[k].f) CHECK(e1.bl.hit && e1.bl.tn == 0, "FOLLOW OFF: the kick at TUNE (%+d)", e1.bl.tn);
            else CHECK(e1.bl.hit && got % 100u == 0u && (got / 100u) % 12u == want % 12u &&
                       (int32_t)(got / 100u) - e1.bl.v[SD_BL_TUNE] >= -6 && (int32_t)(got / 100u) - e1.bl.v[SD_BL_TUNE] <= 5,
                       "FOLLOW %u (keys %u %u, transposes %d %d), BOOM 80, SCATTER 100: the kick at %u cents, the track "
                       "at %u (its note class, whole, nearest TUNE %d)", F[k].f, F[k].ra, F[k].rb, F[k].xa, F[k].xb, got,
                       want, e1.bl.v[SD_BL_TUNE]);
        }
    }
    {                                           /* DUCK with DIST: the kick alone, DUCK 0 and 100 the same */
        fx.fx_off = 0;
        if (!fx.d_mix) fx.d_mix = 40000;
        for (k = 0; k < 2u; k++) {
            bl_one(k ? &e2 : &e1, &fx);
            e2.sp_room = e1.sp_room;            /* (bl_one takes turns: the same SPACE for both) */
            (k ? &e2 : &e1)->bl.v[SD_BL_CLICK] = 0;   /* (the click's noise each hit its own: out) */
            (k ? &e2 : &e1)->bl.x[SD_BI_DIST] = 100;
            (k ? &e2 : &e1)->bl.duck = (uint8_t)(k ? 100u : 0u);
            (k ? &e2 : &e1)->bl.req = 0;        /* (a tick first: the patch's engines on, as they are when played) */
            run(k ? &e2 : &e1, k ? b : a, SD_SUB, SD_SUB);
            (k ? &e2 : &e1)->bl.req = SD_BL_VN;
            run(k ? &e2 : &e1, k ? b : a, SD_FS / 2u, 256);
        }
        for (i = 0; i < SD_FS && a[i] == b[i]; i++) {}
        CHECK(i == SD_FS, "DUCK 100 with DIST 100: the kick through DISTROY as with DUCK 0 (frame %u differs)", i / 2u);
    }
}
/* a kick at any setting of its knobs, deep at the hit: 50 ms after a hit its pitch within an octave of TUNE (PUNCH,
   SWEEP, BOOM at their tops, every angle SCATTER gives); past it only through the matrix (B PUNCH and B SWEEP full:
   two octaves over it still) */
static void test_blast_kick(void)
{
    SdPatch q = SD_PATCH[0];
    uint32_t h, t, side;
    int32_t worst = 0, zap = 1 << 30;
    q.fx_off = 0xFFu;
    for (side = 0; side < 2u; side++) {
        SdPatch p = q;
        if (side) {                             /* (the matrix: B PUNCH and B SWEEP full, from the wheel up) */
            p.mod[0].src = SD_MS_WHEEL; p.mod[0].dst = SD_MD_BPUNCH; p.mod[0].amt = 32767;
            p.mod[1].src = SD_MS_WHEEL; p.mod[1].dst = SD_MD_BSWEEP; p.mod[1].amt = 32767;
        }
        bl_one(&e1, &p);
        e1.wheel = side ? 127u : 0u;
        e1.bl.v[SD_BL_PUNCH] = SD_BL_MAX[SD_BL_PUNCH];
        e1.bl.v[SD_BL_SWEEP] = SD_BL_MAX[SD_BL_SWEEP];
        e1.bl.v[SD_BL_BOOM] = SD_BL_MAX[SD_BL_BOOM];
        e1.bl.x[SD_BI_SCATTER] = 100;
        for (h = 0; h < 24u; h++) {
            int32_t c;
            e1.bl.req = SD_BL_VN;
            for (t = 0; t < SD_FS / 20u; t += SD_SUB) run(&e1, a, SD_SUB, SD_SUB);   /* (50 ms) */
            c = (int32_t)(((int64_t)e1.bl.pu * 100 * e1.bl.pe) >> 30);   /* (cents over TUNE now) */
            if (side) { if (c < zap) zap = c; } else if (c > worst) worst = c;
            for (t = 0; t < SD_FS / 4u; t += SD_SUB) run(&e1, a, SD_SUB, SD_SUB);
        }
    }
    CHECK(worst <= 1200, "BLAST: its knobs a kick: 50 ms after a hit at most %d cents over TUNE (want an octave at most)",
          worst);
    CHECK(zap >= 2400, "BLAST: B PUNCH and B SWEEP past the kick: 50 ms after a hit at least %d cents over (want 2400)",
          zap);
}
static void test_blast_impact(void)
{
    SdPatch q = SD_PATCH[0], fx = SD_PATCH[0];
    uint32_t i, k, n;
    q.fx_off = 0xFFu;
    {                                           /* SCATTER */
        int32_t sa[8], sp[8], pk[8];
        uint32_t distinct = 0, straight = 1;
        for (k = 0; k < 2u; k++) {
            bl_setup(&e1, &q, SD_BF_STEPS, 0);
            for (i = 0; i < 16u; i += 2u) e1.bl.steps = SD_BL_SET(e1.bl.steps, i, i == 8u ? 2u : 1u);
            e1.bl.v[SD_BL_CLICK] = 0;           /* (the click's noise each hit its own: out) */
            e1.bl.x[SD_BI_SCATTER] = (uint8_t)(k ? 100 : 0);
            for (n = 0, i = 0; i < 2u * SD_FS; i += SD_SUB) {
                run(&e1, a, SD_SUB, SD_SUB);
                if (e1.bl.hit && n < 8u) { sa[n] = e1.bl.sa; sp[n] = e1.bl.sp; pk[n] = 0; n++; }
                else if (n) { uint32_t j; for (j = 0; j < 2u * SD_SUB; j++) if (a[j] > pk[n - 1u]) pk[n - 1u] = a[j]; }
            }
            if (!k) {
                uint32_t same = n == 8u;
                for (i = 1; i < n; i++)         /* (the output's DC blocker and limiter remember the hit before) */
                    same &= sa[i] == 0 && sp[i] == 0 && (i == 4u || (pk[i] - pk[1]) * 100 <= pk[1] && (pk[1] - pk[i]) * 100 <= pk[1]);
                CHECK(same, "SCATTER 0: %u hits, each the same (peaks %d %d %d)", n, pk[1], pk[2], pk[3]);
            } else {
                for (i = 2; i < n; i++)
                    distinct += sp[i] != sp[1] && ((pk[i] - pk[1]) * 50 > pk[1] || (pk[1] - pk[i]) * 50 > pk[1]);
                straight = sa[4] == 0;          /* (the accent: the fifth hit) */
                CHECK(n == 8u && distinct >= 3u && straight, "SCATTER 100: %u of %u hits its own (2 %% apart), the accent straight (%d)",
                      distinct, n, sa[4]);
            }
        }
    }
    {                                           /* NOISE, COLOR, RING */
        double e0, en, ed, eb, r0, rr, l0, lr;
        uint32_t len = SD_FS * 2u, rest = 0;
        for (k = 0; k < 5u; k++) {
            bl_one(&e1, &q);
            e1.bl.v[SD_BL_CLICK] = 0;
            if (k == 1u || k == 2u || k == 3u) e1.bl.x[SD_BI_NOISE] = 100;
            if (k == 2u) e1.bl.x[SD_BI_COLOR] = 0;
            if (k == 3u) e1.bl.x[SD_BI_COLOR] = 100;
            if (k == 4u) e1.bl.x[SD_BI_RING] = 100;
            run(&e1, a, len, 256);
            if (k == 0u) {
                e0 = bl_energy(a, 1, SD_FS / 8u, 1);
                r0 = bl_energy(a, SD_FS / 50u, SD_FS / 5u, 1);
                l0 = bl_energy(a, SD_FS / 2u, SD_FS * 3u / 2u, 0);
            }
            if (k == 1u) en = bl_energy(a, 1, SD_FS / 8u, 1);
            if (k == 2u) ed = bl_energy(a, 1, SD_FS / 8u, 1);
            if (k == 3u) eb = bl_energy(a, 1, SD_FS / 8u, 1);
            if (k == 4u) { rr = bl_energy(a, SD_FS / 50u, SD_FS / 5u, 1); lr = bl_energy(a, SD_FS / 2u, SD_FS * 3u / 2u, 0); }
            for (i = 0; i < 6u * SD_FS && e1.bl.live; i += 256u) run(&e1, b, 256, 256);
            rest += !e1.bl.live;
        }
        CHECK(en > e0 * 4 && eb > en && ed < en, "NOISE: its debris in the top (x %.1f); COLOR 0 darker (%.2f), 100 brighter "
              "(%.2f)", e0 > 0 ? en / e0 : 0.0, en > 0 ? ed / en : 0.0, en > 0 ? eb / en : 0.0);
        CHECK(rr > r0 * 4, "RING 100: x %.1f the top 20 .. 200 ms after the hit", r0 > 0 ? rr / r0 : 0.0);
        CHECK(lr < l0 * 1.2 + 1e6, "RING 100: no tail (0.5 .. 1.5 s x %.2f)", l0 > 0 ? lr / l0 : 0.0);
        CHECK(rest == 5u, "BLAST at rest after each (%u of 5)", rest);
    }
    {                                           /* the sends: through a patch with DISTROY, TIME and SPACE on */
        double tail[5];
        uint32_t woke = 1;
        fx.fx_off = 0;
        if (!fx.d_mix) fx.d_mix = 40000;
        if (!fx.s_dlevel) fx.s_dlevel = 30000;
        if (!fx.s_rlevel) fx.s_rlevel = 30000;
        bl_one(&e1, &q);                        /* (the engines off: the dry alone) */
        run(&e1, a, SD_FS, 256);
        bl_one(&e2, &fx);                       /* (on, the sends 0: silent, at rest) */
        run(&e2, b, SD_FS, 256);
        for (i = 0; i < 2u * SD_FS && a[i] == b[i]; i++) {}
        CHECK(i == 2u * SD_FS, "BLAST's sends 0: the dry alone, sample for sample (frame %u differs)", i / 2u);
        for (k = 0; k < 5u; k++) {              /* none, DIST, D-SEND, R-SEND (the plate, the room) */
            bl_one(&e2, &fx);
            if (k) e2.bl.x[SD_BI_DIST + (k > 3u ? 2u : k - 1u)] = 100;
            for (i = 0; i < SD_FS; i += SD_SUB) {
                run(&e2, b + 2u * i, SD_SUB, SD_SUB);
                if (k == 1u && e2.bl.live && e2.d.rest) woke = 0;
            }
            run(&e2, b, SD_FS, 256);            /* (BLAST gone by now: what its engines keep) */
            tail[k] = bl_energy(b, 0, SD_FS, 0);
            CHECK(!e2.bl.live, "BLAST's send %u: the kick gone after 1 s", k);
        }
        CHECK(woke, "DIST: DISTROY awake while it sounds");
        {                                       /* DIST and the dry: whole to its middle, half at 75, none at 100;
                                                   DISTROY off: whole at 100 too */
            static const uint8_t D[5] = {0, 50, 75, 100, 100};
            int32_t o[2u * SD_SUB], g[5];
            bl_one(&e2, &fx);
            e2.bl.panv = 0;
            for (i = 0; i < SD_SUB; i++) e2.bl.bb[i] = 10000;
            for (k = 0; k < 5u; k++) {
                e2.bl.x[SD_BI_DIST] = D[k];
                e2.d.on = (uint8_t)(k < 4u);
                memset(o, 0, sizeof o);
                sd_blast_mix(&e2, o, SD_SUB, e2.bl.bb, e2.bl.panv, e2.bl.x[SD_BI_DIST]);
                g[k] = o[0];
            }
            CHECK(g[0] > 1000 && g[1] == g[0] && g[2] * 2 >= g[0] - g[0] / 50 && g[2] * 2 <= g[0] + g[0] / 50 && g[3] == 0 &&
                  g[4] == g[0], "DIST's dry: 0 %d, 50 %d, 75 %d, 100 %d, 100 with DISTROY off %d", g[0], g[1], g[2], g[3],
                  g[4]);
        }
        CHECK(tail[0] < 1e6 && tail[2] > 3e7 && tail[3] > 3e7 && tail[4] > 3e7, "D-SEND, R-SEND: a tail after the kick "
              "(%.0f, %.0f %.0f; none %.0f)", tail[2], tail[3], tail[4], tail[0]);
    }
    {                                           /* every value at its top, every send, the matrix full: in range */
        SdPatch p = fx;
        int32_t pk = 0;
        uint32_t s = 0;
        p.mod[0].src = SD_MS_LFO1; p.mod[0].dst = SD_MD_BBOOM; p.mod[0].amt = 32767;
        p.mod[1].src = SD_MS_LFO1; p.mod[1].dst = SD_MD_BDECAY; p.mod[1].amt = 32767;
        p.mod[2].src = SD_MS_LFO1; p.mod[2].dst = SD_MD_BLVL; p.mod[2].amt = 32767;
        p.mod[3].src = SD_MS_LFO1; p.mod[3].dst = SD_MD_BDRIVE; p.mod[3].amt = 32767;
        p.lfo_shape[0] = SD_LS_SQR; p.lfo_rate[0] = 30000;
        for (k = 0; k < 16u; k++) s = SD_BL_SET(s, k, k & 1u ? 2u : 1u);
        bl_setup(&e1, &p, SD_BF_STEPS, s);
        for (k = 0; k < 8u; k++) e1.bl.v[k] = SD_BL_MAX[k];
        for (k = 0; k < SD_BIS; k++) e1.bl.x[k] = 100;
        e1.bl.level = 100;
        e1.bl.duck = 100;
        run(&e1, a, N, 256);
        for (i = 0; i < 2u * N; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; }
        CHECK(pk <= 32767 && pk > 8000, "BLAST all at its tops, every send: the peak %d", pk);
        e1.bl.x[SD_BI_COLOR] = 0;
        run(&e1, a, SD_FS, 256);
    }
    {                                           /* its place in the mix: at 1/4, its first sound and LEVEL, its
                                                   loudest 400 ms (a meter's momentary, K-weighted) 2..5 dB under a
                                                   factory patch's (their TRIM: -11 LUFS) */
        Bq ks[2], kh[2];
        double win[40] = {0}, mm = -200;
        uint32_t len = 3u * SD_FS;
        bl_setup(&e1, &q, SD_BF_4, 0);
        e1.bl.level = SD_BL_LEVEL0;
        run(&e1, a, len, 256);
        kw_init(&ks[0], &kh[0]); kw_init(&ks[1], &kh[1]);
        for (i = 0; i < len; i++) {
            double l = bq(&kh[0], bq(&ks[0], a[2u * i] / 32768.0)), r = bq(&kh[1], bq(&ks[1], a[2u * i + 1u] / 32768.0));
            win[i / 4410u % 40u] += l * l + r * r;
        }
        for (i = 3; i < len / 4410u; i++) {
            double m = -0.691 + 10.0 * log10((win[i] + win[i - 1u] + win[i - 2u] + win[i - 3u]) / 17640.0 + 1e-20);
            if (m > mm) mm = m;
        }
        CHECK(mm < -13.0 && mm > -16.0, "BLAST at 1/4, its first LEVEL: its loudest 400 ms %.1f LUFS (the factory's -11)", mm);
    }
}
/* NOISE (sd_blast.h): linked, the kick's debris, struck with it and never without; a voice of its own: its steps at
 * their 16ths, the same in any chunks, whether BLAST is on or not, FIRE's others counted, the kick as it was beside it;
 * each step its VEL, LENGTH, COLOR and ROLL; the N LENGTH, N COLOR and N LEVEL destinations; off: nothing; it never
 * ducks a held note nor moves BLAST, PUMP, TRIG or ONE CYCLE; its own sends and PAN; every value at its top with the
 * matrix full: no overflow (UBSan's run), never past full scale; then at rest */
static void ns_setup(SdEngine *e, const SdPatch *p, uint32_t fire, uint32_t steps, uint32_t kick)
{
    bl_setup(e, p, fire == SD_NF_SEQA ? SD_BF_SEQA : SD_BF_STEPS, kick ? bl_quarters() : 0u);   /* (SEQ A's notes kept) */
    e->bl.on = (uint8_t)kick;
    e->bl.non = 1;
    e->bl.nfire = (uint8_t)fire;
    e->bl.nst = (uint16_t)steps;
    e->bl.x[SD_BI_NOISE] = 50;
    e->bl.x[SD_BI_COLOR] = 90;
    e->bl.nlen = 48;
}
static uint32_t ns_ms(const int32_t *x, uint32_t from, uint32_t n)   /* how long a hit at from lasts, to 1 % of its top, ms */
{
    int32_t pk = 0, v;
    uint32_t i, last = 0;
    for (i = 0; i < n; i++) { v = x[2u * (from + i)]; v = v < 0 ? -v : v; if (v > pk) pk = v; }
    for (i = 0; i < n; i++) { v = x[2u * (from + i)]; v = v < 0 ? -v : v; if (v * 100 > pk) last = i; }
    return last * 1000u / SD_FS;
}
/* TRACK's LENGTH and DIV: a row's step is SEQ's at every sub-block, SEQ A the master at the same LENGTH, DIV and SWING, its
 * steps heard or not, RESYNC off and at its bars; the other row by a LENGTH of its own; each step begins once; ROLL
 * inside its step. FIRE other than STEPS: the bar's 16 16ths whatever TRACK says. A DIV or a LENGTH turned while it plays:
 * no hit late in a step, and the row where it would have been from PLAY */
static SdPattern bl_track_pat(uint32_t len, uint32_t div, uint32_t swing)
{
    SdPattern p;
    sd_pattern_empty(&p);
    p.len = (uint8_t)len; p.div = (uint8_t)div; p.swing = (uint8_t)swing; p.seg_count = 1;
    return p;
}
static void test_bl_track(void)
{
    static const uint8_t LEN[] = {1, 3, 5, 7, 12, 16}, SW[] = {50, 62, 75}, RS[] = {SD_RS_OFF, SD_RS_BAR1, SD_RS_BAR2};
    SdPatch q = SD_PATCH[0];
    uint32_t d, l, c = 0, i, off = 0, trips = 0, began = 0, steps = 0, late = 0;
    q.fx_off = 0xFFu;
    for (d = 0; d < SD_SDIVS; d++)
        for (l = 0; l < sizeof LEN; l++, c++) {
            SdPattern p = bl_track_pat(LEN[l], d, SW[c % 3u]);
            uint32_t r = c / 2u % 2u, rs = RS[c / 3u % 3u], was = 0xFFFFFFFFu, row = 0xFFFFFFFFu, n = SD_FS * 5u, lag = 0;
            bl_setup(&e1, &q, SD_BF_STEPS, 0);
            sd_engine_pattern(&e1, &p);
            e1.rs_mode = (uint8_t)rs;
            e1.bpm = (uint8_t)(90u + c % 7u * 20u);
            e1.bl.non = 1; e1.bl.nfire = SD_NF_STEPS;
            e1.bl.rlen[r] = LEN[l]; e1.bl.rdiv[r] = (uint8_t)(d + 1u);
            e1.bl.rlen[r ^ 1u] = 11; e1.bl.rdiv[r ^ 1u] = 3;
            for (i = 0; i < n; i += SD_SUB) {
                uint32_t s;
                run(&e1, a, SD_SUB, SD_SUB);
                s = r ? e1.bl.nstep : e1.bl.step;
                if (e1.t[0].seq_count != was) { was = e1.t[0].seq_count; steps++; }
                if (e1.bl.row[r].n != row) { row = e1.bl.row[r].n; began++; }
                lag = s != e1.t[0].seq_shown || row != was ? lag + 1u : 0u;
                if (lag > 2u) off++;            /* (a sub-block or two: each rounds its own way) */
            }
            trips++;
        }
    CHECK(!off && steps + 2u * trips > began && began + 2u * trips > steps, "TRACK: a row off SEQ's step for %u sub-blocks of "
          "%u runs (its steps %u, SEQ's %u)", off, trips, began, steps);
    for (c = 0; c < 2u; c++) {                  /* FIRE 1/4, 1/8: the bar's, whatever TRACK says; STEPS: LENGTH 5's */
        bl_setup(&e1, &q, c ? SD_BF_STEPS : SD_BF_4, 1u);
        e1.bl.rlen[0] = 5; e1.bl.rdiv[0] = c ? 3 : 6;
        e1.bl.non = 1; e1.bl.nfire = c ? SD_NF_STEPS : SD_NF_8; e1.bl.nst = 1; e1.bl.x[SD_BI_NOISE] = 50; e1.bl.nlen = 40;
        e1.bl.rlen[1] = 3; e1.bl.rdiv[1] = c ? 5 : 1;
        e1.bl.srol[0] = 4;
        run(&e1, a, SD_FS * 3u, 256);           /* (24 16ths: five and four rolled, six; three eighths four, twelve) */
        CHECK(c ? e1.bl.cnt == 20u && e1.bl.ncnt == 4u : e1.bl.cnt == 6u && e1.bl.ncnt == 12u,
              "TRACK, FIRE %s: %u kicks, %u noises in 3 s", c ? "STEPS" : "1/4 and 1/8", e1.bl.cnt, e1.bl.ncnt);
    }
    bl_setup(&e1, &q, SD_BF_STEPS, 0x55555555u);   /* turned as it plays, every 0.11 s: a hit only as a step begins */
    for (i = 0, l = 0, c = 0; i < SD_FS * 8u; i += SD_SUB) {
        if (i % 4864u == 0u) { l++; e1.bl.rdiv[0] = (uint8_t)(1u + l * 5u % SD_SDIVS); e1.bl.rlen[0] = (uint8_t)(1u + l * 7u % 16u); e1.bl.row[0].len = 0; }
        run(&e1, a, SD_SUB, SD_SUB);
        if (e1.bl.cnt == c) continue;
        c = e1.bl.cnt;
        late += e1.grid_q8 - e1.bl.row[0].lo > e1.bl.row[0].w / 4u + 256u * SD_SUB;
        late += e1.bl.step != e1.bl.row[0].n % e1.bl.rlen[0];
    }
    CHECK(!late && c > 20u, "TRACK turned as it plays: %u of %u hits late in a step or off it", late, c);
}

static void test_noise(void)
{
    static const uint32_t CH[] = {1, 7, 33, 256};
    SdPatch q = SD_PATCH[0], fx = SD_PATCH[0];
    uint32_t c, i, k, n, last;
    int32_t pk;
    q.fx_off = 0xFFu;
    ns_setup(&e1, &q, SD_NF_STEPS, 0x4444u, 0);   /* its steps, BLAST off: the eighths between the quarters */
    run(&e1, a, N, 256);
    for (pk = 0, i = 0; i < 2u * N; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; }
    CHECK(pk > 3000 && pk < 26000 && e1.bl.ncnt == 8u && !e1.bl.cnt, "NOISE alone: %u hits in 4 s (want 8), BLAST's %u, "
          "the peak %d", e1.bl.ncnt, e1.bl.cnt, pk);
    for (c = 0; c < sizeof CH / sizeof CH[0]; c++) {
        ns_setup(&e2, &q, SD_NF_STEPS, 0x4444u, 0);
        run(&e2, b, N, CH[c]);
        for (i = 0; i < 2u * N && a[i] == b[i]; i++) {}
        CHECK(i == 2u * N, "NOISE in chunks of %u: frame %u differs", CH[c], i / 2u);
    }
    ns_setup(&e2, &q, SD_NF_STEPS, 0x4444u, 0);   /* (each at its 16th: 5512.5 frames apart, to a sub-block) */
    for (n = 0, last = 0, k = 0, i = 0; i < N; i += SD_SUB) {
        run(&e2, b, SD_SUB, SD_SUB);
        if (e2.bl.ncnt == last) continue;
        last = e2.bl.ncnt;
        k++;
        n += (i + SD_FS / 4u) % (SD_FS / 2u) >= 2u * SD_SUB || e2.bl.nstep % 4u != 2u;
    }
    CHECK(!n && k == 8u, "NOISE: %u of %u hits off their 16th", n, k);
    e2.bl.non = 0;                              /* off: silent, and at rest */
    run(&e2, b, SD_FS, 256);
    run(&e2, b, SD_FS, 256);
    for (n = 0, i = 0; i < 2u * SD_FS; i++) n += b[i] != b[i & 1u] || b[i] > 2 || b[i] < -2;   /* (the DC blocker's last
                                                   step or two of 32767, standing still, as after the kick) */
    CHECK(!n && !e2.bl.nlive && !e2.bl.nfeed, "NOISE off: %u of a second's samples not at rest", n);
    {                                           /* FIRE's others, 2 s at 120 BPM */
        static const uint8_t F[4] = {SD_NF_8, SD_NF_16, SD_NF_SEQA, SD_NF_SEQB}, W[4] = {8, 16, 0, 0};
        for (k = 0; k < 4u; k++) {
            ns_setup(&e1, &q, F[k], 0, 0);
            run(&e1, a, 2u * SD_FS, 256);
            n = e1.bl.ncnt;
            CHECK(k == 2u ? n >= 4u : n == W[k], "NOISE FIRE %u: %u hits in 2 s (want %u; SEQ A some)", F[k], n, W[k]);
        }
        {
            SdPatch r = q;
            uint32_t ones = 0;
            r.tur_set = 0x80u; r.tur_ld = 5u;
            ns_setup(&e1, &r, SD_NF_RADAR, 0, 0);
            for (i = 0, last = e1.tur_count; i < 2u * SD_FS; i += SD_SUB) {
                run(&e1, a, SD_SUB, SD_SUB);
                if (e1.tur_count != last) { last = e1.tur_count; ones += e1.tur_reg & 1u; }
            }
            CHECK(ones > 2u && e1.bl.ncnt + 1u >= ones && e1.bl.ncnt <= ones + 1u, "NOISE FIRE RADAR: %u hits, %u ones",
                  e1.bl.ncnt, ones);
        }
    }
    {                                           /* LINK: with the kick, never without; the kick beside a voice of its own */
        double k0, k1, k2;
        ns_setup(&e1, &q, SD_NF_LINK, 0xFFFFu, 1);
        run(&e1, a, N, 256);
        CHECK(e1.bl.cnt == 8u && !e1.bl.ncnt && !e1.bl.nlive, "NOISE linked: the kick's %u hits, no voice of its own (%u)",
              e1.bl.cnt, e1.bl.ncnt);
        k1 = bl_energy(a, SD_FS / 2u, SD_FS / 2u + SD_FS / 50u, 1);
        e1.bl.x[SD_BI_NOISE] = 0;
        ns_setup(&e2, &q, SD_NF_LINK, 0xFFFFu, 1);
        e2.bl.on = 0;
        run(&e2, b, SD_FS, 256);
        for (pk = 0, i = 0; i < 2u * SD_FS; i++) pk |= b[i];
        CHECK(!pk, "NOISE linked, BLAST off: silent (%d)", pk);
        ns_setup(&e2, &q, SD_NF_STEPS, 0, 1);   /* (own, no steps: the kick alone) */
        run(&e2, b, N, 256);
        k0 = bl_energy(b, SD_FS / 2u, SD_FS / 2u + SD_FS / 50u, 1);
        CHECK(k1 > k0 * 2, "NOISE linked: heard in the kick's top (x %.1f)", k0 > 0 ? k1 / k0 : 0.0);
        ns_setup(&e1, &q, SD_NF_STEPS, 0x4444u, 0);
        run(&e1, a, N, 256);                    /* (the noise alone, the kick alone (b), both: their sum) */
        ns_setup(&e2, &q, SD_NF_STEPS, 0x4444u, 1);
        for (k2 = 0, i = 0; i < N; i += 256u) {
            uint32_t j, m = N - i < 256u ? N - i : 256u;
            int32_t o[512];
            run(&e2, o, m, 256);
            for (j = 0; j < 2u * m; j++) { double d = o[j] - a[2u * i + j] - b[2u * i + j]; d = d < 0 ? -d : d; if (d > k2) k2 = d; }
        }
        CHECK(k2 <= 4.0, "NOISE beside BLAST: the two's sum, the kick as it was (off by %.0f at most)", k2);
    }
    {                                           /* each step its own; the destinations */
        uint32_t ms[4], g = SD_FS / 2u;
        double hi[2], lo[2];
        ns_setup(&e1, &q, SD_NF_STEPS, 0x1111u, 0);
        e1.bl.x[SD_BI_COLOR] = 60;
        e1.bl.nsl[4] = 24; e1.bl.nsc[4] = -30; e1.bl.nvel[8] = 40; e1.bl.nsl[12] = -20;
        run(&e1, a, 2u * SD_FS, 256);
        for (k = 0; k < 4u; k++) ms[k] = ns_ms(a, k * g, g - 512u);
        CHECK(ms[0] >= 25u && ms[0] <= 45u && ms[1] >= 160u && ms[1] <= 230u && ms[3] <= 20u, "STEP LENGTH: as set %u ms, "
              "+24 %u, -20 %u", ms[0], ms[1], ms[3]);
        for (k = 0; k < 2u; k++) { hi[k] = bl_energy(a, k * g + 1u, k * g + 1500u, 1); lo[k] = bl_energy(a, k * g + 1u, k * g + 1500u, 0); }
        CHECK(hi[1] / lo[1] < hi[0] / lo[0] * 0.8, "STEP COLOR -30: darker (%.2f under %.2f)", hi[1] / lo[1], hi[0] / lo[0]);
        CHECK(bl_energy(a, 2u * g + 1u, 2u * g + 1500u, 0) < lo[0] * 0.6, "STEP VEL 40 under 78");
        ns_setup(&e1, &q, SD_NF_STEPS, 1u, 0);
        e1.bl.nroll = 3u;
        run(&e1, a, SD_FS / 8u, 256);
        CHECK(e1.bl.ncnt == 4u, "STEP ROLL 4: %u hits in its 16th", e1.bl.ncnt);
        for (k = 0; k < 3u; k++) {              /* N LENGTH, N COLOR, N LEVEL, the wheel up */
            SdPatch p = q;
            uint32_t j;
            double e[2], h[2];
            p.mod[0].src = SD_MS_WHEEL; p.mod[0].amt = (int16_t)(k == 0u ? 16384 : -16384);
            p.mod[0].dst = (uint8_t)(k == 0u ? SD_MD_NLEN : k == 1u ? SD_MD_NCOL : SD_MD_BNOISE);
            for (j = 0; j < 2u; j++) {
                ns_setup(&e1, &p, SD_NF_STEPS, 0x10u, 0);
                e1.wheel = j ? 127u : 0u;
                run(&e1, a, SD_FS, 256);
                ms[j] = ns_ms(a, g, g - 512u);
                e[j] = bl_energy(a, g + 1u, g + 1500u, 0);
                h[j] = bl_energy(a, g + 1u, g + 1500u, 1) / (e[j] + 1);
            }
            if (k == 0u) CHECK(ms[1] > 3u * ms[0], "N LENGTH +50 %%: %u ms from %u", ms[1], ms[0]);
            if (k == 1u) CHECK(h[1] < h[0] * 0.8, "N COLOR -50 %%: darker (%.2f under %.2f)", h[1], h[0]);
            if (k == 2u) CHECK(e[1] < e[0] * 0.05, "N LEVEL -50 %% on LEVEL 50: %.3f of it", e[1] / e[0]);
        }
    }
    {                                           /* a note held: as loud under NOISE's hits, DUCK full */
        SdPatch p = SD_PATCH[0];
        uint32_t moved = 0;
        p.fx_off = 0xFFu;
        for (k = 0; k < 2u; k++) {
            SdEngine *e = k ? &e2 : &e1;
            ns_setup(e, &p, SD_NF_16, 0, 0);
            e->t[0].mute = 1;
            e->bl.non = (uint8_t)k;
            e->bl.x[SD_BI_NOISE] = 0;           /* (unheard: the synth alone) */
            e->bl.duck = 100;
            sd_engine_note(e, 57, 110);
            for (i = 0; i < SD_FS; i += SD_SUB) {
                run(e, (k ? b : a) + 2u * i, SD_SUB, SD_SUB);
                moved |= e->bl.hit | (uint32_t)(e->bl.pumpq | e->bl.envq);
            }
        }
        for (i = 0; i < 2u * (SD_FS - SD_SUB) && a[i] == b[i]; i++) {}
        CHECK(i == 2u * (SD_FS - SD_SUB) && e2.bl.ncnt == 8u && !moved, "NOISE under DUCK 100: the synth as it was "
              "(frame %u differs), %u hits, none BLAST's", i / 2u, e2.bl.ncnt);
    }
    {                                           /* its sends: each heard in its engine after it is gone; PAN */
        double tail[4];
        int32_t pl = 0, pr = 0;
        fx.fx_off = 0;
        if (!fx.d_mix) fx.d_mix = 40000;
        if (!fx.s_dlevel) fx.s_dlevel = 30000;
        if (!fx.s_rlevel) fx.s_rlevel = 30000;
        for (k = 0; k < 4u; k++) {
            uint32_t woke = 1;
            bl_one(&e1, &fx);
            e1.bl.req = 0;
            e1.bl.nfire = SD_NF_STEPS;
            e1.bl.nlen = 70;
            e1.bl.x[SD_BI_NOISE] = 100;
            if (k) e1.bl.nsx[k - 1u] = 100;
            e1.bl.nreq = 100;
            for (i = 0; i < SD_FS; i += SD_SUB) {
                run(&e1, a, SD_SUB, SD_SUB);
                if (k == 1u && e1.bl.nlive && e1.d.rest) woke = 0;
            }
            run(&e1, a, SD_FS, 256);
            tail[k] = bl_energy(a, 0, SD_FS, 0);
            CHECK(woke && !e1.bl.nlive && !e1.bl.nfeed && e1.bl.ncnt == 1u, "NOISE's send %u: gone after 1 s", k);
        }
        CHECK(tail[0] < 1e6 && tail[2] > 1e7 && tail[3] > 1e7, "NOISE's D-SEND, R-SEND: a tail after it (%.0f %.0f; none "
              "%.0f)", tail[2], tail[3], tail[0]);
        ns_setup(&e1, &q, SD_NF_16, 0, 0);
        e1.bl.npan = 99;
        run(&e1, a, SD_FS, 256);
        for (i = 0; i < SD_FS; i++) { if (a[2u * i] > pl) pl = a[2u * i]; if (a[2u * i + 1u] > pr) pr = a[2u * i + 1u]; }
        CHECK(pr > pl * 2 && pl * 6 > pr, "NOISE PAN R99: L %d R %d", pl, pr);
    }
    for (k = 0; k < 4u; k++) {                  /* every value at its top (COLOR at each end), the matrix full */
        SdPatch p = fx;
        p.mod[0].src = SD_MS_LFO1; p.mod[0].dst = SD_MD_NLEN; p.mod[0].amt = 32767;
        p.mod[1].src = SD_MS_LFO1; p.mod[1].dst = SD_MD_NCOL; p.mod[1].amt = (int16_t)(k & 1u ? 32767 : 0);
        p.mod[2].src = SD_MS_LFO1; p.mod[2].dst = SD_MD_BNOISE; p.mod[2].amt = 32767;
        p.lfo_shape[0] = SD_LS_SQR; p.lfo_rate[0] = 30000;
        ns_setup(&e1, &p, SD_NF_STEPS, 0xFFFFu, 1);
        for (i = 0; i < 16u; i++) { e1.bl.nvel[i] = 100; e1.bl.nsl[i] = i & 1u ? 31 : -32; e1.bl.nsc[i] = (int8_t)(i & 2u ? 100 : -100); }
        e1.bl.nroll = 0xFFFFFFFFu;
        e1.bl.x[SD_BI_NOISE] = 100;
        e1.bl.x[SD_BI_COLOR] = (uint8_t)(k & 2u ? 100 : 0);
        e1.bl.nlen = SD_NL_MAX;
        e1.bl.nsx[0] = e1.bl.nsx[1] = e1.bl.nsx[2] = 100;
        e1.bl.npan = (int8_t)(k & 1u ? 99 : -99);
        e1.bl.level = 100; e1.bl.duck = 100; e1.bl.x[SD_BI_DIST] = 100;
        run(&e1, a, 2u * SD_FS, 256);
        for (pk = 0, i = 0; i < 4u * SD_FS; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > pk) pk = v; }
        CHECK(pk <= 32767 && pk > 4000, "NOISE all at its tops (%u): the peak %d", k, pk);
    }
}
#endif

static void test_silence(void)
{
    uint32_t i;
    sd_engine_init(&e1);
    run(&e1, a, SD_FS, 256);
    for (i = 0; i < 2u * SD_FS; i++)
        if (a[i]) break;
    CHECK(i == 2u * SD_FS, "silence: frame %u is %d", i / 2u, a[i]);
}

static void test_chunking(void)
{
    static const uint32_t CH[] = {1, 7, 31, 32, 33, 100, 256, 1000};
    uint32_t c, i, p;
    for (p = 0; p < SD_PATCHES; p++) {       /* every patch: the fold ramp, the Reactor, DISTROY, SPACE continue
                                                   across calls too */
        static SdSpaceMem cm1, cm2;
        memset(&cm1, 0, sizeof cm1);
        sd_engine_init(&e1);
        e1.sm = &cm1;
        sd_engine_patch(&e1, &SD_PATCH[p]);
        e1.seq_run = 1;
        run(&e1, a, N, 256);
        for (c = 0; c < sizeof CH / sizeof CH[0]; c++) {
            memset(&cm2, 0, sizeof cm2);
            sd_engine_init(&e2);
            e2.sm = &cm2;
            sd_engine_patch(&e2, &SD_PATCH[p]);
            e2.seq_run = 1;
            run(&e2, b, N, CH[c]);
            for (i = 0; i < 2u * N; i++)
                if (a[i] != b[i]) break;
            CHECK(i == 2u * N, "%s, chunks of %u: differs from 256 at frame %u", SD_PATCH_NAME[p], CH[c], i / 2u);
        }
    }
}

static void test_timing(void)
{
    static const uint32_t BPM[] = {40, 97, 120, 133, 175, 240};
    uint32_t t, f;
    for (t = 0; t < sizeof BPM / sizeof BPM[0]; t++) {
        uint32_t starts = 0, worst = 0;
        uint8_t last = 0xFF;
        sd_engine_init(&e1);
        e1.bpm = (uint16_t)BPM[t];
        e1.seq_run = 1;
        for (f = 0; f < N; f++) {               /* frame by frame: a step's first frame is where seq_shown changes */
            int32_t o[2] = {0, 0};
            sd_engine_render(&e1, o, 1);
            if (e1.t[0].seq_shown != last || (f == 0)) {
                /* exact start of step k: k * FS * 60 / (bpm * 4) frames; seq_shown changed in the frame just rendered */
                double exact = (double)starts * SD_FS * 60.0 / (BPM[t] * 4.0);
                double late = (double)f - exact;
                uint32_t l = late < 0 ? 999u : (uint32_t)late;
                if (l > worst) worst = l;
                last = e1.t[0].seq_shown;
                starts++;
            }
        }
        CHECK(starts > 4u, "%u BPM: only %u steps", BPM[t], starts);
        CHECK(worst < SD_SUB, "%u BPM: a step %u frames late (more than a sub-block)", BPM[t], worst);
    }
}

static void test_clicks(void)
{
    uint32_t i;
    int32_t worst = 0;
    sd_engine_init(&e1);
    e1.bpm = 240;
    e1.seq_run = 1;
    run(&e1, a, N, 256);
    for (i = 1; i < N; i++) {
        int32_t d = a[2u * i] - a[2u * (i - 1u)];
        if (d < 0) d = -d;
        if (d > worst) worst = d;
    }
    /* the highest note of the loop (root + 15 = C4, 261.6 Hz) at its level (120 * 128): slope 2 pi f / fs * A = 573 */
    CHECK(worst <= 640, "a jump of %d between two frames (the sine alone: <= 573)", worst);
}

/* ---- the operator alone: one cycle of 1024 frames (inc 2^22) at full level, no ramps */
#define CYC 1024u
static SdBank tb;                               /* a bank alone, without the engine: the oscillator's tests */
static SdVoice tv;

static void bank_cycle(const SdPatch *p, int32_t *buf)   /* two cycles of 1024 frames (note inc 2^22); the 2nd */
{
    uint32_t i, c;
    memset(&tb, 0, sizeof tb);
    memset(&tv, 0, sizeof tv);
    tb.sh.fg = tb.sh.fg_next = 4096;
    tb.sh.last_tr = -1;
    tv.inc = 1u << 22;
    tv.note = 60;                               /* below the tracking's knee */
    tv.env2.lvl = SD_ONE;                       /* ENV2 full: a modulator's index is its level x XM */
    sd_bank_params(&tb, p, &p->bank[0], &tv, 1, 65536u);   /* twice first: the level and fold ramps settle */
    for (c = 0; c < 2u; c++)
        for (i = 0; i < CYC; i += SD_SUB) {
            sd_bank_params(&tb, p, &p->bank[0], &tv, 1, 65536u);
            memset(tb.bus, 0, sizeof tb.bus);
            memset(tb.mix, 0, sizeof tb.mix);
            sd_bank_run(&tb, 0, SD_SUB);
            memcpy(buf + i, tb.mix, sizeof tb.mix);
        }
}

static int32_t op_cycle(uint32_t warp, uint32_t fold, int32_t *wave)   /* one oscillator; -> the largest |sample| */
{
    static int32_t buf[CYC];
    SdPatch p = SD_PATCH_SINE;
    int32_t peak = 0;
    uint32_t i;
    p.warp = (uint16_t)warp; p.fold = (uint16_t)fold;
    bank_cycle(&p, buf);
    for (i = 0; i < CYC; i++) {
        int32_t a = buf[i] < 0 ? -buf[i] : buf[i];
        if (wave) wave[i] = buf[i];
        if (a > peak) peak = a;
    }
    return peak;
}

static double harm(const int32_t *w, uint32_t h)   /* the h-th harmonic's amplitude, full scale 1 */
{
    double re = 0, im = 0;
    uint32_t i;
    for (i = 0; i < CYC; i++) {
        re += w[i] * cos(2 * M_PI * h * i / CYC);
        im += w[i] * sin(2 * M_PI * h * i / CYC);
    }
    return 2 * sqrt(re * re + im * im) / CYC / 32767.0;
}

static double rms_diff(const int32_t *a, const int32_t *b)
{
    double s = 0;
    uint32_t i;
    for (i = 0; i < CYC; i++) s += (double)(a[i] - b[i]) * (a[i] - b[i]);
    return sqrt(s / CYC) / 32767.0;
}

static uint32_t crossings(const int32_t *w)     /* sign changes in a cycle */
{
    uint32_t i, c = 0;
    for (i = 0; i < CYC; i++) c += (w[i] < 0) != (w[(i + 1u) % CYC] < 0);
    return c;
}

static void test_lut(void)
{
    uint32_t i;
    double worst = 0;
    for (i = 0; i < 65536u; i++) {
        uint32_t p = i * 65537u;
        double err = fabs(sd_lut(p) - 32767.0 * sin(2 * M_PI * p / 4294967296.0));
        if (err > worst) worst = err;
    }
    CHECK(worst <= 2.5, "the table's sine is %.1f LSB off", worst);
}

static void test_identity(void)
{
    static int32_t w[CYC];
    uint32_t i;
    int32_t worst = 0;
    op_cycle(0, 0, w);
    for (i = 0; i < CYC; i++) {
        int32_t d = w[i] - ((sd_lut(((i + 1u) << 22) + 0x40000000u) * 32767) >> 15);   /* level 65535 = 32767 */
        if (d < 0) d = -d;
        if (d > worst) worst = d;
    }
    CHECK(worst == 0, "warp 0 fold 0 is not the plain cosine: %d LSB off", worst);
}

static double step_median(const double *step, uint32_t n)
{
    double t[257];
    uint32_t i, j;
    memcpy(t, step, n * sizeof *t);
    for (i = 0; i < n; i++)
        for (j = i + 1u; j < n; j++)
            if (t[j] < t[i]) { double x = t[i]; t[i] = t[j]; t[j] = x; }
    return t[n / 2u];
}

/* the warp: sine 0, triangle 20, saw 40, pulse 99 */
static void test_warp(void)
{
    static const struct { uint32_t w; const char *name; double h2lo, h2hi, h3lo, h3hi; } A[] = {
        {0, "sine (0)", 0, 0.001, 0, 0.001},
        {SD_WARP_ROW_TRI * 512u, "triangle (20)", 0, 0.01, 0.09, 0.13},          /* 1/9 */
        {SD_WARP_ROW_SAW * 512u, "saw (40)", 0.42, 0.56, 0.27, 0.38},            /* 1/2, 1/3 */
        {65535, "pulse (99)", 0, 0.05, 0.25, 0.40}};                             /* 0, 1/3 */
    static int32_t w0[CYC], w1[CYC];
    double step[257], med, worst = 0, h1, h2, h3;
    uint32_t i, at = 0, n = 0, b;
    for (i = 0; i < 4u; i++) {
        op_cycle(A[i].w, 0, w0);
        h1 = harm(w0, 1); h2 = harm(w0, 2) / h1; h3 = harm(w0, 3) / h1;
        printf("warp %-14s h2/h1 %.3f h3/h1 %.3f\n", A[i].name, h2, h3);
        CHECK(h2 >= A[i].h2lo && h2 <= A[i].h2hi && h3 >= A[i].h3lo && h3 <= A[i].h3hi, "warp at %s is off", A[i].name);
    }
    /* continuity: consecutive steps of 1/256 move the waveform by similar, small amounts, the hand-overs included */
    op_cycle(0, 0, w0);
    for (i = 256; i <= 65536u; i += 256u, n++) {
        op_cycle(i > 65535u ? 65535u : i, 0, w1);
        step[n] = rms_diff(w0, w1);
        if (step[n] > worst) { worst = step[n]; at = i; }
        memcpy(w0, w1, sizeof w0);
    }
    med = step_median(step, n);
    printf("warp sweep: steps of 1/256 move the wave %.4f (median) .. %.4f (at %u) rms\n", med, worst, at);
    CHECK(worst < 0.04, "warp jumps %.3f rms at %u", worst, at);
    for (b = SD_WARP_ROW_TRI * 2u; b <= SD_WARP_ROW_SAW * 2u; b += (SD_WARP_ROW_SAW - SD_WARP_ROW_TRI) * 2u) {
        /* the steps that cross a hand-over, against the steps just before and after: a seam stands out */
        double around = step[b - 3u] > step[b + 1u] ? step[b - 3u] : step[b + 1u];
        printf("warp hand-over at %u/256: steps %.4f %.4f %.4f %.4f\n", b, step[b - 3u], step[b - 1u], step[b],
               step[b + 1u]);
        CHECK(step[b - 1u] < 2.0 * around && step[b] < 2.0 * around, "warp jumps at its hand-over %u/256", b);
    }
}

static void test_fold(void)
{
    static const uint32_t AT[] = {0, 19661, 42598, 55705, 65535};   /* 0, .30, .65, .85, 1 */
    static int32_t w0[CYC], w1[CYC];
    uint32_t i, c[5], n, at = 0;
    double step[257], worst = 0;
    for (i = 0; i < 5u; i++) { op_cycle(0, AT[i], w0); c[i] = crossings(w0); }
    printf("fold: crossings a cycle at 0 .30 .65 .85 1: %u %u %u %u %u\n", c[0], c[1], c[2], c[3], c[4]);
    CHECK(c[0] == 2u && c[1] == 2u, "fold up to .30 should only bend the peaks");
    CHECK(c[2] >= 4u && c[2] <= 6u, "fold at .65 should fold once or twice");
    CHECK(c[3] > c[2] && c[4] > c[3] && c[4] >= 14u, "fold should keep folding to the end");
    /* continuity: no step of 1/256 moves the wave much more than its neighbours do (the fold speeds up toward the
     * extreme region by design, so the test is local: a jump, not a fast region) */
    op_cycle(0, 0, w0);
    for (i = 256, n = 0; i <= 65536u; i += 256u, n++) {
        op_cycle(0, i > 65535u ? 65535u : i, w1);
        step[n] = rms_diff(w0, w1);
        memcpy(w0, w1, sizeof w0);
    }
    for (i = 1; i + 1u < n; i++) {
        double r = step[i] / (step[i - 1u] > step[i + 1u] ? step[i - 1u] : step[i + 1u]);
        if (r > worst) { worst = r; at = i; }
    }
    printf("fold sweep: steps of 1/256 move the wave %.4f (at .30) %.4f (.65) %.4f (.85) %.4f (1) rms; worst jump "
           "%.2f x its neighbours\n", step[76], step[166], step[217], step[n - 1u], worst);
    CHECK(worst < 2.0, "fold jumps at %u/256: %.2f x its neighbours", at + 1u, worst);
}

static void test_extremes(void)
{
    static const uint16_t V[] = {0, 32768, 65535};
    uint32_t x, y, al, md, note, k;
    int32_t worst = 0;
    for (x = 0; x < 3u; x++)
        for (y = 0; y < 3u; y++) {
            int32_t p = op_cycle(V[x], V[y], 0);
            if (p > worst) worst = p;
        }
    CHECK(worst <= 32767, "the operator reaches %d", worst);
    /* the whole engine: every algorithm in every bank, everything at max, the field's centre, every mode, lowest and
     * highest note. The bound: every carrier of every bank at full level on one side */
    for (al = 0; al < SD_ALGOS; al++)
        for (md = 0; md < SD_MODES; md++)
            for (note = 0; note < 128u; note += 127u) {
                SdPatch p = SD_PATCH_SINE;
                uint32_t i, b, carriers = 0;
                int32_t peak = 0;
                for (b = 0; b < SD_BANKS; b++) {
                    for (k = 0; k < SD_OPS; k++) {
                        p.bank[b].osc[k] = (SdOscPatch){(uint8_t)(32u - k - b), 99, sd_role_of(SD_ALGO[al][k]), 0, 65535};
                        carriers += SD_ALGO[al][k] == 'C';
                    }
                    p.bank[b].xm = p.bank[b].wp = p.bank[b].fd = p.bank[b].dt = 32767;
                }
                p.xm = p.warp = p.fold = p.dt = 65535;
                p.e2_warp = 32767; p.e2_fold = 32767; p.x = p.y = 32768; p.width = 65535;
                sd_engine_init(&e1);
                e1.mode = (uint8_t)md;
                sd_engine_patch(&e1, &p);
                for (i = 0; i < 4u; i++) sd_engine_note(&e1, note, 127);
                run(&e1, a, SD_FS / 4u, 256);
                for (i = 0; i < SD_FS / 2u; i++) { int32_t s = a[i] < 0 ? -a[i] : a[i]; if (s > peak) peak = s; }
                CHECK(peak <= (int32_t)carriers * (127 * 128 + 64), "%s mode %u note %u all at max: peak %d", SD_ALGO[al],
                      md, note, peak);
            }
}

/* PM against the formula: a 1:1 pair, x = cos(phi + beta cos(phi)), beta = 4 pi * level */
static void test_pm(void)
{
    static const uint16_t L[] = {5215, 16384, 32768, 65535};   /* beta ~ 1, pi, 2 pi, 4 pi rad */
    static int32_t w[CYC];
    uint32_t t, i;
    for (t = 0; t < 4u; t++) {
        SdPatch p = SD_PATCH_SINE;
        double worst = 0, beta = 4.0 * M_PI * (((L[t] >> 1) * 65535u) >> 16) / 32768.0;   /* level x XM */
        p.bank[0].osc[0] = (SdOscPatch){1, 0, SD_ROLE_S, 0, L[t]};
        p.bank[0].osc[1] = (SdOscPatch){1, 0, SD_ROLE_C, 0, 65535};
        p.xm = 65535;
        bank_cycle(&p, w);
        for (i = 0; i < CYC; i++) {
            double ph = 2 * M_PI * (i + 1u) / CYC, x = 32767.0 * 32767.0 / 32768.0 * cos(ph + beta * cos(ph));
            double d = fabs(w[i] - x) / 32767.0;
            if (d > worst) worst = d;
        }
        CHECK(worst < 0.005, "PM beta %.2f rad: %.4f off the formula", beta, worst);
    }
}

/* the roles, left to right: S feeds the oscillator just right of it, P the nearest carrier right of it */
static void test_routing(void)
{
    static const struct { const char *roles; uint8_t tgt[SD_OPS]; } R[] = {
        {"SSSC", {1, 2, 3, SD_CARRIER}}, {"PSSC", {3, 2, 3, SD_CARRIER}}, {"PPPC", {3, 3, 3, SD_CARRIER}},
        {"SCSC", {1, SD_CARRIER, 3, SD_CARRIER}}, {"PPCC", {2, 2, SD_CARRIER, SD_CARRIER}},
        {"CSSC", {SD_CARRIER, 2, 3, SD_CARRIER}}, {"SCCC", {1, SD_CARRIER, SD_CARRIER, SD_CARRIER}},
        {"CCCC", {SD_CARRIER, SD_CARRIER, SD_CARRIER, SD_CARRIER}},
        {"CCCS", {SD_CARRIER, SD_CARRIER, SD_CARRIER, SD_NOWHERE}}, {"PCCP", {1, SD_CARRIER, SD_CARRIER, SD_NOWHERE}}};
    uint32_t r, k;
    for (r = 0; r < sizeof R / sizeof R[0]; r++) {
        SdPatch p = SD_PATCH_SINE;
        for (k = 0; k < SD_OPS; k++) p.bank[0].osc[k].role = sd_role_of(R[r].roles[k]);
        memset(&tb, 0, sizeof tb);
        memset(&tv, 0, sizeof tv);
        sd_bank_params(&tb, &p, &p.bank[0], &tv, 1, 65536u);
        for (k = 0; k < SD_OPS; k++)
            CHECK(tb.osc[k].tgt == R[r].tgt[k], "%s: oscillator %u feeds %u, not %u", R[r].roles, k + 1u, tb.osc[k].tgt,
                  R[r].tgt[k]);
    }
}

/* NAV's picture and ROUTING's list (why a patch goes silent): sd_bank_live says what the
 * engine plays. Every factory patch, each bank alone (MONO at its corner, nothing moving X / Y), under every
 * routing: its oscillators silent (the sound as with all their levels 0) exactly when it says no carrier is heard; each modulator with a level changes the sound exactly
 * when it says it is live (its level taken away: the same sound, sample for sample, when it is not) */
#define BL_FR (SD_FS / 20u)
static int32_t bl_a[2u * BL_FR], bl_b[2u * BL_FR];
static void bl_render(const SdPatch *p, int32_t *o)
{
    uint32_t i, done = 0;
    sd_engine_init(&e2);
    sd_engine_patch(&e2, p);
    for (i = 0; i < 100u; i++) sd_engine_render(&e2, o, SD_SUB);
    sd_engine_note(&e2, 48, 100);
    memset(o, 0, sizeof bl_a);
    while (done < BL_FR) { uint32_t n = BL_FR - done < SD_SUB ? BL_FR - done : SD_SUB; sd_engine_render(&e2, o + 2u * done, n); done += n; }
}
static void test_bank_live(void)
{
    static const uint16_t CX[4] = {0, 65535, 65535, 0}, CY[4] = {65535, 65535, 0, 0};   /* A B C D's corners */
    uint32_t pi, b, a, k, i, cases = 0, bad = 0, silent = 0;
    for (pi = 0; pi < SD_PATCHES; pi++)
        for (b = 0; b < SD_BANKS; b++)
            for (a = 0; a < SD_ALGOS; a++) {
                SdPatch p = SD_PATCH[pi];
                uint8_t lv[SD_OPS];
                uint32_t heard, loud = 0;
                p.x = CX[b]; p.y = CY[b]; p.course = 0;
                p.e1_a = p.e2_a = 0;                /* (a slow attack would hide a modulator in 50 ms: RISER's) */
                memset(p.mod, 0, sizeof p.mod);
                for (k = 0; k < SD_OPS; k++) p.bank[b].osc[k].role = sd_role_of(SD_ALGO[a][k]);
                heard = sd_bank_live(&p.bank[b], sd_clamp16((int32_t)p.xm + 2 * (int32_t)p.bank[b].xm) > 0, lv);
                {                               /* (silent: as with every level 0; SUB and the attack's snap are not
                                                   the bank's) */
                    SdPatch q = p;
                    for (k = 0; k < SD_OPS; k++) q.bank[b].osc[k].level = 0;
                    bl_render(&q, bl_b);
                }
                bl_render(&p, bl_a);
                for (i = 0; i < 2u * BL_FR; i++) loud |= bl_a[i] != bl_b[i];
                cases++;
                silent += !heard;
                if (!loud != !heard && bad++ < 5)
                    CHECK(0, "%s bank %c %s: %s, but sd_bank_live says %s", SD_PATCH_NAME[pi], 'A' + b, SD_ALGO[a],
                          loud ? "it sounds" : "silent", heard ? "heard" : "silent");
                for (k = 0; k < SD_OPS; k++) {
                    SdPatch q = p;
                    uint32_t diff = 0;
                    if (p.bank[b].osc[k].role == SD_ROLE_C || !p.bank[b].osc[k].level) continue;
                    q.bank[b].osc[k].level = 0;
                    bl_render(&q, bl_b);
                    for (i = 0; i < 2u * BL_FR; i++) diff |= bl_a[i] != bl_b[i];
                    if (!diff != !lv[k] && bad++ < 5)
                        CHECK(0, "%s bank %c %s: oscillator %u %s, but sd_bank_live says %s", SD_PATCH_NAME[pi], 'A' + b,
                              SD_ALGO[a], k + 1u, diff ? "changes the sound" : "changes nothing", lv[k] ? "live" : "dead");
                }
            }
    CHECK(!bad, "sd_bank_live: %u of %u wrong", bad, cases);
    printf("bank_live: %u banks x routings, %u silent, as the engine plays them\n", cases, silent);
}

/* the patch hand-over: the audio never takes a patch the main loop is halfway through */
static void test_patch_lock(void)
{
    int32_t o[2u * SD_SUB];
    sd_engine_init(&e1);
    e1.patch_seq = 1;                           /* the main loop is writing */
    e1.patch_in.bank[0].osc[0].level = 1234;
    run(&e1, o, SD_SUB, SD_SUB);
    CHECK(e1.patch.bank[0].osc[0].level == 65535, "the audio took a patch while it was being written");
    e1.patch_seq = 2;
    run(&e1, o, SD_SUB, SD_SUB);
    CHECK(e1.patch.bank[0].osc[0].level == 1234, "the audio did not take the finished patch");
}

static void test_env(void)
{
    /* attack 64 = 1 ms * 10000^(64/127) = 104 ms to full; release 64 = 104 ms to 1 % */
    uint32_t t, ticks;
    double ms;
    SdPatch p = SD_PATCH_SINE;
    p.e1_a = 64; p.e1_r = 64;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    sd_engine_note(&e1, 60, 127);
    for (t = 0; t < 2000u && e1.voice[0].env1.stage != SD_ENV_DECAY; t++) { int32_t o[2u * SD_SUB]; run(&e1, o, SD_SUB, SD_SUB); }
    ms = t * SD_SUB * 1000.0 / SD_FS;
    CHECK(fabs(ms - 104.0) < 6.0, "attack 64 took %.1f ms (104)", ms);
    sd_engine_note(&e1, 60, 0);
    for (ticks = 0; ticks < 4000u && e1.voice[0].env1.lvl > SD_ONE / 100; ticks++) { int32_t o[2u * SD_SUB]; run(&e1, o, SD_SUB, SD_SUB); }
    ms = ticks * SD_SUB * 1000.0 / SD_FS;
    CHECK(fabs(ms - 104.0) < 6.0, "release 64 took %.1f ms to 1 %% (104)", ms);
}

/* ---- V3 */
static void test_nav(void)                   /* the weights: corners, centre, DUO, POLY */
{
    static const uint16_t CX[4] = {0, 65535, 65535, 0}, CY[4] = {65535, 65535, 0, 0};   /* A B C D */
    int32_t w[SD_BANKS];
    uint32_t c, b;
    for (c = 0; c < 4u; c++) {
        sd_engine_init(&e1);
        e1.patch.x = CX[c]; e1.patch.y = CY[c];
        sd_nav(&e1, w);
        for (b = 0; b < SD_BANKS; b++)
            CHECK(b == c ? w[b] >= 32700 : w[b] == 0, "corner %c: bank %c weighs %d", 'A' + c, 'A' + b, w[b]);
    }
    sd_engine_init(&e1);
    e1.patch.x = e1.patch.y = 32768;
    sd_nav(&e1, w);
    for (b = 0; b < SD_BANKS; b++)
        CHECK(w[b] > 11585 - 120 && w[b] < 11585 + 120, "centre: bank %c weighs %d, not 0.354", 'A' + b, w[b]);
    /* DUO and POLY follow MONO's mix (2026-11-16): a DUO voice's two banks normalised as MONO's four are (at the
       centre 0.595 each, as DUO always was), a POLY voice's one 0.707 (MONO's four at 0.354: the same power) */
    e1.mode_on = SD_MODE_DUO;
    e1.bank[0].src = 0; e1.bank[1].src = 1; e1.bank[2].src = 2; e1.bank[3].src = 3;
    sd_nav(&e1, w);
    CHECK(w[0] > 19483 - 120 && w[0] < 19483 + 120 && w[1] > 19483 - 120 && w[1] < 19483 + 120 && w[2] > 19483 - 120 &&
          w[3] < 19483 + 120, "DUO at the centre: %d %d", w[0], w[1]);
    e1.mode_on = SD_MODE_POLY;
    sd_nav(&e1, w);
    CHECK(w[0] == w[3] && w[0] > 23170 - 120 && w[0] < 23170 + 120, "POLY at the centre: %d", w[0]);
}

/* ROUND (a round's length in bars, on the tempo): VOYAGE's round (three legs
 * of 1.5 s) FREE as before; ROUND 1 BAR at 120 BPM a round of 2 s, at 60 BPM 4 s, at 120 BPM 4 BARS 8 s; its legs
 * keep their shares (NOVA's 250 / 2500 / 4000 ms) */
static uint32_t k_panic;
static double round_s(const SdPatch *p, uint32_t bpm)   /* a note: the time till it is held at the last point, s */
{
    uint32_t done = 0;
    int32_t o[2u * SD_SUB];
    sd_engine_init(&e1);
    e1.bpm = (uint16_t)bpm;
    sd_seq_retime(&e1);
    sd_engine_patch(&e1, p);
    sd_engine_note(&e1, 45, 100);
    run(&e1, o, SD_SUB, SD_SUB); done += SD_SUB;
    while (done < 20u * SD_FS && !(e1.course_seg == 2u && !e1.course_step)) { run(&e1, o, SD_SUB, SD_SUB); done += SD_SUB; }
    return (double)done / SD_FS;
}
static void test_course_round(void)
{
    static const struct { uint32_t round, bpm; double s; } R[] = {{0, 120, 4.5}, {2, 120, 2.0}, {2, 60, 4.0}, {4, 120, 8.0},
                                                                  {1, 120, 1.0}};
    SdPatch p = SD_PATCH[SD_P_VOYAGE];
    uint32_t i;
    memset(p.mod, 0, sizeof p.mod);
    for (i = 0; i < sizeof R / sizeof R[0]; i++) {
        double t;
        p.course = (uint8_t)(SD_COURSE_ON | R[i].round << 4);
        t = round_s(&p, R[i].bpm);
        CHECK(fabs(t - R[i].s) < 0.03, "ROUND %u at %u BPM: a round of %.2f s, not %.2f", R[i].round, R[i].bpm, t, R[i].s);
    }
    p = SD_PATCH[SD_P_NOVA];
    p.course = (uint8_t)(SD_COURSE_ON | 4u << 4);   /* 4 BARS at 120: 8 s, the legs 8 x 250 / 6750 .. */
    CHECK(sd_course_ms(&p, SD_FS / 2u, 0) == 8000u * 250u / 6750u && sd_course_ms(&p, SD_FS / 2u, 2) == 8000u * 4000u / 6750u,
          "NOVA's legs at 4 BARS: %u %u %u ms", sd_course_ms(&p, SD_FS / 2u, 0), sd_course_ms(&p, SD_FS / 2u, 1),
          sd_course_ms(&p, SD_FS / 2u, 2));
    p.course = SD_COURSE_LOOP | 2u << 4;        /* LOOP: four legs (4 -> 1 as long as 1 -> 2) in 1 BAR */
    CHECK(sd_course_ms(&p, SD_FS / 2u, 0) * 2u + sd_course_ms(&p, SD_FS / 2u, 1) + sd_course_ms(&p, SD_FS / 2u, 2) <= 2000u &&
          sd_course_ms(&p, SD_FS / 2u, 0) * 2u + sd_course_ms(&p, SD_FS / 2u, 1) + sd_course_ms(&p, SD_FS / 2u, 2) > 1996u,
          "LOOP's round at 1 BAR is not 2 s");
    {                                           /* 16 and 32 BARS (2026-11-27): a scene; 32 at 40 BPM, 192 s, past 32
                                                   bits the way it was counted */
        uint32_t a, b;
        p = SD_PATCH[SD_P_NOVA];
        p.course = (uint8_t)(SD_COURSE_ON | 6u << 4);
        a = sd_course_ms(&p, SD_FS / 2u, 0) + sd_course_ms(&p, SD_FS / 2u, 1) + sd_course_ms(&p, SD_FS / 2u, 2);
        p.course = (uint8_t)(SD_COURSE_ON | 7u << 4);
        b = sd_course_ms(&p, 66150u, 0) + sd_course_ms(&p, 66150u, 1) + sd_course_ms(&p, 66150u, 2);
        printf("course: ROUND 16 BARS at 120 BPM %u ms (32000), 32 BARS at 40 BPM %u ms (192000)\n", a, b);
        CHECK(a > 31980u && a <= 32000u && b > 191900u && b <= 192000u, "ROUND 16 / 32 BARS: %u, %u ms", a, b);
    }
}

static void test_course(void)                     /* VOYAGE's COURSE: from the gate, A -> B -> C -> D, 1.5 s each, then held */
{
    static const struct { double s; uint16_t x, y; } AT[] = {{0.02, 0, 65535}, {1.5, 65535, 65535}, {3.0, 65535, 0},
                                                            {4.5, 0, 0}, {6.0, 0, 0}};
    uint32_t i, done = 0;
    SdPatch p = SD_PATCH[SD_P_VOYAGE];
    memset(p.mod, 0, sizeof p.mod);             /* COURSE alone (VOYAGE's LFOs move X and Y on top: C1) */
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    sd_engine_note(&e1, 45, 100);
    for (i = 0; i < 5u; i++) {
        uint32_t to = (uint32_t)(AT[i].s * SD_FS);
        int32_t o[2u * SD_SUB];
        while (done < to) { run(&e1, o, SD_SUB, SD_SUB); done += SD_SUB; }
        CHECK(abs((int)e1.nav_x - AT[i].x) < 1200 && abs((int)e1.nav_y - AT[i].y) < 1200, "COURSE at %.2f s: %u %u, not %u %u",
              AT[i].s, e1.nav_x, e1.nav_y, AT[i].x, AT[i].y);
    }
    /* ON: a note starts it again from A; LOOP: notes do not, it goes on round (D -> A as long as A -> B, then A -> B
       again), and the master's START takes it back to A */
    {
        static const struct { double s; uint16_t x, y; int note, start; } LP[] = {
            {0.75, 32768, 65535, 0, 0}, {1.5, 65535, 65535, 1, 0},   /* (a note at 0.8 s: not again from A) */
            {4.5, 0, 0, 1, 0}, {5.25, 0, 32768, 0, 0}, {6.0, 0, 65535, 0, 0}, {6.75, 32768, 65535, 0, 0},
            {7.01, 0, 65535, 0, 1}};              /* (PLAY at 7.0 s: from A on the master's START) */
        uint32_t onx;
        int32_t o[2u * SD_SUB];
        done = 0;
        sd_engine_init(&e1);
        sd_engine_patch(&e1, &p);
        sd_engine_note(&e1, 45, 100);
        while (done < (uint32_t)(0.8 * SD_FS)) { run(&e1, o, SD_SUB, SD_SUB); done += SD_SUB; }
        sd_engine_note(&e1, 45, 0); sd_engine_note(&e1, 48, 100);   /* ON: again from A */
        run(&e1, o, SD_SUB, SD_SUB); done += SD_SUB;
        onx = e1.nav_x;
        p.course = SD_COURSE_LOOP;
        sd_engine_init(&e1);
        sd_engine_patch(&e1, &p);
        {
            SdPattern sq;
            sd_pattern_default(&sq);
            sd_engine_pattern_to(&e1, 0, &sq);
        }
        done = 0;
        for (i = 0; i < sizeof LP / sizeof LP[0]; i++) {
            uint32_t to = (uint32_t)(LP[i].s * SD_FS);
            while (done < to) {
                if (LP[i].note && done + SD_SUB >= (uint32_t)(0.8 * SD_FS) && done < (uint32_t)(0.8 * SD_FS)) sd_engine_note(&e1, 48, 100);
                if (LP[i].start && done >= (uint32_t)(7.0 * SD_FS)) e1.seq_run = 1;
                run(&e1, o, SD_SUB, SD_SUB);
                done += SD_SUB;
            }
            CHECK(abs((int)e1.nav_x - LP[i].x) < 1200 && abs((int)e1.nav_y - LP[i].y) < 1200, "COURSE LOOP at %.2f s: %u %u, not %u %u",
                  LP[i].s, e1.nav_x, e1.nav_y, LP[i].x, LP[i].y);
        }
        printf("course: ON from each note (a note at 0.8 s: X %u, back at A); LOOP round on its own: a note at 0.8 s "
               "goes on, D -> A from 4.5 s, A again at 6.0 s, START at 7.0 s from A (X %u)\n", onx, e1.nav_x);
        CHECK(onx < 1200, "COURSE ON: a note did not start it again from A (X %u)", onx);
    }
}

static void test_modes(void)                    /* POLY and DUO allocate and steal; a mode waits for quiet */
{
    static const uint8_t CH[5] = {48, 52, 55, 59, 62};
    int32_t o[2u * SD_SUB];
    uint32_t i;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &T_BELL);
    sd_engine_note(&e1, 60, 100);
    run(&e1, o, SD_SUB, SD_SUB);
    e1.mode = SD_MODE_POLY;
    run(&e1, o, SD_SUB, SD_SUB);
    CHECK(e1.mode_on == SD_MODE_MONO, "the mode changed while a voice still sounded");
    for (i = 0; i < 8000u && e1.mode_on != SD_MODE_POLY; i++) run(&e1, o, SD_SUB, SD_SUB);   /* BELL rings ~1.5 s */
    CHECK(e1.mode_on == SD_MODE_POLY && e1.nvoices == 4u, "POLY never came (mode %u)", e1.mode_on);
    for (i = 0; i < 4u; i++) { sd_engine_note(&e1, CH[i], 100); run(&e1, o, SD_SUB, SD_SUB); }
    {   /* every note on its own voice, held; a fifth takes the oldest (the first note's) */
        uint32_t seen = 0, k;
        for (i = 0; i < 4u; i++)
            for (k = 0; k < 4u; k++)
                if (e1.voice[i].note == CH[k] && e1.voice[i].gate) seen |= 1u << k;
        CHECK(seen == 15u, "POLY: the four notes are not on four held voices (%x)", seen);
        sd_engine_note(&e1, CH[4], 100);
        run(&e1, o, SD_SUB, SD_SUB);
        for (i = 0, seen = 0; i < 4u; i++)
            for (k = 1; k < 5u; k++)
                if (e1.voice[i].note == CH[k]) seen |= 1u << k;
        CHECK(seen == 30u, "a fifth note did not take the oldest voice (%x)", seen);
    }
    for (i = 0; i < SD_BANKS; i++) CHECK(e1.bank[i].voice == i && e1.bank[i].src == 0, "POLY bank %u map", i);
    e1.mode = SD_MODE_DUO;
    for (i = 0; i < 5u; i++) sd_engine_note(&e1, CH[i], 0);
    for (i = 0; i < 8000u && e1.mode_on != SD_MODE_DUO; i++) run(&e1, o, SD_SUB, SD_SUB);
    CHECK(e1.mode_on == SD_MODE_DUO && e1.nvoices == 2u && e1.bank[2].voice == 1 && e1.bank[3].src == 1, "DUO map");
}

/* the stereo (a patch may lean, never hard left or right): WIDTH 0 is mono; a corner's bank alone, at WIDTH's most,
 * plays in the middle; and no factory patch's note, MONO or POLY, leans more than 6.5 dB either way (WIDTH's 6 dB at
 * most, the rest the Reactor's own stereo), POLY's at WIDTH's most 2.6 dB at most */
static double st_lr(SdEngine *en, const uint8_t *notes, uint32_t n)   /* L - R, dB, from the note on for 0.25 s */
{
    double l = 0, r = 0;
    uint32_t i, f;
    for (i = 0; i < n; i++) sd_engine_note(en, notes[i], 100);
    for (f = 0; f < SD_FS / 4u; f += SD_SUB) {
        run(en, a, SD_SUB, SD_SUB);
        for (i = 0; i < SD_SUB; i++) { l += (double)a[2u * i] * a[2u * i]; r += (double)a[2u * i + 1u] * a[2u * i + 1u]; }
    }
    for (i = 0; i < n; i++) sd_engine_note(en, notes[i], 0);
    run(en, a, SD_FS / 2u, 256);
    return 10 * log10((l + 1) / (r + 1));
}
static void test_stereo(void)
{
    static const uint8_t NT[4] = {69, 72, 74, 76};
    uint32_t i, pi, md, k;
    double l = 0, r = 0, worst = 0, wpoly = 0, d;
    int same = 1;
    const char *wn = "";
    SdPatch p = SD_PATCH[SD_P_AURORA];
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &T_GLASS);
    sd_engine_note(&e1, 57, 100);
    run(&e1, a, SD_FS / 4u, 256);
    for (i = 0; i < SD_FS / 4u; i++) same &= a[2u * i] == a[2u * i + 1u];
    CHECK(same, "WIDTH 0 is not mono");
    p.width = 65535;                            /* corner A, WIDTH at its most: bank A alone, in the middle */
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    sd_engine_note(&e1, 57, 100);
    run(&e1, a, SD_FS / 4u, 256);
    for (i = SD_FS / 8u; i < SD_FS / 4u; i++) { l += (double)a[2u * i] * a[2u * i]; r += (double)a[2u * i + 1u] * a[2u * i + 1u]; }
    CHECK(fabs(sqrt(r / l) - 1) < 0.02, "bank A alone at WIDTH 1: right / left %.3f, not 1", sqrt(r / l));
    for (pi = 0; pi < SD_PATCHES; pi++)
        for (md = 0; md < 2u; md++) {
            p = SD_PATCH[pi];
            p.s_dlevel = 0; p.s_rlevel = 0;
            sd_engine_init(&e1);
            e1.mode = md ? SD_MODE_POLY : SD_MODE_MONO;
            sd_engine_patch(&e1, &p);
            run(&e1, a, 4096u, 256);
            for (k = 0; k < 5u; k++) {
                d = fabs(k < 4u ? st_lr(&e1, &NT[k], 1) : st_lr(&e1, NT, 4));
                if (d > worst) { worst = d; wn = SD_PATCH_NAME[pi]; }
                if (md && k < 4u && d > wpoly && pi == SD_P_AURORA) wpoly = d;
                                                /* (WIDTH at its most, no Reactor) */
            }
        }
    printf("stereo: a corner's bank alone at WIDTH 1 in the middle (right / left %.3f); the factory patches' notes "
           "lean %.1f dB at most (%s), POLY's at WIDTH 1 %.1f dB\n", sqrt(r / l), worst, wn, wpoly);
    CHECK(worst < 6.5, "%s leans %.1f dB: never hard left or right", wn, worst);
    CHECK(wpoly < 2.6, "a POLY note leans %.1f dB at WIDTH 1", wpoly);
}

/* the aliasing tracking: a saw at C7 aliases less with it, and below the knee nothing changes */
static double off_series_db(const int32_t *x, uint32_t n, double f0)   /* energy off the harmonics, dB of all */
{
    double on = 0, off = 0;
    uint32_t k, i;
    for (k = 1; k < n / 2u; k += 1u) {
        double re = 0, im = 0, f = (double)k * SD_FS / n, h = f / f0, dev = fabs(h - floor(h + 0.5)) * f0;
        for (i = 0; i < n; i++) {
            double w = 0.5 - 0.5 * cos(2 * M_PI * i / n);
            re += x[2u * i] * w * cos(2 * M_PI * k * i / n);
            im += x[2u * i] * w * sin(2 * M_PI * k * i / n);
        }
        if (dev < 2.0 * SD_FS / n) on += re * re + im * im;
        else off += re * re + im * im;
    }
    return 10 * log10(off / (on + off));
}

static void test_alias(void)
{
    static const uint32_t NOTE[2] = {45, 96};
    double db[2][2];
    uint32_t n, t;
    SdPatch p = SD_PATCH_SINE;
    p.warp = SD_WARP_ROW_SAW * 512u;            /* the saw */
    for (n = 0; n < 2u; n++)
        for (t = 0; t < 2u; t++) {
            sd_engine_init(&e1);
            e1.track = (uint8_t)t;
            sd_engine_patch(&e1, &p);
            sd_engine_note(&e1, NOTE[n], 127);
            run(&e1, n ? b : a, 8192u + 4096u, 256);
            db[n][t] = off_series_db((n ? b : a) + 2u * 4096u, 2048u, 440.0 * pow(2.0, (NOTE[n] - 69.0) / 12.0));
        }
    printf("aliasing (energy off the harmonics): A2 %.1f / %.1f dB, C7 %.1f / %.1f dB (tracking off / on)\n", db[0][0],
           db[0][1], db[1][0], db[1][1]);
    CHECK(fabs(db[0][0] - db[0][1]) < 0.01, "the tracking changed a note below its knee");
    CHECK(db[1][1] < db[1][0] - 6.0, "the tracking did not take 6 dB off C7's aliasing");
}

/* An oscillator that turns into a modulator with nothing to its right (a patch, ALGORITHM or a generator changing a
 * bank's roles while it sounds) is silent at once. Its level used to fade from the old one for a sub-block, written
 * into a bus that does not exist (bus[SD_NOWHERE]: DERELICT's patch changes found it, the sanitizers on Linux) */
static void test_nowhere(void)
{
    SdPatch p = T_GLASS;                        /* four carriers */
    int32_t o[2u * SD_SUB];
    uint32_t i, b;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    sd_engine_note(&e1, 57, 100);
    for (i = 0; i < 64u; i++) run(&e1, o, SD_SUB, SD_SUB);
    for (b = 0; b < SD_BANKS; b++) p.bank[b].osc[3].role = SD_ROLE_S;   /* the 4th: a series modulator, nothing right */
    sd_engine_patch(&e1, &p);
    for (i = 0; i < 64u; i++) run(&e1, o, SD_SUB, SD_SUB);
    for (b = 0; b < SD_BANKS; b++)
        CHECK(e1.bank[b].osc[3].lvl == 0 && e1.bank[b].osc[3].lvl_next == 0, "bank %u's 4th, feeding nothing, at %d",
              b, e1.bank[b].osc[3].lvl);
    printf("nowhere: a modulator with nothing to its right is silent at once, its bus never written\n");
}

static void test_gen(void)                      /* the generators */
{
    SdPatch p = T_BELL;
    uint32_t seed = 1, g, k, i;
    sd_gen(&p, 1, 0, &seed);
    CHECK(p.bank[1].osc[0].harm == 1 && p.bank[1].osc[3].harm == 4, "ALL");
    CHECK(p.bank[1].osc[1].level == T_BELL.bank[1].osc[1].level, "ALL changed a level");
    sd_gen(&p, 1, 1, &seed);
    CHECK(p.bank[1].osc[1].harm == 3 && p.bank[1].osc[3].harm == 7, "ODD");
    for (i = 0; i < 200u; i++)
        for (g = 2; g < 4u; g++) {
            sd_gen(&p, 2, g, &seed);
            for (k = 0; k < SD_OPS; k++) CHECK(p.bank[2].osc[k].harm >= 1 && p.bank[2].osc[k].harm <= 32, "%s: %u", sd_gen_name(g), p.bank[2].osc[k].harm);
        }
    sd_gen(&p, 3, 4, &seed);
    CHECK(p.bank[3].osc[0].harm == 4 && p.bank[3].osc[1].harm == 5 && p.bank[3].osc[2].harm == 6, "MAJ");
    for (g = 4; g < 4u + SD_CHORDS; g++) {
        sd_gen(&p, 0, g, &seed);
        for (k = 0; k < SD_OPS; k++) CHECK(p.bank[0].osc[k].harm <= 32 && p.bank[0].osc[k].harm >= 1, "%s", sd_gen_name(g));
    }
    sd_gen(&p, 0, SD_GENS - 1u, &seed);
    for (k = 1; k < SD_BANKS; k++) CHECK(!memcmp(&p.bank[k], &p.bank[0], sizeof p.bank[0]), "CPY to bank %u", k);
}

/* ---- R1, the Reactor */
static uint16_t midi256(double hz) { return (uint16_t)lround(256.0 * (69.0 + 12.0 * log2(hz / 440.0))); }

/* one filter of the Reactor alone, its centre at hz: the gain (dB) of a sine at test_hz, after it settles */
static double reactor_gain(uint32_t model, uint16_t res, double hz, double test_hz)
{
    static int32_t in[2u * SD_SUB], out[2u * SD_SUB];
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, b, k;
    double ph = 0, a2 = 0, o2 = 0;
    for (k = 0; k < 6u; k++) p.stage[k].pitch[0] = midi256(hz), p.stage[k].level[0] = 32768;
    p.r_model = (uint8_t)model; p.r_res = res; p.r_drive = 16384; p.r_mix = 65535;
    sd_engine_init(&e1);
    e1.patch = p;
    sd_reactor_params(&e1);
    for (b = 0; b < 3000u; b++) {               /* 2.2 s: the last 0.7 s measured */
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = (int32_t)lround(1000.0 * sin(ph));
            ph += 2 * M_PI * test_hz / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            out[2u * i] = out[2u * i + 1u] = 0;
        }
        sd_reactor_run(&e1, in, out, SD_SUB, 0);
        if (b >= 2000u)
            for (i = 0; i < SD_SUB; i++) { a2 += (double)in[2u * i] * in[2u * i]; o2 += (double)out[2u * i] * out[2u * i]; }
    }
    return 10 * log10(o2 / a2) - 20 * log10(SD_RMAKEUP[model] / 4096.0);   /* the shape, without the make-up */
}

static void test_reactor_response(void)
{
    static const double HZ[] = {100, 440, 2000, 8000, 13000};
    uint32_t h, m;
    for (h = 0; h < 5u; h++) {
        double best = -1e9, at = 0, f, c;
        for (f = HZ[h] * 0.8; f <= HZ[h] * 1.25; f *= 1.005) {   /* the peak, VBP at a high RES */
            double g = reactor_gain(SD_RM_VBP, 52000, HZ[h], f);
            if (g > best) { best = g; at = f; }
        }
        c = reactor_gain(SD_RM_VBP, 52000, HZ[h], HZ[h]);
        printf("reactor VBP at %5.0f Hz: peak at %7.1f Hz (%+.2f dB); an octave off %+.1f dB\n", HZ[h], at, best,
               reactor_gain(SD_RM_VBP, 52000, HZ[h], HZ[h] * (HZ[h] < 10000 ? 2.0 : 0.5)));
        CHECK(fabs(at / HZ[h] - 1) < 0.02, "reactor VBP at %.0f Hz peaks at %.1f Hz", HZ[h], at);
        CHECK(fabs(c) < 0.5, "reactor VBP at %.0f Hz: %.2f dB at its centre, not 0", HZ[h], c);
    }
    for (m = 0; m <= SD_RM_VBP; m++) {          /* each band-pass model: a band, not a shelf */
        double c = reactor_gain(m, 30000, 1000, 1000), lo = reactor_gain(m, 30000, 1000, 250), hi = reactor_gain(m, 30000, 1000, 4000);
        printf("reactor model %u at 1 kHz: centre %+.1f, 250 Hz %+.1f, 4 kHz %+.1f dB\n", m, c, lo, hi);
        CHECK(c > lo + 9 && c > hi + 9, "reactor model %u is not a band-pass", m);
    }
    CHECK(reactor_gain(SD_RM_BP12, 30000, 1000, 4000) < reactor_gain(SD_RM_BP6, 30000, 1000, 4000) - 6,
          "BP12 is not steeper than BP6");
    CHECK(reactor_gain(SD_RM_BP6, 60000, 1000, 1000) > reactor_gain(SD_RM_BP6, 20000, 1000, 1000) + 10,
          "BP6 does not grow louder as it rings");
}

/* ---- R2: the delay models and the allpasses */
static SdPatch reactor_patch(uint32_t model, uint16_t res, double hz)   /* all four filters at hz, level 1 */
{
    SdPatch p = SD_PATCH_SINE;
    uint32_t k, f;
    for (k = 0; k < 6u; k++)
        for (f = 0; f < 4u; f++) p.stage[k].pitch[f] = midi256(hz), p.stage[k].level[f] = 32768;
    p.r_model = (uint8_t)model; p.r_res = res; p.r_drive = 16384; p.r_mix = 65535;
    return p;
}

/* the Reactor alone on a test signal: an impulse (sine_hz 0) or a sine; frames of output, left / right */
static void reactor_feed(const SdPatch *p, double sine_hz, uint32_t frames, int32_t *outbuf)
{
    static int32_t in[2u * SD_SUB];
    uint32_t i, b;
    double ph = 0;
    sd_engine_init(&e1);
    e1.patch = *p;
    for (b = 0; b * SD_SUB < frames; b++) {
        sd_reactor_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = sine_hz > 0 ? (int32_t)lround(1000.0 * sin(ph)) : (b == 0 && i == 0 ? 20000 : 0);
            ph += 2 * M_PI * sine_hz / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_reactor_run(&e1, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
    }
}

static double ac_pitch(const int32_t *x, uint32_t n, double guess)   /* autocorrelation near a guessed period */
{
    double best = -1e300, at = 0;
    uint32_t lo = (uint32_t)(SD_FS / guess * 0.9), hi = (uint32_t)(SD_FS / guess * 1.1) + 1u, l, i;
    double r[4096];
    for (l = lo - 1u; l <= hi + 1u; l++) {
        double s = 0;
        for (i = 0; i + l < n; i++) s += (double)x[2u * i] * x[2u * (i + l)];
        r[l - lo + 1u] = s;
    }
    for (l = lo; l <= hi; l++)
        if (r[l - lo + 1u] > best) { best = r[l - lo + 1u]; at = l; }
    {                                           /* a parabola through the peak: the period between samples */
        double y0 = r[(uint32_t)at - lo], y1 = r[(uint32_t)at - lo + 1u], y2 = r[(uint32_t)at - lo + 2u];
        at += 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2);
    }
    return SD_FS / at;
}

static void test_reactor_kp(void)
{
    static const double HZ[] = {55, 110, 220, 440, 880, 1760};
    uint32_t h;
    double worst = 0, t1, t2;
    for (h = 0; h < 6u; h++) {                  /* pinged: the comb's pitch, in cents off */
        SdPatch p = reactor_patch(SD_RM_KP, 60000, HZ[h]);
        double f, c;
        reactor_feed(&p, 0, SD_FS / 2u, a);
        f = ac_pitch(a + 2u * 2000u, SD_FS / 2u - 2000u, HZ[h]);
        c = 1200.0 * log2(f / HZ[h]);
        if (fabs(c) > worst) worst = fabs(c);
        printf("reactor KP at %6.1f Hz: rings at %8.2f Hz (%+.1f cents)\n", HZ[h], f, c);
    }
    CHECK(worst < 5.0, "KP is %.1f cents off its pitch", worst);
    {                                           /* RES: a longer ring */
        SdPatch p = reactor_patch(SD_RM_KP, 40000, 220);
        uint32_t i;
        double e0 = 0, e1v = 0;
        reactor_feed(&p, 0, SD_FS, a);
        for (i = 0; i < 4410u; i++) e0 += (double)a[2u * i] * a[2u * i], e1v += (double)a[2u * (i + 22050u)] * a[2u * (i + 22050u)];
        t1 = 10 * log10(e1v / e0);
        p = reactor_patch(SD_RM_KP, 62000, 220);
        reactor_feed(&p, 0, SD_FS, a);
        e0 = e1v = 0;
        for (i = 0; i < 4410u; i++) e0 += (double)a[2u * i] * a[2u * i], e1v += (double)a[2u * (i + 22050u)] * a[2u * (i + 22050u)];
        t2 = 10 * log10(e1v / e0);
        printf("reactor KP at 220 Hz: after 0.5 s %.1f dB (RES 61) / %.1f dB (RES 94)\n", t1, t2);
        CHECK(t2 > t1 + 10, "KP: RES does not lengthen the ring");
    }
}

static void test_reactor_ap(void)                 /* RES 0: flat; RES max: notches, left and right apart */
{
    static const double HZ[] = {200, 700, 1500, 3000, 6000};
    uint32_t m, h, i;
    for (m = SD_RM_AP1; m <= SD_RM_AP2; m++) {
        double flat = 0, top = 0, lmin = 1e9, rmin = 1e9, lmax = -1e9;
        for (h = 0; h < 5u; h++) {
            SdPatch p = reactor_patch(m, 0, 1000);
            double ein = 0, el = 0;
            reactor_feed(&p, HZ[h], SD_FS / 2u, a);
            for (i = SD_FS / 4u; i < SD_FS / 2u; i++) { double x = 1000.0 * sin(2 * M_PI * HZ[h] * i / SD_FS); ein += x * x; el += (double)a[2u * i] * a[2u * i]; }
            double g = 10 * log10(el / ein) - 20 * log10(SD_RMAKEUP[m] / 4096.0);   /* without the make-up */
            if (h == 4u) top = g;               /* 6 kHz: AP1's linear reads in its loops dip there */
            else if (fabs(g) > flat) flat = fabs(g);
        }
        for (h = 0; h < 120u; h++) {            /* RES max: sweep 100 Hz .. 10 kHz */
            double hz = 100 * pow(100.0, h / 119.0), ein = 0, el = 0, er = 0, gl, gr;
            SdPatch p = reactor_patch(m, 65535, 1000);
            p.stage[0].pitch[1] = midi256(1300); p.stage[0].pitch[2] = midi256(2100); p.stage[0].pitch[3] = midi256(3400);
            reactor_feed(&p, hz, SD_FS / 4u, a);
            for (i = SD_FS / 8u; i < SD_FS / 4u; i++) {
                double x = 1000.0 * sin(2 * M_PI * hz * i / SD_FS);
                ein += x * x; el += (double)a[2u * i] * a[2u * i]; er += (double)a[2u * i + 1u] * a[2u * i + 1u];
            }
            gl = 10 * log10(el / ein + 1e-12); gr = 10 * log10(er / ein + 1e-12);
            if (gl < lmin) lmin = gl;
            if (gr < rmin) rmin = gr;
            if (gl > lmax) lmax = gl;
        }
        printf("reactor AP%u: RES 0 within %.2f dB of flat to 3 kHz (6 kHz %+.1f dB); RES max: left %.1f .. %+.1f dB, "
               "right down to %.1f dB\n", m - SD_RM_AP1 + 1u, flat, top, lmin, lmax, rmin);
        CHECK(flat < 1.5, "AP%u at RES 0 is %.2f dB off flat", m - SD_RM_AP1 + 1u, flat);
        CHECK(lmin < -15 && rmin < -15 && lmax > 3, "AP%u at RES max has no notches", m - SD_RM_AP1 + 1u);
    }
}

static void test_reactor_rest(void)               /* a comb rings out, then rests: no work while silent */
{
    SdPatch p = reactor_patch(SD_RM_KP, 60000, 220);
    uint32_t t;
    int32_t o[2u * SD_SUB];
    p.e1_r = 30;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    sd_engine_note(&e1, 57, 100);
    for (t = 0; t < 100u; t++) run(&e1, o, SD_SUB, SD_SUB);
    CHECK(!e1.r.rest, "the Reactor rests while a note sounds");
    sd_engine_note(&e1, 57, 0);
    for (t = 0; t < 12000u && !e1.r.rest; t++) run(&e1, o, SD_SUB, SD_SUB);   /* RES 92: a long ring */
    printf("reactor KP rests %.2f s after the release\n", t * SD_SUB / (double)SD_FS);
    CHECK(e1.r.rest, "the Reactor never rests after a comb rang out");
}

/* ---- R3: each model's level against the dry voice: a saw through VOWEL's stage A, RES and level one half */
static double reactor_vs_dry(uint32_t model)
{
    SdPatch p = SD_DPATCH[SD_D_VOWEL];
    uint32_t i;
    double d = 0, w = 0;
    p.r_div = 0; p.r_pos = 0; p.r_slew = 0; p.e1_s = 127;
    memset(p.mod, 0, sizeof p.mod);             /* the model alone (PLUCKS's RAND moves POS: C1) */
    for (i = 0; i < 4u; i++) p.stage[0].level[i] = 32768;
    p.r_model = (uint8_t)model; p.r_res = 32768; p.r_drive = 16384;
    p.r_mix = 0;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 45, 100);
    run(&e1, a, SD_FS, 256);
    p.r_mix = 65535;
    sd_engine_init(&e2); sd_engine_patch(&e2, &p); sd_engine_note(&e2, 45, 100);
    run(&e2, b, SD_FS, 256);
    for (i = SD_FS / 2u; i < SD_FS; i++) {
        d += ((double)a[2u * i] * a[2u * i] + (double)a[2u * i + 1u] * a[2u * i + 1u]);
        w += ((double)b[2u * i] * b[2u * i] + (double)b[2u * i + 1u] * b[2u * i + 1u]);
    }
    return 10 * log10(w / d);
}

static void test_reactor_makeup(void)             /* switching model keeps the level: each within 3 dB of the dry */
{
    static const char *const MN[SD_RMODELS] = {"BP6", "BP12", "VBP", "KP", "AP1", "AP2"};
    uint32_t m;
    printf("reactor against the dry voice:");
    for (m = 0; m < SD_RMODELS; m++) {
        double g = reactor_vs_dry(m);
        printf(" %s %+.1f", MN[m], g);
        CHECK(fabs(g) < 3.0, "reactor %s is %+.1f dB from the dry voice", MN[m], g);
    }
    printf(" dB\n");
}

static double h3_of(const int32_t *x, uint32_t n, double f0)   /* the 3rd harmonic against the 1st (left) */
{
    double r1 = 0, i1 = 0, r3 = 0, i3 = 0;
    uint32_t i;
    for (i = 0; i < n; i++) {
        double w = 0.5 - 0.5 * cos(2 * M_PI * i / n), v = x[2u * i] * w;
        r1 += v * cos(2 * M_PI * f0 * i / SD_FS); i1 += v * sin(2 * M_PI * f0 * i / SD_FS);
        r3 += v * cos(6 * M_PI * f0 * i / SD_FS); i3 += v * sin(6 * M_PI * f0 * i / SD_FS);
    }
    return sqrt(r3 * r3 + i3 * i3) / sqrt(r1 * r1 + i1 * i1);
}

static void test_reactor_saturation(void)         /* clean while small; DRIVE and RES ring into the loop's ceiling */
{
    static int32_t in[2u * SD_SUB];
    SdPatch p = reactor_patch(SD_RM_BP6, 52000, 1000);
    uint32_t b, i, d, k;
    double h[2], pk[2], ph;
    for (d = 0; d < 2u; d++) {
        ph = 0; pk[d] = 0;
        p.r_drive = d ? 65535 : 16384;
        for (k = 0; k < 6u; k++) p.stage[k].level[0] = 16384, p.stage[k].level[1] = p.stage[k].level[2] = p.stage[k].level[3] = 0;
        sd_engine_init(&e1);
        e1.patch = p;
        for (b = 0; b < 2000u; b++) {
            sd_reactor_params(&e1);
            for (i = 0; i < SD_SUB; i++) {
                int32_t x = (int32_t)lround((d ? 8000.0 : 300.0) * sin(ph));
                ph += 2 * M_PI * 1000.0 / SD_FS;
                in[2u * i] = in[2u * i + 1u] = x;
                a[2u * (b * SD_SUB + i)] = a[2u * (b * SD_SUB + i) + 1u] = 0;
            }
            sd_reactor_run(&e1, in, a + 2u * b * SD_SUB, SD_SUB, 0);
        }
        h[d] = h3_of(a + 2u * 40000u, 16384u, 1000.0);
        for (i = 40000u; i < 56384u; i++) if (abs(a[2u * i]) > pk[d]) pk[d] = abs(a[2u * i]);
        for (i = 0; i < 4u; i++) CHECK(abs(e1.r.ic1[0][i]) < (16 << 19), "an integrator past 16 x full scale");
    }
    printf("reactor BP6 at RES 79: a quiet sine h3/h1 %.4f %%; DRIVE 4x on a loud one %.1f %% (peak %.0f)\n", 100 * h[0],
           100 * h[1], pk[1]);
    CHECK(h[0] < 0.001, "the Reactor is not clean while small: h3/h1 %.4f", h[0]);
    CHECK(h[1] > 0.03, "the Reactor does not saturate when driven: h3/h1 %.4f", h[1]);
    CHECK(SD_RLEVEL[64] == 4096 && SD_RLEVEL[128] == 16384 && SD_RLEVEL[0] == 0, "the level law's anchors");
    for (i = 1; i < 129u; i++) CHECK(SD_RLEVEL[i] > SD_RLEVEL[i - 1u], "the level law falls at %u", i);
}

/* ---- D1: DISTROY's crossover, bias, shapers */
static SdPatch distroy_patch(uint32_t type, uint16_t gain, uint16_t alt, int16_t bias)   /* every band alike */
{
    SdPatch p = SD_PATCH_SINE;
    uint32_t k;
    p.d_split[0] = midi256(150); p.d_split[1] = midi256(800); p.d_split[2] = midi256(4000);
    for (k = 0; k < 4u; k++) { p.d_type[k] = (uint8_t)type; p.d_gain[k] = gain; p.d_alt[k] = alt; p.d_bias[k] = bias; p.d_level[k] = 32768; }
    p.d_mix = 65535;
    return p;
}

/* DISTROY alone on a sine of amp at hz: frames of output (left / right), after a settle */
static void distroy_feed(const SdPatch *p, double hz, double amp, uint32_t frames, int32_t *outbuf)
{
    static int32_t in[2u * SD_SUB];
    uint32_t i, b;
    double ph = 0;
    sd_engine_init(&e1);
    e1.patch = *p;
    for (b = 0; b * SD_SUB < frames; b++) {
        sd_distroy_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = (int32_t)lround(amp * sin(ph));
            ph += 2 * M_PI * hz / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_distroy_run(&e1, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
    }
}

static double harm_db(const int32_t *x, uint32_t n, double f, uint32_t h)   /* the h-th harmonic, dB of the 1st */
{
    double r[2] = {0, 0}, q[2] = {0, 0};
    uint32_t i, j;
    for (i = 0; i < n; i++) {
        double w = 0.5 - 0.5 * cos(2 * M_PI * i / n), v = x[2u * i] * w;
        for (j = 0; j < 2u; j++) {
            double hh = j ? h : 1;
            r[j] += v * cos(2 * M_PI * hh * f * i / SD_FS); q[j] += v * sin(2 * M_PI * hh * f * i / SD_FS);
        }
    }
    return 20 * log10(sqrt(r[1] * r[1] + q[1] * q[1]) / sqrt(r[0] * r[0] + q[0] * q[0]) + 1e-12);
}

static void test_distroy(void)
{
    static const double HZ[] = {60, 300, 1800, 9000};       /* a band's middle each, splits 150 800 4000 */
    uint32_t i, h, k, t, x;
    for (x = SD_DX_CMP; x <= SD_DX_LR4; x++) {   /* both crossovers: they sum back; how much the bands bleed */
    {   /* neutral: the bands sum to the input (the DC blockers aside) */
        double worst = 0;
        for (h = 0; h < 4u; h++) {
            SdPatch p = distroy_patch(SD_DS_NONE, 0, 0, 0);
            p.d_xover = (uint8_t)x;
            double ein = 0, eo = 0;
            distroy_feed(&p, HZ[h] < 100 ? 200 : HZ[h], 8000, SD_FS / 2u, a);
            for (i = SD_FS / 4u; i < SD_FS / 2u; i++) { double x = 8000 * sin(2 * M_PI * (HZ[h] < 100 ? 200 : HZ[h]) * i / SD_FS); ein += x * x; eo += (double)a[2u * i] * a[2u * i]; }
            if (fabs(10 * log10(eo / ein)) > worst) worst = fabs(10 * log10(eo / ein));
        }
        printf("distroy %s neutral: the bands sum to the input within %.3f dB\n", x ? "LR4" : "CMP", worst);
        CHECK(worst < 0.05, "DISTROY's bands do not sum back: %.3f dB", worst);
    }
    {   /* the slope: each band alone (the others' level 0), a sine at each band's middle: how much of it it passes */
        printf("distroy %s bands (rows: a sine at 60 300 1800 9000 Hz; columns: band 1..4 alone, dB)\n", x ? "LR4" : "CMP");
        for (h = 0; h < 4u; h++) {
            printf("   %5.0f Hz:", HZ[h]);
            for (k = 0; k < 4u; k++) {
                SdPatch p = distroy_patch(SD_DS_NONE, 0, 0, 0);
                double ein = 0, eo = 0;
                p.d_xover = (uint8_t)x;
                for (t = 0; t < 4u; t++) p.d_level[t] = t == k ? 32768 : 0;
                distroy_feed(&p, HZ[h], 8000, SD_FS / 2u, a);
                for (i = SD_FS / 4u; i < SD_FS / 2u; i++) { double x = 8000 * sin(2 * M_PI * HZ[h] * i / SD_FS); ein += x * x; eo += (double)a[2u * i] * a[2u * i]; }
                printf(" %6.1f", 10 * log10(eo / ein + 1e-12));
                if (k == h) CHECK(10 * log10(eo / ein) > -3.5, "band %u passes its own middle at %.1f dB", k + 1u, 10 * log10(eo / ein));
                else if (k + 1u < h || k > h + 1u) CHECK(10 * log10(eo / ein) < -15, "band %u leaks %.1f dB at %.0f Hz", k + 1u, 10 * log10(eo / ein), HZ[h]);
            }
            printf("\n");
        }
    }
    }
    {   /* the shapers at +24 dB on a 1 kHz sine of 0.25: each its own colour */
        static const char *const SN[SD_DSHAPES] = {"NONE", "SOFT", "HARD", "FOLD", "CRUSH"};
        for (t = SD_DS_SOFT; t < SD_DSHAPES; t++) {
            SdPatch p = distroy_patch(t, 43690, 32768, 0);
            double h2, h3;
            int32_t peak = 0;
            distroy_feed(&p, 1000, 8000, SD_FS / 2u, a);
            h2 = harm_db(a + 2u * 8192u, 8192u, 1000, 2); h3 = harm_db(a + 2u * 8192u, 8192u, 1000, 3);
            for (i = 8192u; i < 16384u; i++) if (abs(a[2u * i]) > peak) peak = abs(a[2u * i]);
            printf("distroy %-5s +24 dB ALT 50: h2 %6.1f h3 %6.1f dB, peak %d\n", SN[t], h2, h3, peak);
            CHECK(h3 > -30, "%s does not distort", SN[t]);
            CHECK(peak <= 4 * 32768, "%s reaches %d", SN[t], peak);
            if (t == SD_DS_SOFT) CHECK(h2 > -40, "SOFT is not asymmetric: h2 %.1f dB", h2);
            if (t == SD_DS_HARD) CHECK(h2 < -50, "HARD is not symmetric: h2 %.1f dB", h2);
        }
    }
    {   /* BIAS: before HARD, even harmonics; after it no DC */
        SdPatch p = distroy_patch(SD_DS_HARD, 43690, 0, 20000);
        double dc = 0;
        distroy_feed(&p, 1000, 8000, SD_FS, a);
        for (i = SD_FS / 2u; i < SD_FS; i++) dc += a[2u * i];
        dc /= SD_FS / 2u;
        printf("distroy HARD with BIAS +0.3: h2 %.1f dB, DC %.1f\n", harm_db(a + 2u * 24000u, 8192u, 1000, 2), dc);
        CHECK(harm_db(a + 2u * 24000u, 8192u, 1000, 2) > -25, "BIAS makes no even harmonics");
        CHECK(fabs(dc) < 30, "a DC of %.1f after the blocker", dc);
    }
    {   /* CRUSH at ALT max: a handful of levels */
        SdPatch p = distroy_patch(SD_DS_CRUSH, 0, 65535, 0);
        uint32_t n = 0;
        int32_t seen[64];
        p.d_level[0] = p.d_level[1] = p.d_level[2] = 0;   /* the top band alone: the blocker barely moves it */
        distroy_feed(&p, 9000, 30000, SD_FS / 4u, a);
        (void)seen;
        for (i = 0; i < 4u; i++) n += (uint32_t)(e1.d.crush[i] == 8192);
        CHECK(n == 4u, "CRUSH's step at ALT max is not 2^13");
    }
    {   /* MIX 0: no DISTROY at all, bit for bit */
        SdPatch p = SD_PATCH[SD_P_VOYAGE];
        sd_engine_init(&e1); sd_engine_patch(&e1, &SD_PATCH[SD_P_VOYAGE]); sd_engine_note(&e1, 50, 100); run(&e1, a, SD_FS / 2u, 256);
        p.d_type[0] = SD_DS_FOLD; p.d_gain[0] = 65535; p.d_mix = 0;
        sd_engine_init(&e2); sd_engine_patch(&e2, &p); sd_engine_note(&e2, 50, 100); run(&e2, b, SD_FS / 2u, 256);
        for (i = 0; i < SD_FS; i++) if (a[i] != b[i]) break;
        CHECK(i == SD_FS, "DISTROY at MIX 0 changed the sound");
    }
    {   /* every shaper at every maximum, through the whole engine: bounded (and the sanitizers' second run) */
        for (t = 0; t < SD_DSHAPES; t++) {
            SdPatch p = SD_PATCH[SD_PATCH_WORST];
            int32_t peak = 0;
            for (k = 0; k < 4u; k++) { p.d_type[k] = (uint8_t)t; p.d_gain[k] = 65535; p.d_alt[k] = 65535; p.d_bias[k] = k & 1 ? 32767 : -32767; p.d_level[k] = 65535; p.d_pan[k] = 0; }
            p.d_split[0] = SD_R_LO * 256; p.d_split[1] = 70 * 256; p.d_split[2] = SD_R_HI * 256; p.d_mix = 65535;
            sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 40, 127);
            run(&e1, a, SD_FS / 2u, 256);
            for (i = 0; i < SD_FS; i++) if (abs(a[i]) > peak) peak = abs(a[i]);
            CHECK(peak <= 4 * 4 * 4 * 32768, "DISTROY shaper %u at max: peak %d", t, peak);   /* 4 bands x 4 FS x 4 */
        }
    }
}

/* ---- S1: SPACE */
static SdSpaceMem tsm;
static uint8_t space_one;                       /* SPACE on one core (the delay, the room, the looper), else the
                                                   delay here and the second core's plate and looper (here run in the
                                                   render, no hooks) */

static SdPatch space_patch(uint16_t time, uint8_t mode, uint16_t fb, uint16_t dlvl, uint16_t rlvl, uint16_t decay)
{
    SdPatch p = SD_PATCH_SINE;
    p.s_time = time; p.s_mode = mode; p.s_fb = fb; p.s_dtone = 65535; p.s_dlevel = dlvl;
    p.s_size = 65535; p.s_decay = decay; p.s_rtone = 50000; p.s_rlevel = rlvl;
    return p;
}

/* SPACE alone: an impulse (or a held sine of amp, hz > 0) at frame 0, frames of output */
static void space_feed(const SdPatch *p, double hz, double amp, uint32_t frames, int32_t *outbuf, uint32_t bpm)
{
    static int32_t in[2u * SD_SUB];
    uint32_t i, b;
    double ph = 0;
    memset(&tsm, 0, sizeof tsm);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    e1.sp_room = space_one;
    e1.bpm = (uint16_t)bpm;
    sd_seq_retime(&e1);
    e1.patch = *p;
    for (b = 0; b * SD_SUB < frames; b++) {
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = hz > 0 ? (int32_t)lround(amp * sin(ph)) : (b == 0 && i == 0 ? 20000 : 0);
            ph += 2 * M_PI * hz / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
    }
}

static uint32_t first_peak(const int32_t *x, uint32_t ch, uint32_t from, uint32_t to)   /* the loudest frame */
{
    uint32_t i, at = from;
    int32_t best = -1;
    for (i = from; i < to; i++) if (abs(x[2u * i + ch]) > best) { best = abs(x[2u * i + ch]); at = i; }
    return at;
}

/* ---- D2: DISTROY's dynamics. One band (2, 150 .. 800 Hz) alone, NONE, a 300 Hz sine whose peak follows env(t) */
static SdEngine dyn_e;
static void dyn_feed(const SdPatch *p, double (*env)(double), uint32_t frames, int32_t *outbuf)
{
    static int32_t in[2u * SD_SUB];
    uint32_t i, b;
    sd_engine_init(&dyn_e);
    dyn_e.patch = *p;
    for (b = 0; b * SD_SUB < frames; b++) {
        sd_distroy_params(&dyn_e);
        for (i = 0; i < SD_SUB; i++) {
            double t = (double)(b * SD_SUB + i) / SD_FS;
            in[2u * i] = in[2u * i + 1u] = (int32_t)lround(env(t) * sin(2 * M_PI * 300 * t));
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_distroy_run(&dyn_e, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
    }
}
static double env_step(double t) { return t < 0.5 ? 328 : 10362; }            /* -40 dBFS, then -10 */
static double env_pluck(double t) { return 16384 * exp(-fmod(t, 0.25) / 0.06); }   /* -6 dBFS, 60 ms, 4 a second */
static double env_floor(double t) { (void)t; return 1; }                      /* -90 dBFS */
static double rms_db(const int32_t *a, uint32_t from, uint32_t to)
{
    double e = 0;
    uint32_t i;
    for (i = from; i < to; i++) e += (double)a[2u * i] * a[2u * i];
    return 10 * log10(e / (to - from) + 1e-9);
}
static SdPatch dyn_patch(int16_t shape, double t_db)
{
    SdPatch p = distroy_patch(SD_DS_NONE, 0, 0, 0);
    uint32_t k;
    p.d_xover = SD_DX_CMP;
    for (k = 0; k < 4u; k++) p.d_level[k] = k == 1u ? 32768 : 0;
    p.d_shape[1] = shape;
    p.d_body[1] = (uint16_t)lround((t_db + 54) / 48 * 65535);
    return p;
}

static void test_dynamics(void)
{
    static int32_t a[2u * (SD_FS + SD_SUB)];   /* dyn_feed writes whole sub-blocks */
    uint32_t k, n = SD_FS;
    double step0, step1, c0, c1, pk;
    {   /* SHAPE 0: the gain is GAIN's, bit for bit (D1's sound) */
        SdPatch p = dyn_patch(0, -30);
        dyn_feed(&p, env_step, n, a);
        for (k = 0; k < 4u; k++)
            CHECK(dyn_e.d.gs[k] == 0 && dyn_e.d.g0[k] >> 4 == dyn_e.d.gain[k], "SHAPE 0 moves band %u's gain", k + 1u);
    }
    {   /* PHAT: a 30 dB step from under T = -25 dBFS to over it comes out ~18.75 dB (-40 lifted 4:1 upward) */
        SdPatch p = dyn_patch(0, -25);
        dyn_feed(&p, env_step, n, a);
        step0 = rms_db(a, n * 8u / 10u, n) - rms_db(a, n * 3u / 10u, n / 2u);
        p = dyn_patch(-32767, -25);
        dyn_feed(&p, env_step, n, a);
        step1 = rms_db(a, n * 8u / 10u, n) - rms_db(a, n * 3u / 10u, n / 2u);
        printf("dynamics PHAT: a 30 dB step, T -25 dBFS: %.1f dB without, %.1f dB with PHAT; the gain at -10: %+.1f dB\n",
               step0, step1, dyn_e.d.dyn[1] / 256.0);
        CHECK(fabs(step0 - 30) < 0.5, "without PHAT the step is %.1f dB", step0);
        CHECK(step1 > 16 && step1 < 21, "PHAT's step is %.1f dB (4:1 upward: ~18.75)", step1);
        CHECK(abs(dyn_e.d.dyn[1]) < 64, "PHAT moves -10 dBFS (over T) by %+.1f dB", dyn_e.d.dyn[1] / 256.0);
    }
    {   /* SHARP: plucks come out spikier (peak over rms), the tails shorter */
        SdPatch p = dyn_patch(0, -54);
        dyn_feed(&p, env_pluck, n, a);
        pk = 0;
        for (k = n / 2u; k < n; k++) pk = fmax(pk, fabs((double)a[2u * k]));
        c0 = 20 * log10(pk) - rms_db(a, n / 2u, n);
        p = dyn_patch(32767, -54);
        dyn_feed(&p, env_pluck, n, a);
        pk = 0;
        for (k = n / 2u; k < n; k++) pk = fmax(pk, fabs((double)a[2u * k]));
        c1 = 20 * log10(pk) - rms_db(a, n / 2u, n);
        printf("dynamics SHARP: plucks' crest %.1f dB without, %.1f dB with SHARP; peak %.0f\n", c0, c1, pk);
        CHECK(c1 > c0 + 2, "SHARP raises the crest only %.1f -> %.1f dB", c0, c1);
        CHECK(pk < 5 * 32768, "SHARP's peak %.0f unbounded (NONE guards at 4 x full scale)", pk);
    }
    {   /* PHAT lifts nothing from under -72 dB: the noise floor stays down */
        SdPatch p = dyn_patch(-32767, -6);
        dyn_feed(&p, env_floor, n / 4u, a);
        printf("dynamics PHAT at -90 dBFS, T -6: the gain %+.1f dB\n", dyn_e.d.dyn[1] / 256.0);
        CHECK(dyn_e.d.dyn[1] <= 0, "PHAT lifts -90 dBFS by %+.1f dB", dyn_e.d.dyn[1] / 256.0);
    }
}

/* ---- D3: DISTROY's feedback, TAME, the limiter. Every band NONE at 0 dB, MIX full; input from a function */
static SdEngine d3_e;
static void d3_feed(const SdPatch *p, int32_t (*src)(uint32_t), uint32_t frames, int32_t *outbuf)
{
    static int32_t in[2u * SD_SUB];
    uint32_t i, b;
    sd_engine_init(&d3_e);
    d3_e.patch = *p;
    for (b = 0; b * SD_SUB < frames; b++) {
        sd_distroy_params(&d3_e);
        for (i = 0; i < SD_SUB; i++) {
            in[2u * i] = in[2u * i + 1u] = src(b * SD_SUB + i);
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_distroy_run(&d3_e, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
    }
}
static int32_t src_burst(uint32_t i) { return i < 44u ? (int32_t)lround(8192 * sin(2 * M_PI * 1000 * i / SD_FS)) : 0; }
static int32_t src_noise(uint32_t i) { static uint32_t r = 1; r = r * 1664525u + 1013904223u; return i < SD_FS / 4u ? (int32_t)(r >> 17) - 16384 : 0; }
static double d3_hz;
static int32_t src_sine(uint32_t i) { return (int32_t)lround(8192 * sin(2 * M_PI * d3_hz * i / SD_FS)); }
static SdPatch d3_patch(void)
{
    SdPatch p = distroy_patch(SD_DS_NONE, 0, 0, 0);
    p.d_xover = SD_DX_CMP;
    return p;
}
static double win_db(const int32_t *a, uint32_t from, uint32_t to)
{
    double e = 0;
    uint32_t i;
    for (i = from; i < to; i++) e += (double)a[2u * i] * a[2u * i];
    return 10 * log10(e + 1e-9);
}

static void test_feedback(void)
{
    static int32_t a[2u * (SD_FS * 2u + SD_SUB)];
    uint32_t i, n;
    {   /* an echo at TIME: 10 ms (441 frames + 44), FB 0.5: the repeat ~6 dB down (the loop's lowpass a little more) */
        SdPatch p = d3_patch();
        int32_t dl;
        double e0, e1;
        p.d_fb = 36409;                          /* 0.5 / 0.9 */
        p.d_ftime = (uint16_t)((441 - 44) * 65536 / 838 + 1);
        d3_feed(&p, src_burst, SD_FS / 10u, a);
        dl = d3_e.d.fd[0];
        e0 = win_db(a, 0, 88);
        e1 = win_db(a, (uint32_t)dl, (uint32_t)dl + 88u);
        printf("feedback: delay %d frames, the first repeat %.1f dB under the burst\n", (int)dl, e1 - e0);
        CHECK(dl >= 440 && dl <= 442, "feedback's delay %d, not 441", (int)dl);
        CHECK(e1 - e0 < -4 && e1 - e0 > -9, "the repeat %.1f dB (FB 0.5: ~-6)", e1 - e0);
        CHECK(win_db(a, 2u * (uint32_t)dl, 2u * (uint32_t)dl + 88u) < e1 - 4, "no second repeat under the first");
    }
    {   /* a moderate loop dies out to nothing: no limit cycle */
        SdPatch p = d3_patch();
        int32_t mx = 0;
        p.d_fb = 58000;
        p.d_ftime = 20000;
        d3_feed(&p, src_burst, SD_FS * 2u, a);
        for (i = SD_FS * 3u / 2u; i < SD_FS * 2u; i++) mx = abs(a[2u * i]) > mx ? abs(a[2u * i]) : mx;
        printf("feedback FB 0.8: 1.5 .. 2 s after a burst, peak %d\n", (int)mx);
        CHECK(mx <= 2, "FB 0.8 leaves %d after 1.5 s (a limit cycle?)", (int)mx);   /* 2: the crossover's last
                                                   bit through the DC blocker's floor, -84 dB; DISTROY rests there */
    }
    {   /* everything at max: +36 dB in every band, FB 0.9, noise in: it screams, bounded (since the make-ups,
           2026-11-21, DRIVE alone no longer gets there: LEVEL at 4x too, the patch as the engine takes it, lv 1) */
        SdPatch p = distroy_patch(SD_DS_NONE, 65535, 0, 0);
        int32_t mx = 0;
        uint32_t k;
        for (k = 0; k < 4u; k++) p.d_level[k] = 65535;
        p.lv = 1;
        p.d_xover = SD_DX_CMP;
        p.d_fb = 65535;
        p.d_ftime = 0;
        p.d_spread = 65535;
        d3_feed(&p, src_noise, SD_FS * 2u, a);
        for (i = SD_FS / 2u; i < SD_FS * 2u; i++) mx = abs(a[2u * i]) > mx ? abs(a[2u * i]) : mx;
        printf("feedback at max (+36 dB, FB 0.9): peak %d (%.2f x full scale), the limiter at %.2f\n", (int)mx, mx / 32768.0, d3_e.d.lg / 32768.0);
        CHECK(mx < 2 * 32768, "feedback at max reaches %d", (int)mx);
        CHECK(d3_e.d.lg < 32768, "the limiter never acted at max");
    }
    {   /* the limiter alone: a sine of 0.25 clipped HARD at +36 dB, LEVEL at 4x (4 x full scale into it), holds near
           1.5 x full scale (+36 dB NONE did it before the make-ups) */
        SdPatch p = distroy_patch(SD_DS_HARD, 65535, 0, 0);
        int32_t mx = 0;
        uint32_t k;
        for (k = 0; k < 4u; k++) p.d_level[k] = 65535;
        p.lv = 1;
        p.d_xover = SD_DX_CMP;
        d3_hz = 300;
        d3_feed(&p, src_sine, SD_FS, a);
        for (i = SD_FS / 2u; i < SD_FS; i++) mx = abs(a[2u * i]) > mx ? abs(a[2u * i]) : mx;
        printf("limiter: 0.25 full scale clipped HARD at +36 dB, LEVEL 4x, holds at %.2f x full scale\n", mx / 32768.0);
        CHECK(mx < 1.6 * 32768 && mx > 1.3 * 32768, "the limiter holds at %.2f x full scale", mx / 32768.0);
    }
    {   /* TAME: off at 0; at max 10 kHz goes, 100 Hz stays; at its least 10 kHz stays */
        static const uint16_t TM[3] = {0, 1, 65535};
        double r[3][2];
        uint32_t t, h;
        n = SD_FS / 2u;
        for (t = 0; t < 3u; t++)
            for (h = 0; h < 2u; h++) {
                SdPatch p = d3_patch();
                p.d_tame = TM[t];
                d3_hz = h ? 10000 : 100;
                d3_feed(&p, src_sine, n, a);
                r[t][h] = win_db(a, n / 2u, n);
            }
        printf("TAME: 100 Hz %+.1f / %+.1f dB, 10 kHz %+.1f / %+.1f dB (at its least / its most, against off)\n",
               r[1][0] - r[0][0], r[2][0] - r[0][0], r[1][1] - r[0][1], r[2][1] - r[0][1]);
        CHECK(fabs(r[2][0] - r[0][0]) < 1, "TAME at max moves 100 Hz %.1f dB", r[2][0] - r[0][0]);
        CHECK(r[2][1] - r[0][1] < -20, "TAME at max cuts 10 kHz only %.1f dB", r[2][1] - r[0][1]);
        CHECK(fabs(r[1][1] - r[0][1]) < 1.5, "TAME at its least moves 10 kHz %.1f dB", r[1][1] - r[0][1]);
    }
}

static void test_space_mode(uint32_t one)       /* one: the delay and the room on one core; else the delay and the plate */
{
    uint32_t at, i;
    const char *mode = one ? "one core" : "two cores";
    space_one = (uint8_t)one;
    {   /* a free 250 ms: the echo 11025 frames on, its loudest within a frame or two (the tone's lowpass) */
        SdPatch p = space_patch(SD_SPMS(250u), 0, 0, 65535, 0, 0);
        space_feed(&p, 0, 0, SD_FS / 2u, a, 120);
        at = first_peak(a, 0, 100, SD_FS / 2u);
        printf("space (%s): a free 250 ms echo at frame %u (11025)\n", mode, at);
        CHECK(at >= 11024u && at <= 11027u, "the 250 ms echo is at frame %u", at);
    }
    {   /* synced: 1/8 at 120 BPM = 0.25 s; 1/4D at 100 BPM = 0.9 s */
        SdPatch p = space_patch(SD_SPDIV(5), SD_SP_SYNC, 0, 65535, 0, 0);
        space_feed(&p, 0, 0, SD_FS / 2u, a, 120);
        at = first_peak(a, 0, 100, SD_FS / 2u);
        CHECK(at >= 11024u && at <= 11027u, "1/8 at 120 BPM: the echo at frame %u, not 11025", at);
        p = space_patch(SD_SPDIV(10), SD_SP_SYNC, 0, 65535, 0, 0);
        space_feed(&p, 0, 0, SD_FS, b, 100);
        at = first_peak(b, 0, 100, SD_FS);
        printf("space (%s): synced 1/8 at 120 BPM, 1/4D at 100 BPM: frame %u (39690)\n", mode, at);
        CHECK(at >= 39689u && at <= 39692u, "1/4D at 100 BPM: the echo at frame %u, not 39690", at);
    }
    {   /* on the beat, always: a triplet exact to
           its fourth echo; a division longer than the line halved (1/2 at 100 BPM plays 1/4, 1/4D at 84 plays 1/8D,
           1/2 at 40 plays 1/8), never held at 1 s; 1/2 at 120 BPM fits as it is */
        static const struct { uint32_t d, bpm, at, fold; } C[5] = {   /* (the delay: its line 1 s, on either) */
            {6, 120, 14700, 0}, {11, 100, 26460, 1}, {10, 84, 23625, 1}, {11, 40, 33075, 2}, {11, 120, 44100, 0}};
        uint32_t c, f, l4;
        for (c = 0; c < 5u; c++) {
            SdPatch p = space_patch(SD_SPDIV(C[c].d), SD_SP_SYNC, c ? 0 : 50000, 65535, 0, 0);
            space_feed(&p, 0, 0, c ? C[c].at + 2000u : 4u * C[c].at + 2000u, a, C[c].bpm);
            at = first_peak(a, 0, 100, C[c].at + 2000u);
            sd_space_sync_q8(e1.tempo_q8, C[c].d, &f, SD_SP_LIM);
            CHECK(at >= C[c].at - 1u && at <= C[c].at + 2u && f == C[c].fold,
                  "synced case %u: the echo at frame %u (%u), %u halvings (%u)", c, at, C[c].at, f, C[c].fold);
            if (!c) {
                l4 = first_peak(a, 0, 3u * C[c].at + 2000u, 4u * C[c].at + 2000u);
                printf("space (%s): 1/4T at 120 BPM: the 1st echo at %u, the 4th at %u (14700, 58800); 1/2 at 100 BPM, "
                       "1/4D at 84 and 1/2 at 40 halved onto the beat\n", mode, at, l4);
                CHECK(l4 >= 58799u && l4 <= 58803u, "1/4T's 4th echo at frame %u, not 58800", l4);
            }
        }
    }
    {   /* ping-pong: the first echo left, the second right */
        SdPatch p = space_patch(SD_SPMS(100u), SD_SP_PP, 40000, 65535, 0, 0);   /* 100 ms */
        uint32_t l1, r1;
        space_feed(&p, 0, 0, SD_FS / 2u, a, 120);
        l1 = first_peak(a, 0, 100, 6000);
        r1 = first_peak(a, 1, 100, 10000);
        printf("space (%s): ping-pong, 100 ms: left at %u, right at %u\n", mode, l1, r1);
        CHECK(l1 >= 4409u && l1 <= 4412u && r1 >= 8819u && r1 <= 8823u, "ping-pong: left %u right %u", l1, r1);
    }
    {   /* FDBK at max, a loud sine for 3 s: it sings, but stays under its ceiling */
        SdPatch p = space_patch(20000, 0, 65535, 65535, 65535, 65535);
        int32_t peak = 0;
        space_feed(&p, 220, 30000, 3u * SD_FS, a, 120);
        for (i = 0; i < 3u * SD_FS; i++) if (abs(a[2u * i]) > peak) peak = abs(a[2u * i]);
        printf("space (%s): FDBK and DECAY at max on a loud sine: peak %d\n", mode, peak);
        CHECK(peak < 6 * 32768, "SPACE runs away: peak %d", peak);
    }
    {   /* DECAY: a longer tail */
        double t[2];
        uint32_t d;
        for (d = 0; d < 2u; d++) {
            SdPatch p = space_patch(1000, 0, 0, 0, 65535, d ? 52000 : 26000);
            double e0 = 0, e2 = 0;
            space_feed(&p, 0, 0, 3u * SD_FS / 2u, a, 120);
            for (i = 0; i < 8820u; i++) e0 += (double)a[2u * i] * a[2u * i];
            for (i = SD_FS; i < SD_FS + 8820u; i++) e2 += (double)a[2u * i] * a[2u * i];
            t[d] = 10 * log10(e2 / e0 + 1e-15);
        }
        printf("space: the reverb 1 s after an impulse: %.1f dB (DECAY 40), %.1f dB (DECAY 79)\n", t[0], t[1]);
        CHECK(t[1] > t[0] + 10, "DECAY does not lengthen the tail");
    }
    {   /* both levels 0: no SPACE, bit for bit */
        SdPatch p = SD_PATCH[SD_P_VOYAGE];
        sd_engine_init(&e1); sd_engine_patch(&e1, &SD_PATCH[SD_P_VOYAGE]); sd_engine_note(&e1, 50, 100); run(&e1, a, SD_FS / 2u, 256);
        p.s_time = 9000; p.s_fb = 50000; p.s_decay = 50000; p.s_dlevel = 0; p.s_rlevel = 0;
        memset(&tsm, 0, sizeof tsm);
        sd_engine_init(&e2); e2.sm = &tsm; sd_engine_patch(&e2, &p); sd_engine_note(&e2, 50, 100); run(&e2, b, SD_FS / 2u, 256);
        for (i = 0; i < SD_FS; i++) if (a[i] != b[i]) break;
        CHECK(i == SD_FS, "SPACE at levels 0 changed the sound");
    }
    {   /* a note, its tail, then rest */
        SdPatch p = space_patch(9000, 0, 30000, 40000, 40000, 30000);
        uint32_t t2;
        int32_t o[2u * SD_SUB];
        memset(&tsm, 0, sizeof tsm);
        sd_engine_init(&e1); e1.sm = &tsm; sd_engine_patch(&e1, &p);
        sd_engine_note(&e1, 57, 100);
        for (t2 = 0; t2 < 200u; t2++) run(&e1, o, SD_SUB, SD_SUB);
        CHECK(!e1.sp.rest, "SPACE rests while a note sounds");
        sd_engine_note(&e1, 57, 0);
        for (t2 = 0; t2 < 30000u && !e1.sp.rest; t2++) run(&e1, o, SD_SUB, SD_SUB);
        printf("space: rests %.1f s after the release\n", t2 * SD_SUB / (double)SD_FS);
        CHECK(e1.sp.rest, "SPACE never rests");
    }
    space_one = 0;
}
/* TIME's and SPACE's LOW CUT: a sine 0.2 s, then
   what rings on 0.3 .. 1 s. The delay's in its loop (FDBK 0.6): at 1 kHz the 100 Hz echoes far down, 4 kHz kept; the
   reverb's at 2 kHz takes its 150 Hz tail down, at 20 Hz lets more of it through than its 200 Hz (0, as before) */
static double lc_tail(uint32_t delay, uint8_t dlow, int8_t rlow, double hz)
{
    static int32_t o[2u * (SD_FS + SD_SUB)];
    static int32_t in[2u * SD_SUB];
    SdPatch p = delay ? space_patch(SD_SPMS(100u), 0, 40000, 65535, 0, 0) : space_patch(SD_SPMS(100u), 0, 0, 0, 65535, 50000);
    uint32_t i, b, n = 0;
    double ph = 0, e = 0;
    p.s_dlow = dlow; p.s_rlow = rlow;
    memset(&tsm, 0, sizeof tsm);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    e1.sp_room = space_one;
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    for (b = 0; b * SD_SUB < SD_FS; b++) {
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            uint32_t at = b * SD_SUB + i;
            in[2u * i] = in[2u * i + 1u] = at < SD_FS / 5u ? (int32_t)lround(6000 * sin(ph)) : 0;
            ph += 2 * M_PI * hz / SD_FS;
            o[2u * i] = o[2u * i + 1u] = 0;
        }
        sd_space_run(&e1, in, o, SD_SUB, 0);
        for (i = 0; i < SD_SUB; i++)
            if (b * SD_SUB + i >= 3u * SD_FS / 10u) { e += (double)o[2u * i] * o[2u * i]; n++; }
    }
    return 10 * log10(e / (n ? n : 1u) + 1e-9);
}
static void test_lowcut_mode(uint32_t one)
{
    const char *mode = one ? "one core" : "two cores";
    double d0, d1, h0, h1, r0, r1, r2;
    space_one = (uint8_t)one;
    d0 = lc_tail(1, 0, 0, 100); d1 = lc_tail(1, 216, 0, 100); h0 = lc_tail(1, 0, 0, 4000); h1 = lc_tail(1, 216, 0, 4000);
    r0 = lc_tail(0, 0, 0, 150); r1 = lc_tail(0, 0, 127, 150); r2 = lc_tail(0, 0, -128, 150);
    printf("low cut (%s): TIME's at 1 kHz, its 100 Hz echoes %.1f dB, 4 kHz %+.1f dB; SPACE's at 2 kHz, its 150 Hz "
           "tail %.1f dB, at 20 Hz %+.1f dB (against its 200 Hz)\n", mode, d1 - d0, h1 - h0, r1 - r0, r2 - r0);
    CHECK(d1 - d0 < -20 && h1 - h0 > -2, "TIME's LOW CUT: 100 Hz %.1f dB, 4 kHz %.1f dB", d1 - d0, h1 - h0);
    CHECK(r1 - r0 < -15 && r2 - r0 > 2, "SPACE's LOW CUT: 2 kHz %.1f dB, 20 Hz %+.1f dB", r1 - r0, r2 - r0);
    space_one = 0;
}
static void test_space(void) { test_space_mode(0); test_space_mode(1); test_lowcut_mode(0); test_lowcut_mode(1); }
/* Every factory patch: a chord held 0.75 s, let go; the chain rests (REACTOR, DISTROY, SPACE: no work while silent,
 * and the app's quiet for its flash) within 30 s, at the patch's TIME TONE and at its ends. A state parked short of
 * zero by a shift's floor kept SPACE up for good (the echoes' tone at a low TONE, the DC blocker before them), a
 * REACTOR band's integrators a few LSB off zero, DISTROY's loop peak never cleared */
static void test_rest_all(void)
{
    static const int TONE[3] = {-1, 0, 65535};
    uint32_t p, t, j, worst = 0, slow = 0;
    int32_t o[2u * SD_SUB];
    for (j = 0; j < 3u; j++)
        for (p = 0; p < SD_PATCHES; p++) {
            SdPatch pt = SD_PATCH[p];
            if (TONE[j] >= 0) pt.s_dtone = (uint16_t)TONE[j];
            memset(&tsm, 0, sizeof tsm);
            sd_engine_init(&e1); e1.sm = &tsm; sd_engine_patch(&e1, &pt);
            sd_engine_note(&e1, 45, 110); sd_engine_note(&e1, 57, 110);
            for (t = 0; t < 1000u; t++) run(&e1, o, SD_SUB, SD_SUB);
            sd_engine_note(&e1, 45, 0); sd_engine_note(&e1, 57, 0);
            for (t = 0; t < 41000u && !((!e1.r.on || e1.r.rest) && (!e1.d.on || e1.d.rest) && (!e1.sp.on || e1.sp.rest)); t++)
                run(&e1, o, SD_SUB, SD_SUB);
            CHECK(t < 41000u, "%s (TIME TONE %d): never rests after a chord (REACTOR %u/%u DISTROY %u/%u SPACE %u/%u)",
                  SD_PATCH_NAME[p], TONE[j], e1.r.on, e1.r.rest, e1.d.on, e1.d.rest, e1.sp.on, e1.sp.rest);
            if (t > worst) worst = t, slow = p;
        }
    printf("rest: every factory patch rests after a chord, at its TIME TONE, 0 and full; the longest %.1f s (%s)\n",
           worst * SD_SUB / (double)SD_FS, SD_PATCH_NAME[slow]);
}
/* LFO's ONE CYCLE EACH BEAT (2026-11-27, the workshop: a pump without the drums): playing at 120 BPM, its restart
   comes on each beat, four in 2 s; and PANIC (GLO + PLAY): the voices out, the delay's and the reverb's tails out
   and emptied within its 1.16 s, no step past the sound's own on the way out, and after it a note heard again */
static void test_lfo_beat_panic(void)
{
    static int32_t o[2u * (4u * SD_FS + SD_SUB)];
    SdPatch p = SD_PATCH_SINE;
    uint32_t b, n = 0, beats = 0, i;
    double tail = 0, ctl = 0, after = 0;
    int32_t own = 0, cut = 0;
    p.lfo_mode[0] = (uint8_t)(SD_LM_SYNC | SD_LM_ONE | 5u << 3);
    sd_engine_init(&e1);
    e1.bpm = 120;
    sd_seq_retime(&e1);
    sd_engine_patch(&e1, &p);
    e1.seq_run = 1;
    for (b = 0; b * SD_SUB < 2u * SD_FS; b++) { run(&e1, o, SD_SUB, SD_SUB); beats += (e1.lfo_trg >> 5) & 1u; }
    printf("lfo: ONE CYCLE EACH BEAT, %u restarts in 2 s at 120 BPM (4)\n", beats);
    CHECK(beats == 4u || beats == 5u, "EACH BEAT: %u restarts in 2 s", beats);
    for (k_panic = 0; k_panic < 2u; k_panic++) {   /* (1: PANIC at 1 s; 0: as it rings, to compare) */
        memset(&tsm, 0, sizeof tsm);
        p = SD_PATCH_SINE;
        p.s_time = SD_SPMS(400u); p.s_fb = 52000; p.s_dtone = 65535; p.s_dlevel = 40000;
        p.s_size = 65535; p.s_decay = 65535; p.s_rtone = 50000; p.s_rlevel = 40000;
        sd_engine_init(&e1);
        e1.sm = &tsm;
        e1.bpm = 120;
        sd_seq_retime(&e1);
        sd_engine_patch(&e1, &p);
        sd_engine_note(&e1, 57, 100);
        for (n = 0; n * SD_SUB < 4u * SD_FS; n++) {
            if (n * SD_SUB == SD_FS / 2u / SD_SUB * SD_SUB) sd_engine_note(&e1, 57, 0);
            if (k_panic && n == SD_FS / SD_SUB) e1.panic_req = 1;
            if (n == 3u * SD_FS / SD_SUB) sd_engine_note(&e1, 64, 100);   /* (a note after it: heard) */
            run(&e1, o + 2u * n * SD_SUB, SD_SUB, SD_SUB);
        }
        {
            double *acc = k_panic ? &tail : &ctl;
            for (i = (uint32_t)(2.3 * SD_FS); i < (uint32_t)(2.9 * SD_FS); i++) *acc += (double)o[2u * i] * o[2u * i];
        }
        if (k_panic) {
            for (i = (uint32_t)(0.8 * SD_FS) + 1u; i < SD_FS; i++) { int32_t d = abs(o[2u * i] - o[2u * i - 2u]); own = d > own ? d : own; }
            for (i = SD_FS + 1u; i < (uint32_t)(1.1 * SD_FS); i++) { int32_t d = abs(o[2u * i] - o[2u * i - 2u]); cut = d > cut ? d : cut; }
            for (i = (uint32_t)(3.1 * SD_FS); i < (uint32_t)(3.4 * SD_FS); i++) after += (double)o[2u * i] * o[2u * i];
        }
    }
    tail = 10 * log10(tail / ctl + 1e-12);
    printf("panic: the tails 1.3 s after it %.1f dB against ringing on, the largest step on the way out %d (the tail's "
           "own %d), a note after it %s\n", tail, cut, own, after > 1e6 ? "heard" : "SILENT");
    CHECK(tail < -50 && cut <= own * 3 / 2 + 64 && after > 1e6, "PANIC: the tails %.1f dB, step %d (own %d), after %g", tail, cut,
          own, after);
}


/* TIME's looper (the delay's layer looped and pitched, into the reverb as the synth goes, the delay going on): a
 * 440 Hz sine 0 .. 1 s,
 * LOOP at 1 s with LENGTH 500 ms (2 s of memory here). It holds (the same level at 2 and at 9 s), at 440 Hz; +12 and
 * -12 at its SPEED play it an octave up and down; where it comes round and where it is let go, no step bigger than
 * the sine's own; the delay goes on while it loops (an impulse at 5 s echoes on TIME); it goes into the reverb as
 * the synth does (R-LEVEL up: more there); on one core the same, into the room */
static double tl_freq(const int32_t *x, uint32_t from, uint32_t to)   /* Hz, the left: its rising zero crossings,
                                                   between samples, first to last */
{
    double t0 = -1, t1 = -1;
    uint32_t i, n = 0;
    for (i = from + 1u; i < to; i++)
        if (x[2u * i - 2u] < 0 && x[2u * i] >= 0) {
            double t = i - 1 + (double)-x[2u * i - 2u] / (x[2u * i] - x[2u * i - 2u]);
            if (t0 < 0) t0 = t; else n++;
            t1 = t;
        }
    return n && t1 > t0 ? n * SD_FS / (t1 - t0) : 0;
}
static double tl_cross(const int32_t *x, uint32_t from, uint32_t to)   /* zero crossings a second, the left */
{
    uint32_t i, n = 0;
    for (i = from + 1u; i < to; i++) n += (x[2u * i - 2u] < 0) != (x[2u * i] < 0);
    return n * (double)SD_FS / (to - from);
}
static double tl_rms(const int32_t *x, uint32_t from, uint32_t to)
{
    double e = 0;
    uint32_t i;
    for (i = from; i < to; i++) e += (double)x[2u * i] * x[2u * i];
    return sqrt(e / (to - from));
}
static int32_t tl_step(const int32_t *x, uint32_t from, uint32_t to)
{
    uint32_t i;
    int32_t m = 0;
    for (i = from + 1u; i < to; i++) { int32_t d = abs(x[2u * i] - x[2u * i - 2u]); if (d > m) m = d; }
    return m;
}
static uint8_t tl_mem[24576];                   /* the looper's memory here, as the app's: half the delay line and
                                                   this, 5.1 s */
static double tl_rev_at = 99, tl_rev_off = 99;  /* REVERSE from .. to (s) */
static int tl_ramp;                             /* the sine rising from 0.5 to 1 s (0 .. 12000), else flat */
static double tl_t[4];                          /* (tl_nv of them) the speed set at tl_t[i] to tl_v[i]; GLIDE */
static int16_t tl_v[4];
static uint32_t tl_nv;
static uint16_t tl_glide;
static double tl_wob, tl_wob_at = 99, tl_wob_off = 99;   /* the matrix's free SPEED: a 2 Hz sine of tl_wob semitones */
static int32_t tl_tq;                           /* RADAR's SPEED (semitones x 256) from tl_wob_at to tl_wob_off */
static double tl_play[3] = {99, 99, 99};        /* the transport: START, STOP, START again (s) */
static uint32_t tl_pk_b = 0xFFFFFFFFu, tl_pk, tl_pk1, tl_pk_ln;   /* block tl_pk_b's plan: its head, the
                                                   crossfade's second (0: none), the loop's length */
static void tl_feed(int32_t *outbuf, uint32_t frames, uint16_t rlvl, uint16_t dlvl, double loop_at, double loop_off,
                    double up_at, int16_t speed, double imp_at)
{
    static int32_t in[2u * SD_SUB];
    SdPatch p = space_patch(SD_SPMS(300u), 0, 0, dlvl, rlvl, 30000);
    uint32_t i, b;
    double ph = 0;
    memset(&tsm, 0, sizeof tsm);
    memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    e1.sp_room = space_one;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.lp_len = SD_LPDIV(8u);   /* (1/4: 500 ms at 120 BPM; LENGTH synced always) */ e1.lp_lvl = 65535;
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        e1.lp_on = t >= loop_at && t < loop_off;
        e1.lp_rev = t >= tl_rev_at && t < tl_rev_off;
        e1.lp_speed = t >= up_at ? speed : 0;
        for (i = 0; i < tl_nv; i++) if (t >= tl_t[i]) e1.lp_speed = tl_v[i];
        e1.lp_glide = tl_glide;
        {
            int w = t >= tl_wob_at && t < tl_wob_off;
            e1.lp_mfree = w && tl_wob != 0 ? (int32_t)lround(tl_wob * 256 * sin(2 * M_PI * 2 * (t - tl_wob_at))) : 0;
            e1.lp_mon = (uint8_t)(w && tl_wob != 0);
            e1.lp_mtq = w ? tl_tq : 0;
        }
        {
            uint8_t run = (uint8_t)((t >= tl_play[0]) + (t >= tl_play[1]) + (t >= tl_play[2]) == 1 ||
                                    t >= tl_play[2]);
            e1.seq_started = (uint8_t)(run && !e1.seq_run);
            e1.seq_run = run;
        }
        sd_space_params(&e1);
        if (b == tl_pk_b) { tl_pk = e1.sp.lt.k0; tl_pk1 = e1.sp.lt.bl ? e1.sp.lt.k1 : 0xFFFFFFFFu; tl_pk_ln = e1.sp.pln; }
        for (i = 0; i < SD_SUB; i++) {
            double tt = (double)(b * SD_SUB + i) / SD_FS, am = !tl_ramp ? 12000 : tt < 0.5 ? 0 : (tt - 0.5) * 24000;
            int32_t x = t < loop_at ? (int32_t)lround(am * sin(ph)) : 0;
            if (imp_at > 0 && b == (uint32_t)(imp_at * SD_FS / SD_SUB) && !i) x = 20000;
            ph += 2 * M_PI * 440 / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
    }
}
static void test_looper_mode(uint32_t one)
{
    static int32_t o[2u * (12u * SD_FS + SD_SUB)], o2[2u * (12u * SD_FS + SD_SUB)];
    uint32_t F = SD_FS, i, at;
    double l2, l9, c2, cu, cd, w0, w1;
    int32_t sw, sr, s0;
    const char *mode = one ? "one core" : "two cores";
    space_one = (uint8_t)one;
    /* held, at its pitch; then let go at 10 s (the delay off: the looper alone) */
    tl_feed(o, 12u * F, 0, 0, 1.0, 10.0, 99, 0, 0);
    l2 = tl_rms(o, 2u * F, 3u * F); l9 = tl_rms(o, 9u * F, 10u * F);
    c2 = tl_cross(o, 2u * F, 3u * F);
    s0 = tl_step(o, F / 2u, F);                 /* the sine playing: its own steps */
    sw = tl_step(o, 2u * F, 9u * F);            /* round and round (the wrap each 0.5 s) */
    sr = tl_step(o, 10u * F - F / 10u, 10u * F + F / 2u);   /* let go */
    printf("looper (%s): held %.2f dB from 2 to 9 s, at %.0f Hz (440); the largest step round %d, let go %d (the sine "
           "playing: %d)\n", mode, 20 * log10(l9 / l2), c2 / 2, sw, sr, s0);
    CHECK(fabs(20 * log10(l9 / l2)) < 0.5 && l2 > 1000, "the looper does not hold: %.1f then %.1f", l2, l9);
    CHECK(fabs(c2 / 2 - 440) < 5, "the looper plays at %.0f Hz, not 440", c2 / 2);
    CHECK(sw <= s0 * 3 / 2 && sr <= s0 * 3 / 2, "the looper clicks: round %d, let go %d (the sine's own %d)", sw, sr, s0);
    CHECK(tl_rms(o, 11u * F, 12u * F) < 1, "let go, the looper still plays");
    /* its speed: +12 and -12 from 3 s */
    tl_feed(o, 6u * F, 0, 0, 1.0, 99, 3.0, 3072, 0);
    cu = tl_cross(o, 4u * F, 6u * F) / 2;
    tl_feed(o, 6u * F, 0, 0, 1.0, 99, 3.0, -3072, 0);
    cd = tl_cross(o, 4u * F, 6u * F) / 2;
    printf("looper (%s): its speed +12 plays %.0f Hz (880), -12 %.0f Hz (220)\n", mode, cu, cd);
    CHECK(fabs(cu - 880) < 10 && fabs(cd - 220) < 4, "the looper's speed: %.0f and %.0f Hz", cu, cd);
    /* the delay goes on: an impulse at 5 s while it loops, its echo 300 ms on (o: with the impulse, o2 without) */
    tl_feed(o, 6u * F, 0, 65535, 1.0, 99, 99, 0, 5.0);
    tl_feed(o2, 6u * F, 0, 65535, 1.0, 99, 99, 0, 0);
    for (i = 0; i < 2u * 6u * F; i++) o[i] -= o2[i];
    at = first_peak(o, 0, 5u * F + 4000u, 5u * F + 20000u);
    printf("looper (%s): the delay goes on while it loops: an echo %u frames after the impulse (13230)\n", mode,
           at - (uint32_t)(5.0 * F / SD_SUB) * SD_SUB);
    CHECK(abs((int)(at - (uint32_t)(5.0 * F / SD_SUB) * SD_SUB) - 13230) <= 3, "the delay while looping: the echo at %u", at);
    /* into the reverb as the synth goes: the wet (R-LEVEL 76 against 0) from 2 to 3 s, the looper alone playing; and
       the synth's own way in kept: its tail at 1 .. 1.2 s the same with the looper's level at 0 */
    tl_feed(o2, 3u * F, 0, 0, 1.0, 99, 99, 0, 0);
    w0 = tl_rms(o2, 2u * F, 3u * F);
    tl_feed(o, 3u * F, 50000, 0, 1.0, 99, 99, 0, 0);
    for (i = 0; i < 2u * 3u * F; i++) o[i] -= o2[i];
    w1 = tl_rms(o, 2u * F, 3u * F);
    printf("looper (%s): into the %s as the synth: its wet %.1f dB under it (R-LEVEL 76)\n", mode, one ? "room" : "plate",
           20 * log10(w0 / w1));
    CHECK(w1 > w0 * 0.03, "the looper does not reach the reverb: its wet %.0f against %.0f", w1, w0);
    {   /* REVERSE: the sine rising through its 500 ms plays rising forward and falling backward (the 10 ms pieces'
           steps, mostly up or mostly down); round its start, and at the turn (3 s), no step bigger than its own */
        int up[2] = {0, 0}, dn[2] = {0, 0};
        uint32_t r, j;
        tl_ramp = 1;
        for (r = 0; r < 2u; r++) {
            double prev = -1;
            tl_rev_at = r ? 1.0 : 99;
            tl_feed(o, 4u * F, 0, 0, 1.0, 99, 99, 0, 0);
            for (j = 2u * F; j < 4u * F; j += F / 100u) {
                double v = tl_rms(o, j, j + F / 100u);
                if (prev >= 0) { if (v > prev * 1.01) up[r]++; else if (v < prev * 0.99) dn[r]++; }
                prev = v;
            }
        }
        tl_ramp = 0;
        tl_rev_at = 1.0;
        tl_feed(o, 4u * F, 0, 0, 1.0, 99, 99, 0, 0);
        sw = tl_step(o, 2u * F, 4u * F);
        tl_rev_at = 3.0;
        tl_feed(o, 4u * F, 0, 0, 1.0, 99, 99, 0, 0);
        sr = tl_step(o, 3u * F - F / 10u, 3u * F + F / 10u);
        tl_rev_at = 99;
        printf("looper (%s): REVERSE: forward %d pieces up, %d down; backward %d up, %d down; round its start %d, the "
               "turn %d (its own %d)\n", mode, up[0], dn[0], up[1], dn[1], sw, sr, s0);
        CHECK(up[0] > 3 * dn[0] && dn[1] > 3 * up[1], "REVERSE does not turn it round: %d/%d, %d/%d", up[0], dn[0], up[1], dn[1]);
        CHECK(sw <= s0 * 3 / 2 && sr <= s0 * 3 / 2, "REVERSE clicks: round %d, the turn %d (its own %d)", sw, sr, s0);
    }
    space_one = 0;
}
/* the looper's grid (an octave finds it again, over GLIDE or at once): an octave down at an odd time and back, gliding
 * (300 ms) or at once, and REVERSE there and back: settled at -12 the head is where its grid has it, and back at its
 * pitch the loop plays bit for bit as it would have never moved; no step bigger than the sine's own on the way */
static void test_looper_grid_mode(uint32_t one)
{
    static int32_t o[2u * (8u * SD_FS + SD_SUB)], r0[2u * (8u * SD_FS + SD_SUB)], o2g[2u * (4u * SD_FS + SD_SUB)];
    static const struct { uint16_t glide; int16_t to; double rev; const char *what; } C[4] = {
        {4915, -3072, 0, "gliding 300 ms"}, {0, -3072, 0, "at once"}, {14746, 3072, 0, "+12 gliding 900 ms"},
        {0, 0, 2.213, "REVERSE"}};
    uint32_t F = SD_FS, c, i, s0, sw;
    int32_t R, md;
    const char *mode = one ? "one core" : "two cores";
    space_one = (uint8_t)one;
    tl_feed(r0, 8u * F, 0, 0, 1.0, 99, 99, 0, 0);
    s0 = (uint32_t)tl_step(r0, 2u * F, 3u * F);
    for (c = 0; c < 4u; c++) {
        tl_nv = C[c].to ? 2u : 0u; tl_t[0] = 2.137; tl_t[1] = 4.311; tl_v[0] = C[c].to; tl_v[1] = 0;
        tl_glide = C[c].glide;
        if (C[c].rev > 0) { tl_rev_at = C[c].rev; tl_rev_off = 3.377; }
        tl_feed(o, (uint32_t)(3.9 * F), 0, 0, 1.0, 99, 99, 0, 0);   /* settled there */
        R = C[c].to ? sd_lp_near(sd_lp_grid(&e1.sp, (uint32_t)sd_lp_oct(e1.sp.pr), 0), e1.sp.pk,
                                 C[c].to < 0 ? e1.sp.pln / 2u : e1.sp.pln) : 0;
        CHECK(!e1.sp.pbl && R == 0 && (!C[c].to || e1.sp.pr == (C[c].to < 0 ? 32768 : 131072)),
              "the looper %s: at 3.9 s off its grid by %d (crossfading %d, speed %d)", C[c].what, R, e1.sp.pbl, e1.sp.pr);
        tl_feed(o, 8u * F, 0, 0, 1.0, 99, 99, 0, 0);
        for (i = 13u * F / 2u, md = 0; i < 8u * F; i++) { int32_t d = abs(o[2u * i] - r0[2u * i]); if (d > md) md = d; }
        sw = (uint32_t)tl_step(o, 2u * F, 13u * F / 2u);
        printf("looper (%s): %s there and back: on its grid there; from 6.5 s %s; the largest step %u (the sine's "
               "own %u)\n", mode, C[c].what, md ? "NOT as before" : "bit for bit as it would have been", sw, s0);
        CHECK(md == 0, "the looper %s: back, %d off the loop never moved", C[c].what, md);
        CHECK(sw <= 3u * s0 / 2u * (C[c].to > 0 ? 2u : 1u), "the looper %s clicks: %u (its own %u)", C[c].what, sw, s0);
        tl_rev_at = tl_rev_off = 99;
    }
    tl_nv = 0; tl_glide = 0;
    {   /* the matrix to SPEED (an LFO a slight wobble; RADAR in semitones): a 2 Hz wobble of
           0.3 semitones from 2.1 to 4.37 s, the grid following it, then taken back; RADAR's +7 at once from 2.1 s */
        double lo = 1e9, hi = 0, f7;
        uint32_t j;
        tl_wob = 0.3; tl_wob_at = 2.1; tl_wob_off = 4.37;
        tl_feed(o, 8u * F, 0, 0, 1.0, 99, 99, 0, 0);
        for (j = 0; j < 8u; j++) {              /* its pitch in 50 ms pieces, 2.2 .. 2.7 s (a cycle) */
            double c = tl_freq(o, 2u * F + F / 5u + j * F / 16u, 2u * F + F / 5u + j * F / 16u + F / 20u);
            lo = c < lo ? c : lo; hi = c > hi ? c : hi;
        }
        for (i = 13u * F / 2u, md = 0; i < 8u * F; i++) { int32_t d = abs(o[2u * i] - r0[2u * i]); if (d > md) md = d; }
        sw = (uint32_t)tl_step(o, 2u * F, 13u * F / 2u);
        tl_wob = 0; tl_tq = 7 * 256;
        tl_feed(o2g, 4u * F, 0, 0, 1.0, 99, 99, 0, 0);
        f7 = tl_cross(o2g, 3u * F, 4u * F) / 2;
        tl_tq = 0; tl_wob_at = tl_wob_off = 99;
        printf("looper (%s): the matrix's SPEED: a wobble of 0.3 semitones plays %.1f .. %.1f Hz (432.4 .. 447.7 at its ends), the "
               "grid with it; let go, from 6.5 s %s; the largest step %u; RADAR's +7 plays %.0f Hz (659)\n", mode, lo, hi,
               md ? "NOT as before" : "bit for bit as it would have been", sw, f7);
        CHECK(lo > 430 && lo < 435 && hi > 445 && hi < 450, "the looper's wobble: %.1f .. %.1f Hz", lo, hi);
        CHECK(md == 0, "the looper after its wobble: %d off the loop never moved", md);
        CHECK(sw <= 3u * s0 / 2u, "the looper's wobble clicks: %u (its own %u)", sw, s0);
        CHECK(fabs(f7 - 659.3) < 5, "RADAR's +7 on the looper plays %.0f Hz", f7);
    }
    space_one = 0;
}
/* the looper's memory, borrowed (armed while L-LEVEL is above 0, mono mu-law, ~5 s): armed, a free 800 ms echo plays
 * at 400 ms (the delay has its line's first half), let go at 800 again; arming
 * while echoes ring fades them out and back, no step bigger than the sine's own; a 440 Hz sine looped through the
 * mu-law bytes keeps its noise 30 dB under it; the memory 5.1 s */
static int32_t lb_out[2u * (4u * SD_FS + SD_SUB)];
static double lb_clr_at = 99;                   /* CLEAR from then (s): the level and LOOP gone in one tick, as the
                                                   app's CLEAR */
static void lb_feed(uint32_t ms, double arm_at, double imp_at, double sine_amp, double loop_at, uint32_t frames)
{
    static int32_t in[2u * SD_SUB];
    SdPatch p = space_patch(SD_SPMS(ms), 0, sine_amp > 0 ? 30000 : 0, loop_at < 99 ? 0 : 65535, 0, 30000);   /* (the
                                                   loop's: the dry alone) */
    uint32_t i, b;
    double ph = 0;
    memset(&tsm, 0, sizeof tsm);
    memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    e1.sp_room = space_one;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.lp_len = SD_LPDIV(8u);   /* (1/4: 500 ms at 120 BPM; LENGTH synced always) */
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        e1.lp_lvl = t >= arm_at && t < lb_clr_at ? 65535 : 0;
        e1.lp_on = t >= loop_at && t < lb_clr_at;
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = sine_amp > 0 && t < loop_at ? (int32_t)lround(sine_amp * sin(ph)) : 0;
            if (imp_at >= 0 && b == (uint32_t)(imp_at * SD_FS / SD_SUB) && !i) x = 20000;
            ph += 2 * M_PI * 440 / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            lb_out[2u * (b * SD_SUB + i)] = lb_out[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, lb_out + 2u * b * SD_SUB, SD_SUB, 0);
    }
}
/* SLICE's START (where in the sample the loop is, on the grid by default; RADAR on it chops): a 440 Hz sine
 * rising 1000 .. 11000 over its first second, LOOP at 1 s (1/8:
 * 250 ms at 120 BPM). START 0 plays its last 250 ms; turned to 2/16 at 1.5 s the loop is the 250 ms before that,
 * as loud as the ramp was there, through a crossfade (no step past the sine's own); the matrix's on START (6/64 of a
 * full source, GRID: 6 16ths) the ramp's first 250 ms */
static void ls_feed(int32_t *o, uint32_t frames, uint16_t start2, int16_t mst)
{
    static int32_t in[2u * SD_SUB];
    SdPatch p = space_patch(SD_SPMS(300u), 0, 0, 0, 0, 30000);
    uint32_t i, b;
    double ph = 0;
    memset(&tsm, 0, sizeof tsm);
    memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    e1.sp_room = space_one;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.lp_len = SD_LPDIV(5u); e1.lp_lvl = 65535; e1.lp_grid = 1;
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        e1.lp_on = t >= 1.0;
        e1.lp_start = t >= 1.5 ? start2 : 0;
        e1.lp_mst = t >= 1.5 ? mst : 0;
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            double tt = (double)(b * SD_SUB + i) / SD_FS;
            in[2u * i] = in[2u * i + 1u] = tt < 1.0 ? (int32_t)lround((1000 + 10000 * tt) * sin(ph)) : 0;
            ph += 2 * M_PI * 440 / SD_FS;
            o[2u * (b * SD_SUB + i)] = o[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, o + 2u * b * SD_SUB, SD_SUB, 0);
    }
}
static double ls_rms(const int32_t *o, double t0, double t1)
{
    uint32_t i, a = (uint32_t)(t0 * SD_FS), z = (uint32_t)(t1 * SD_FS);
    double e = 0;
    for (i = a; i < z; i++) e += (double)o[2u * i] * o[2u * i];
    return sqrt(e / (z - a));
}
static void test_looper_start_mode(uint32_t one)
{
    static int32_t o[2u * (3u * SD_FS + SD_SUB)];
    const char *mode = one ? "one core" : "two cores";
    double r0, r1, want, mx;
    uint32_t own, jump;
    space_one = (uint8_t)one;
    ls_feed(o, 3u * SD_FS, 2u * 192u, 0);
    r0 = ls_rms(o, 1.2, 1.45); r1 = ls_rms(o, 1.65, 1.95);
    want = 20 * log10(7250.0 / 9750.0);         /* (the ramp's mean over 0.5 .. 0.75 s, over 0.75 .. 1 s) */
    own = (uint32_t)tl_step(o, (uint32_t)(1.2 * SD_FS), (uint32_t)(1.45 * SD_FS));
    jump = (uint32_t)tl_step(o, (uint32_t)(1.45 * SD_FS), (uint32_t)(1.65 * SD_FS));
    ls_feed(o, 3u * SD_FS, 0, 3072);           /* (6/64 of a full source: 6 16ths back, the ramp's first 250 ms) */
    mx = 20 * log10(ls_rms(o, 1.65, 1.95) / r0);
    printf("looper (%s): START 2/16 plays the 250 ms before (%.1f dB, the ramp's %.1f), its step %u (the sine's own %u); "
           "the matrix's on START 6 16ths back %.1f dB (the ramp's %.1f)\n", mode, 20 * log10(r1 / r0), want, jump, own, mx,
           20 * log10(2250.0 / 9750.0));
    CHECK(fabs(20 * log10(r1 / r0) - want) < 1.0, "START 2/16: %.1f dB (the ramp's %.1f)", 20 * log10(r1 / r0), want);
    CHECK(jump <= own * 3u / 2u, "START's crossfade: a step %u (the sine's own %u)", jump, own);
    CHECK(fabs(mx - 20 * log10(2250.0 / 9750.0)) < 1.5, "the matrix's on START: %.1f dB", mx);
    space_one = 0;
}
/* The looper's wishes (2026-11-17): armed by the player (lp_arm) it records at L-LEVEL 0 and the loop fades in after;
 * its FILTER (a lowpass shut, a highpass high) takes a 440 Hz loop down; R-SEND and D-SEND take it into the reverb
 * and the delay (more there than without). A 440 Hz sine 0 .. 0.6 s, LOOP at 0.6, L-LEVEL up at 0.8 */
static double lw_rms(uint8_t arm, uint16_t lvl0, uint16_t filt, uint16_t rs, uint16_t ds, uint16_t rlvl, uint16_t dlvl,
                     double t0, double t1, double off_at)
{
    static int32_t in[2u * SD_SUB], o[2u * (2u * SD_FS + SD_SUB)];
    SdPatch p = space_patch(SD_SPMS(120u), 0, 0, dlvl, rlvl, 30000);
    uint32_t i, b, frames = 2u * SD_FS;
    double ph = 0, e = 0;
    memset(&tsm, 0, sizeof tsm);
    memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.lp_len = SD_LPDIV(6u);   /* (1/4T: 333 ms) */
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    e1.lp_arm = arm; e1.lp_filt = filt; e1.lp_rsend = rs; e1.lp_dsend = ds;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        e1.lp_lvl = t >= 0.8 ? 65535 : lvl0;
        e1.lp_on = t >= 0.6 && t < off_at;
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = t < 0.6 ? (int32_t)lround(12000 * sin(ph)) : 0;
            ph += 2 * M_PI * 440 / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            o[2u * (b * SD_SUB + i)] = o[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, o + 2u * b * SD_SUB, SD_SUB, 0);
    }
    for (i = (uint32_t)(t0 * SD_FS); i < (uint32_t)(t1 * SD_FS); i++) e += (double)o[2u * i] * o[2u * i];
    return sqrt(e / ((t1 - t0) * SD_FS)) + 1e-9;
}
static void test_looper_wishes(void)
{
    double armed0 = lw_rms(1, 0, 32768, 65535, 0, 0, 0, 0.9, 1.4, 9), quiet = lw_rms(1, 0, 32768, 65535, 0, 0, 0, 0.65, 0.78, 9);
    double none = lw_rms(0, 0, 32768, 65535, 0, 0, 0, 0.9, 1.4, 9), off = lw_rms(1, 52000, 32768, 65535, 0, 0, 0, 0.9, 1.4, 9);
    double lp = lw_rms(1, 52000, 0, 65535, 0, 0, 0, 0.9, 1.4, 9), hp = lw_rms(1, 52000, 65535, 65535, 0, 0, 0, 0.9, 1.4, 9);
    double r1 = lw_rms(1, 52000, 32768, 65535, 0, 40000, 0, 1.45, 1.9, 1.4), r0 = lw_rms(1, 52000, 32768, 0, 0, 40000, 0, 1.45, 1.9, 1.4);   /* (the
                                                   tail after the loop: its own only if it went in) */
    double d1 = lw_rms(1, 52000, 32768, 65535, 65535, 0, 50000, 0.9, 1.4, 9), d0 = lw_rms(1, 52000, 32768, 65535, 0, 0, 50000, 0.9, 1.4, 9);
    CHECK(armed0 > 20 * none && armed0 > 1000, "looper armed at L-LEVEL 0: the loop faded in %.0f, unarmed %.0f", armed0, none);
    CHECK(quiet < 30, "looper at L-LEVEL 0 while it loops: silent (%.0f)", quiet);
    CHECK(lp < 0.25 * off && hp < 0.25 * off, "looper FILTER: lowpass shut %.2f, highpass high %.2f of none", lp / off, hp / off);
    {                                           /* FILTER turned at once: the cutoff glides there, never past it */
        uint32_t b, first = 0, there = 0, over = 0;
        sd_engine_init(&e1);
        e1.sm = &tsm;
        e1.patch = space_patch(SD_SPMS(120u), 0, 0, 0, 65535, 30000);
        e1.lp_filt = 8000;
        for (b = 0; b < 400u; b++) {
            sd_space_params(&e1);
            if (!b) first = e1.sp.lff;
            if (!there && e1.sp.lff == 8000u) there = b + 1u;
            over |= e1.sp.lff < 8000u;
        }
        CHECK(first < 32768u && first > 8000u + 20000u && there && there < 200u && !over,
              "looper FILTER: 32768 -> 8000 at once: %u after a tick, there after %u ticks, past it %u", first, there, over);
    }
    CHECK(r1 > 2 * r0, "looper R-SEND: the reverb's tail after the loop with it %.0f, without %.0f", r1, r0);
    CHECK(d1 > 1.15 * d0, "looper D-SEND: the delay with it %.0f, without %.0f", d1, d0);
    printf("looper wishes: armed at L-LEVEL 0 it records (faded in: %.0f, unarmed %.0f, silent while at 0: %.0f); FILTER "
           "a lowpass shut %.0f dB, a highpass high %.0f dB on a 440 Hz loop; R-SEND %+.1f dB, D-SEND %+.1f dB\n",
           armed0, none, quiet, 20 * log10(lp / off), 20 * log10(hp / off), 20 * log10(r1 / r0), 20 * log10(d1 / d0));
}
/* The looper's PAN (its knob, the matrix's on it): the loop alone (0.9 .. 1.4 s, as lw_rms), both sides' RMS */
static void lpan_rms(int16_t pan, int16_t mpn, double *l, double *r)
{
    static int32_t in[2u * SD_SUB], o[2u * (2u * SD_FS + SD_SUB)];
    SdPatch p = space_patch(SD_SPMS(120u), 0, 0, 0, 0, 30000);
    uint32_t i, b, frames = 2u * SD_FS;
    double ph = 0, el = 0, er = 0;
    memset(&tsm, 0, sizeof tsm);
    memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.lp_len = SD_LPDIV(6u);
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    e1.lp_arm = 1; e1.lp_lvl = 52000; e1.lp_rsend = 0;
    e1.lp_pan = pan; e1.lp_mpn = mpn;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        e1.lp_on = t >= 0.6;
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) {
            int32_t x = t < 0.6 ? (int32_t)lround(12000 * sin(ph)) : 0;
            ph += 2 * M_PI * 440 / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            o[2u * (b * SD_SUB + i)] = o[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, o + 2u * b * SD_SUB, SD_SUB, 0);
    }
    for (i = (uint32_t)(0.9 * SD_FS); i < (uint32_t)(1.4 * SD_FS); i++) {
        el += (double)o[2u * i] * o[2u * i];
        er += (double)o[2u * i + 1u] * o[2u * i + 1u];
    }
    *l = sqrt(el / (0.5 * SD_FS)) + 1e-9;
    *r = sqrt(er / (0.5 * SD_FS)) + 1e-9;
}
/* the looper and the transport (STOP stops the tracks only: the loop plays on; PLAY puts its start on the one): START
 * at 0.1 s, LOOP at 1.03 s (off any beat: 0.93 s after START), STOP at 2.0 s: it plays on at its level, no step
 * bigger than the sine's own; START again at 2.6 s: it crossfades to its start on the one (the second head at 0), as
 * loud, a step no bigger than two heads in phase. Then LOOP while stopped: START puts its start on the one, crossfaded */
static void test_looper_transport_mode(uint32_t one)
{
    static int32_t o[2u * (6u * SD_FS + SD_SUB)];
    uint32_t F = SD_FS, bS2;
    double before, stopped, back;
    int32_t s0, st, ss;
    const char *mode = one ? "one core" : "two cores";
    space_one = (uint8_t)one;
    tl_play[0] = 0.1; tl_play[1] = 2.0; tl_play[2] = 2.6;
    bS2 = (uint32_t)ceil(2.6 * F / SD_SUB);
    tl_pk_b = bS2;
    tl_feed(o, 6u * F, 0, 0, 1.03, 99, 99, 0, 0);
    before = tl_rms(o, (uint32_t)(1.2 * F), (uint32_t)(1.95 * F));
    stopped = tl_rms(o, (uint32_t)(2.06 * F), (uint32_t)(2.59 * F));
    back = tl_rms(o, (uint32_t)(2.7 * F), (uint32_t)(3.5 * F));
    s0 = tl_step(o, F / 2u, F);
    ss = tl_step(o, (uint32_t)(1.9 * F), (uint32_t)(2.2 * F));
    st = tl_step(o, (uint32_t)(2.55 * F), (uint32_t)(2.8 * F));
    printf("looper (%s), the transport: LOOP 0.93 s after START; STOP: it plays on, %.2f dB of before, the largest "
           "step %d (the sine's own %d); START: the second head at %u (its start), %.2f dB of before, the largest step "
           "%d\n", mode, 20 * log10(stopped / before), ss, s0, tl_pk1, 20 * log10(back / before), st);
    CHECK(fabs(20 * log10(stopped / before)) < 0.5, "STOP: the loop at %.2f dB of before (it plays on)",
          20 * log10(stopped / before));
    CHECK(ss <= s0 + s0 / 8, "STOP: a step of %d (the sine's own %d)", ss, s0);
    CHECK(tl_pk1 == 0u, "START: the second head at %u, not its start on the one", tl_pk1);
    CHECK(fabs(20 * log10(back / before)) < 0.5, "START: the loop at %.2f dB", 20 * log10(back / before));
    CHECK(st <= s0 + s0 / 2 + s0 / 10, "START: a step of %d (the sine's own %d)", st, s0);   /* (x 1.5 where the heads
                                                   meet in phase, and the fade's own slope) */
    /* LOOP while stopped (at 1.03 s; START at 2.0 s): it plays, then START crossfades it to its start on the one */
    tl_play[0] = 2.0; tl_play[1] = tl_play[2] = 99;
    tl_pk_b = (uint32_t)ceil(2.0 * F / SD_SUB);
    tl_feed(o, 4u * F, 0, 0, 1.03, 99, 99, 0, 0);
    st = tl_step(o, (uint32_t)(1.9 * F), (uint32_t)(2.2 * F));
    printf("looper (%s), looped while stopped: START at 2 s crossfades it to its start (the second head at %u), the "
           "largest step %d (the sine's own %d: two heads at equal power, x 1.5 at most)\n", mode, tl_pk1, st, s0);
    CHECK(tl_pk1 == 0u, "looped while stopped, START: the second head at %u, not its start", tl_pk1);
    CHECK(st <= s0 + s0 / 2 + s0 / 10, "looped while stopped, START: a step of %d (the sine's own %d)", st, s0);   /* (x 1.5
                                                   where the heads meet in phase, and the fade's own slope) */
    tl_play[0] = tl_play[1] = tl_play[2] = 99;
    tl_pk_b = 0xFFFFFFFFu;
}

static void test_looper_borrow_mode(uint32_t one)
{
    uint32_t F = SD_FS, i0 = (uint32_t)(0.5 * F / SD_SUB) * SD_SUB, a_off, a_on, sw, s0, i;
    double re = 0, im = 0, e = 0, snr;
    const char *mode = one ? "one core" : "two cores";
    space_one = (uint8_t)one;
    lb_feed(800u, 99, 0.5, 0, 99, 2u * F);      /* not armed: 800 ms */
    a_off = first_peak(lb_out, 0, i0 + 4000u, 2u * F) - i0;
    lb_feed(800u, 0, 0.5, 0, 99, 2u * F);       /* armed from the start: 400 ms */
    a_on = first_peak(lb_out, 0, i0 + 4000u, 2u * F) - i0;
    lb_feed(300u, 1.0, -1, 12000, 99, 2u * F);  /* armed at 1 s, a sine in the delay's echoes */
    s0 = (uint32_t)tl_step(lb_out, F / 2u, 9u * F / 10u);
    sw = (uint32_t)tl_step(lb_out, 9u * F / 10u, 3u * F / 2u);
    lb_feed(300u, 0, -1, 12000, 1.0, 3u * F);   /* a sine looped (the dry alone), its noise */
    for (i = 2u * F; i < 3u * F; i++) {         /* the loop's strongest line, and what is not it */
        double w = 2 * M_PI * 440 * i / SD_FS;
        re += lb_out[2u * i] * cos(w); im += lb_out[2u * i] * sin(w); e += (double)lb_out[2u * i] * lb_out[2u * i];
    }
    {
        double tone = 2 * (re * re + im * im) / F;
        snr = 10 * log10((e - tone) / tone + 1e-12);
    }
    printf("looper (%s): its memory %.2f s (half the delay line and 24 KB); a free 800 ms echo at %u frames not armed "
           "(35280), %u armed (17640); armed over ringing echoes: the largest step %u (the sine's own %u); a looped "
           "sine's noise %.1f dB under it\n", mode, (sd_lp_total(&e1) - SD_LP_XF - 32u) / 22050.0, a_off, a_on, sw, s0, snr);
    CHECK(abs((int)a_off - 35280) <= 3 && abs((int)a_on - 17640) <= 3, "the delay, lent: %u and %u", a_off, a_on);
    CHECK(sw <= 3u * s0 / 2u, "arming the looper clicks: %u (its own %u)", sw, s0);
    CHECK(snr < -30, "the mu-law loop's noise %.1f dB under it", snr);
    CHECK(sd_lp_total(&e1) > 5u * 22050u, "the looper's memory %u samples", sd_lp_total(&e1));
    lb_clr_at = 2.0;                            /* CLEAR as the loop plays (no click): out
                                                   through LOOP's own fade, then the memory back */
    lb_feed(300u, 0, -1, 12000, 1.0, 3u * F);
    lb_clr_at = 99;
    {
        uint32_t own = (uint32_t)tl_step(lb_out, 3u * F / 2u, 2u * F - 64u), cut = (uint32_t)tl_step(lb_out, 2u * F - 64u, 3u * F);
        printf("looper (%s): CLEAR as the loop plays: the largest step %u (the loop's own %u)\n", mode, cut, own);
        CHECK(own > 200u && cut <= own * 3u / 2u, "CLEAR as the loop plays clicks: %u (its own %u)", cut, own);
    }
    space_one = 0;
}
/* LOOP synced while the tracks play: it locks on the grid (sd_lp_snap). START at 0, 120 BPM (a bar 2 s): the lock's
   block, its end before where it recorded (the samples back to a line passed), the head there; a sine in, rising */
static uint32_t lq_b, lq_back, lq_k0, lq_g1, lq_ln, lq_gap;
static void lq_feed(int32_t *outbuf, uint32_t frames, double loop_at, uint32_t div, int sync, int run)
{
    static int32_t in[2u * SD_SUB];
    SdPatch p = space_patch(SD_SPMS(300u), sync ? SD_SP_SYNC : 0, 0, 0, 0, 30000);
    uint32_t i, b;
    double ph = 0;
    memset(&tsm, 0, sizeof tsm);
    memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm;
    e1.sp_room = space_one;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.lp_len = (uint16_t)(div * 65536u / SD_LP_NDIV + 100u); e1.lp_lvl = 65535;
    e1.bpm = 120;
    sd_seq_retime(&e1);
    e1.patch = p;
    lq_b = 0xFFFFFFFFu;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        uint8_t was = e1.sp.pon;
        e1.lp_on = t >= loop_at;
        e1.seq_started = (uint8_t)(run && b == 0u);
        e1.seq_run = (uint8_t)run;
        sd_arp_tick(&e1);                       /* (the grid's clock) */
        sd_space_params(&e1);
        if (!was && e1.sp.pon && lq_b == 0xFFFFFFFFu) {
            lq_b = b; lq_back = e1.sp.lt.back; lq_k0 = e1.sp.lt.k0; lq_g1 = e1.sp.pG[1]; lq_ln = e1.sp.pln;
        }
        for (i = 0; i < SD_SUB; i++) {
            double tt = (double)(b * SD_SUB + i) / SD_FS;
            int32_t x = t < loop_at ? (int32_t)lround((2000 + 2000 * tt) * sin(ph)) : 0;
            ph += 2 * M_PI * 440 / SD_FS;
            in[2u * i] = in[2u * i + 1u] = x;
            outbuf[2u * (b * SD_SUB + i)] = outbuf[2u * (b * SD_SUB + i) + 1u] = 0;
        }
        sd_space_run(&e1, in, outbuf + 2u * b * SD_SUB, SD_SUB, 0);
        if (b == lq_b + 2u) lq_gap = (e1.sp.lw + sd_lp_total(&e1) - e1.sp.lbase) % sd_lp_total(&e1);   /* (the job a
                                                   block on, on two cores: two blocks after it, it holds still) */
    }
}
static void test_looper_lock_mode(uint32_t one)
{
    static int32_t o[2u * (8u * SD_FS + SD_SUB)];
    const uint32_t BAR = 12u, QUARTER = 8u;     /* (LENGTH's divisions: 1 BAR, 1/4) */
    uint32_t F = SD_FS, line = (uint32_t)ceil(4.0 * F / SD_SUB), press, s0, st;
    const char *mode = one ? "one core" : "two cores";
    double ms;
    space_one = (uint8_t)one;
    /* 90 ms late: the loop's end on the line passed, at once; the head on 90 ms, its grid with it */
    lq_feed(o, 8u * F, 4.09, BAR, 1, 1);
    press = (uint32_t)ceil(4.09 * F / SD_SUB);
    ms = lq_back / 22.05;
    s0 = (uint32_t)tl_step(o, (uint32_t)(3.0 * F), (uint32_t)(4.0 * F));   /* (the sine, rising) */
    st = (uint32_t)tl_step(o, (uint32_t)(4.15 * F), (uint32_t)(7.0 * F));  /* the loop: faded in, round its seam at 6 s
                                                   (the line), on (the sine itself stops at the press) */
    printf("looper (%s), LOOP synced 90 ms after a bar line: locked at once (block %u, pressed %u), its end %.1f ms "
           "back on the line (its memory %u before where it stopped recording), the head %u, its grid %u; the loop's largest step %u "
           "(the sine's %u)\n",
           mode, lq_b, press, ms, lq_gap, lq_k0, lq_g1, st, s0);
    CHECK(lq_b == press, "late: locked at block %u, pressed at %u", lq_b, press);
    CHECK(fabs(ms - 90.0) < 1.0, "late: its end %.1f ms back, not 90", ms);
    CHECK(lq_gap == lq_back, "late: the loop ends %u samples before where it recorded, not %u", lq_gap, lq_back);
    CHECK(lq_k0 == lq_back * 256u && lq_g1 == lq_back * 256u + 4096u, "late: the head %u and its grid %u (a tick on), not %u",
          lq_k0, lq_g1, lq_back * 256u);
    CHECK(st <= s0 + s0 / 8u, "late: a step of %u (the sine's own %u)", st, s0);
    /* 70 ms early: it waits for the line, and locks there */
    lq_feed(o, 6u * F, 3.93, BAR, 1, 1);
    printf("looper (%s), LOOP synced 70 ms before a bar line: locked at block %u (the line %u), its end %u back\n",
           mode, lq_b, line, lq_back);
    CHECK(lq_b + 1u >= line && lq_b <= line + 1u && lq_back == 0u, "early: locked at block %u (back %u), the line at %u", lq_b, lq_back, line);
    /* the weighting, a bar long: 57 % into the bar back to its line, 63 % on to the next */
    lq_feed(o, 8u * F, 4.0 + 1.14, BAR, 1, 1);
    ms = lq_back / 22.05;
    lq_feed(o, 8u * F, 4.0 + 1.26, BAR, 1, 1);
    printf("looper (%s), a bar long: pressed 1.14 s into the bar, back %.0f ms; 1.26 s in, locked at block %u (the next "
           "line %u)\n", mode, ms, lq_b, (uint32_t)ceil(6.0 * F / SD_SUB));
    CHECK(fabs(ms - 1140.0) < 2.0, "57 %%: back %.0f ms, not 1140", ms);
    CHECK(lq_b + 1u >= (uint32_t)ceil(6.0 * F / SD_SUB) && lq_b <= (uint32_t)ceil(6.0 * F / SD_SUB) + 1u, "63 %%: locked at block %u", lq_b);
    /* a quarter long: 380 ms after beat 2, the half bar 120 ms on draws it (the next beat as near, weaker) */
    lq_feed(o, 8u * F, 4.88, QUARTER, 1, 1);
    printf("looper (%s), a quarter long: pressed 120 ms before the half bar, locked at block %u (the half bar %u)\n",
           mode, lq_b, (uint32_t)ceil(5.0 * F / SD_SUB));
    CHECK(lq_b + 1u >= (uint32_t)ceil(5.0 * F / SD_SUB) && lq_b <= (uint32_t)ceil(5.0 * F / SD_SUB) + 1u && lq_back == 0u,
          "a quarter: locked at block %u (back %u)", lq_b, lq_back);
    /* TIME FREE: on the grid all the same (LENGTH synced whatever TIME's MODE, 2026-11-24); stopped: where it is
       pressed */
    lq_feed(o, 6u * F, 4.09, BAR, 0, 1);
    st = lq_back; s0 = lq_b;
    lq_feed(o, 6u * F, 4.09, BAR, 1, 0);
    printf("looper (%s), TIME FREE: locked at block %u, back %.1f ms; stopped: block %u, back %u (pressed %u)\n", mode,
           s0, st / 22.05, lq_b, lq_back, press);
    CHECK(s0 == press && fabs(st / 22.05 - 90.0) < 1.0, "TIME FREE: not on the grid (block %u, back %u)", s0, st);
    CHECK(lq_b == press && lq_back == 0u, "stopped: not where it was pressed");
    space_one = 0;
}
/* The loop in time with the master's clock, kept and in sync through the looper off and on. A bar's LOOP, synced,
 * the transport running; the clock is a MIDI clock's (clk_adv a sub-block, jittered), the 16th as the tracks hold it
 * (seq_len_q8, 120 BPM). The head (LOOP's own, x 1) against where the clock puts it (its bars since LOOP round the
 * loop): a clock 0.2 % fast (a MIDI clock read a little off) stays within 6 samples; LOOPER off (held) 1.5 s and on:
 * nothing recorded, the loop's end where it was, silent, the head in time all the while; a clock 10 % fast (a new
 * TEMPO): the loop is set back on its line each bar (never off by more than a bar's 10 %, where it went 10 % a bar
 * further each bar); LOOP taken from a still tape (LOOPER off with LOOP off, then LOOP): its end where the tape
 * stopped, the head where that end has come round to */
static double lc_err(uint32_t k0, double c, uint32_t ln)   /* the head against the clock (c bars since LOOP), samples */
{
    double want = (c - floor(c)) * ln, d = (double)k0 - want;
    while (d > ln / 2.0) d -= ln;
    while (d < -(double)ln / 2.0) d += ln;
    return d / 256.0;
}
static void test_looper_clock_mode(uint32_t one)
{
    static int32_t in[2u * SD_SUB], out[2u * SD_SUB];
    SdPatch p = space_patch(SD_SPMS(300u), SD_SP_SYNC, 0, 0, 0, 30000);
    uint32_t F = SD_FS, nb = 14u * F / SD_SUB, bk, i, ln = 0, base0 = 0, lw_h = 0, rec = 0, still = 0;
    double ph = 0, C = 0, C0 = 0, ctape = 0, r, e_slow = 0, e_hold = 0, e_fast = 0, e_fast_last = 0, jit = 0, e_still = 0;
    int lev_ok = 1, back_ok = 0, pass;
    const char *mode = one ? "one core" : "two cores";
    space_one = (uint8_t)one;
    p.s_dlevel = 1;                             /* (SPACE on: the looper's plan runs) */
    for (pass = 0; pass < 2; pass++) {          /* 0: the clock, held, a new tempo; 1: LOOP from a still tape */
        memset(&tsm, 0, sizeof tsm);
        memset(tl_mem, 0, sizeof tl_mem);
        sd_engine_init(&e1);
        e1.sm = &tsm;
        e1.sp_room = space_one;
        sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
        e1.lp_len = (uint16_t)(12u * 65536u / SD_LP_NDIV + 100u);   /* (1 bar) */
        e1.lp_lvl = 65535; e1.lp_arm = 1;
        e1.bpm = 120;
        sd_seq_retime(&e1);
        e1.patch = p;
        C = 0; C0 = -1; lw_h = 0;
        for (bk = 0; bk < nb; bk++) {
            double t = (double)bk * SD_SUB / F;
            uint32_t adv;
            r = t < 7.0 ? 1.002 : 1.10;
            jit = sin(bk * 0.37) * 0.04;        /* (a clock's estimate, sub-block to sub-block) */
            adv = (uint32_t)lround(8192.0 * r * (1.0 + jit));
            if (pass == 0) {
                e1.lp_on = t >= 1.0;
                e1.lp_hold = t >= 3.0 && t < 4.5;
                e1.lp_arm = !e1.lp_hold;
            } else {
                e1.lp_hold = t >= 2.0 && t < 3.0;
                e1.lp_arm = !e1.lp_hold;
                e1.lp_on = t >= 2.5;
            }
            e1.seq_started = (uint8_t)(bk == 0u);
            e1.seq_run = 1;
            e1.clk_adv = adv;
            sd_space_params(&e1);
            if (e1.sp.pon && C0 < 0) { C0 = pass ? ctape : C; ln = e1.sp.pln; }
            if (pass == 0 && t >= 2.0 && !base0) base0 = e1.sp.lbase + 1u;   /* (+1: taken) */
            if (!e1.sp.lt.on && e1.sp.lact) ctape = C + (double)adv / (16.0 * e1.seq_len_q8);   /* (the tape's end,
                                                   bars: this tick's) */
            if (pass == 1 && t >= 2.1 && !lw_h) lw_h = e1.sp.lw ? e1.sp.lw : 1u;   /* (the tape stood: the last block in) */
            if (e1.sp.pon && C0 >= 0 && e1.sp.pln == ln && !e1.sp.lt.bl) {
                double er = fabs(lc_err(e1.sp.lt.k0, C - C0, ln));
                if (pass) { if (t > 2.6 && t < 6.9) e_still = er > e_still ? er : e_still; }
                else if (t > 1.5 && t < 3.0) e_slow = er > e_slow ? er : e_slow;
                else if (t >= 3.0 && t < 6.9) e_hold = er > e_hold ? er : e_hold;
                else if (t >= 8.0) { e_fast = er > e_fast ? er : e_fast; if (t > 13.0) e_fast_last = er > e_fast_last ? er : e_fast_last; }
            }
            if (pass == 0 && t >= 3.1 && t < 4.5) {
                lev_ok &= e1.sp.plev == 0 && e1.sp.pon;
                if (!lw_h) lw_h = e1.sp.lw; else rec |= e1.sp.lw != lw_h;
            }
            if (pass == 0 && t >= 4.6 && t < 4.7) back_ok = e1.sp.plev == 16384 && e1.sp.lbase + 1u == base0;
            if (pass == 1 && t >= 2.6 && !still) still = 1u + (e1.sp.lbase == lw_h && e1.sp.pon);
            C += (double)adv / (16.0 * e1.seq_len_q8);   /* (this tick's clock, bars) */
            for (i = 0; i < SD_SUB; i++) {
                in[2u * i] = in[2u * i + 1u] = (int32_t)lround(8000 * sin(ph));
                ph += 2 * M_PI * 440 / F;
                out[2u * i] = out[2u * i + 1u] = 0;
            }
            sd_space_run(&e1, in, out, SD_SUB, 0);
        }
        C0 = -1;
    }
    printf("looper (%s), the master's clock leads: 0.2 %% fast, the head within %.1f samples; LOOPER off 1.5 s and on: "
           "%s, nothing recorded %s, the same loop back %s, the head within %.1f; 10 %% fast: at most %.0f samples off "
           "(a bar's 10 %%: %.0f; the last second %.0f); from a still tape: %s, the head within %.1f\n", mode, e_slow,
           lev_ok ? "silent, going round" : "NOT SILENT", rec ? "NO" : "yes", back_ok ? "yes" : "NO", e_hold, e_fast,
           0.1 * ln / 256.0, e_fast_last, still == 2u ? "the tape's last LENGTH" : "NOT", e_still);
    CHECK(e_slow < 6.0, "the clock 0.2 %% fast: the head %.1f samples off", e_slow);
    CHECK(lev_ok && !rec && back_ok, "held: silent and going round %d, recording %u, the same loop back %d", lev_ok, rec, back_ok);
    CHECK(e_hold < 6.0, "held and back: the head %.1f samples off", e_hold);
    CHECK(e_fast < 0.13 * ln / 256.0 && e_fast_last < 0.13 * ln / 256.0, "10 %% fast: %.0f samples off (a bar's 10 %%: %.0f)", e_fast, 0.1 * ln / 256.0);
    CHECK(still == 2u && e_still < 20.0, "from a still tape: %u, the head %.1f samples off", still, e_still);
}
/* SEQ A as a MOD source with its track OFF (FREEZE PITCH pitched from SEQ; a track switched off kept time
 * silent, but its note as a source stood still): the steps' notes still lead
 * FRZ PITCH, a semitone a semitone, and no voice plays */
static void test_seq_src_off(void)
{
    static const int8_t LINE[8] = {0, 7, 0, 5, 0, 12, 0, 3};
    int32_t o[2u * SD_SUB];
    SdPattern q;
    SdPatch p = SD_PATCH_SINE;
    uint32_t k, done = 0, bad = 0, seen = 0, loud = 0, last = 99;
    memset(p.mod, 0, sizeof p.mod); memset(p.mod_off, 0, sizeof p.mod_off);
    p.mod[0].src = SD_MS_SEQA; p.mod[0].dst = SD_MD_SPITCH; p.mod[0].amt = 32767;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    sd_pattern_default(&q);
    q.len = 8;
    for (k = 0; k < 8u; k++) {
        q.step[k].note = (uint8_t)(57 + LINE[k]); q.step[k].type = SD_ST_NOTE; q.step[k].gate = 50;
        q.step[k].vel = 100; q.step[k].prob = 100; q.step[k].ratchet = 1; memset(q.step[k].chord, 0, 3);
    }
    sd_engine_pattern_to(&e1, 0, &q);
    e1.t[0].mute = 1;
    e1.seq_run = 1;
    while (done < 3u * SD_FS) {
        run(&e1, o, SD_SUB, SD_SUB);
        done += SD_SUB;
        for (k = 0; k < 2u * SD_SUB; k++) loud |= o[k] > 64 || o[k] < -64;
        if (e1.t[0].seq_on && e1.t[0].seq_step != last && e1.t[0].seq_pos_q8 > 64u * 256u) {   /* (a step in) */
            last = e1.t[0].seq_step;
            seen++;
            if (e1.sp_mod != LINE[last % 8u]) bad++;
        }
    }
    printf("SEQ A with its track OFF: FRZ PITCH followed %u of %u steps, no voice %s\n", seen - bad, seen, loud ? "NO" : "yes");
    CHECK(seen >= 16u && !bad, "SEQ A OFF to FRZ PITCH: %u of %u steps wrong", bad, seen);
    CHECK(!loud, "SEQ A OFF: a voice played");
}
/* The looper and FREEZE held over a patch change. The output's
 * limiter carries each patch's TRIM, and the looper and the reverb come before it: a loop taken under STARDUST (+8.5
 * dB) fell 19 dB as GRAVITY (-10.5 dB, its TIME FREE) loaded, and its 1 BAR became 868 ms. Held over that change,
 * at 120 BPM with the transport running: the loop keeps its level (within 0.5 dB), its length, and no blip where the
 * patch changes (against the same take with no change, ~1 % at most); a FREEZE held over it keeps its level too (the
 * two patches' SPACE the same but TIME's MODE: TRIM alone differs); and under GRAVITY an octave down over GLIDE (its
 * TIME FREE: GLIDE in ms) and back, the loop is on its grid again, bit for bit as if it had never moved */
static SdRoomMem hp_frm;
static int32_t hp_o[3][2u * 16u * SD_FS];
static uint8_t hp_one;                          /* one core: the room in the plate's place, the looper on core 0 */
static void hp_take(int32_t *o, int change, int frz, int glide)   /* change 2: GRAVITY itself, its wet off */
{
    SdPatch A = SD_PATCH[SD_P_STARDUST], B;
    uint32_t F = SD_FS, f = 0;
    A.s_mode |= SD_SP_SYNC;
    A.s_dlevel = 0; A.s_rlevel = frz ? 40000 : 0;   /* (the loop alone, no wet; the frozen tail alone) */
    A.s_fb = 0;
    A.e1_r = A.e2_r = 0;                        /* (its note gone soon after the key: only the loop, the tail heard) */
    B = A;                                      /* STARDUST as GRAVITY's TRIM and TIME FREE: the rest the same */
    B.trim = SD_PATCH[SD_P_GRAVITY].trim;
    B.s_mode = (uint8_t)(A.s_mode & ~SD_SP_SYNC);
    if (change == 2) { B = SD_PATCH[SD_P_GRAVITY]; B.s_mode &= (uint8_t)~SD_SP_SYNC; B.s_dlevel = B.s_rlevel = 0; }
    memset(&tsm, 0, sizeof tsm); memset(&hp_frm, 0, sizeof hp_frm); memset(tl_mem, 0, sizeof tl_mem);
    sd_engine_init(&e1);
    e1.sm = &tsm; e1.frm = &hp_frm;
    e1.sp_room = hp_one;
    sd_engine_looper_borrow(&e1, tl_mem, sizeof tl_mem);
    e1.bpm = 120;
    sd_engine_patch(&e1, &A);
    e1.seq_run = 1;                             /* (SEQ A's first pattern plays, its steps rests from LOOP on: then only
                                                   the loop, or the frozen tail, is heard) */
    if (!frz) { e1.lp_len = SD_LPDIV(12u); e1.lp_lvl = 32768; e1.lp_arm = 1; e1.lp_rsend = 0; e1.lp_dsend = 0; }
    e1.lp_glide = 9000;                         /* (under A a division, under B ms) */
    memset(o, 0, 2u * 16u * F * sizeof *o);
    for (f = 0; f < 16u * F; f += SD_SUB) {
        double s = (double)f / F;
        if (f == (uint32_t)(4.0 * F / SD_SUB) * SD_SUB) {
            uint32_t k, t;
            for (t = 0; t < 2u; t++) for (k = 0; k < SD_PSTEPS; k++) e1.t[t].pat.step[k].type = SD_ST_REST;
            if (!frz) e1.lp_on = 1;             /* LOOP on the bar line: the second bar held */
        }
        if (frz && f == (uint32_t)(3.0 * F / SD_SUB) * SD_SUB) e1.sp_freeze = 1;
        if (change && f == (uint32_t)(10.25 * F / SD_SUB) * SD_SUB) sd_engine_patch(&e1, &B);   /* (the loop sounding) */
        e1.lp_speed = (int16_t)(glide && s >= 10.5 && s < 12.5 ? -3072 : 0);
        sd_engine_render(&e1, o + 2u * f, SD_SUB);
    }
}
static double hp_rms(const int32_t *o, double t0, double t1)
{
    double e = 0;
    uint32_t i, a = (uint32_t)(t0 * SD_FS), b = (uint32_t)(t1 * SD_FS);
    for (i = a; i < b; i++) e += (double)o[2u * i] * o[2u * i] + (double)o[2u * i + 1u] * o[2u * i + 1u];
    return sqrt(e / (2.0 * (b - a))) + 1e-9;
}
static int32_t hp_diff(const int32_t *x, const int32_t *y, double t0, double t1)
{
    int32_t m = 0;
    uint32_t i;
    for (i = (uint32_t)(t0 * SD_FS) * 2u; i < (uint32_t)(t1 * SD_FS) * 2u; i++) {
        int32_t d = x[i] - y[i];
        d = d < 0 ? -d : d;
        m = d > m ? d : m;
    }
    return m;
}
static void test_looper_patch_change(void)
{
    if (SD_PATCH[SD_P_STARDUST].trim - SD_PATCH[SD_P_GRAVITY].trim < 30)
        printf("(the test wants STARDUST's TRIM far over GRAVITY's: %d and %d)\n", SD_PATCH[SD_P_STARDUST].trim,
               SD_PATCH[SD_P_GRAVITY].trim);
    double l0, l1, r1, f0, f1, g0;
    int32_t pk = 0, blip, fblip, gd;
    uint32_t i, ln_c, ln_r, len_c, len_r;
    hp_take(hp_o[0], 0, 0, 0);                  /* STARDUST throughout */
    ln_r = e1.sp.pln; len_r = (uint32_t)e1.sp.llen;
    hp_take(hp_o[1], 1, 0, 0);                  /* GRAVITY from 10 s */
    ln_c = e1.sp.pln; len_c = (uint32_t)e1.sp.llen;
    for (i = 2u * 8u * SD_FS; i < 2u * 10u * SD_FS; i++) pk = abs(hp_o[0][i]) > pk ? abs(hp_o[0][i]) : pk;
    l0 = hp_rms(hp_o[1], 8.0, 10.0); l1 = hp_rms(hp_o[1], 12.0, 14.0); r1 = hp_rms(hp_o[0], 12.0, 14.0);
    blip = hp_diff(hp_o[1], hp_o[0], 10.15, 10.45);
    printf("the looper over a patch change (STARDUST, then it at GRAVITY's TRIM, TIME FREE): its level %+.2f dB (%+.2f against no change), "
           "its loop %.3f s (%.3f), its LENGTH %.3f s (%.3f), the change %d against the loop's peak %d\n",
           20 * log10(l1 / l0), 20 * log10(l1 / r1), ln_c / 256.0 / 22050, ln_r / 256.0 / 22050,
           len_c / 256.0 / 22050, len_r / 256.0 / 22050, blip, pk);
    CHECK(l0 > 300, "the looper over a patch change: the loop is not heard (%.0f)", l0);
    CHECK(fabs(20 * log10(l1 / l0)) < 0.5 && fabs(20 * log10(l1 / r1)) < 0.5, "the looper over a patch change: %+.2f dB",
          20 * log10(l1 / l0));
    CHECK(ln_c == ln_r && len_c == len_r && fabs(ln_c / 256.0 / 22050 - 2.0) < 0.001, "the looper over a patch change: "
          "the loop %u, LENGTH %u (want %u, %u: 1 BAR)", ln_c, len_c, ln_r, len_r);
    CHECK(blip <= pk / 100 + 2, "the looper over a patch change: a blip of %d where it changes (its peak %d)", blip, pk);
    hp_take(hp_o[2], 2, 0, 0);                  /* GRAVITY itself (its own sound, its matrix: the loop alone heard) */
    g0 = hp_rms(hp_o[2], 12.0, 14.0);
    printf("the looper over a change to GRAVITY itself: its level %+.2f dB\n", 20 * log10(g0 / l0));
    CHECK(fabs(20 * log10(g0 / l0)) < 0.5, "the looper over a change to GRAVITY: %+.2f dB", 20 * log10(g0 / l0));
    hp_take(hp_o[2], 1, 0, 1);                  /* ... and an octave down over GLIDE and back under it */
    gd = hp_diff(hp_o[2], hp_o[1], 15.0, 16.0);
    g0 = hp_rms(hp_o[2], 11.5, 12.4);
    printf("the looper under GRAVITY (TIME FREE), an octave down over GLIDE and back: on its grid again, %d off the loop "
           "that never moved (%.0f while down)\n", gd, g0);
    CHECK(gd == 0 && g0 > 300, "the looper back from an octave under another patch: %d off its grid", gd);
    hp_take(hp_o[0], 0, 1, 0);                  /* FREEZE, STARDUST throughout */
    hp_take(hp_o[1], 1, 1, 0);                  /* ... GRAVITY from 10 s */
    f0 = hp_rms(hp_o[1], 8.0, 10.0); f1 = hp_rms(hp_o[1], 11.0, 13.0); r1 = hp_rms(hp_o[0], 11.0, 13.0);
    fblip = hp_diff(hp_o[1], hp_o[0], 10.15, 10.45);
    pk = 0;
    for (i = 2u * 8u * SD_FS; i < 2u * 10u * SD_FS; i++) pk = abs(hp_o[0][i]) > pk ? abs(hp_o[0][i]) : pk;
    printf("FREEZE over a patch change (STARDUST, then at GRAVITY's TRIM): the held tail %+.2f dB against no change (%+.2f against "
           "before), the change %d against its peak %d\n", 20 * log10(f1 / r1), 20 * log10(f1 / f0), fblip, pk);
    CHECK(f0 > 100, "FREEZE over a patch change: no tail (%.0f)", f0);
    CHECK(fabs(20 * log10(f1 / r1)) < 0.5, "FREEZE over a patch change: the held tail %+.2f dB", 20 * log10(f1 / r1));
    CHECK(fblip <= pk / 100 + 2, "FREEZE over a patch change: a blip of %d where it changes (its peak %d)", fblip, pk);
    hp_one = 1;                                 /* one core: the looper on core 0, into the room */
    hp_take(hp_o[0], 0, 0, 0);
    hp_take(hp_o[1], 1, 0, 0);
    l0 = hp_rms(hp_o[1], 8.0, 10.0); l1 = hp_rms(hp_o[1], 12.0, 14.0);
    blip = hp_diff(hp_o[1], hp_o[0], 10.15, 10.45);
    pk = 0;
    for (i = 2u * 8u * SD_FS; i < 2u * 10u * SD_FS; i++) pk = abs(hp_o[0][i]) > pk ? abs(hp_o[0][i]) : pk;
    printf("the looper over a patch change, one core: its level %+.2f dB, the change %d against its peak %d\n",
           20 * log10(l1 / l0), blip, pk);
    CHECK(l0 > 300 && fabs(20 * log10(l1 / l0)) < 0.5, "the looper over a patch change, one core: %+.2f dB",
          20 * log10(l1 / l0));
    CHECK(blip <= pk / 100 + 2, "the looper over a patch change, one core: a blip of %d (its peak %d)", blip, pk);
    hp_one = 0;
}
static void test_looper(void)
{
    test_looper_mode(0); test_looper_mode(1); test_looper_grid_mode(0); test_looper_grid_mode(1);
    test_looper_borrow_mode(0); test_looper_borrow_mode(1); test_looper_start_mode(0); test_looper_start_mode(1);
    test_looper_transport_mode(0); test_looper_transport_mode(1);
    test_looper_lock_mode(0); test_looper_lock_mode(1);
    test_looper_clock_mode(0); test_looper_clock_mode(1);
    test_looper_patch_change();
}

/* SPACE's plate (raw and long; a prototype's LFO stuttered and clicked): its T60 at 700 Hz follows DECAY's law,
 * whatever the SIZE; SIZE swept the whole way and back
 * while a chord rings (a tape) leaves no click in the wet; FREEZE holds the tail's level and keeps new notes out;
 * SHIMMER at its most on the longest DECAY still dies away */
static int32_t pl_out[2u * 32u * SD_FS], pl_in[2u * 32u * SD_FS];
#define PL_LATE (2u * (SD_PL_LAT - SD_PL_BLK))  /* frames: the plate's block more (2026-11-25), its wet the same sound
                                                   that much later (the click count's windows where they stood) */
static int8_t pl_pitch;                         /* SPACE's PITCH for plate_feed */
static SdRoomMem pl_frm;                        /* the room beside the frozen plate, for plate_feed (pl_room) */
static int pl_room;
static void plate_feed(SdPatch *p, uint32_t frames, uint32_t sweep, double frz_on, double frz_off)
{
    uint32_t b, i;
    memset(&tsm, 0, sizeof tsm);
    sd_engine_init(&e1); e1.sm = &tsm; e1.bpm = 120; sd_seq_retime(&e1);
    if (pl_room) e1.frm = &pl_frm;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        if (sweep) p->s_size = (uint16_t)(32767.5 + 32767.5 * sin(2 * M_PI * t / 4.0));   /* the whole way in 2 s */
        e1.sp_freeze = (uint8_t)(frz_on >= 0 && t >= frz_on && (frz_off < 0 || t < frz_off));
        e1.sp_pitch = pl_pitch;
        e1.patch = *p;
        sd_space_params(&e1);
        for (i = 0; i < SD_SUB; i++) pl_out[2u * (b * SD_SUB + i)] = pl_out[2u * (b * SD_SUB + i) + 1u] = 0;
        sd_space_run(&e1, pl_in + 2u * b * SD_SUB, pl_out + 2u * b * SD_SUB, SD_SUB, 0);
        for (i = 0; i < 2u * SD_SUB; i++) pl_out[2u * b * SD_SUB + i] -= pl_in[2u * b * SD_SUB + i];   /* the wet */
    }
}
static double pl_db(uint32_t f0, uint32_t f1)  /* the wet's left, its RMS in dB, frames f0..f1 */
{
    double s = 0;
    uint32_t i;
    for (i = f0; i < f1; i++) s += (double)pl_out[2u * i] * pl_out[2u * i];
    return 10 * log10(s / (f1 - f0) + 1e-9);
}
/* PITCH: a 440 Hz tone into the plate, FREEZE at 1.5 s (the tone off at 2 s): the held tail at PITCH 0, +12, -12, +7
 * plays 440, 880, 220, 659 Hz; PITCH set but never frozen, and the frozen tail at PITCH 0: the plate bit for bit */
static double pl_band(uint32_t f0, uint32_t f1, double hz)   /* the wet's left: its energy within 4 % of hz (the
                                                   shifter's two heads crossfaded: sidebands round the pitch) */
{
    double e = 0, f;
    uint32_t i;
    for (f = hz * 0.96; f <= hz * 1.04; f += 1) {
        double w = 2 * cos(2 * M_PI * f / SD_FS), s1 = 0, s2 = 0;
        for (i = f0; i < f1; i++) { double s0 = pl_out[2u * i] + w * s1 - s2; s2 = s1; s1 = s0; }
        e += s1 * s1 + s2 * s2 - w * s1 * s2;
    }
    return e;
}
/* A frozen tail holds: a chord at -37 dBFS into the plate,
 * FREEZE at 1.5 s; its level at 4-5 s and at 30-31 s within 1 dB (rounded toward zero in the tank it lost 4 dB by 30
 * s and was gone in 1.5 min; quieter ones in seconds); let go at 31 s, it dies as before */
static void test_freeze_quiet(void)
{
    SdPatch p = SD_PATCH[SD_P_GRAVITY];
    uint32_t i, F = SD_FS;
    double a, b, c;
    p.s_rlevel = 65535; p.s_decay = 40000; p.s_size = 40000; p.s_dlevel = 0;
    memset(pl_in, 0, sizeof pl_in);
    for (i = 0; i < (uint32_t)(1.2 * F); i++) {
        double t = (double)i / F, v = 1500 * (sin(2 * M_PI * 220 * t) + sin(2 * M_PI * 277 * t) + sin(2 * M_PI * 330 * t));
        pl_in[2 * i] = pl_in[2 * i + 1] = (int32_t)v;
    }
    pl_pitch = 0; pl_room = 0;
    plate_feed(&p, 32u * F, 0, 1.5, 31.0);
    a = pl_db(4 * F, 5 * F); b = pl_db(30 * F, 31 * F); c = pl_db(31.8 * F, 32 * F);
    CHECK(fabs(b - a) < 1.0 && b - c > 6.0, "a frozen tail: %.1f dB at 4 s, %.1f at 30 s, %.1f let go", a, b, c);
}
/* the room beside the frozen plate: 440 Hz into the plate, FREEZE at 1.2 s, then 660 Hz played over it (2 .. 2.5 s):
 * after it, its tail at 660 Hz with the room, none without (the plate's input closed); FREEZE let go at 3.5 s: the
 * room off again once quiet (its tail as long as the plate's since 2026-11-23: by 16 s); never frozen: the room never
 * on, the plate bit for bit */
static void test_freeze_room(void)
{
    static int32_t ref[2u * 16u * SD_FS];
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, n = 16u * SD_FS, same = 1;
    double with, without, at440;
    p.s_dlevel = 0; p.s_rlevel = 65535; p.s_rtone = 50000; p.s_mode = 0; p.s_decay = 52000; p.s_size = 32768;
    for (i = 0; i < n; i++) {
        double tt = (double)i / SD_FS;
        pl_in[2u * i] = pl_in[2u * i + 1u] = (int32_t)lrint(tt < 1 ? 9000 * sin(2 * M_PI * 440 * tt) :
                                                             tt >= 2 && tt < 2.5 ? 9000 * sin(2 * M_PI * 660 * tt) : 0);
    }
    pl_room = 0;
    plate_feed(&p, n, 0, -1, -1);
    memcpy(ref, pl_out, sizeof ref);
    pl_room = 1;
    plate_feed(&p, n, 0, -1, -1);
    for (i = 0; i < 2u * n; i++) same &= ref[i] == pl_out[i];
    CHECK(same && !e1.sp.fr_on, "the room beside the plate came on, never frozen");
    pl_room = 0;
    plate_feed(&p, n, 0, 1.2, 3.5);
    without = 10 * log10(pl_band(2u * SD_FS + SD_FS * 6u / 10u, 3u * SD_FS + SD_FS * 4u / 10u, 660) + 1);
    pl_room = 1;
    plate_feed(&p, n, 0, 1.2, 3.5);
    with = 10 * log10(pl_band(2u * SD_FS + SD_FS * 6u / 10u, 3u * SD_FS + SD_FS * 4u / 10u, 660) + 1);
    at440 = 10 * log10(pl_band(2u * SD_FS + SD_FS * 6u / 10u, 3u * SD_FS + SD_FS * 4u / 10u, 440) + 1);
    CHECK(with > without + 30 && !e1.sp.fr_on, "the room beside the frozen plate: 660 Hz's tail %.0f dB with it, %.0f "
          "without; still on at the end: %u", with, without, e1.sp.fr_on);
    pl_room = 0;
    printf("plate: FROZEN, a note played over it: its tail %+.0f dB with the room beside (the held 440 %+.0f dB against it), "
           "none without; let go, the room off once quiet; never frozen, the plate bit for bit\n", with - without,
           at440 - with);
}
/* the room beside the frozen plate rings as the plate would (at DECAY 90 its tail was 12 dB under the plate's 3 s
 * on, at a small SIZE five times
 * shorter): 50 ms of noise into the plate, and into the room beside it (frozen empty, from the start), at four
 * DECAYs and SIZEs: its T60 (Schroeder, -5 .. -25 dB, x 3) within x 0.7 .. 1.5 of the plate's, its first 300 ms
 * within 3 dB */
static double pl_t60(uint32_t f0, uint32_t n, double *early)
{
    double tot = 0, e = 0, t5 = -1, t25 = -1;
    uint32_t i;
    for (i = f0; i < n; i++) tot += (double)pl_out[2u * i] * pl_out[2u * i];
    for (i = f0; i < f0 + SD_FS * 3u / 10u; i++) e += (double)pl_out[2u * i] * pl_out[2u * i];
    *early = 10 * log10(e / (SD_FS * 0.3) + 1e-9);
    e = tot;
    for (i = f0; i < n && t25 < 0; i++) {
        double db = 10 * log10(e / tot + 1e-30);
        if (t5 < 0 && db < -5) t5 = (double)(i - f0) / SD_FS;
        if (db < -25) t25 = (double)(i - f0) / SD_FS;
        e -= (double)pl_out[2u * i] * pl_out[2u * i];
    }
    return t5 >= 0 && t25 >= 0 ? 3 * (t25 - t5) : -1;
}
/* the frozen tail into the room beside it, the reverb that takes over:
 * 440 Hz into the plate, FREEZE at 1.2 s, nothing played over it: with the room beside, the held 440 also
 * comes out of the room (what the room adds, at 440, within 15 dB of the tail itself), the whole up 2 dB at most */
static void test_freeze_into_room(void)
{
    static int32_t ref[2u * 5u * SD_FS];
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, n = 5u * SD_FS, f0 = 3u * SD_FS, f1 = 4u * SD_FS;
    double tail, added, up, e0 = 0, e1 = 0;
    p.s_dlevel = 0; p.s_rlevel = 65535; p.s_rtone = 50000; p.s_mode = 0; p.s_decay = 52000; p.s_size = 49152;
    for (i = 0; i < n; i++) {
        double tt = (double)i / SD_FS;
        pl_in[2u * i] = pl_in[2u * i + 1u] = tt < 1 ? (int32_t)lrint(9000 * sin(2 * M_PI * 440 * tt)) : 0;
    }
    pl_room = 0;
    plate_feed(&p, n, 0, 1.2, -1);
    memcpy(ref, pl_out, sizeof ref);
    tail = pl_band(f0, f1, 440);
    pl_room = 1;
    plate_feed(&p, n, 0, 1.2, -1);
    for (i = f0; i < f1; i++) { e0 += (double)ref[2u * i] * ref[2u * i]; e1 += (double)pl_out[2u * i] * pl_out[2u * i]; }
    for (i = 0; i < 2u * n; i++) pl_out[i] -= ref[i];   /* (what the room adds) */
    added = 10 * log10(pl_band(f0, f1, 440) / (tail + 1e-9) + 1e-12);
    up = 10 * log10(e1 / (e0 + 1e-9));
    pl_room = 0;
    printf("plate: FROZEN, nothing played over it: the room beside it carries the held 440 Hz too, %+.1f dB against "
           "the tail, the whole %+.1f dB\n", added, up);
    CHECK(added > -15, "the frozen tail into the room: only %+.1f dB of it from the room", added);
    CHECK(up > 0.1 && up < 2.0, "the frozen tail into the room: the whole %+.1f dB", up);
}
static void test_freeze_room_tail(void)
{
    static const uint16_t DS[4][2] = {{39321, 16384}, {49152, 49152}, {58982, 65535}, {63570, 32768}};
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, k, n = 24u * SD_FS, b0 = SD_FS / 10u, b1 = b0 + SD_FS / 20u, seed = 99;
    double tp, tr, ep, er, worst = 1, wl = 0;
    p.s_dlevel = 0; p.s_rlevel = 65535; p.s_rtone = 36000; p.s_mode = 0; p.s_fb = 0;
    for (i = 0; i < n; i++) {
        int32_t x = 0;
        if (i >= b0 && i < b1) { seed = seed * 1664525u + 1013904223u; x = ((int32_t)(seed >> 16) - 32768) / 3; }
        pl_in[2u * i] = pl_in[2u * i + 1u] = x;
    }
    printf("plate: the room beside FREEZE against the plate, T60 and the first 300 ms:");
    for (k = 0; k < 4u; k++) {
        p.s_decay = DS[k][0]; p.s_size = DS[k][1];
        pl_room = 0;
        plate_feed(&p, n, 0, -1, -1);
        tp = pl_t60(b1 + SD_FS / 100u, n, &ep);
        pl_room = 1;
        plate_feed(&p, n, 0, 0.0, -1);
        tr = pl_t60(b1 + SD_FS / 100u, n, &er);
        printf(" DECAY %u SIZE %u: %.1f s / %.1f s, %+.1f dB;", DS[k][0] * 100u / 65535u, DS[k][1] * 100u / 65535u, tr, tp, er - ep);
        CHECK(tp > 0 && tr > 0.7 * tp && tr < 1.5 * tp, "the room beside FREEZE, DECAY %u SIZE %u: T60 %.1f s, the plate's %.1f",
              DS[k][0], DS[k][1], tr, tp);
        CHECK(fabs(er - ep) < 3, "the room beside FREEZE, DECAY %u SIZE %u: %+.1f dB against the plate", DS[k][0], DS[k][1], er - ep);
        if (tp > 0 && fabs(log(tr / tp)) > fabs(log(worst))) worst = tr / tp;
        if (fabs(er - ep) > fabs(wl)) wl = er - ep;
    }
    pl_room = 0;
    printf(" (worst x %.2f, %+.1f dB)\n", worst, wl);
}
static void test_plate_pitch(void)
{
    static int32_t ref[2u * 4u * SD_FS];
    static const int8_t ST[4] = {0, 12, -12, 7};
    static const double HZ[4] = {440, 880, 220, 659.3};
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, k, n = 4u * SD_FS, same = 1;
    double got[4];
    p.s_dlevel = 0; p.s_rlevel = 65535; p.s_rtone = 50000; p.s_mode = 0; p.s_decay = 52000; p.s_size = 32768;
    for (i = 0; i < n; i++) {
        double tt = (double)i / SD_FS;
        pl_in[2u * i] = pl_in[2u * i + 1u] = tt < 2 ? (int32_t)lrint(9000 * sin(2 * M_PI * 440 * tt)) : 0;
    }
    pl_pitch = 0;
    plate_feed(&p, n, 0, -1, -1);
    memcpy(ref, pl_out, sizeof ref);
    pl_pitch = 12;
    plate_feed(&p, n, 0, -1, -1);               /* (never frozen: PITCH does nothing) */
    for (i = 0; i < 2u * n; i++) same &= ref[i] == pl_out[i];
    CHECK(same, "PITCH set, never frozen: the plate changed");
    for (k = 0; k < 4u; k++) {                  /* the held tail at 3 .. 4 s: its energy at the new pitch over 440's */
        pl_pitch = ST[k];
        plate_feed(&p, n, 0, 1.5, -1);
        got[k] = k ? 10 * log10(pl_band(3u * SD_FS, 4u * SD_FS, HZ[k]) / (pl_band(3u * SD_FS, 4u * SD_FS, 440) + 1e-9)) :
                     10 * log10(pl_band(3u * SD_FS, 4u * SD_FS, 440) / (pl_band(3u * SD_FS, 4u * SD_FS, 880) + 1e-9));
        CHECK(got[k] > 20, "PITCH %+d on a frozen 440 Hz: %.1f Hz only %.1f dB over the rest", ST[k], HZ[k], got[k]);
    }
    pl_pitch = 0;
    printf("plate: PITCH on the frozen tail of 440 Hz, the new pitch over 440 (0: 440 over 880): 0 %+.0f dB, +12 %+.0f, "
           "-12 %+.0f, +7 %+.0f; set but never frozen, the plate bit for bit\n", got[0], got[1], got[2], got[3]);
}
static void test_plate(void)
{
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, k, f, clicks = 0, seed = 7;
    double worst = 1, h0, h1, z0, z1, a, b2, top, sh3, sh30, rt[4];
    p.s_dlevel = 0; p.s_rlevel = 65535; p.s_rtone = 50000; p.s_mode = 0;
    /* T60 at 700 Hz (a burst of noise, 50 ms at -7 dBFS): DECAY 36000 and 48000, SIZE 0 and 65535: within 25 %. Over
     * 20 dB (-5 .. -25, x 3): the band's last 10 dB of 30 lie near the rounding's floor, where a DC the delay's tone
     * once held moved the reading by 4 % */
    for (k = 0; k < 4u; k++) {
        static const uint16_t D[2] = {36000, 48000};
        double w = 2 * M_PI * 700 / SD_FS, al = sin(w) / 1.4, a0 = 1 + al, x1 = 0, x2 = 0, y1 = 0, y2 = 0, env, tp = -1e9, t5 = -1, t25 = -1, law;
        uint32_t n = 14u * SD_FS;
        p.s_decay = D[k & 1u]; p.s_size = k & 2u ? 65535 : 0;
        for (i = 0; i < n; i++) {
            int32_t x = 0;
            if (i < 2205u) { seed = seed * 1664525u + 1013904223u; x = ((int32_t)(seed >> 20) - 2048) * 12; }
            pl_in[2u * i] = pl_in[2u * i + 1u] = x;
        }
        plate_feed(&p, n, 0, -1, -1);
        for (i = 0; i < n; i++) {               /* (a bandpass round 700 Hz, in place) */
            double x = pl_out[2u * i], y = (al / a0) * x - (al / a0) * x2 - (-2 * cos(w) / a0) * y1 - ((1 - al) / a0) * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            pl_out[2u * i] = (int32_t)lrint(y);
        }
        for (f = 0; f + 2205u <= n; f += 2205u) {
            env = pl_db(f, f + 2205u);
            if (env > tp) tp = env;
            if (t5 < 0 && env < tp - 5) t5 = f / (double)SD_FS;
            if (t25 < 0 && env < tp - 25) { t25 = f / (double)SD_FS; break; }
        }
        law = SD_PL_T60[p.s_decay >> 9] / 1000.0;
        a = t25 > 0 ? 3 * (t25 - t5) / law : 0;
        rt[k] = a;
        if (fabs(a - 1) > fabs(worst - 1)) worst = a;
        CHECK(a > 0.75 && a < 1.25, "the plate's T60 (DECAY %u, SIZE %u): %.1f s, the law %.1f s", p.s_decay, p.s_size,
              3 * (t25 - t5), law);
    }
    /* clicks: a chord of three (A3 C#4 E4 at -12 dBFS, its own slow swell) while SIZE sweeps 0 .. 65535 and back */
    p.s_decay = 52000;
    for (i = 0; i < 12u * SD_FS; i++) {
        double t = (double)i / SD_FS, v = 8000 * (sin(2 * M_PI * 220 * t) + sin(2 * M_PI * 277.2 * t) + sin(2 * M_PI * 329.6 * t)) *
                   (0.6 + 0.4 * sin(2 * M_PI * 0.3 * t)) * (t < 8 ? 1 : 0);
        pl_in[2u * i] = pl_in[2u * i + 1u] = (int32_t)lrint(v);
    }
    plate_feed(&p, 12u * SD_FS, 1, -1, -1);
    for (i = 3u * SD_FS + PL_LATE; i + 2u < 12u * SD_FS; i++) {   /* the second difference 8 x over its 10 ms round
                                                   it (from where it stood before the plate's extra block: PL_LATE) */
        static double r2[441];
        double hh = pl_out[2u * (i + 2u)] - 2.0 * pl_out[2u * (i + 1u)] + pl_out[2u * i], loc = 0;
        uint32_t j;
        if ((i - PL_LATE) % 441u == 0u || i == 3u * SD_FS + PL_LATE) {
            for (j = 0; j < 441u && i + j + 2u < 12u * SD_FS; j++) {
                double q = pl_out[2u * (i + j + 2u)] - 2.0 * pl_out[2u * (i + j + 1u)] + pl_out[2u * (i + j)];
                r2[j] = q * q;
            }
        }
        for (j = 0; j < 441u; j++) loc += r2[j];
        loc = sqrt(loc / 441) + 1;
        if (fabs(hh) > 8 * loc && pl_db(i, i + 441u) > 30) { clicks++; i += 441u; }
    }
    CHECK(!clicks, "the plate clicks %u times while SIZE sweeps", clicks);
    /* FREEZE at 1 s on a second of noise: the tail's level 2..3 s and 9..10 s within 1.5 dB; a loud tone from 4 s
       stays out (the wet as without it); thawed at 11 s, it dies away */
    p.s_size = 49000; p.s_decay = 30000;
    for (i = 0; i < 16u * SD_FS; i++) {
        int32_t x = 0;
        if (i < SD_FS) { seed = seed * 1664525u + 1013904223u; x = ((int32_t)(seed >> 20) - 2048) * 6; }
        pl_in[2u * i] = pl_in[2u * i + 1u] = x;
    }
    plate_feed(&p, 16u * SD_FS, 0, 1.0, 11.0);
    z0 = pl_db(2u * SD_FS, 3u * SD_FS); z1 = pl_db(9u * SD_FS, 10u * SD_FS);
    h0 = pl_db(12u * SD_FS, 13u * SD_FS); h1 = pl_db(15u * SD_FS, 16u * SD_FS);
    for (i = 4u * SD_FS; i < 8u * SD_FS; i++) pl_in[2u * i] = pl_in[2u * i + 1u] = (int32_t)lrint(20000 * sin(2 * M_PI * 1000 * i / SD_FS));
    a = pl_db(5u * SD_FS, 8u * SD_FS);
    plate_feed(&p, 16u * SD_FS, 0, 1.0, 11.0);
    for (i = 4u * SD_FS; i < 8u * SD_FS; i++) pl_out[2u * i] += 0;   /* (the wet, the dry already taken off) */
    b2 = pl_db(5u * SD_FS, 8u * SD_FS);
    CHECK(fabs(z1 - z0) < 1.5 && fabs(b2 - a) < 1.0 && h1 < h0 - 10,
          "FREEZE: held %.1f -> %.1f dB, a tone in moved it %.1f dB, thawed %.1f -> %.1f dB", z0, z1, b2 - a, h0, h1);
    /* SHIMMER at its most on DECAY's most: 3 s of the chord, then 30 s: still there at 5 s, under its top at the end */
    p.s_size = 65535; p.s_decay = 65535; p.s_mode = 63u << 2;
    for (i = 0; i < 32u * SD_FS; i++) {
        double t = (double)i / SD_FS, v = t < 3 ? 6000 * (sin(2 * M_PI * 220 * t) + sin(2 * M_PI * 329.6 * t)) : 0;
        pl_in[2u * i] = pl_in[2u * i + 1u] = (int32_t)lrint(v);
    }
    plate_feed(&p, 32u * SD_FS, 0, -1, -1);
    top = -1e9;
    for (f = 0; f + 2205u <= 6u * SD_FS; f += 2205u) if (pl_db(f, f + 2205u) > top) top = pl_db(f, f + 2205u);
    sh3 = pl_db(5u * SD_FS, 6u * SD_FS); sh30 = pl_db(30u * SD_FS, 31u * SD_FS);
    CHECK(sh30 < top - 6, "SHIMMER at its most runs on: %.1f dB at 30 s, %.1f at its top", sh30, top);
    CHECK(sh3 > top - 20, "SHIMMER at its most cuts the tail short: %.1f dB at 5 s, %.1f at its top", sh3, top);
    printf("plate: T60 at 700 Hz x %.2f %.2f (SIZE 0, DECAY 36000 48000) x %.2f %.2f (SIZE 65535) of the law; SIZE swept the whole way: %u clicks; FREEZE held %.1f -> %.1f "
           "dB, a tone kept out (%.1f dB), thawed %.1f -> %.1f dB; SHIMMER at its most: %.0f dB under its top at 30 s "
           "(%.0f at 5 s)\n", rt[0], rt[1], rt[2], rt[3], clicks, z0, z1, b2 - a, h0, h1, top - sh30, top - sh3);
}

/* the plate's jobs (on the second core, the room the fallback, never on core 0): handed over and run later (as on
 * the second core: a block at a time, read a
 * block on), the sound is the one the engine makes alone, bit for bit; a block not back is dropped, never run here,
 * and the room takes over clean, as it does put in at a run's middle */
static uint32_t pj_pending, pj_have, pj_drop, pj_mis, pj_mis_n, pj_seed = 11, pj_runs, pj_drop_at = 0xFFFFFFFFu;
/* a second core that reads RAM wrong (on some FM-1s bit 21 now and then): one word the job reads, flipped, every job
   from 1.5 to 2 s. Its settings (a chunk's) as it read them, then right again (the RAM held them); its state written
   back from what it read, as the core would */
static void pj_misread(SdEngine *e, uint32_t b)
{
    SdSpace *s = &e->sp;
    SdPlateP *pp, keep;
    uint32_t r, k, c = s->qb0[b & 1u];
    double t = (double)b * SD_PL_BLK / (SD_FS / 2.0);
    pj_runs++;
    if (!pj_mis || t < 1.5 || t >= 2.0) { sd_plate_job(e, b); return; }
    pj_seed = pj_seed * 1664525u + 1013904223u;
    r = pj_seed >> 8;
    pp = &s->qp[(c + (r >> 8) % 4u) % SD_PL_CH];
    keep = *pp;
    k = r % 40u;
    if (k < 12u) pp->di[k] ^= 1u << 21;
    else if (k < 26u) pp->ti[k - 12u] ^= 1u << 21;
    else switch (k) {
        case 26: pp->g ^= 1 << 21; break;           case 27: pp->c ^= 1 << 21; break;
        case 28: pp->sg ^= 1 << 21; break;          case 29: pp->d2 ^= 1 << 21; break;
        case 30: pp->ma[r & 1u] ^= 1u << 21; break; case 31: pp->sc0 ^= 1 << 21; pp->G = 1; break;
        case 32: pp->snext ^= 1 << 21; pp->G = 1; break;
        case 33: s->pw[(r >> 9) % 13u] ^= 1u << 21; break;
        case 34: s->lpi ^= 1 << 21; break;          case 35: s->ig ^= 1 << 21; break;
        case 36: s->lp[r & 1u] ^= 1 << 21; break;   case 37: s->fbk[r & 1u] ^= 1 << 21; break;
        case 38: s->qb0[b & 1u] ^= 1u << 21; break; default: s->qfm[(r >> 9) & 511u] ^= 1 << 21; break;
    }
    pj_mis_n++;
    sd_plate_job(e, b);
    *pp = keep;
    if (k == 38) s->qb0[b & 1u] ^= 1u << 21;
}
static int pj_post(void *ev, uint32_t b)
{
    if (pj_drop && b > pj_drop_at) { ((SdEngine *)ev)->sp_room = 1; return 0; }   /* (off: not handed over) */
    pj_pending = b; pj_have = 1; return 1;
}
static int pj_join(void *ev)
{
    SdEngine *e = (SdEngine *)ev;
    if (!pj_have) return 0;
    pj_have = 0;
    if (pj_drop && pj_pending >= pj_drop_at) { e->sp_room = 1; return -1; }   /* (the second core gave up: the
                                                   block dropped, and the room, as the app does) */
    pj_misread(e, pj_pending);
    return 0;
}
static void pj_feed(SdEngine *e, int32_t *outbuf, uint32_t frames, uint32_t hooks, double room_at)
{
    static int32_t in[2u * SD_SUB];
    SdPatch p = SD_PATCH_SINE;
    uint32_t b, i, seed = 5;
    p.s_dlevel = 12000; p.s_rlevel = 40000; p.s_size = 45000; p.s_decay = 50000; p.s_rtone = 45000; p.s_time = 12000;
    memset(&tsm, 0, sizeof tsm);
    sd_engine_init(e); e->sm = &tsm; e->bpm = 120; sd_seq_retime(e);
    if (hooks) { e->pl_post = pj_post; e->pl_join = pj_join; }
    pj_have = 0;
    for (b = 0; b * SD_SUB < frames; b++) {
        double t = (double)b * SD_SUB / SD_FS;
        uint32_t m1 = 1u + (b * 5u) % 31u;
        if (t > 1.5 && t < 2.5) p.s_size = (uint16_t)(32767.5 + 32767.5 * sin(t * 4));
        if (room_at >= 0) e->sp_room = t >= room_at;
        e->patch = p;
        sd_space_params(e);
        for (i = 0; i < SD_SUB; i++) {
            uint32_t f = b * SD_SUB + i;
            double v = t < 1 || (t > 3 && t < 3.3) ? 8000 * (sin(2 * M_PI * 220 * f / SD_FS) + sin(2 * M_PI * 277 * f / SD_FS)) : 0;
            seed = seed * 1664525u + 1013904223u;
            if (t > 1.2 && t < 1.25) v += ((int32_t)(seed >> 20) - 2048) * 6;
            in[2u * i] = (int32_t)v; in[2u * i + 1u] = (int32_t)(v * 0.8);
            outbuf[2u * f] = outbuf[2u * f + 1u] = 0;
        }
        sd_space_run(e, in, outbuf + 2u * b * SD_SUB, m1, 0);   /* (a call split in two, as the render may) */
        sd_space_run(e, in + 2u * m1, outbuf + 2u * (b * SD_SUB + m1), SD_SUB - m1, m1);
    }
}
static uint32_t pj_drop_at_frames(double t) { return (uint32_t)(t * SD_FS / 2.0) / SD_PL_BLK * SD_PL_BLK * 2u; }
/* The second core's half of each sub-block (sd_c1_share: banks 3 and 4, REACTOR's resonators 3 and 4, DISTROY's
 * right channel), run before the first core's half or after it, the core busy now and then (c1_post 0: the first
 * core does it), or giving one up (c1_join -1, dropped, never run: the first core does it): the same sound bit for bit
 * as one core, for every REACTOR model, both crossovers, DISTROY's feedback, POLY, calls of odd lengths */
static void run_ms(SdEngine *e, uint32_t ms);
static uint32_t c1t_n, c1t_arg, c1t_have, c1t_busy, c1t_drop, c1t_before, c1t_after;
static int c1t_post(void *ev, uint32_t arg)
{
    if (++c1t_n % 7u == 3u) { c1t_busy++; return 0; }
    c1t_arg = arg;
    c1t_have = 1;
    if (c1t_n & 1u) { sd_c1_share((SdEngine *)ev, arg); c1t_have = 2; c1t_before++; }
    return 1;
}
static int c1t_join(void *ev)
{
    int r = 0;
    if (c1t_have == 1) {
        if (c1t_n % 11u == 4u) { c1t_drop++; r = -1; }
        else { sd_c1_share((SdEngine *)ev, c1t_arg); c1t_after++; }
    }
    c1t_have = 0;
    return r;
}
static void test_c1_halves(void)
{
    static SdEngine e[2];
    static SdSpaceMem sm2;
    static int32_t o[2][2u * SD_FS];
    static const uint8_t MODEL[SD_RMODELS] = {SD_RM_BP6, SD_RM_BP12, SD_RM_VBP, SD_RM_KP, SD_RM_AP1, SD_RM_AP2};
    uint32_t mi, x, k, i, diff = 0, frames = SD_FS * 3u / 4u, runs = 0;
    int32_t pk = 0;
    for (mi = 0; mi < SD_RMODELS; mi++)
        for (x = 0; x < 2u; x++) {
            SdPatch p = SD_PATCH[SD_P_DISTROY];
            p.r_model = MODEL[mi]; p.r_mix = 40000; p.r_drive = 20000;
            p.d_mix = 50000; p.d_xover = x ? SD_DX_LR4 : SD_DX_CMP; p.d_fb = x ? 30000 : 0;
            p.s_dlevel = 12000; p.s_rlevel = 30000;
            for (k = 0; k < 2u; k++) {
                uint32_t done = 0, c = 0;
                memset(k ? (void *)&sm2 : (void *)&tsm, 0, sizeof tsm);
                sd_engine_init(&e[k]); e[k].sm = k ? &sm2 : &tsm; e[k].bpm = 120; sd_seq_retime(&e[k]);
                if (k) { e[k].c1_post = c1t_post; e[k].c1_join = c1t_join; }
                sd_engine_patch(&e[k], &p);
                e[k].mode = SD_MODE_POLY;
                run_ms(&e[k], 20);
                sd_engine_note(&e[k], 45, 120); sd_engine_note(&e[k], 52, 100); sd_engine_note(&e[k], 57, 90);
                sd_engine_note(&e[k], 64, 110);
                memset(o[k], 0, sizeof o[k]);
                while (done < frames) {         /* calls of 1 .. 47 frames: the halves start inside sub-blocks */
                    uint32_t n = 1u + (c++ * 13u) % 47u;
                    n = n > frames - done ? frames - done : n;
                    sd_engine_render(&e[k], o[k] + 2u * done, n);
                    done += n;
                }
            }
            for (i = 0; i < 2u * frames; i++) {
                diff += o[0][i] != o[1][i];
                if (abs(o[0][i]) > pk) pk = abs(o[0][i]);
            }
            runs++;
        }
    CHECK(diff == 0 && c1t_before && c1t_after && c1t_busy && c1t_drop && pk > 1000,
          "the second core's halves: %u samples differ (%u before, %u after, %u busy, %u dropped; peak %d)", diff,
          c1t_before, c1t_after, c1t_busy, c1t_drop, pk);
    printf("second core: %u patches (every REACTOR model, both crossovers, POLY): the halves run before the first core's "
           "%u times, after it %u, busy %u, dropped %u: the same sound bit for bit (peak %d)\n", runs, c1t_before,
           c1t_after, c1t_busy, c1t_drop, pk);
}

static void test_plate_jobs(void)
{
    static SdEngine ej;
    static int32_t o1[2u * (5u * SD_FS + SD_SUB)], o2[2u * (5u * SD_FS + SD_SUB)];   /* (pj_feed: whole sub-blocks) */
    uint32_t n = 5u * SD_FS, i;
    int32_t pk0 = 0, pk1 = 0;
    pj_feed(&ej, o1, n, 0, -1);
    pj_drop = 0;
    pj_feed(&ej, o2, n, 1, -1);
    CHECK(!memcmp(o1, o2, sizeof o1), "the plate's jobs run later differ from the engine's own");
    {   /* the second core gives up at 2.5 s (a block not back): never the plate here, the block's
           tail fades out, the room from the next tick; until then the same bit for bit */
        uint32_t f0, f1, j, runs_at = 0;
        int32_t step = 0, pkr = 0;
        double er = 0;
        pj_drop = 1; pj_drop_at = (uint32_t)(2.5 * SD_FS / 2.0) / SD_PL_BLK; pj_runs = 0;
        pj_feed(&ej, o2, n, 1, -1);
        runs_at = pj_runs;
        pj_drop = 0; pj_drop_at = 0xFFFFFFFFu;
        f0 = pj_drop_at_frames(2.5);
        CHECK(!memcmp(o1, o2, sizeof(int32_t) * 2u * (f0 - 2u * SD_PL_BLK * 2u)), "before the second core gave up: not the same");
        CHECK(ej.sp.room && runs_at <= (uint32_t)(2.5 * SD_FS / 2.0) / SD_PL_BLK + 1u,
              "the plate ran after the second core gave up (%u jobs)", runs_at);
        for (j = f0 - 4u * SD_PL_BLK; j < f0 + 8u * SD_PL_BLK; j++) {   /* the wet's step, sample to sample, there */
            int32_t d = abs(o2[2u * (j + 1u)] - o2[2u * j]);
            if (d > step) step = d;
        }
        f1 = (uint32_t)(3.4 * SD_FS);
        for (j = f1; j < f1 + SD_FS / 5u; j++) { er += (double)o2[2u * j] * o2[2u * j]; if (abs(o2[2u * j]) > pkr) pkr = abs(o2[2u * j]); }
        printf("plate jobs: the second core gave up at 2.5 s: %u jobs before, none after; the largest step there %d; "
               "the room after (peak %d)\n", runs_at, step, pkr);
        CHECK(step < 6000 && er > 1e6, "the hand-over to the room: a step of %d, the room %.3g", step, er);
    }
    pj_feed(&ej, o2, n, 0, 2.8);                /* the room from 2.8 s: clean, and it rings */
    for (i = 2u * SD_FS; i < (uint32_t)(2.8 * SD_FS); i++) if (abs(o2[2u * i]) > pk0) pk0 = abs(o2[2u * i]);
    for (i = (uint32_t)(2.8 * SD_FS); i < n; i++) if (abs(o2[2u * i]) > pk1) pk1 = abs(o2[2u * i]);
    CHECK(ej.sp.room && pk1 < 2 * (pk0 > 20000 ? pk0 : 20000), "the room put in mid-run: peak %d after, %d before", pk1, pk0);
    {
        double t = 0;
        for (i = (uint32_t)(3.4 * SD_FS); i < (uint32_t)(3.6 * SD_FS); i++) t += (double)o2[2u * i] * o2[2u * i];
        CHECK(t > 1e6, "the room put in mid-run is silent");
    }
    printf("plate jobs: run later, the same sound bit for bit; the room put in mid-run takes over clean (peak %d, %d "
           "before)\n", pk1, pk0);
    {   /* misread (a word a job, 1.5 .. 2 s; under ASan in the second run: nothing out of its lines): what it reads is
           kept in range, so the tail stays bounded and dies away as the clean one does */
        double c1 = 0, c2 = 0, m1 = 0, m2 = 0;
        int32_t pk = 0;
        pj_drop = 0; pj_mis = 1; pj_mis_n = 0;
        pj_feed(&ej, o2, n, 1, -1);
        pj_mis = 0;
        for (i = 0; i < 2u * n; i++) if (abs(o2[i]) > pk) pk = abs(o2[i]);
        for (i = (uint32_t)(4.0 * SD_FS); i < (uint32_t)(4.4 * SD_FS); i++) c1 += (double)o1[2u * i] * o1[2u * i], m1 += (double)o2[2u * i] * o2[2u * i];
        for (i = (uint32_t)(4.6 * SD_FS); i < n; i++) c2 += (double)o1[2u * i] * o1[2u * i], m2 += (double)o2[2u * i] * o2[2u * i];
        printf("plate jobs: %u words read wrong (bit 21) in 0.5 s: the peak %d, the tail at 4 s %+.1f dB and 4.6 s %+.1f dB "
               "against the clean one's\n", pj_mis_n, pk, 10 * log10((m1 + 1) / (c1 + 1)), 10 * log10((m2 + 1) / (c2 + 1)));
        CHECK(pj_mis_n > 50 && pk <= 4 * 32767, "misreads: %u, the peak %d", pj_mis_n, pk);
        CHECK(m2 < m1 && m2 < 4 * c2 + 1e6, "misreads: the tail does not die away (%.3g then %.3g; clean %.3g)", m1, m2, c2);
    }
}

/* ---- R4: MIX fills, the lows keep, HARM */
static void test_reactor_r4(void)
{
    static int32_t a[2u * (SD_FS / 2u + SD_SUB)];
    uint32_t n = SD_FS / 2u, k, h, ok;
    double e_dry, e_mid, e_keep, e_nokeep;
    /* the law's table: the dry whole up to the middle (-3 dB there with the wet), the ends exact */
    CHECK(SD_RMIX[0][0] == 32767 && SD_RMIX[0][1] == 0 && SD_RMIX[128][0] == 0 && SD_RMIX[128][1] == 32767,
          "MIX's ends are not dry / wet");
    CHECK(abs((int)SD_RMIX[64][0] - 23170) < 2 && abs((int)SD_RMIX[64][1] - 23170) < 2, "MIX's middle is not -3 dB each");
    for (k = 1; k <= 64u; k++) CHECK(SD_RMIX[k][1] >= SD_RMIX[k - 1u][1], "MIX's wet falls at %u", k);
    {   /* a 1 kHz sine with the filters at 4 kHz (they pass little): at the middle the dry comes through at -3 dB,
           not half as before R4 */
        SdPatch p = reactor_patch(SD_RM_BP12, 20000, 4000);
        p.r_mix = 1;                            /* (MIX 0 is no Reactor: the dry by 1 LSB of MIX) */
        reactor_feed(&p, 1000, n, a);
        e_dry = rms_db(a, n / 2u, n);
        p.r_mix = 32768;
        reactor_feed(&p, 1000, n, a);
        e_mid = rms_db(a, n / 2u, n);
        printf("reactor R4: MIX at the middle passes the dry at %+.1f dB (the old law: -6)\n", e_mid - e_dry);
        CHECK(e_mid - e_dry > -5 && e_mid - e_dry < -1, "MIX's middle passes the dry at %+.1f dB", e_mid - e_dry);   /* -3,
                                                   and a little of the wet against it */
    }
    {   /* the low keep: a 60 Hz sine, the filters at 2 kHz, MIX full: with r_low it stays, without it goes */
        SdPatch p = reactor_patch(SD_RM_BP12, 20000, 2000);
        reactor_feed(&p, 60, n, a);
        e_nokeep = rms_db(a, n / 2u, n);
        p.r_low = 40000;                        /* ~264 Hz */
        reactor_feed(&p, 60, n, a);
        e_keep = rms_db(a, n / 2u, n);
        p.r_mix = 1;
        reactor_feed(&p, 60, n, a);
        e_dry = rms_db(a, n / 2u, n);
        printf("reactor R4: 60 Hz at MIX full: %+.1f dB without the low keep, %+.1f dB with it\n", e_nokeep - e_dry, e_keep - e_dry);
        CHECK(e_keep - e_dry > -2, "the low keep loses 60 Hz: %+.1f dB", e_keep - e_dry);
        CHECK(e_nokeep - e_dry < -15, "without the low keep 60 Hz still passes %+.1f dB", e_nokeep - e_dry);
    }
    {   /* HARM: every filter lands on a harmonic of the note (none under it) */
        SdPatch p = reactor_patch(SD_RM_BP12, 20000, 1000);
        uint32_t f;
        p.r_track = SD_RT_HARM;
        for (f = 0; f < 4u; f++) p.stage[0].pitch[f] = (uint16_t)midi256(150.0 + 700.0 * f);   /* 150 .. 2250 Hz */
        p.r_slew = 0;
        sd_engine_init(&e1);
        e1.patch = p;
        e1.r.note = 50;                         /* D3, 146.8 Hz */
        sd_reactor_params(&e1);
        ok = 1;
        for (f = 0; f < 4u; f++) {
            int32_t sv = (e1.r.pitch[f] >> 8) - 50 * 256, hit = 0;
            for (h = 0; h < 32u; h++) hit |= sv == (int32_t)SD_HARM_ST[h];
            ok &= (uint32_t)hit;
        }
        printf("reactor R4 HARM: 150 850 1550 2250 Hz over D3 -> harmonics %.2f %.2f %.2f %.2f\n",
               pow(2, ((e1.r.pitch[0] >> 8) - 50 * 256) / 3072.0), pow(2, ((e1.r.pitch[1] >> 8) - 50 * 256) / 3072.0),
               pow(2, ((e1.r.pitch[2] >> 8) - 50 * 256) / 3072.0), pow(2, ((e1.r.pitch[3] >> 8) - 50 * 256) / 3072.0));
        CHECK(ok, "HARM leaves a filter off the harmonics");
    }
}

static void test_reactor_bypass(void)             /* MIX 0: the Reactor is not there, bit for bit */
{
    SdPatch p = SD_PATCH[SD_P_VOYAGE];
    uint32_t i;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &SD_PATCH[SD_P_VOYAGE]);
    sd_engine_note(&e1, 50, 100);
    run(&e1, a, SD_FS / 2u, 256);
    p.stage[0] = SD_DPATCH[SD_D_VOWEL].stage[0];
    p.r_model = SD_RM_BP12; p.r_res = 60000; p.r_drive = 65535; p.r_mix = 0;
    sd_engine_init(&e2);
    sd_engine_patch(&e2, &p);
    sd_engine_note(&e2, 50, 100);
    run(&e2, b, SD_FS / 2u, 256);
    for (i = 0; i < SD_FS; i++) if (a[i] != b[i]) break;
    CHECK(i == SD_FS, "MIX 0 changed the sound at frame %u", i / 2u);
}

static void test_reactor_pos(void)                /* between stages in log pitch; SLEW 0 jumps, SLEW glides */
{
    SdPatch p = SD_PATCH_SINE;
    uint32_t k, t;
    int32_t o[2u * SD_SUB];
    for (k = 0; k < 6u; k++)
        for (t = 0; t < 4u; t++) p.stage[k].pitch[t] = (uint16_t)((40u + 8u * k + 2u * t) * 256u), p.stage[k].level[t] = 30000;
    p.r_mix = 65535; p.r_drive = 16384;
    p.r_pos = 2u * 256u + 128u;                 /* 3.5: halfway from stage 3 to stage 4 */
    p.r_slew = 0;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &p);
    run(&e1, o, SD_SUB, SD_SUB);
    CHECK(e1.r.pitch[1] >> 16 == 40 + 16 + 2, "SLEW 0: POS 3.5 is not stage 3 (%d)", e1.r.pitch[1] >> 16);
    p.r_slew = 20000;                           /* a glide: the target is the midpoint, reached in time */
    sd_engine_patch(&e1, &p);
    for (t = 0; t < 2000u; t++) run(&e1, o, SD_SUB, SD_SUB);
    CHECK(abs((e1.r.pitch[1] >> 8) - (40 + 16 + 2 + 4) * 256) < 4, "SLEW: POS 3.5 is at %d, not halfway (%d)",
          e1.r.pitch[1] >> 8, (40 + 16 + 2 + 4) * 256);
    p.r_pos = 5u * 256u;                        /* to stage 6: 200 ms later still on the way, 2 s later there */
    p.r_slew = 50u << 9;
    sd_engine_patch(&e1, &p);
    for (t = 0; t < 30u; t++) run(&e1, o, SD_SUB, SD_SUB);
    CHECK((e1.r.pitch[1] >> 16) < 40 + 40 + 2 - 1, "SLEW: the jump to stage 6 did not glide");
    for (t = 0; t < 3000u; t++) run(&e1, o, SD_SUB, SD_SUB);
    CHECK(abs((e1.r.pitch[1] >> 8) - (40 + 40 + 2) * 256) < 4, "SLEW: stage 6 never reached");
}

static void test_reactor_clock(void)              /* the stage clock: modes, range */
{
    static const struct { uint8_t mode, lo, hi; const char *want; } C[] = {
        {SD_RC_FWD, 0, 5, "234561234"}, {SD_RC_BWD, 0, 5, "654321654"}, {SD_RC_PP, 0, 3, "234321234"},
        {SD_RC_FWD, 2, 4, "453453453"}};               /* from stage lo (BWD: lo, so it wraps to hi first) */
    uint32_t c, k;
    for (c = 0; c < 4u; c++) {
        char got[10];
        sd_engine_init(&e1);
        e1.patch.r_div = 1; e1.patch.r_cmode = C[c].mode; e1.patch.r_min = C[c].lo; e1.patch.r_max = C[c].hi;
        e1.r.stage = C[c].mode == SD_RC_BWD ? 0 : C[c].lo;
        for (k = 0; k < 9u; k++) { sd_reactor_clock(&e1); got[k] = (char)('1' + e1.r.stage); }
        got[9] = 0;
        CHECK(!strcmp(got, C[c].want), "reactor clock mode %u range %u..%u: %s, not %s", C[c].mode, C[c].lo + 1, C[c].hi + 1,
              got, C[c].want);
    }
    sd_engine_init(&e1);
    e1.patch.r_div = 1; e1.patch.r_cmode = SD_RC_RND; e1.patch.r_min = 1; e1.patch.r_max = 3;
    for (k = 0; k < 200u; k++) { sd_reactor_clock(&e1); CHECK(e1.r.stage >= 1 && e1.r.stage <= 3, "RND left its range"); }
}

static void test_reactor_extremes(void)           /* every model, RES / DRIVE / levels at max, the range's ends */
{
    static const uint16_t P[] = {SD_R_LO * 256, 69 * 256, SD_R_HI * 256};
    uint32_t m, q, i, k;
    for (m = 0; m < SD_RMODELS; m++)
        for (q = 0; q < 3u; q++) {
            SdPatch p = SD_PATCH[SD_PATCH_WORST];
            int32_t peak = 0, st = 0;
            for (k = 0; k < 6u; k++)
                for (i = 0; i < 4u; i++) p.stage[k].pitch[i] = P[q], p.stage[k].level[i] = 65535;
            p.r_model = (uint8_t)m; p.r_res = 65535; p.r_drive = 65535; p.r_mix = 65535; p.r_div = 0;
            sd_engine_init(&e1);
            sd_engine_patch(&e1, &p);
            sd_engine_note(&e1, q == 2u ? 100 : 30, 127);
            run(&e1, a, SD_FS / 2u, 256);
            for (i = 0; i < SD_FS; i++) { int32_t s = a[i] < 0 ? -a[i] : a[i]; if (s > peak) peak = s; }
            for (i = 0; i < 4u; i++) { int32_t s = abs(e1.r.ic1[0][i]) > abs(e1.r.ic2[0][i]) ? abs(e1.r.ic1[0][i]) : abs(e1.r.ic2[0][i]); if (s > st) st = s; }
            CHECK(peak <= 4 * 32768 + 64, "reactor model %u at %u x 256, all at max: peak %d", m, P[q] / 256u, peak);
            CHECK(st < (1 << 30), "reactor model %u at %u x 256: an integrator at %d", m, P[q] / 256u, st);
        }
}

/* C1: the modulation. None: the patch exactly (the renders above). A slot moves its destination by its amount of
 * the range; the LFOs keep their rate and sync; KEY restarts; PITCH tunes; the macros stay in range everywhere */
static SdSpaceMem mod_sm;
static void mod_run(SdEngine *e, const SdPatch *p, uint32_t ticks)   /* that many ticks, the output dropped */
{
    static int32_t o[2u * SD_SUB];
    uint32_t t;
    for (t = 0; t < ticks; t++) { memset(o, 0, sizeof o); sd_engine_render(e, o, SD_SUB); }
    (void)p;
}
static void mod_init(SdEngine *e, const SdPatch *p)
{
    sd_engine_init(e);
    memset(&mod_sm, 0, sizeof mod_sm);
    e->sm = &mod_sm;
    sd_engine_patch(e, p);
}
/* PAN (the matrix's, the synth's place before SPACE) and the looper's PAN: balances. A full source at +-100 % takes
 * it to one side: the far side a quarter (-12 dB, never one side alone), the near as it was; in the middle nothing
 * runs (bit for bit); it glides (~6 ms: a tick after a jump on its way, 90 % there in 20 ticks, 15 ms, all of it in 80,
 * never past); a square LFO on it steps it with no step in the sound bigger than the note's own; any chunks the
 * same */
static void test_pan(void)
{
    static int32_t a[2u * SD_FS], b[2u * SD_FS];
    uint32_t n = SD_FS / 2u, i, side, t;
    double ql[2], qr[2];
    SdPatch p = SD_PATCH[0];
    p.fx_off = 0xFFu;
    for (side = 0; side < 2u; side++) {         /* the wheel through a slot: right, then left (FX off: the pass on
                                                   the output) */
        double l0 = 0, r0 = 0, l1 = 0, r1 = 0;
        SdPatch q = p;
        mod_init(&e1, &q);
        sd_engine_note(&e1, 45, 110);
        run(&e1, a, n, 256);
        q.mod[0] = (SdModSlot){SD_MS_WHEEL, SD_MD_PAN, (int16_t)(side ? -32767 : 32767)};
        mod_init(&e1, &q);
        e1.wheel = 127;
        sd_engine_note(&e1, 45, 110);
        run(&e1, b, n, 256);
        for (i = n / 2u; i < n; i++) {
            l0 += (double)a[2u * i] * a[2u * i]; r0 += (double)a[2u * i + 1u] * a[2u * i + 1u];
            l1 += (double)b[2u * i] * b[2u * i]; r1 += (double)b[2u * i + 1u] * b[2u * i + 1u];
        }
        ql[side] = sqrt(l1 / l0); qr[side] = sqrt(r1 / r0);
    }
    printf("PAN: the wheel at +100 %%: left x %.3f right x %.3f; at -100 %%: left x %.3f right x %.3f\n",
           ql[0], qr[0], ql[1], qr[1]);
    CHECK(fabs(ql[0] - 0.25) < 0.01 && fabs(qr[0] - 1) < 0.002, "PAN +100 %%: left x %.3f right x %.3f", ql[0], qr[0]);
    CHECK(fabs(qr[1] - 0.25) < 0.01 && fabs(ql[1] - 1) < 0.002, "PAN -100 %%: left x %.3f right x %.3f", ql[1], qr[1]);
    {                                           /* in the middle (the slot there, the wheel at 0): bit for bit */
        SdPatch q = p;
        mod_init(&e1, &q);
        sd_engine_note(&e1, 45, 110);
        run(&e1, a, n, 256);
        q.mod[0] = (SdModSlot){SD_MS_WHEEL, SD_MD_PAN, 32767};
        mod_init(&e1, &q);
        sd_engine_note(&e1, 45, 110);
        run(&e1, b, n, 256);
        CHECK(!memcmp(a, b, 2u * n * sizeof *a), "PAN in the middle changed the sound");
    }
    {                                           /* the glide */
        SdPatch q = p;
        int16_t v[100];
        uint32_t there = 0, over = 0;
        q.mod[0] = (SdModSlot){SD_MS_WHEEL, SD_MD_PAN, 32767};
        mod_init(&e1, &q);
        e1.wheel = 127;                         /* (the wheel at full: 32766, x 100 %: the target 32765) */
        for (t = 0; t < 100u; t++) { run(&e1, a, SD_SUB, SD_SUB); v[t] = e1.pan_v; }
        for (t = 0; t < 100u; t++) {
            if (!there && v[t] == v[99]) there = t + 1u;
            over |= v[t] > v[99] || v[t] < 0 || (t && v[t] < v[t - 1u]);
        }
        CHECK(v[99] > 32700 && v[0] > 0 && v[0] < 16384 && v[19] > v[99] / 10 * 9 && there && there < 80u && !over,
              "PAN's glide: %d after a tick, %d after 20 (%d after 100), there after %u ticks, past it or back %u", v[0],
              v[19], v[99], there, over);
    }
    {                                           /* a square LFO on it (SPACE on: the pass before it), in chunks of 7
                                                   and of 256; its steps no bigger than the note's own */
        SdPatch q = SD_PATCH[0];
        int32_t s0 = 0, s1 = 0;
        q.lfo_shape[0] = SD_LS_SQR; q.lfo_rate[0] = 40000;
        mod_init(&e1, &q);
        sd_engine_note(&e1, 45, 110);
        run(&e1, a, n, 256);
        for (i = 1; i < n; i++) { int32_t d = abs(a[2u * i] - a[2u * i - 2u]); s0 = d > s0 ? d : s0; }
        q.mod[0] = (SdModSlot){SD_MS_LFO1, SD_MD_PAN, 32767};
        mod_init(&e1, &q);
        sd_engine_note(&e1, 45, 110);
        run(&e1, a, n, 256);
        for (i = 1; i < n; i++) { int32_t d = abs(a[2u * i] - a[2u * i - 2u]); s1 = d > s1 ? d : s1; }
        mod_init(&e1, &q);
        sd_engine_note(&e1, 45, 110);
        run(&e1, b, n, 7);
        CHECK(!memcmp(a, b, 2u * n * sizeof *a), "PAN under a square LFO: chunks of 7 differ from 256");
        CHECK(s1 <= s0 + s0 / 20, "PAN under a square LFO: a step %d (the note's own %d)", s1, s0);
        printf("PAN: a square LFO on it, SPACE on: its largest step %d (the note's own %d), the same in any chunks\n", s1, s0);
    }
    {                                           /* the looper's: its knob, the matrix's, and the two against each other */
        double l, r, lr, rr, lm, rm, lc, rc;
        lpan_rms(0, 0, &l, &r);
        lpan_rms(32767, 0, &lr, &rr);
        lpan_rms(0, -32767, &lm, &rm);
        lpan_rms(32767, -32767, &lc, &rc);
        printf("looper PAN: MID %.0f / %.0f; R99 left x %.3f right x %.3f; the matrix's -100 %% left x %.3f right x "
               "%.3f; R99 and -100 %% left x %.3f right x %.3f\n", l, r, lr / l, rr / r, lm / l, rm / r, lc / l, rc / r);
        CHECK(l > 1000 && fabs(l / r - 1) < 0.001, "looper PAN MID: left %.0f right %.0f", l, r);
        CHECK(fabs(lr / l - 0.25) < 0.01 && fabs(rr / r - 1) < 0.002, "looper PAN R99: left x %.3f right x %.3f", lr / l, rr / r);
        CHECK(fabs(rm / r - 0.25) < 0.01 && fabs(lm / l - 1) < 0.002, "looper PAN, the matrix's -100 %%: left x %.3f right x %.3f",
              lm / l, rm / r);
        CHECK(fabs(lc / l - 1) < 0.002 && fabs(rc / r - 1) < 0.002, "looper PAN R99 and the matrix's -100 %%: left x %.3f right x %.3f",
              lc / l, rc / r);
    }
}
/* The crossovers as destinations: D SPLIT1, D SPLIT2 and D SPLIT (the upper) each move their own; one
 * moved past another goes through it (sorted each tick). Then the wheel sweeps the lower one up through the middle
 * one, every band driven: no step at the crossing larger than the sound's own about it (the sweep's largest are
 * elsewhere: where the lower crossover passes the note itself) */
static const char *const DST_NAMES_T[3] = {"D SPLIT1", "D SPLIT2", "D SPLIT"};
static void test_split_through(void)
{
    static const struct { uint8_t d; int16_t amt; double hz[3]; } C[] = {
        {SD_MD_DSPLIT1, 32767, {800, 150.0 * 16, 4000}},    /* +48: the lower one up through the middle one */
        {SD_MD_DSPLIT2, 16384, {150, 800.0 * 4, 4000}},     /* +24: the middle one, in place */
        {SD_MD_DSPLIT, -32767, {150, 4000.0 / 16, 800}},    /* -48: the upper one down through the middle one */
    };
    SdPatch p = distroy_patch(SD_DS_SOFT, 30000, 16384, 0);
    uint32_t c, k, t, i;
    int32_t worst = 0;
    for (c = 0; c < 3u; c++) {
        SdPatch q = p;
        q.mod[0] = q.mod[1] = (SdModSlot){SD_MS_WHEEL, C[c].d, C[c].amt};
        mod_init(&e1, &q);
        e1.wheel = 127;
        mod_run(&e1, &q, 2);
        for (k = 0; k < 3u; k++) {
            int32_t want = (int32_t)midi256(C[c].hz[k]), got = e1.patch.d_split[k];
            if (abs(got - want) > worst) worst = abs(got - want);
            CHECK(abs(got - want) <= 8, "%s: crossover %u at %.1f Hz, not %.1f", DST_NAMES_T[c], k + 1u,
                  440.0 * pow(2.0, (got / 256.0 - 69.0) / 12.0), C[c].hz[k]);
        }
        CHECK(e1.patch.d_split[0] <= e1.patch.d_split[1] && e1.patch.d_split[1] <= e1.patch.d_split[2], "unsorted");
    }
    printf("split: D SPLIT1 +48 through the middle one, D SPLIT2 +24, D SPLIT -48 through it: each where it should be "
           "(within %d of 256 a semitone)\n", worst);
    for (c = 0; c < 4u; c++) {                  /* each band's GAIN (D HIGH the top's): its band alone, by 2 x the slot */
        static const uint8_t G[4] = {SD_MD_DGAIN1, SD_MD_DGAIN2, SD_MD_DGAIN3, SD_MD_DHIGH};
        SdPatch q = p;
        q.mod[0] = (SdModSlot){SD_MS_WHEEL, G[c], 8192};
        mod_init(&e1, &q);
        e1.wheel = 127;
        mod_run(&e1, &q, 2);
        for (k = 0; k < 4u; k++) {
            int32_t want = k == c ? 30000 + 2 * ((8192 * 127 * 258) >> 15) : 30000;
            CHECK(abs((int32_t)e1.patch.d_gain[k] - want) <= 2, "GAIN %u by slot %u: band %u at %u, not %d", c + 1u,
                  c + 1u, k + 1u, e1.patch.d_gain[k], want);
        }
    }
    printf("gain: D GAIN1..3 and D HIGH (GAIN 4) each move their own band's GAIN, the others' kept\n");
    {   /* the sweep: the wheel 0 -> 127 over 2 s (SPLIT1 150 Hz -> 2.4 kHz, through 800 Hz), a 300 Hz note */
        static int32_t o[2u * SD_SUB];
        double big[2] = {0, 0}, prof[16] = {0};
        int32_t prev = 0;
        uint32_t ticks = 2u * SD_FS / SD_SUB;
        for (k = 0; k < 2u; k++) {
            SdPatch q = p;
            q.mod[0] = q.mod[1] = (SdModSlot){SD_MS_WHEEL, SD_MD_DSPLIT1, 32767};
            mod_init(&e1, &q);
            e1.wheel = k ? 0 : 77;              /* (still: at the crossing; swept: from 0) */
            sd_engine_note(&e1, 62, 100);
            mod_run(&e1, &q, 400);
            for (t = 0; t < ticks; t++) {
                if (k) e1.wheel = (uint8_t)(t * 128u / ticks);
                memset(o, 0, sizeof o);
                sd_engine_render(&e1, o, SD_SUB);
                for (i = 0; i < SD_SUB; i++) {
                    double st = fabs((double)o[2u * i] - prev);
                    if ((t || i) && st > big[k]) big[k] = st;
                    if (k && (t || i) && st > prof[e1.wheel / 8u]) prof[e1.wheel / 8u] = st;
                    prev = o[2u * i];
                }
            }
        }
        {   /* at the crossing (the wheel 64..95: 800 Hz at 77) against either side of it and held there */
            double at = prof[8] > prof[9] ? prof[8] : prof[9], at2 = prof[10] > prof[11] ? prof[10] : prof[11];
            double side = prof[6] > prof[7] ? prof[6] : prof[7], side2 = prof[12] > prof[13] ? prof[12] : prof[13];
            double ref = side > side2 ? side : side2;
            at = at > at2 ? at : at2;
            ref = ref > big[0] ? ref : big[0];
            printf("split: the lower crossover swept up through the middle one (150 Hz -> 2.4 kHz, every band driven, a "
                   "D4): the largest step at the crossing %.0f, either side %.0f, held there %.0f\n", at,
                   side > side2 ? side : side2, big[0]);
            CHECK(at < 1.25 * ref, "a step as one crossover goes through another: %.0f (%.0f about it)", at, ref);
        }
    }
}

static void test_mod(void)
{
    SdPatch p = T_GLASS;
    uint32_t t, k, lo, hi, cyc, last, wraps;
    /* LFO1 (sine, ~1 Hz free) -> XM at +25 %: XM swings +-25 % of the range around the patch's (100 %: +-all) */
    p.xm = 32768;
    p.lfo_rate[0] = 34000;                      /* 0.02 x 2000^(34000/65536): ~1 Hz */
    p.mod[0] = (SdModSlot){SD_MS_LFO1, SD_MD_XM, 8192};
    mod_init(&e1, &p);
    sd_engine_note(&e1, 60, 100);
    lo = 65535; hi = 0;
    for (t = 0; t < 3000u; t++) {
        mod_run(&e1, &p, 1);
        if (e1.patch.xm < lo) lo = e1.patch.xm;
        if (e1.patch.xm > hi) hi = e1.patch.xm;
    }
    printf("mod: LFO1 -> XM +25 %%: XM %u .. %u around 32768\n", lo, hi);
    CHECK(lo < 32768u - 15000u && lo > 32768u - 17500u && hi > 32768u + 15000u && hi < 32768u + 17500u,
          "LFO1 -> XM swings %u .. %u", lo, hi);
    CHECK(e1.base.xm == 32768u, "the matrix wrote the base: %u", e1.base.xm);
    {   /* OFFSET (2026-11-19): +100 % from the set value up only, its top as before; -100 % down only; 50 % a third
           below, all above */
        static const int8_t OFF[3] = {100, -100, 50};
        uint32_t i;
        for (i = 0; i < 3u; i++) {
            uint32_t l2 = 65535, h2 = 0;
            p.mod_off[0] = OFF[i];
            mod_init(&e1, &p);
            sd_engine_note(&e1, 60, 100);
            for (t = 0; t < 3000u; t++) {
                mod_run(&e1, &p, 1);
                if (e1.patch.xm < l2) l2 = e1.patch.xm;
                if (e1.patch.xm > h2) h2 = e1.patch.xm;
            }
            printf("mod: LFO1 -> XM +25 %%, OFFSET %+d %%: XM %u .. %u\n", OFF[i], l2, h2);
            if (OFF[i] == 100) CHECK(l2 >= 32768u - 200u && h2 > 32768u + 15000u && h2 < 32768u + 17500u, "OFFSET +100: %u .. %u", l2, h2);
            if (OFF[i] == -100) CHECK(h2 <= 32768u + 200u && l2 < 32768u - 15000u && l2 > 32768u - 17500u, "OFFSET -100: %u .. %u", l2, h2);
            if (OFF[i] == 50) CHECK(l2 < 32768u - 4000u && l2 > 32768u - 7000u && h2 > 32768u + 15000u, "OFFSET +50: %u .. %u", l2, h2);
        }
        p.mod_off[0] = 0;
    }
    {   /* the looper's SPEED: LFO1 at +3 % free (+-0.36 semitones: the wobble, a slot sending all the
           while); RADAR at +50 % in whole semitones (+-6), on the master key's notes from its root (A minor) */
        int32_t mlo = 1 << 30, mhi = -(1 << 30), qn = 0, qbad = 0, qlo = 1 << 30, qhi = -(1 << 30), kbad = 0, kr;
        uint32_t mon = 1, kn = 0, kseen = 0;
        p = T_GLASS;
        p.lfo_rate[0] = 34000;
        p.mod[0] = (SdModSlot){SD_MS_LFO1, SD_MD_LSPEED, 983};
        p.mod[1] = (SdModSlot){SD_MS_TUR, SD_MD_LSPEED, 16384};
        p.tur_set = 0x80u | 50u; p.tur_ld = 8u;
        mod_init(&e1, &p);
        e1.bpm = 120; sd_seq_retime(&e1);
        e1.t[0].seq_on = 1;
        e1.t[e1.lead & 1u].pat.scale = SD_SC_MINOR;
        e1.t[e1.lead & 1u].pat.step[0].note = 57;   /* (A: the key's root) */
        e1.t[e1.lead & 1u].pat.root = 0;
        sd_engine_note(&e1, 60, 100);
        for (t = 0; t < 6000u; t++) {
            mod_run(&e1, &p, 1);
            kr = ((e1.lp_mtq >> 8) % 12 + 12) % 12;   /* (from the root: A minor's 0 2 3 5 7 8 10) */
            kbad += !(0x5ADu >> kr & 1u);
            if (e1.lp_mtq) kseen |= 1u << kr, kn++;
            if (e1.lp_mfree < mlo) mlo = e1.lp_mfree;
            if (e1.lp_mfree > mhi) mhi = e1.lp_mfree;
            mon &= e1.lp_mon;
            qbad |= e1.lp_mtq & 255;
            if (e1.lp_mtq < qlo) qlo = e1.lp_mtq;
            if (e1.lp_mtq > qhi) qhi = e1.lp_mtq;
            qn += e1.lp_mtq != 0;
        }
        printf("mod: LFO1 -> L SPEED +3 %%: %.2f .. %.2f semitones, free; RADAR -> L SPEED +50 %%: %d .. %d, whole "
               "semitones%s, A minor's notes from its root (%u places of 7 met)\n", mlo / 256.0, mhi / 256.0, qlo / 256,
               qhi / 256, qbad ? " NOT" : "", (unsigned)__builtin_popcount(kseen));
        CHECK(mlo < -80 && mlo > -100 && mhi > 80 && mhi < 100 && mon, "LFO1 -> L SPEED: %d .. %d (x 256)", mlo, mhi);
        CHECK(!qbad && qn > 0 && qlo >= -7 * 256 && qhi <= 7 * 256, "RADAR -> L SPEED: %d .. %d, not whole semitones", qlo, qhi);
        CHECK(!kbad && kn > 0 && __builtin_popcount(kseen) >= 3, "RADAR -> L SPEED: %d steps off A minor (%u places met)",
              kbad, (unsigned)__builtin_popcount(kseen));
    }
    /* SYNC: 4 sixteenths (a beat) at 120 BPM is 0.5 s: 689 ticks a cycle */
    p = T_GLASS;
    p.lfo_mode[0] = SD_LM_SYNC;
    p.lfo_rate[0] = (uint16_t)(3u * 65536u / SD_LFO_DIVS + 100u);   /* the 4th division: 4 sixteenths */
    p.lfo_shape[0] = SD_LS_RAMP;
    p.mod[0] = (SdModSlot){SD_MS_LFO1, SD_MD_XM, 100};
    mod_init(&e1, &p);
    e1.bpm = 120;
    wraps = 0; cyc = 0; last = 0;
    for (t = 0; t < 4000u; t++) {
        uint32_t ph0 = e1.lfo_ph[0];
        mod_run(&e1, &p, 1);
        if (e1.lfo_ph[0] < ph0) { if (wraps) cyc = t - last; last = t; wraps++; }
    }
    printf("mod: LFO SYNC a beat at 120 BPM: a cycle every %u ticks (689 expected)\n", cyc);
    CHECK(cyc >= 687u && cyc <= 691u, "SYNC's cycle is %u ticks", cyc);
    /* KEY: a note restarts the LFO */
    p.lfo_mode[0] = SD_LM_KEY;
    p.lfo_rate[0] = 20000;
    mod_init(&e1, &p);
    mod_run(&e1, &p, 333);
    sd_engine_note(&e1, 60, 100);
    mod_run(&e1, &p, 1);
    CHECK(e1.lfo_ph[0] == 0u, "KEY: the phase after a note is %u", e1.lfo_ph[0]);
    /* ONE: a SAW once a note: from the top down to the bottom over its cycle, held there, again at the next note */
    p = T_GLASS;
    p.lfo_shape[0] = SD_LS_SAW; p.lfo_mode[0] = SD_LM_ONE; p.lfo_rate[0] = 34000;   /* ~1 Hz: a second down */
    p.mod[0] = (SdModSlot){SD_MS_LFO1, SD_MD_XM, 8192};
    mod_init(&e1, &p);
    sd_engine_note(&e1, 60, 100);
    mod_run(&e1, &p, 2);
    CHECK(e1.lfo_out[0] > 32000, "ONE starts at %d, not the top", e1.lfo_out[0]);
    mod_run(&e1, &p, 3000);                     /* 2.2 s: past its cycle */
    CHECK(e1.lfo_out[0] >= 0 && e1.lfo_out[0] < 200, "ONE ends at %d, not 0 (the patch's own value)", e1.lfo_out[0]);
    mod_run(&e1, &p, 500);
    CHECK(e1.lfo_out[0] >= 0 && e1.lfo_out[0] < 200, "ONE did not hold: %d", e1.lfo_out[0]);
    sd_engine_note(&e1, 62, 100);
    mod_run(&e1, &p, 2);
    CHECK(e1.lfo_out[0] > 32000, "ONE did not restart at the note: %d", e1.lfo_out[0]);
    /* the engines as sources: STEP walks the pattern; D LOW follows the low band; ECHO follows SPACE */
    {
        SdPattern q;
        int32_t st0 = 0, st1 = 0, dl = 0, ec = 0;
        uint32_t t;
        p = SD_PATCH[SD_P_DISTROY];                        /* DISTROY: DISTROY and SPACE on */
        sd_pattern_default(&q);
        mod_init(&e1, &p);
        sd_engine_pattern(&e1, &q);
        e1.seq_run = 1;
        for (t = 0; t < 1400u; t++) {           /* ~1 s at 120 BPM: steps 0 .. 7 */
            int32_t s0;
            mod_run(&e1, &p, 1);
            s0 = e1.t[0].seq_shown;
            if (t == 20u) st0 = s0;
            if (t == 1300u) st1 = s0;
            if (e1.d.on && e1.d.ef[0] + 48 * 256 > dl) dl = e1.d.ef[0] + 48 * 256;
            if (e1.echo_env > ec) ec = e1.echo_env;
        }
        CHECK(st1 > st0, "the steps did not move (%d -> %d)", st0, st1);
        CHECK(dl > 12 * 256, "D LOW never rose: %d dB over -48", dl / 256);
        CHECK(ec > 300, "ECHO never rose: %d", ec);
    }
    /* PITCH: the wheel at full, +50 %: +12 semitones, an octave */
    p = T_GLASS;
    p.mod[0] = (SdModSlot){SD_MS_WHEEL, SD_MD_PITCH, 16384};
    mod_init(&e1, &p);
    e1.wheel = 127;
    mod_run(&e1, &p, 2);
    printf("mod: wheel -> PITCH +50 %%: x %.4f (2 expected)\n", e1.pmul / 65536.0);
    CHECK(abs((int)e1.pmul - 131072) < 400, "PITCH at +12: x %.4f", e1.pmul / 65536.0);
    p.mod[0].amt = -16384;
    mod_init(&e1, &p);
    e1.wheel = 127;
    mod_run(&e1, &p, 2);
    CHECK(abs((int)e1.pmul - 32768) < 200, "PITCH at -12: x %.4f", e1.pmul / 65536.0);
    /* the restore knows every field the modulation writes: everything at full, then put back, is the base again */
    {
        uint32_t d;
        p = SD_PATCH[SD_P_DISTROY];
        for (d = 1; d < SD_MDSTS && d - 1u < SD_MODS * 3u; d++)
            p.mod[(d - 1u) % SD_MODS] = (SdModSlot){(uint8_t)(1u + d % (SD_MSRCS - 1u)), (uint8_t)d, 32767};
        for (k = 0; k < 4u; k++) p.mac[k] = 65535;
        p.mac_air = p.mac_drown = 255;
        mod_init(&e1, &p);
        e1.filt = 65535u;
        sd_engine_note(&e1, 60, 127);
        e1.wheel = e1.after = 127;
        for (d = 1; d < SD_MDSTS; d++) {        /* each destination in turn in slot 1, so all get written */
            e1.base.mod[0] = (SdModSlot){SD_MS_WHEEL, (uint8_t)d, 32767};
            e1.patch.mod[0] = e1.base.mod[0];
            mod_run(&e1, &p, 1);
        }
        sd_mod_restore(&e1);
        CHECK(!memcmp(&e1.patch, &e1.base, sizeof e1.patch), "every macro and DARK at full: the restore misses a field");
    }
    {   /* DARK (HOME's MORE): every cutoff down together; at 0 the FILTER open and
           not run */
        uint32_t m;
        for (m = 0; m < 2u; m++) {
            p = SD_PATCH[SD_P_DISTROY];
            p.f_type = SD_FT_LP12; p.f_cut = SD_FCUT_OPEN;
            mod_init(&e1, &p);
            e1.filt = m ? 65535u : 0u;
            sd_engine_note(&e1, 60, 100);
            mod_run(&e1, &p, 4);
            if (!m) CHECK(e1.patch.f_cut == SD_FCUT_OPEN && !e1.f_live, "CUTOFF at 0: the filter at %u, run %u", e1.patch.f_cut, e1.f_live);
            else CHECK(e1.patch.f_cut + 39000u < SD_FCUT_OPEN && e1.f_live && e1.patch.d_tame > e1.base.d_tame &&
                       e1.patch.s_rtone < e1.base.s_rtone && e1.patch.s_dtone < e1.base.s_dtone,
                       "CUTOFF at full: FILTER %u, TAME %u (%u), TONEs %u %u", e1.patch.f_cut, e1.patch.d_tame,
                       e1.base.d_tame, e1.patch.s_rtone, e1.patch.s_dtone);
        }
        printf("mod: DARK at full: the FILTER 12 kHz -> MIDI %u, TAME in, both TONEs down; at 0 open, not run\n",
               16u + (uint32_t)e1.patch.f_cut * 114u / 65536u);
    }
    /* every destination by every LFO shape at +-100 %, and every macro of every kind at full, on every patch: in
       range (the sanitizers watch), and never past 4 x full scale */
    {
        static int32_t o[2u * 2048u];
        uint32_t d, pi, worst = 0;
        for (pi = 0; pi < SD_PATCHES; pi++)
            for (d = 1; d < SD_MDSTS + 2u; d++) {
                int32_t pk = 0;
                uint32_t i;
                p = SD_PATCH[pi];
                if (d < SD_MDSTS) {
                    p.mod[0] = (SdModSlot){SD_MS_LFO1, (uint8_t)d, 32767};
                    p.mod[1] = (SdModSlot){SD_MS_LFO2, (uint8_t)d, -32767};
                    p.mod[2] = (SdModSlot){SD_MS_RAND, (uint8_t)d, 32767};
                    p.lfo_shape[0] = (uint8_t)(d % SD_LSHAPES);
                    p.lfo_shape[1] = SD_LS_SH;
                    p.lfo_rate[0] = 60000; p.lfo_rate[1] = 50000;
                } else {
                    for (k = 0; k < 4u; k++) p.mac[k] = 65535;
                    p.mac_air = p.mac_drown = 255;
                }
                mod_init(&e1, &p);
                if (d == SD_MDSTS + 1u) e1.filt = 65535u;
                sd_engine_note(&e1, 48, 127);
                for (t = 0; t < 20u; t++) {
                    memset(o, 0, sizeof o);
                    sd_engine_render(&e1, o, 2048u);
                    if (t == 10u) sd_engine_note(&e1, 72, 127);
                    for (i = 0; i < 2u * 2048u; i++) { int32_t v = abs(o[i]); if (v > pk) pk = v; }
                }
                if ((uint32_t)pk > worst) worst = (uint32_t)pk;
                CHECK(pk <= 4 * 32768, "%s, destination %u: the output reaches %d", SD_PATCH_NAME[pi], d, pk);
            }
        printf("mod: every destination at +-100 %% and every macro at full, all patches: peak %.2f x full scale\n",
               worst / 32768.0);
    }
}

/* The sequencer (sd_seq.h): the traversal through segments, a step's types, DIV and SWING, MUTATE only when on, at
 * the loop's one; the segment editing */
static uint32_t seq_trace(SdEngine *e, const SdPattern *p, uint32_t steps, uint8_t *out, uint32_t *starts)
{   /* the steps as they start, and the frame each starts at */
    static int32_t o[2u * SD_SUB];
    uint32_t n = 0, last = 0xFFFFFFFFu, f = 0;
    sd_engine_init(e);
    sd_engine_patch(e, &T_GLASS);
    sd_engine_pattern(e, p);
    e->bpm = 120;
    e->seq_run = 1;
    while (n < steps && f < 60u * SD_FS) {
        memset(o, 0, sizeof o);
        sd_engine_render(e, o, SD_SUB);
        if (e->t[0].seq_on && e->t[0].seq_count != last) {
            last = e->t[0].seq_count;
            if (starts) starts[n] = f;
            out[n++] = e->t[0].seq_shown;
        }
        f += SD_SUB;
    }
    return n;
}
static int seq_is(const uint8_t *got, const char *want)   /* "0 1 2 ..." */
{
    uint32_t i = 0;
    const char *c = want;
    while (*c) {
        uint32_t v = (uint32_t)strtoul(c, (char **)&c, 10);
        if (got[i++] != v) return 0;
        while (*c == ' ') c++;
    }
    return 1;
}
/* STEP's MORE: MOVE and LENGTH (sd_note_move, sd_note_resize) on a pattern written as letters: N a NOTE, S a SLIDE,
 * T a TIE, - a REST, x a SKIP; each NOTE's pitch its step, so a moved note is seen as itself */
static void np_set(SdPattern *p, const char *w)
{
    uint32_t k;
    sd_pattern_empty(p);
    p->len = (uint8_t)strlen(w);
    for (k = 0; w[k]; k++) {
        p->step[k].type = (uint8_t)(w[k] == 'N' ? SD_ST_NOTE : w[k] == 'S' ? SD_ST_SLIDE : w[k] == 'T' ? SD_ST_TIE :
                                    w[k] == 'x' ? SD_ST_SKIP : SD_ST_REST);
        p->step[k].note = (uint8_t)(40u + k);
    }
}
static int np_is(const SdPattern *p, const char *w)
{
    static const char L[SD_STYPES] = {'N', 'S', 'T', '-', 'x'};
    uint32_t k;
    if (p->len != strlen(w)) return 0;
    for (k = 0; w[k]; k++) if (L[p->step[k].type % SD_STYPES] != w[k]) return 0;
    return 1;
}
static void test_note_move(void)
{
    SdPattern p;
    /* a held note, found from any of its steps; a REST, a stray TIE: none */
    np_set(&p, "-NTT-T");
    CHECK(sd_note_at(&p, 1) == 1 && sd_note_at(&p, 3) == 1 && sd_note_len(&p, 1) == 3, "note at: its first step, 3 long");
    CHECK(sd_note_at(&p, 0) < 0 && sd_note_at(&p, 5) < 0, "note at: a rest, a tie after a rest: none");
    /* the case in point: C held 1-3, D one step late at 4 held to 5, E at 6. MOVE D earlier: the change a step sooner,
       C shorter, D ends where it did (legato into E) */
    np_set(&p, "NTTNTN");
    CHECK(sd_note_move(&p, 3, -1) == 2 && np_is(&p, "NTNTTN") && p.step[2].note == 43, "MOVE earlier, legato: %d", 0);
    /* and back: later again, its end kept, C held into the step it leaves */
    CHECK(sd_note_move(&p, 2, 1) == 3 && np_is(&p, "NTTNTN") && p.step[3].note == 43, "MOVE later, legato: back");
    /* detached: the whole note, its length kept, a rest where it was */
    np_set(&p, "N--NT--");
    CHECK(sd_note_move(&p, 3, 1) == 4 && np_is(&p, "N---NT-") && p.step[4].note == 43, "MOVE later, detached");
    CHECK(sd_note_move(&p, 4, -1) == 3 && sd_note_move(&p, 3, -1) == 2 && np_is(&p, "N-NT---"), "MOVE earlier, detached");
    /* never onto another note's first step, nor past the ends, nor a SKIP */
    CHECK(sd_note_move(&p, 2, -1) == 1 && np_is(&p, "NNT----"), "MOVE earlier into a rest, up to the note before");
    CHECK(sd_note_move(&p, 1, -1) == -1 && np_is(&p, "NNT----"), "MOVE: not onto another note");
    CHECK(sd_note_move(&p, 0, -1) == -1, "MOVE: not before step 1");
    np_set(&p, "N-NT");
    CHECK(sd_note_move(&p, 2, 1) == -1 && np_is(&p, "N-NT"), "MOVE: not past the end");
    np_set(&p, "NxN");
    CHECK(sd_note_move(&p, 0, 1) == -1, "MOVE: not into a SKIP");
    /* legato out and one step long: its start cannot pass the next note */
    np_set(&p, "-NN");
    CHECK(sd_note_move(&p, 1, 1) == -1 && np_is(&p, "-NN"), "MOVE: a one-step note legato into the next stays");
    /* a SLIDE moves as a NOTE does */
    np_set(&p, "N-S-");
    CHECK(sd_note_move(&p, 2, 1) == 3 && np_is(&p, "N--S"), "MOVE: a SLIDE");
    /* LENGTH: over rests, never into a note or past the end; at least one step */
    np_set(&p, "N--N");
    CHECK(sd_note_resize(&p, 0, 1) == 2 && sd_note_resize(&p, 0, 1) == 3 && np_is(&p, "NTTN"), "LENGTH longer");
    CHECK(sd_note_resize(&p, 0, 1) == 0 && np_is(&p, "NTTN"), "LENGTH: not into the next note");
    CHECK(sd_note_resize(&p, 0, -1) == 2 && sd_note_resize(&p, 0, -1) == 1 && sd_note_resize(&p, 0, -1) == 0 &&
          np_is(&p, "N--N"), "LENGTH shorter, one step at least");
    CHECK(sd_note_resize(&p, 3, 1) == 0, "LENGTH: not past the end");
}

static void test_seq(void)
{
    static SdPattern p;
    static uint8_t tr[256];
    static uint32_t at[256];
    uint32_t k, n;
    /* the default: 16 steps, four segments of four, forwards */
    sd_pattern_default(&p);
    n = seq_trace(&e1, &p, 20, tr, at);
    CHECK(n == 20u && seq_is(tr, "0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 0 1 2 3"), "default order");
    CHECK(at[1] - at[0] == 5512u || at[1] - at[0] == 5536u, "a 16th at 120 BPM is %u frames", at[1] - at[0]);
    /* orders and repeats: A x2, B reversed, C ping-pong, D skipped; the loop keeps to the LENGTH, 16 steps, then
       step 1 again (2026-11-17: the repeats and the ping-pong made it 18, and B and ORBIT drifted off its one) */
    p.seg_rep[0] = 2; p.seg_order[1] = SD_SO_REV; p.seg_order[2] = SD_SO_PP; p.seg_skip = 1u << 3;
    n = seq_trace(&e1, &p, 22, tr, 0);
    CHECK(seq_is(tr, "0 1 2 3 0 1 2 3 7 6 5 4 8 9 10 11 0 1 2 3 0 1"), "segments: got %u %u %u %u %u %u %u %u %u %u %u %u",
          tr[0], tr[1], tr[2], tr[3], tr[8], tr[9], tr[10], tr[11], tr[12], tr[13], tr[16], tr[18]);
    sd_pattern_default(&p);                     /* A x4 fills the LENGTH: A again, B to D not reached */
    p.seg_rep[0] = 4;
    n = seq_trace(&e1, &p, 20, tr, 0);
    CHECK(seq_is(tr, "0 1 2 3 0 1 2 3 0 1 2 3 0 1 2 3 0 1 2 3"), "A x4 in 16: got %u %u %u %u .. %u %u %u %u",
          tr[0], tr[1], tr[2], tr[3], tr[16], tr[17], tr[18], tr[19]);
    /* RND: each pass a shuffle of its steps */
    sd_pattern_default(&p);
    p.seg_count = 1; p.seg_order[0] = SD_SO_RND;
    n = seq_trace(&e1, &p, 48, tr, 0);
    {
        uint32_t pass, seen, same = 1;
        for (pass = 0; pass < 3u; pass++) {
            seen = 0;
            for (k = 0; k < 16u; k++) seen |= 1u << tr[pass * 16u + k];
            CHECK(seen == 0xFFFFu, "RND pass %u misses steps (%04x)", pass, seen);
        }
        for (k = 0; k < 16u; k++) same &= tr[k] == tr[16u + k];
        CHECK(!same, "RND plays the same order twice");
    }
    /* SKIP steps are out; a pattern of skips is silent, not stuck */
    sd_pattern_default(&p);
    p.step[1].type = SD_ST_SKIP; p.step[5].type = SD_ST_SKIP;
    n = seq_trace(&e1, &p, 8, tr, 0);
    CHECK(seq_is(tr, "0 2 3 4 6 7 8 9"), "SKIP: %u %u %u %u %u", tr[0], tr[1], tr[2], tr[3], tr[4]);
    for (k = 0; k < SD_PSTEPS; k++) p.step[k].type = SD_ST_SKIP;
    n = seq_trace(&e1, &p, 4, tr, 0);
    CHECK(n == 0u && sd_engine_silent(&e1), "all skipped: %u steps, silent %d", n, sd_engine_silent(&e1));
    /* DIV 1/8: twice a 16th; SWING 66: the pair splits 66 / 34 */
    sd_pattern_default(&p);
    p.div = 4;
    seq_trace(&e1, &p, 3, tr, at);
    CHECK(at[1] - at[0] >= 11008u && at[1] - at[0] <= 11072u, "DIV 1/8: %u frames", at[1] - at[0]);
    p.div = 2; p.swing = 66;
    seq_trace(&e1, &p, 3, tr, at);
    CHECK(at[1] - at[0] > at[2] - at[1] + 3000u, "SWING: %u then %u frames", at[1] - at[0], at[2] - at[1]);
    /* TIE holds the note through (no release); SLIDE glides (no new attack) */
    sd_pattern_default(&p);
    for (k = 0; k < 16u; k++) { p.step[k].type = SD_ST_TIE; p.step[k].gate = 50; }
    p.step[0].type = SD_ST_NOTE; p.step[0].note = 45;
    seq_trace(&e1, &p, 6, tr, 0);
    CHECK(e1.voice[0].gate && e1.voice[0].note == 45, "TIE: the note is not held (gate %u)", e1.voice[0].gate);
    /* GATE 100 % (no more past 100; at 100 right up to the next step): the whole step, off as a
       REST after it starts, as 50 is; an older save's 200 reads as 100 */
    {
        static int32_t o[2u * 2048u];
        uint32_t g;
        for (g = 50u; g <= 200u; g += 50u) {
            if (g == 150u) continue;
            sd_pattern_default(&p);
            for (k = 0; k < 16u; k++) p.step[k].type = SD_ST_REST;
            p.step[0].type = SD_ST_NOTE; p.step[0].note = 45; p.step[0].gate = (uint8_t)g; p.step[0].ratchet = 1;
            p.step[3].type = SD_ST_NOTE; p.step[3].note = 52; p.step[3].gate = 50; p.step[3].ratchet = 1;
            seq_trace(&e1, &p, 2, tr, 0);       /* (step 2, the REST, just started) */
            run(&e1, o, 1024, 32);              /* ~19 % into it */
            CHECK(!e1.voice[0].gate, "GATE %u %%: at a fifth of the REST after it the gate is %u", g, e1.voice[0].gate);
        }
    }
    sd_pattern_default(&p);
    for (k = 0; k < 16u; k++) { p.step[k].type = SD_ST_SLIDE; p.step[k].note = (uint8_t)(45 + (k & 1u) * 12u); }
    p.step[0].type = SD_ST_NOTE;
    seq_trace(&e1, &p, 2, tr, 0);
    {
        uint32_t ages = e1.ages;
        static int32_t o[2u * 2048u];
        run(&e1, o, 2048, 32);
        CHECK(e1.ages == ages && e1.voice[0].gate, "SLIDE retriggers (ages %u -> %u)", ages, e1.ages);
        CHECK(abs((int)(e1.voice[0].inc - e1.voice[0].inc_tgt)) < (int)(e1.voice[0].inc_tgt / 1000u),
              "SLIDE has not arrived after 46 ms");
    }
    /* the segment editing: a cut, a join, EVEN, a length, a new pattern length */
    sd_pattern_default(&p);
    {
        uint8_t b[SD_SEGS + 1u];
        CHECK(sd_seg_toggle(&p, 6) == 2 && sd_seg_bounds(&p, b) == 5u && b[2] == 6u, "cut at 7");
        CHECK(sd_seg_toggle(&p, 6) == 1 && sd_seg_bounds(&p, b) == 4u, "join at 7");
        CHECK(sd_seg_toggle(&p, 0) == -1, "step 1 cut");
        sd_seg_set_len(&p, 0, 6);
        sd_seg_bounds(&p, b);
        CHECK(b[1] == 6u && b[2] == 10u && b[3] == 14u, "A to 6: %u %u %u", b[1], b[2], b[3]);
        sd_seg_even(&p);
        sd_seg_bounds(&p, b);
        CHECK(b[1] == 4u && b[2] == 8u && b[3] == 12u, "EVEN: %u %u %u", b[1], b[2], b[3]);
        p.len = 8;
        sd_seg_rescale(&p, 16);
        sd_seg_bounds(&p, b);
        CHECK(b[1] == 2u && b[2] == 4u && b[3] == 6u && b[4] == 8u, "16 -> 8: %u %u %u", b[1], b[2], b[3]);
    }
    /* RANDOMIZE keeps step 1 (the key) and the scale */
    sd_pattern_default(&p);
    {
        uint32_t r = 7, ok = 1;
        p.scale = SD_SC_PMIN;
        sd_pattern_randomize(&p, &r);
        for (k = 0; k < 16u; k++)
            ok &= (SD_SCALE_MASK[SD_SC_PMIN] >> ((p.step[k].note + 12u - 45u) % 12u)) & 1u;
        CHECK(p.step[0].note == 45u && ok, "RANDOMIZE left the scale or the key");
    }
    /* RATCHET: 3 hits in a 16th at 100 BPM (150 ms: 50 ms apart), each softer; at 240 BPM a 16th is 62 ms: one hit */
    {
        static int32_t o[2u * SD_SUB];
        uint32_t f, ons = 0, last_age, bpm, t;
        uint8_t vels[8];
        for (t = 0; t < 2u; t++) {
            bpm = t ? 240u : 100u;
            sd_pattern_default(&p);
            for (k = 0; k < 16u; k++) { p.step[k].type = SD_ST_REST; }
            p.step[0].type = SD_ST_NOTE; p.step[0].ratchet = 3; p.step[0].gate = 40; p.step[0].vel = 120;
            sd_engine_init(&e1);
            sd_engine_patch(&e1, &T_GLASS);
            sd_engine_pattern(&e1, &p);
            e1.bpm = (uint16_t)bpm;
            e1.seq_run = 1;
            ons = 0; last_age = 0;
            for (f = 0; f < SD_FS * 60u / bpm / 4u; f += SD_SUB) {   /* one 16th */
                memset(o, 0, sizeof o);
                sd_engine_render(&e1, o, SD_SUB);
                if (e1.ages != last_age) { last_age = e1.ages; if (ons < 8u) vels[ons] = e1.voice[0].vel; ons++; }
            }
            if (!t) {
                CHECK(ons == 3u && vels[1] < vels[0] && vels[2] < vels[1] && vels[2] >= 60u,
                      "RATCHET 3 at 100 BPM: %u hits, velocities %u %u %u", ons, vels[0], vels[1], vels[2]);
            } else {
                CHECK(ons == 1u, "RATCHET 3 at 240 BPM (62 ms a 16th): %u hits, not 1", ons);
            }
        }
    }
    /* PROB 50: about half the steps play; 100: all; 0: none */
    {
        uint32_t played = 0, i;
        static int32_t o[2u * SD_SUB];
        sd_pattern_default(&p);
        for (k = 0; k < 16u; k++) { p.step[k].type = SD_ST_NOTE; p.step[k].prob = 50; p.step[k].gate = 30; }
        sd_engine_init(&e1);
        sd_engine_patch(&e1, &T_GLASS);
        sd_engine_pattern(&e1, &p);
        e1.seq_run = 1;
        for (i = 0; i < 64u * 5512u / SD_SUB; i++) {   /* 64 steps at 120 BPM */
            uint32_t a0 = e1.ages;
            memset(o, 0, sizeof o);
            sd_engine_render(&e1, o, SD_SUB);
            played += e1.ages != a0;
        }
        CHECK(played > 20u && played < 44u, "PROB 50: %u of 64 steps played", played);
    }
    printf("seq: segments, orders, skips, DIV, SWING, TIE, SLIDE, RATCHET, PROB, the editing\n");
}

/* the filter, the chords, track B, the arpeggiator */
static uint32_t gates_on(const SdEngine *e, uint8_t *notes)   /* the voices with a gate, their notes (sorted) */
{
    uint32_t i, n = 0, k;
    for (i = 0; i < e->nvoices; i++)
        if (e->voice[i].gate) notes[n++] = e->voice[i].note;
    for (i = 1; i < n; i++)
        for (k = i; k > 0u && notes[k - 1u] > notes[k]; k--) { uint8_t x = notes[k]; notes[k] = notes[k - 1u]; notes[k - 1u] = x; }
    return n;
}
static void run_ms(SdEngine *e, uint32_t ms)
{
    static int32_t o[2u * SD_SUB];
    uint32_t f;
    for (f = 0; f < ms * 441u / 10u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(e, o, SD_SUB); }   /* (zeroed
                                                   each time, as the platform hands it: the limiter's line keeps it) */
}
/* HOLD (2026-11-25): C E G held over a TIE, then C E A: C and E go on unstruck (the same voices, their ages), G off,
 * A struck; held to the HOLD with no gap (its gate past the TIE's); a NOTE after it strikes anew. And a HOLD after a
 * REST strikes all its notes; PROB still reads through SD_PROB */
static uint32_t voice_age(const SdEngine *e, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < e->nvoices; i++) if (e->voice[i].gate && e->voice[i].note == note) return e->voice[i].age + 1u;
    return 0;
}
/* POLY's level by how many sound (2026-11-26): three notes alike at 1/sqrt 3 each (equal power, a chord as loud as a
 * note), two at 1/sqrt 2; one alone 1. Until then the loudest's (65536^2) wrapped to 0 in uint32: a chord of notes
 * alike counted none and played at full each, +5 dB for three */
static void test_poly_level(void)
{
    SdEngine e1;
    uint32_t k;
    static const uint8_t PL_N[3] = {57, 60, 64};
    for (k = 1; k <= 3u; k++) {
        uint32_t i, want = k == 1u ? 32768u : k == 2u ? 23170u : 18919u;
        sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
        e1.mode = SD_MODE_POLY; run_ms(&e1, 5);
        for (i = 0; i < k; i++) sd_engine_note(&e1, PL_N[i], 110);
        run_ms(&e1, 300);
        CHECK((uint32_t)e1.vg + 200u >= want && (uint32_t)e1.vg <= want + 200u, "POLY's level, %u notes alike: vg %d (%u)",
              k, e1.vg, want);
    }
}
static void test_seq_hold(void)
{
    SdEngine e1;
    SdPattern q;
    uint8_t nt[8];
    uint32_t n, i, aC, aE, aG;
    sd_pattern_default(&q);
    for (i = 0; i < q.len; i++) { q.step[i].type = SD_ST_REST; q.step[i].gate = 100; }
    q.step[0].type = SD_ST_NOTE; q.step[0].note = 48; q.step[0].chord[0] = 4; q.step[0].chord[1] = 7;
    q.step[1].type = SD_ST_TIE;
    q.step[2].type = SD_ST_NOTE; q.step[2].note = 48; q.step[2].chord[0] = 4; q.step[2].chord[1] = 9;
    q.step[2].prob = 100u | SD_HOLD; q.step[2].vel = 100;
    q.step[3].type = SD_ST_TIE;
    q.step[4].type = SD_ST_NOTE; q.step[4].note = 50; q.step[4].gate = 50;
    q.step[6].type = SD_ST_NOTE; q.step[6].note = 55; q.step[6].prob = 100u | SD_HOLD; q.step[6].gate = 50;
    CHECK(SD_IS_HOLD(&q.step[2]) && SD_PROB(&q.step[2]) == 100u && !SD_IS_HOLD(&q.step[0]), "HOLD's bit and PROB");
    sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
    e1.mode = SD_MODE_POLY; run_ms(&e1, 5);
    sd_engine_pattern(&e1, &q); e1.bpm = 120; e1.seq_run = 1;
    run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 3u && nt[0] == 48u && nt[1] == 52u && nt[2] == 55u, "HOLD: the chord C E G (%u notes)", n);
    aC = voice_age(&e1, 48); aE = voice_age(&e1, 52); aG = voice_age(&e1, 55);
    run_ms(&e1, 222);                           /* the TIE's end, just before the HOLD (a 16th at 120: 125 ms) */
    n = gates_on(&e1, nt);
    CHECK(n == 3u && e1.t[0].seq_shown == 1u, "HOLD: held to it, no gap (%u notes at step %u)", n, e1.t[0].seq_shown);
    run_ms(&e1, 25);
    n = gates_on(&e1, nt);
    CHECK(e1.t[0].seq_shown == 2u && n == 3u && nt[0] == 48u && nt[1] == 52u && nt[2] == 57u,
          "HOLD: C E A at step 3 (%u notes: %u %u %u, step %u)", n, nt[0], nt[1], nt[2], e1.t[0].seq_shown);
    CHECK(voice_age(&e1, 48) == aC && voice_age(&e1, 52) == aE && aG && voice_age(&e1, 57) &&
          voice_age(&e1, 57) != aG, "HOLD: C and E struck again, or A not struck");
    run_ms(&e1, 250);                           /* step 5: a NOTE, D alone, struck */
    n = gates_on(&e1, nt);
    CHECK(e1.t[0].seq_shown == 4u && n == 1u && nt[0] == 50u, "after a HOLD a NOTE: %u notes at step %u", n,
          e1.t[0].seq_shown);
    run_ms(&e1, 250);                           /* step 7: a HOLD after a REST: struck as a NOTE */
    n = gates_on(&e1, nt);
    CHECK(e1.t[0].seq_shown == 6u && n == 1u && nt[0] == 55u, "a HOLD after a REST: %u notes at step %u", n,
          e1.t[0].seq_shown);
}

/* Headroom (never clipping anywhere, even with everything on): every factory patch, as made
 * and with everything on at full (all the FX, the Reactor's DRIVE, DISTROY +36 dB with feedback and BIAS, SPACE and
 * TIME at their tops, SHIMMER, FREEZE with PITCH, the filter at 90 % RES, the macros, all eight MOD slots, the wheel),
 * MONO and POLY, loud chords low and high, a fast line. Each ceiling is soft by construction (sd_soft: never flat);
 * here: as made none is pushed deep (4 S past its knee) and the output never reaches its shoulder; with everything on
 * the output never reaches the shoulder's flat; no DC left before the FX or at the output */
static SdRoomMem hr_frm;
static void hr_all_on(SdPatch *p)
{
    static const SdModSlot W[SD_MODS] = {
        {SD_MS_LFO1, SD_MD_RFREQ, 32767}, {SD_MS_LFO2, SD_MD_DSPLIT, 32767}, {SD_MS_LFO1, SD_MD_FCUT, 32767},
        {SD_MS_LFO2, SD_MD_FRES, 32767}, {SD_MS_ENV1, SD_MD_SSIZE, 32767}, {SD_MS_LFO1, SD_MD_STIME, 32767},
        {SD_MS_TUR, SD_MD_RPOS, 32767}, {SD_MS_ENV2, SD_MD_XM, 32767}};
    uint32_t k, j;
    p->fx_off = 0;
    p->r_mix = 65535; p->r_drive = 65535; p->r_res = 60000;
    for (k = 0; k < 6u; k++)
        for (j = 0; j < 4u; j++)
            if (!p->stage[k].level[j]) { p->stage[k].level[j] = 50000; p->stage[k].pitch[j] = (uint16_t)((48u + 7u * j + 5u * k) * 256u); }
    p->d_mix = 65535;
    for (k = 0; k < 4u; k++) {
        if (!p->d_type[k]) p->d_type[k] = (uint8_t)(1u + k % 4u);
        p->d_gain[k] = 65535; p->d_level[k] = 49152; p->d_bias[k] = 12000;
    }
    p->d_fb = 65535; p->d_tame = 0;
    p->s_rlevel = 65535; p->s_size = 65535; p->s_decay = 65535; p->s_dlevel = 65535; p->s_fb = 65535;
    p->s_mode = (uint8_t)((p->s_mode & 3u) | (63u << 2));
    p->f_type = SD_FT_LP24; p->f_res = 58982; p->f_env = 32767;
    for (k = 0; k < 4u; k++) p->mac[k] = 65535;
    for (k = 0; k < SD_MODS; k++) p->mod[k] = W[k];
    p->lfo_rate[0] = 52000; p->lfo_rate[1] = 44000; p->lfo_mode[0] = p->lfo_mode[1] = 0;
    p->tur_set = 0x80u | 50u; p->tur_ld = 8u; p->tur_dst = SD_MD_PITCH; p->tur_amt = 40;
}
static double hr_dc, hr_n;
static void hr_run(SdEngine *e, uint32_t ms)
{
    static int32_t o[2u * SD_SUB];
    uint32_t f, i;
    for (f = 0; f < ms * 441u / 10u; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(e, o, SD_SUB);
        for (i = 0; i < 2u * SD_SUB; i++) hr_dc += o[i];
        hr_n += 2u * SD_SUB;
    }
}
static void test_headroom(void)
{
    static const char *const NM[SD_CK_N] = {"voice filter", "REACTOR in", "REACTOR AP1", "DISTROY sum", "SPACE return",
        "plate store", "TIME / looper", "output shoulder", "REACTOR KP", "banks' sum", "TIME LO CUT"};
    static const uint8_t LO[4] = {36, 43, 48, 55}, HI[4] = {72, 79, 84, 91};
    uint32_t hard, pt, m, k, i, deep_as_made = 0, flat_all = 0, shoulder_as_made = 0;
    int64_t pk[2][SD_CK_N];
    double odc[2] = {0, 0}, bdc[2] = {0, 0};
    memset(pk, 0, sizeof pk);
    for (hard = 0; hard < 2u; hard++)
        for (pt = 0; pt < SD_PATCHES; pt++)
            for (m = 0; m < 3u; m += 2u) {
                SdPatch p = SD_PATCH[pt];
                if (hard) hr_all_on(&p);
                memset(sd_ck_pk, 0, sizeof sd_ck_pk); memset(sd_ck_hit, 0, sizeof sd_ck_hit);
                memset(sd_ck_deep, 0, sizeof sd_ck_deep); sd_ck_dc = 0; sd_ck_dcn = 0; hr_dc = hr_n = 0;
                sd_engine_init(&e1); e1.sm = &tsm; e1.frm = &hr_frm;
                e1.mode = (uint8_t)m;
                sd_engine_patch(&e1, &p);
                if (hard) e1.wheel = 127;
                hr_run(&e1, 30);
                for (k = 0; k < 4u; k++) sd_engine_note(&e1, LO[k], 127);
                hr_run(&e1, 900);
                for (k = 0; k < 4u; k++) { sd_engine_note(&e1, LO[k], 0); sd_engine_note(&e1, HI[k], 127); }
                hr_run(&e1, 600);
                for (k = 0; k < 4u; k++) sd_engine_note(&e1, HI[k], 0);
                for (k = 0; k < 16u; k++) { sd_engine_note(&e1, 36u + (k * 7u) % 48u, 127); hr_run(&e1, 60); sd_engine_note(&e1, 36u + (k * 7u) % 48u, 0); }
                if (hard) { e1.sp_freeze = 1; e1.sp_pitch = 7; }
                for (k = 0; k < 4u; k++) sd_engine_note(&e1, LO[k] + 12u, 127);
                hr_run(&e1, 900);
                for (k = 0; k < 4u; k++) sd_engine_note(&e1, LO[k] + 12u, 0);
                hr_run(&e1, 900);
                for (i = 0; i < SD_CK_N; i++) if (sd_ck_pk[i] > pk[hard][i]) pk[hard][i] = sd_ck_pk[i];
                if (!hard) {
                    for (i = 0; i <= 6u; i++)
                        if (sd_ck_deep[i]) { deep_as_made++; CHECK(0, "headroom: %s, as made (%s), pushed deep %u times", NM[i], SD_PATCH_NAME[pt], sd_ck_deep[i]); }
                    if (sd_ck_hit[7]) { shoulder_as_made++; CHECK(0, "headroom: %s, as made, into the output's shoulder %u times", SD_PATCH_NAME[pt], sd_ck_hit[7]); }
                }
                if (sd_ck_deep[7]) { flat_all++; CHECK(0, "headroom: %s (%s), the output past its shoulder %u times", SD_PATCH_NAME[pt], hard ? "all on" : "as made", sd_ck_deep[7]); }
                if (sd_ck_dcn && fabs((double)sd_ck_dc / sd_ck_dcn) > fabs(bdc[hard])) bdc[hard] = (double)sd_ck_dc / sd_ck_dcn;
                if (hr_n && fabs(hr_dc / hr_n) > fabs(odc[hard])) odc[hard] = hr_dc / hr_n;
            }
    CHECK(fabs(bdc[0]) < 0.002 * 32768 && fabs(bdc[1]) < 0.002 * 32768, "headroom: DC into the FX %.4f / %.4f of full scale",
          bdc[0] / 32768, bdc[1] / 32768);
    CHECK(fabs(odc[0]) < 0.005 * 32768 && fabs(odc[1]) < 0.01 * 32768, "headroom: DC out %.4f / %.4f of full scale",
          odc[0] / 32768, odc[1] / 32768);
    printf("headroom: %u patches, MONO and POLY, as made and all on: nothing cut (every ceiling rounds); as made the deepest "
           "SPACE return %.2fx (of 3x before it rounds), DISTROY %.2fx, plate %.2fx; DC into the FX %.4f, out %.4f / %.4f\n",
           SD_PATCHES, pk[0][4] / 32768.0, pk[0][3] / 32768.0, pk[0][5] / 32768.0, bdc[0] / 32768, odc[0] / 32768, odc[1] / 32768);
    (void)deep_as_made; (void)flat_all; (void)shoulder_as_made;
}
static double band_db(const int32_t *x, uint32_t n, double f0, double f1)   /* left channel, a Hann DFT's bins */
{
    double s = 0;
    uint32_t k, i;
    for (k = (uint32_t)(f0 * n / SD_FS); k <= (uint32_t)(f1 * n / SD_FS); k++) {
        double re = 0, im = 0;
        for (i = 0; i < n; i++) {
            double h = 0.5 - 0.5 * cos(2 * M_PI * i / n), w = 2 * M_PI * k * i / n;
            re += h * x[2u * i] * cos(w);
            im -= h * x[2u * i] * sin(w);
        }
        s += re * re + im * im;
    }
    return 10 * log10(s + 1e-9);
}
static void test_filter_seq_arp(void)
{
    static int32_t o[2u * 4096u];
    SdPatch p = SD_PATCH_SINE;
    SdPattern q;
    uint8_t nt[8];
    double hi0, hi12, hi24, lo0, lo24, he;
    uint32_t n, i, ok;
    /* the filter: off is the voice as it was; LP12 and LP24 at ~400 Hz take a saw's 2-5 kHz down ~30 and ~60 dB, the
       lows kept; RES at full stays in range (the render's shoulder) */
    p.warp = 26000;
    for (i = 0; i < 4u; i++) {
        p.f_type = (uint8_t)(i == 3u ? SD_FT_LP24 : i);
        p.f_cut = 30000; p.f_res = i == 3u ? 65535u : 0u;
        p.e3_s = 127;
        sd_engine_init(&e1); sd_engine_patch(&e1, &p);
        run_ms(&e1, 2); sd_engine_note(&e1, 45, 110); run_ms(&e1, 300);
        memset(o, 0, sizeof o); sd_engine_render(&e1, o, 4096u);
        if (i == 0u) { hi0 = band_db(o, 4096u, 2000, 5000); lo0 = band_db(o, 4096u, 50, 500); }
        if (i == 1u) hi12 = band_db(o, 4096u, 2000, 5000);
        if (i == 2u) { hi24 = band_db(o, 4096u, 2000, 5000); lo24 = band_db(o, 4096u, 50, 500); }
        if (i == 3u) {
            int32_t pk = 0;
            for (n = 0; n < 2u * 4096u; n++) pk = o[n] > pk ? o[n] : -o[n] > pk ? -o[n] : pk;
            CHECK(pk <= 32767, "the filter at full RES: %d", pk);
        }
    }
    CHECK(hi0 - hi12 > 25 && hi0 - hi24 > 55 && fabs(lo0 - lo24) < 3, "the filter: 2-5 kHz -%.1f (LP12) -%.1f dB (LP24), "
          "the lows %+.1f dB", hi0 - hi12, hi0 - hi24, lo24 - lo0);
    /* ENV3 opens it: the same note brighter with depth +100 % and a decay */
    p.f_type = SD_FT_LP24; p.f_res = 0; p.f_cut = 10000; p.f_env = 32767; p.e3_a = 0; p.e3_d = 90; p.e3_s = 0;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p);
    run_ms(&e1, 2); sd_engine_note(&e1, 45, 110); run_ms(&e1, 20);
    memset(o, 0, sizeof o); sd_engine_render(&e1, o, 2048u);
    he = band_db(o, 2048u, 1000, 4000);
    run_ms(&e1, 1500);
    memset(o, 0, sizeof o); sd_engine_render(&e1, o, 2048u);
    he -= band_db(o, 2048u, 1000, 4000);
    CHECK(he > 20, "ENV3 did not open the filter (%.1f dB)", he);
    /* a chord in a step: POLY, the step's note and its three offsets sound together, and stop at the gate */
    sd_pattern_default(&q);
    for (i = 0; i < q.len; i++) { q.step[i].type = SD_ST_NOTE; q.step[i].note = 48; q.step[i].gate = 50; }
    q.step[0].chord[0] = 4; q.step[0].chord[1] = 7; q.step[0].chord[2] = 12;
    sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
    e1.mode = SD_MODE_POLY; run_ms(&e1, 5);
    sd_engine_pattern(&e1, &q); e1.bpm = 120; e1.seq_run = 1;
    run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 4u && nt[0] == 48u && nt[1] == 52u && nt[2] == 55u && nt[3] == 60u, "a chord step: %u notes (%u %u %u %u)",
          n, nt[0], nt[1], nt[2], nt[3]);
    run_ms(&e1, 80);                            /* past the gate (a 16th at 120: 125 ms, 50 %) */
    CHECK(gates_on(&e1, nt) == 0u, "the chord's notes held past the gate");
    /* track B: its own pattern and length, at once with A, on the same sound */
    {
        SdPattern qb;
        sd_pattern_default(&q); sd_pattern_default(&qb);
        for (i = 0; i < SD_PSTEPS; i++) {
            q.step[i].type = qb.step[i].type = SD_ST_NOTE;
            q.step[i].note = 72; qb.step[i].note = 36; q.step[i].gate = qb.step[i].gate = 90;
        }
        q.len = 16; qb.len = 3; qb.seg_count = 1;
        sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
        e1.mode = SD_MODE_DUO; run_ms(&e1, 5);
        sd_engine_pattern_to(&e1, 0, &q); sd_engine_pattern_to(&e1, 1, &qb);
        e1.seqb = 1; e1.bpm = 120; e1.seq_run = 1;
        run_ms(&e1, 30);
        n = gates_on(&e1, nt);
        CHECK(n == 2u && nt[0] == 36u && nt[1] == 72u, "A and B together: %u notes", n);
        run_ms(&e1, 125u * 3u);                 /* B's length 3: its step 0 again at step 3 */
        CHECK(e1.t[1].seq_shown == 0u && e1.t[0].seq_shown == 3u, "B's own length: A at %u, B at %u",
              e1.t[0].seq_shown, e1.t[1].seq_shown);
    }
    /* the arpeggiator: C E G held, UP over two octaves on 16ths: 48 52 55 60 64 67 48 ...; DOWN; HOLD keeps them */
    {
        static const uint8_t UP[8] = {48, 52, 55, 60, 64, 67, 48, 52};
        uint8_t got[8];
        sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
        e1.arp_on = 1; e1.arp_oct = 2; e1.arp_mode = SD_AM_UP; e1.bpm = 120;
        sd_engine_note(&e1, 55, 100); sd_engine_note(&e1, 48, 100); sd_engine_note(&e1, 52, 100);
        for (i = 0; i < 8u; i++) {
            run_ms(&e1, i ? 125 : 10);
            got[i] = e1.arp_cur;
        }
        for (ok = 1, i = 0; i < 8u; i++) ok &= got[i] == UP[i];
        CHECK(ok, "ARP UP: %u %u %u %u %u %u %u %u", got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
        e1.arp_mode = SD_AM_DOWN;
        run_ms(&e1, 125); i = e1.arp_cur;
        run_ms(&e1, 125);
        CHECK(e1.arp_cur + 12u == i || e1.arp_cur + 3u == i || e1.arp_cur + 4u == i || e1.arp_cur + 5u == i ||
              e1.arp_cur == 67u, "ARP DOWN does not fall: %u then %u", i, e1.arp_cur);
        sd_engine_note(&e1, 48, 0); sd_engine_note(&e1, 52, 0); sd_engine_note(&e1, 55, 0);
        run_ms(&e1, 300);
        CHECK(!e1.arp_n && gates_on(&e1, nt) == 0u, "ARP: the keys lifted, the run did not stop");
        e1.arp_hold = 1;
        sd_engine_note(&e1, 50, 100); sd_engine_note(&e1, 50, 0);
        run_ms(&e1, 300);
        CHECK(e1.arp_n == 1u && (e1.arp_cur == 50u || e1.arp_cur == 62u), "ARP HOLD did not keep the note (%u notes, %u)", e1.arp_n, e1.arp_cur);
        e1.arp_on = 0;
        run_ms(&e1, 10);
        CHECK(gates_on(&e1, nt) == 0u && !e1.arp_n, "ARP off left a note");
    }
    printf("filter, chords, track B, ARP: LP12 -%.0f dB, LP24 -%.0f dB at 2-5 kHz (cut ~400 Hz); ENV3 +%.0f dB\n", hi0 - hi12, hi0 - hi24, he);
}

/* EDIT's OFF (fx_off) is the engine as if its level were 0, bit for bit; a track OFF is silent and keeps
   time; B in MONO is silent; GLO's transpose waits for the track's one */
static void render_patch(const SdPatch *p, int32_t *o, uint32_t frames)
{
    sd_engine_init(&e1); sd_engine_patch(&e1, p);
    run_ms(&e1, 2); sd_engine_note(&e1, 45, 110); run_ms(&e1, 200);
    memset(o, 0, frames * 2u * sizeof *o); sd_engine_render(&e1, o, frames);
}
/* The hand's held keys (in MONO, hold a key, play a second, let it go: back to the first): a key let go gives its
 * voice back to the latest key still held without one, legato (no new note-on:
 * the voice's age stays). Keys let go out of order, three keys, and DUO's stolen voice too. */
static void hand_keys(SdEngine *e, uint32_t mode)
{
    sd_engine_init(e); sd_engine_patch(e, &T_GLASS);
    e->mode = mode; run_ms(e, 5);
}
static void test_hand(void)
{
    uint8_t nt[8];
    uint32_t n, age;
    hand_keys(&e1, SD_MODE_MONO);
    sd_engine_note(&e1, 60, 100); run_ms(&e1, 20);
    sd_engine_note(&e1, 64, 100); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 64u, "MONO: the second key does not sound (%u notes, %u)", n, nt[0]);
    age = e1.voice[0].age;
    sd_engine_note(&e1, 64, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 60u, "MONO: the second key let go did not go back to the first (%u notes, %u)", n, nt[0]);
    CHECK(e1.voice[0].age == age && e1.voice[0].inc == sd_note_inc(60), "MONO: back to the first key is not legato");
    sd_engine_note(&e1, 60, 0); run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 0u, "MONO: the last key let go still sounds");
    /* the first key let go first: the second goes on; then nothing */
    sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 64, 100); run_ms(&e1, 20);
    sd_engine_note(&e1, 60, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 64u, "MONO: the first key let go cut the second (%u notes, %u)", n, nt[0]);
    sd_engine_note(&e1, 64, 0); run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 0u, "MONO: a key let go went back to one no longer held");
    /* three keys: 67 up -> 64, 64 up -> 60; out of order: 64 up (silent) changes nothing, 67 up -> 60 */
    sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 64, 100); sd_engine_note(&e1, 67, 100); run_ms(&e1, 20);
    sd_engine_note(&e1, 67, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 64u, "MONO: three keys, the last up: not back to the middle one (%u)", nt[0]);
    sd_engine_note(&e1, 64, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 60u, "MONO: three keys, then the middle up: not back to the first (%u)", nt[0]);
    sd_engine_note(&e1, 60, 0);
    sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 64, 100); sd_engine_note(&e1, 67, 100); run_ms(&e1, 20);
    sd_engine_note(&e1, 64, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 67u, "MONO: a silent held key let go changed the note (%u)", nt[0]);
    sd_engine_note(&e1, 67, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 60u, "MONO: out of order, not back to the first key (%u)", nt[0]);
    sd_engine_note(&e1, 60, 0); run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 0u, "MONO: all keys up, still sounding");
    /* DUO: a third key takes the oldest voice; let go, that voice goes back to the first key */
    hand_keys(&e1, SD_MODE_DUO);
    sd_engine_note(&e1, 60, 100); run_ms(&e1, 5); sd_engine_note(&e1, 64, 100); run_ms(&e1, 5);
    sd_engine_note(&e1, 67, 100); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 2u && nt[0] == 64u && nt[1] == 67u, "DUO: the third key did not take the oldest voice (%u notes)", n);
    sd_engine_note(&e1, 67, 0); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 2u && nt[0] == 60u && nt[1] == 64u, "DUO: the third key let go, not back to the first (%u notes, %u %u)",
          n, nt[0], nt[1]);
    /* ARP on with keys down and off after they lifted: the list is empty, nothing comes back */
    hand_keys(&e1, SD_MODE_MONO);
    sd_engine_note(&e1, 60, 100); run_ms(&e1, 5);
    e1.arp_on = 1; run_ms(&e1, 5);
    sd_engine_note(&e1, 60, 0); run_ms(&e1, 5);
    e1.arp_on = 0; run_ms(&e1, 20);
    sd_engine_note(&e1, 64, 100); run_ms(&e1, 5); sd_engine_note(&e1, 64, 0); run_ms(&e1, 20);
    CHECK(e1.hand_n == 0u && gates_on(&e1, nt) == 0u, "the hand's list kept a key lifted under ARP (%u)", e1.hand_n);
    printf("hand: MONO back to the key still held (legato), out of order, three keys; DUO's taken voice back\n");
}

/* HOLD with ARP off (GLO + SEL, 2026-11-27): the keys' notes go on after they lift; the next key once all are up lets
   them go and starts a new hand; a key added while one is down joins it; HOLD off, or ARP on, lets go of what it held
   (a key still down keeps its own; MONO goes back to it); PANIC lets go */
static void test_hand_hold(void)
{
    uint8_t nt[8];
    uint32_t n;
    hand_keys(&e1, SD_MODE_POLY);
    e1.arp_hold = 1;
    sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 64, 100); sd_engine_note(&e1, 67, 100); run_ms(&e1, 20);
    sd_engine_note(&e1, 60, 0); sd_engine_note(&e1, 64, 0); sd_engine_note(&e1, 67, 0); run_ms(&e1, 300);
    n = gates_on(&e1, nt);
    CHECK(n == 3u && nt[0] == 60u && nt[1] == 64u && nt[2] == 67u, "HOLD: the chord did not go on (%u notes)", n);
    sd_engine_note(&e1, 62, 100); run_ms(&e1, 20);   /* a new hand: the chord let go, the new key alone */
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 62u, "HOLD: a new hand kept the old chord (%u notes, %u)", n, nt[0]);
    sd_engine_note(&e1, 65, 100); run_ms(&e1, 20);   /* (62 still down: 65 joins it) */
    sd_engine_note(&e1, 62, 0); sd_engine_note(&e1, 65, 0); run_ms(&e1, 50);
    n = gates_on(&e1, nt);
    CHECK(n == 2u && nt[0] == 62u && nt[1] == 65u, "HOLD: a key added to the hand was not held with it (%u notes)", n);
    sd_engine_note(&e1, 69, 100); run_ms(&e1, 20);   /* down while HOLD goes off: it stays, the held ones go */
    e1.arp_hold = 0; sd_engine_let(&e1); run_ms(&e1, 20);   /* (the main loop's, as HOLD goes off) */
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 69u, "HOLD off: not only the key still down (%u notes, %u)", n, nt[0]);
    sd_engine_note(&e1, 69, 0); run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 0u, "HOLD off: a key lifted went on");
    /* MONO: the newest note held; HOLD off with the first key still down goes back to it, legato */
    hand_keys(&e1, SD_MODE_MONO);
    e1.arp_hold = 1;
    sd_engine_note(&e1, 60, 100); run_ms(&e1, 20); sd_engine_note(&e1, 64, 100); run_ms(&e1, 20);
    sd_engine_note(&e1, 64, 0); run_ms(&e1, 50);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 64u, "HOLD in MONO: not the newest note (%u notes, %u)", n, nt[0]);
    e1.arp_hold = 0; sd_engine_let(&e1); run_ms(&e1, 20);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 60u, "HOLD off in MONO: not back to the key still down (%u notes, %u)", n, nt[0]);
    sd_engine_note(&e1, 60, 0); run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 0u && !e1.hand_n, "MONO: the last key lifted went on");
    /* ARP on lets the held notes go (its own list from then); PANIC too */
    hand_keys(&e1, SD_MODE_POLY);
    e1.arp_hold = 1;
    sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 60, 0); run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 1u, "HOLD: the note did not go on");
    e1.arp_on = 1; sd_engine_let(&e1); run_ms(&e1, 5);
    n = gates_on(&e1, nt);
    CHECK(n == 0u && !e1.hand_latch, "ARP on: the hand's held note went on (%u notes)", n);
    e1.arp_on = 0; run_ms(&e1, 5);
    sd_engine_note(&e1, 62, 100); sd_engine_note(&e1, 62, 0); run_ms(&e1, 20);
    e1.panic_req = 1; run_ms(&e1, 20);
    CHECK(gates_on(&e1, nt) == 0u, "PANIC: the held note went on");
    sd_engine_note(&e1, 64, 100); run_ms(&e1, 20);   /* (and the next hand plays as it should) */
    CHECK(gates_on(&e1, nt) == 1u && nt[0] == 64u, "after PANIC: the next key (%u)", nt[0]);
    printf("HOLD (ARP off): a chord goes on, a new hand anew, a key added held; off: the key still down (MONO back to it); ARP on, PANIC let go\n");
}

/* The edge (a plain FM patch sounds as it should, with an edge that makes it Star Distroyer's).
 * GROWL and AURORA, an A3 in MONO and a C major chord in POLY, each with the engine the edge gave it, DISTROY, on and
 * off (fx_off): the body (30 Hz .. 1.2 kHz) within 2 dB, the top (over 5 kHz) up by less than 12 dB, no sample at the
 * ceiling */
typedef struct { double b0, b1, b2, a1, a2, z1, z2; } EdgeBq;
static EdgeBq edge_bq(double hz, int high)       /* RBJ's Butterworth biquad, Q 0.707 */
{
    double w = 2.0 * 3.14159265358979 * hz / SD_FS, c = cos(w), al = sin(w) / (2.0 * 0.70710678), a0 = 1.0 + al;
    EdgeBq q = {0};
    q.b0 = (high ? (1.0 + c) : (1.0 - c)) / 2.0 / a0;
    q.b1 = (high ? -(1.0 + c) : (1.0 - c)) / a0;
    q.b2 = q.b0;
    q.a1 = -2.0 * c / a0;
    q.a2 = (1.0 - al) / a0;
    return q;
}
static double edge_db(const int32_t *x, uint32_t n, double lo, double hi)   /* the mid's band, dB (two of each) */
{
    EdgeBq f[4];
    uint32_t i, k, m = 0;
    double e = 0.0;
    f[0] = f[1] = edge_bq(lo, 1);
    f[2] = f[3] = edge_bq(hi, 0);
    for (i = 0; i < n; i++) {
        double v = 0.5 * ((double)x[2u * i] + (double)x[2u * i + 1u]);
        for (k = 0; k < 4u; k++) {
            double y = f[k].b0 * v + f[k].z1;
            f[k].z1 = f[k].b1 * v - f[k].a1 * y + f[k].z2;
            f[k].z2 = f[k].b2 * v - f[k].a2 * y;
            v = y;
        }
        if (i >= 2048u) { e += v * v; m++; }
    }
    return 10.0 * log10(e / (double)m + 1e-9);
}
static void edge_play(const SdPatch *p, uint32_t mode, int32_t *out, uint32_t frames)
{
    static const uint8_t CHORD[4] = {48, 52, 55, 60};
    uint32_t k;
    mod_init(&e1, p);
    e1.mode = (uint8_t)mode;
    mod_run(&e1, p, 4);
    if (mode == SD_MODE_POLY) for (k = 0; k < 4u; k++) sd_engine_note(&e1, CHORD[k], 100);
    else sd_engine_note(&e1, 57, 100);
    run(&e1, out, frames, 256);
}
static void test_edge(void)
{
    static const uint8_t EDGE[2] = {SD_P_GROWL, SD_P_AURORA};
    const uint32_t frames = SD_FS * 3u / 2u;
    uint32_t i, m, k;
    double worst_body = 0.0, worst_top = -99.0;
    for (i = 0; i < 2u; i++)
        for (m = 0; m < 2u; m++) {
            SdPatch on = SD_PATCH[EDGE[i]], off = on;
            uint32_t mode = m ? SD_MODE_POLY : SD_MODE_MONO;
            int32_t peak = 0;
            double body, top;
            off.fx_off = SD_FX_DISTROY;
            edge_play(&on, mode, a, frames);
            edge_play(&off, mode, b, frames);
            for (k = 0; k < 2u * frames; k++) if ((a[k] < 0 ? -a[k] : a[k]) > peak) peak = a[k] < 0 ? -a[k] : a[k];
            body = edge_db(a, frames, 30.0, 1200.0) - edge_db(b, frames, 30.0, 1200.0);
            top = edge_db(a, frames, 5000.0, 20000.0) - edge_db(b, frames, 5000.0, 20000.0);
            if (fabs(body) > fabs(worst_body)) worst_body = body;
            if (top > worst_top) worst_top = top;
            CHECK(fabs(body) < 2.0, "%s %s: the body moved %+.1f dB", SD_PATCH_NAME[EDGE[i]], m ? "POLY" : "MONO", body);
            CHECK(top < 12.0, "%s %s: the top rose %+.1f dB", SD_PATCH_NAME[EDGE[i]], m ? "POLY" : "MONO", top);
            CHECK(peak < 32767, "%s %s: a sample at the ceiling (%d)", SD_PATCH_NAME[EDGE[i]], m ? "POLY" : "MONO", peak);
        }
    printf("edge: GROWL and AURORA keep their body (worst %+.1f dB), the top up at most %+.1f dB\n",
           worst_body, worst_top);
}

/* The code names a patch by SD_P_* (sd_patches.h): each the patch of its name */
static void test_names(void)
{
#define PN(x) {SD_P_##x, #x}
    static const struct { uint32_t i; const char *name; } P[] = {
        PN(DISTROY), PN(VOYAGE), PN(GROWL), PN(GRAVITY), PN(CHROME), PN(ABYSS), PN(NEON), PN(CORE), PN(NOVA),
        PN(SOLAR), PN(LASER), PN(SIGNAL), PN(AURORA), PN(NEBULA), PN(MASS), PN(OVERTONE), PN(HORIZON), PN(CHOIR),
        PN(STRINGS), PN(STARDUST), PN(CIRCUIT), PN(PLUCKS), PN(PULSAR), PN(BRAAM), PN(COLOSSUS), PN(RISER),
        PN(DRONE), PN(TICKER), PN(WARP), PN(SKURK)};
#undef PN
    uint32_t k;
    CHECK(SD_P_COUNT == SD_PATCHES && sizeof P / sizeof P[0] == SD_PATCHES, "SD_P_* has %u names, the bank %u patches",
          (unsigned)SD_P_COUNT, SD_PATCHES);
    for (k = 0; k < sizeof P / sizeof P[0]; k++)
        CHECK(P[k].i < SD_PATCHES && !strcmp(SD_PATCH_NAME[P[k].i], P[k].name), "SD_P_%s is patch %u, %s", P[k].name,
              P[k].i, P[k].i < SD_PATCHES ? SD_PATCH_NAME[P[k].i] : "none");
}

static void test_switches(void)
{
    static int32_t a[2u * 2048u], b[2u * 2048u];
    static const uint8_t BITS[5] = {SD_FX_REACTOR, SD_FX_DISTROY, SD_FX_SPACE, SD_FX_FILTER, SD_FX_SUB};
    SdPatch p, q;
    SdPattern pa, pb;
    uint8_t nt[8];
    uint32_t i, k, n;
    for (k = 0; k < 5u; k++) {
        for (i = 0; i < SD_PATCHES; i++) {      /* a stock patch with that engine in */
            const SdPatch *s = &SD_PATCH[i];
            if ((k == 0u && s->r_mix) || (k == 1u && s->d_mix) || (k == 2u && (s->s_dlevel || s->s_rlevel)) || (k == 3u && s->f_type) ||
                (k == 4u && s->sub_lvl)) break;
        }
        if (i == SD_PATCHES) { p = T_GLASS; p.f_type = SD_FT_LP12; p.f_cut = 30000; p.e3_s = 127; }   /* (no stock filter) */
        else p = SD_PATCH[i];
        q = p;
        p.fx_off = BITS[k];
        if (k == 0u) q.r_mix = 0;
        if (k == 1u) q.d_mix = 0;
        if (k == 2u) q.s_dlevel = q.s_rlevel = 0;
        if (k == 3u) q.f_type = SD_FT_OFF;
        if (k == 4u) q.sub_lvl = 0;             /* (SUB off keeping its level: the app's patches have one ready) */
        render_patch(&p, a, 2048u);
        render_patch(&q, b, 2048u);
        CHECK(!memcmp(a, b, sizeof a), "EDIT OFF (engine %u, patch %u) is not the engine at level 0", k, i);
    }
    sd_pattern_default(&pa); sd_pattern_default(&pb);
    for (i = 0; i < SD_PSTEPS; i++) {
        pa.step[i].type = pb.step[i].type = SD_ST_NOTE;
        pa.step[i].note = 72; pb.step[i].note = 36; pa.step[i].gate = pb.step[i].gate = 90;
    }
    pa.len = pb.len = 4; pa.seg_count = pb.seg_count = 1;
    /* B in MONO: silent (A plays); in DUO both */
    sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
    run_ms(&e1, 5);
    sd_engine_pattern_to(&e1, 0, &pa); sd_engine_pattern_to(&e1, 1, &pb);
    e1.seqb = 1; e1.bpm = 120; e1.seq_run = 1;
    run_ms(&e1, 30);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 72u, "MONO: B sounded (%u notes, %u)", n, nt[0]);
    /* a track OFF: silent, still in time */
    e1.t[0].mute = 1;
    run_ms(&e1, 125);
    CHECK(gates_on(&e1, nt) == 0u, "track A OFF still sounds");
    CHECK(e1.t[0].seq_shown == 1u, "track A OFF stopped its steps (%u)", e1.t[0].seq_shown);
    e1.t[0].mute = 0;
    /* the transpose: +5 asked at step 2, heard from the loop's one (step 1 again) */
    run_ms(&e1, 125);
    e1.t[0].xpose_next = 5;
    run_ms(&e1, 30);
    n = gates_on(&e1, nt);
    CHECK(n == 1u && nt[0] == 72u, "the transpose came before the one (%u)", nt[0]);
    run_ms(&e1, 125u * 2u);                     /* step 4 -> step 1 */
    n = gates_on(&e1, nt);
    CHECK(e1.t[0].seq_shown == 0u && n == 1u && nt[0] == 77u, "the transpose at the one: step %u, note %u", e1.t[0].seq_shown, nt[0]);
    /* the voices' owners and quotas: a note off turns off only its own source's notes; no source takes another's held
       voice; MONO with A playing has no voice for ARP or the hand (REC: the hand takes A's) */
    {
        uint32_t sub, cutA = 0, onA = 0, arpSounds = 0;
        for (i = 0; i < SD_PSTEPS; i++) { pa.step[i].note = 60; pa.step[i].gate = 95; }
        sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
        e1.mode = SD_MODE_POLY; run_ms(&e1, 5);
        sd_engine_pattern_to(&e1, 0, &pa); e1.bpm = 120; e1.seq_run = 1;
        e1.arp_on = 1; e1.arp_gate = 20; e1.arp_div = 0;   /* ARP on 60 too, short gates, 1/32 */
        sd_engine_note(&e1, 60, 100);
        for (sub = 0; sub < 2000u; sub++) {
            int32_t oo[64] = {0};
            uint32_t v, s60 = 0;
            sd_engine_render(&e1, oo, 32);
            for (v = 0; v < e1.nvoices; v++) s60 += e1.voice[v].gate && e1.voice[v].note == 60u && e1.voice[v].src == SD_SRC_A;
            if (e1.t[0].seq_note_on) { onA++; cutA += !s60; }
        }
        CHECK(onA > 100u && cutA * 50u < onA, "POLY: ARP's note offs cut A's same note (%u of %u)", cutA, onA);
        for (k = 0; k < 2u; k++) {              /* MONO, then DUO: A plays with ARP on */
            sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);
            e1.mode = k ? SD_MODE_DUO : SD_MODE_MONO; run_ms(&e1, 5);
            sd_engine_pattern_to(&e1, 0, &pa); e1.bpm = 120; e1.seq_run = 1;
            e1.arp_on = 1; sd_engine_note(&e1, 64, 100); sd_engine_note(&e1, 67, 100);
            cutA = onA = arpSounds = 0;
            for (sub = 0; sub < 2000u; sub++) {
                int32_t oo[64] = {0};
                uint32_t v, sa = 0;
                sd_engine_render(&e1, oo, 32);
                for (v = 0; v < e1.nvoices; v++) {
                    sa += e1.voice[v].gate && e1.voice[v].src == SD_SRC_A;
                    arpSounds += e1.voice[v].gate && e1.voice[v].src == SD_SRC_ARP;
                }
                if (e1.t[0].seq_note_on) { onA++; cutA += !sa; }
            }
            CHECK(onA > 100u && !cutA, "%s: A cut by ARP %u of %u times", k ? "DUO" : "MONO", cutA, onA);
            CHECK(k ? arpSounds > 100u : !arpSounds, "%s: ARP %s (%u)", k ? "DUO" : "MONO", k ? "silent" : "took the voice", arpSounds);
        }
        sd_engine_init(&e1); sd_engine_patch(&e1, &T_GLASS);   /* MONO, A playing: the hand has no voice */
        run_ms(&e1, 5);
        sd_engine_pattern_to(&e1, 0, &pa); e1.bpm = 120; e1.seq_run = 1;
        run_ms(&e1, 30);
        sd_engine_note(&e1, 72, 100); run_ms(&e1, 2);
        CHECK(gates_on(&e1, nt) == 1u && nt[0] == 60u, "MONO: a key took A's voice (%u)", nt[0]);
        sd_engine_note(&e1, 72, 0);
        e1.rec_trk = 0;                         /* REC on A: the key is heard */
        sd_engine_note(&e1, 74, 100); run_ms(&e1, 2);
        CHECK(gates_on(&e1, nt) == 1u && nt[0] == 74u, "MONO REC: the key is not heard (%u)", nt[0]);
        sd_engine_note(&e1, 74, 0); run_ms(&e1, 2);
        CHECK(e1.voice[0].note != 74u || !e1.voice[0].gate, "MONO REC: the key's note stuck");
    }
    printf("switches: EDIT OFF = level 0 (REACTOR DISTROY SPACE FILTER SUB), track OFF, B in MONO, XPOSE at the one; "
           "the voices' owners and quotas\n");
}

/* SPACE's ping-pong (both sides, never one): the first echo on the left, the second on the
 * right as loud, at FDBK 0 too; the third down by FDBK^2, as the stereo mode's after two */
static void test_pingpong(void)
{
    static SdEngine e5;
    static int32_t o[2u * 512u];
    static const uint16_t FB[2] = {0, 32000};
    uint32_t f, t, k, n, per = (uint32_t)(0.300 * SD_FS);
    for (f = 0; f < 2u; f++) {
        SdPatch p = T_GLASS;
        double el[4] = {0, 0, 0, 0}, er[4] = {0, 0, 0, 0};
        p.s_mode = SD_SP_PP; p.s_time = SD_SPMS(300u); p.s_fb = FB[f]; p.s_dlevel = 50000; p.s_rlevel = 0;
        p.s_dtone = 65535;
        sd_engine_init(&e5);
        memset(&tsm, 0, sizeof tsm);
        e5.sm = &tsm;
        sd_engine_patch(&e5, &p);
        run_ms(&e5, 20);
        sd_engine_note(&e5, 60, 127);
        for (t = 0, n = 0; t < 4u * per / 512u + 1u; t++) {
            memset(o, 0, sizeof o);
            if (t == 4u) sd_engine_note(&e5, 60, 0);
            sd_engine_render(&e5, o, 512u);
            for (k = 0; k < 512u; k++, n++)
                if (n / per < 4u) { el[n / per] += (double)o[2u * k] * o[2u * k]; er[n / per] += (double)o[2u * k + 1u] * o[2u * k + 1u]; }
        }
        CHECK(el[1] > 100.0 * er[1] && er[2] > 100.0 * el[2] && fabs(10.0 * log10(er[2] / el[1])) < 1.0,
              "ping-pong at FDBK %u: the 1st echo L %.1f dB (R %.1f), the 2nd R %.1f dB (L %.1f)", FB[f],
              10.0 * log10(el[1] + 1), 10.0 * log10(er[1] + 1), 10.0 * log10(er[2] + 1), 10.0 * log10(el[2] + 1));
    }
    printf("ping-pong: the first echo left, the second right as loud (FDBK 0 and 49 %%)\n");
}

/* MIDI clock (the modulation and the sequencer on another device's clock). Pulses at 100 BPM against the FM-1's own
 * 120, each up to 4 ms late at random (USB, the main loop), START
 * at a pulse; from 60 s 140 BPM; STOP and START again; from 100 s none. Each step starts no sooner than its 6th
 * pulse and within the lateness and two sub-blocks after it, for the whole run and through the change; a synced LFO
 * of a beat starts its cycles with every 24th pulse; the tempo is measured; 0.5 s without pulses: the FM-1's own */
static void test_clock(void)
{
    static SdEngine e6;
    static int32_t o[2u * SD_SUB];
    static double pt[16384];                    /* each pulse's time, frames */
    static uint32_t st_f[4096];                 /* each step's first frame (the last START's on) */
    SdPatch p = T_GLASS;
    const uint32_t LAT = 176u, END = 102u * SD_FS, STOP_F = 100u * SD_FS;
    double t = 1000.0, d_prev = 0, late_lo = 1e9, late_hi = -1e9, lfo_lo = 1e9, lfo_hi = -1e9, b100 = 0, b140 = 0;
    uint32_t np = 0, nd = 0, f, k, rng = 0x1234567u, start_p = 48u, last_cnt = 0xFFFFFFFFu, nst = 0, cyc = 0;
    uint32_t ph_last = 0, steps_on = 0, own_ok = 0, stopped = 0, restarted = 0, lfo0 = 0;
    double dl[16384];
    p.lfo_mode[0] = SD_LM_SYNC;
    p.lfo_rate[0] = 16384u + 100u;              /* (12 divisions: the 4th, a beat) */
    sd_engine_init(&e6);
    sd_engine_patch(&e6, &p);
    e6.bpm = 120;
    while (np < 16384u && t < (double)STOP_F) { /* the pulses and when the main loop hands them over */
        double d;
        pt[np] = t;
        rng = rng * 1103515245u + 12345u;
        d = t + (double)((rng >> 16) % (LAT + 1u));
        dl[np] = d < d_prev ? d_prev : d;       /* (in order) */
        d_prev = dl[np];
        t += SD_FS * 60.0 / ((t < 60.0 * SD_FS ? 100.0 : 140.0) * 24.0);
        np++;
    }
    for (f = 0; f < END; f += SD_SUB) {
        while (nd < np && dl[nd] <= (double)f) {   /* what the main loop read since the last sub-block (clk_rt) */
            e6.clk_in++;
            if (nd == start_p) { e6.seq_run = 1; e6.clk_start++; nst = 0; last_cnt = 0xFFFFFFFFu; cyc = 0; }
            nd++;
        }
        if (f <= 80u * SD_FS && 80u * SD_FS < f + SD_SUB) {   /* STOP; START again a beat after the next one */
            e6.seq_run = 0;
            stopped = 1;
            for (k = nd; k < np && (k - start_p) % 24u; k++) {}
            start_p = k + 24u;
        }
        memset(o, 0, sizeof o);
        sd_engine_render(&e6, o, SD_SUB);
        if (e6.seq_run && e6.t[0].seq_count != last_cnt) {   /* a step began at this sub-block's first frame */
            last_cnt = e6.t[0].seq_count;
            if (nst < 4096u) st_f[nst] = f;
            if (start_p + 6u * nst < np && f < STOP_F) {
                double late = (double)f - pt[start_p + 6u * nst];
                if (late < late_lo) late_lo = late;
                if (late > late_hi) late_hi = late;
                steps_on++;
                if (stopped && nst == 0u) restarted = 1;
            }
            nst++;
        }
        if (e6.seq_run && e6.lfo_ph[0] < ph_last) {   /* the LFO's cycle began */
            if (start_p + 24u * cyc < np && f < STOP_F) {
                double late = (double)f - pt[start_p + 24u * cyc];
                if (late < lfo_lo) lfo_lo = late;
                if (late > lfo_hi) lfo_hi = late;
            }
            if (cyc == 0u && e6.lfo_ph[0] == 0u) lfo0 = 1;
            cyc++;
        }
        ph_last = e6.lfo_ph[0];
        if (f <= 55u * SD_FS && 55u * SD_FS < f + SD_SUB) b100 = e6.clk_beat;
        if (f <= 78u * SD_FS && 78u * SD_FS < f + SD_SUB) b140 = e6.clk_beat;
    }
    if (nst > 8u && !e6.clk_on) {               /* no pulses: the steps at 120 BPM's 16th (5512.5 frames) again */
        double sp = (double)(st_f[nst - 1u] - st_f[nst - 5u]) / 4.0;
        own_ok = fabs(sp - 5512.5) < SD_SUB;
    }
    CHECK(steps_on > 700u && late_lo >= 0.0 && late_hi <= LAT + 2.0 * SD_SUB,
          "MIDI clock: %u steps from %.0f to %.0f frames after their pulse (0 .. %u)", steps_on, late_lo, late_hi,
          LAT + 2u * SD_SUB);
    CHECK(lfo0 && cyc > 20u && lfo_lo >= 0.0 && lfo_hi <= LAT + 2.0 * SD_SUB,
          "MIDI clock: the synced LFO's cycles from %.0f to %.0f frames after every 24th pulse (from 0 at START: %u)",
          lfo_lo, lfo_hi, lfo0);
    CHECK(fabs(b100 - 26460.0) < 26460.0 * 0.006 && fabs(b140 - 18900.0) < 18900.0 * 0.006,
          "MIDI clock: the tempo measured %.0f and %.0f frames a beat (26460, 18900)", b100, b140);
    CHECK(restarted && own_ok && e6.tempo_q8 == e6.seq_len_q8,
          "MIDI clock: START again %u, the FM-1's own tempo after the pulses %u", restarted, own_ok);
    printf("MIDI clock: %u steps %.0f..%.0f frames after their pulse (lateness to 4 ms), the LFO's beat %.0f..%.0f, "
           "the tempo 100 -> 140 BPM, START again, its own after\n", steps_on, late_lo, late_hi, lfo_lo, lfo_hi);
}

/* IN KEY (SEQ B transposed keeps to SEQ A's key and root): the transposes in
 * degrees of A's scale from its key, a chord tone by tone; CHROM in semitones, as before */
static uint32_t xkey_master;                    /* the master xkey_notes plays under (0 A, 1 B) */
static uint32_t xkey_notes(SdEngine *e, const SdPattern *a, const SdPattern *b, int32_t xa, int32_t xb, uint32_t key,
                           uint32_t steps, uint8_t *na, uint8_t *nb)
{   /* the notes A and B start on their first steps: A's lowest held, B's */
    static int32_t out[2u * SD_SUB];
    uint32_t n = 0, f = 0, last = 0xFFFFFFFFu, v;
    sd_engine_init(e);
    sd_engine_patch(e, &T_GLASS);
    e->mode = SD_MODE_POLY;
    sd_engine_pattern_to(e, 0, a);
    sd_engine_pattern_to(e, 1, b);
    e->seqb = 1;
    e->master = (uint8_t)xkey_master;
    e->xkey = (uint8_t)key;
    e->t[0].xpose_next = (int8_t)xa;
    e->t[1].xpose_next = (int8_t)xb;
    e->bpm = 120;
    run_ms(e, 10);
    e->seq_run = 1;
    while (n < steps && f < 10u * SD_FS) {
        memset(out, 0, sizeof out);
        sd_engine_render(e, out, SD_SUB);
        f += SD_SUB;
        if (e->t[0].seq_on && e->t[0].seq_count != last) {
            uint8_t lo = 127, bn = 0;
            last = e->t[0].seq_count;
            for (v = 0; v < e->nvoices; v++) {
                if (!e->voice[v].gate) continue;
                if (e->voice[v].src == SD_SRC_A && e->voice[v].note < lo) lo = e->voice[v].note;
                if (e->voice[v].src == SD_SRC_B) bn = e->voice[v].note;
            }
            na[n] = lo; nb[n++] = bn;
        }
    }
    return n;
}
static void test_xkey(void)
{
    static SdEngine e4;
    static const uint8_t LINE[4] = {60, 63, 67, 62};   /* C minor: C Eb G D */
    SdPattern a, b;
    uint8_t na[8], nb[8];
    uint32_t k, v, chord[3];
    sd_pattern_default(&a);
    a.len = 4; a.seg_count = 1; a.scale = SD_SC_MINOR;
    for (k = 0; k < 4u; k++) { a.step[k].note = LINE[k]; a.step[k].type = SD_ST_NOTE; a.step[k].gate = 90; }
    sd_pattern_default(&b);                     /* B: C3 held, its own scale MAJOR (IN KEY follows A's) */
    b.len = 4; b.seg_count = 1; b.scale = SD_SC_MAJOR;
    for (k = 0; k < 4u; k++) { b.step[k].note = 48; b.step[k].type = SD_ST_NOTE; b.step[k].gate = 90; }
    xkey_notes(&e4, &a, &b, 2, 4, 1, 4, na, nb);
    CHECK(na[0] == 62 && na[1] == 65 && na[2] == 68 && na[3] == 63, "IN KEY, A +2: %u %u %u %u (D F Ab Eb)", na[0], na[1], na[2], na[3]);
    CHECK(nb[0] == 51, "IN KEY, B +4 in A's C minor: %u (Eb3)", nb[0]);
    xkey_notes(&e4, &a, &b, 2, 4, 0, 4, na, nb);
    CHECK(na[0] == 62 && na[1] == 65 && na[2] == 69 && na[3] == 64 && nb[0] == 52, "CHROM, A +2: %u %u %u %u, B +4: %u",
          na[0], na[1], na[2], na[3], nb[0]);
    a.step[0].chord[0] = 3; a.step[0].chord[1] = 7;   /* C minor on step 1, up to Eb in key: Eb G Bb, major */
    for (k = 1; k < 4u; k++) a.step[k].type = SD_ST_TIE;
    xkey_notes(&e4, &a, &b, 3, 0, 1, 1, na, nb);
    for (k = 0, v = 0; v < e4.nvoices && k < 3u; v++) if (e4.voice[v].gate && e4.voice[v].src == SD_SRC_A) chord[k++] = e4.voice[v].note;
    CHECK(k == 3u && chord[0] + chord[1] + chord[2] == 63u + 67u + 70u, "IN KEY, the chord: %u %u %u (Eb G Bb)",
          chord[0], k > 1u ? chord[1] : 0u, k > 2u ? chord[2] : 0u);
    printf("in key: A +2 in C minor D F Ab Eb (CHROM D F A E), B +4 to Eb in A's key, Cm +3 to Eb major\n");
    /* the other track has no key of its own: in the master's, its notes pulled to the nearest (the lower of two as
       near); CHROM leaves them; B master: A in B's key */
    for (k = 0; k < 4u; k++) b.step[k].note = 52;   /* E3: not in C minor */
    xkey_notes(&e4, &a, &b, 0, 0, 1, 1, na, nb);
    CHECK(nb[0] == 51, "IN KEY, B's E3 pulled into A's C minor: %u (Eb3)", nb[0]);
    xkey_notes(&e4, &a, &b, 0, 0, 0, 1, na, nb);
    CHECK(nb[0] == 52, "CHROM, B's E3 as it is: %u", nb[0]);
    for (k = 0; k < 4u; k++) a.step[k].chord[0] = a.step[k].chord[1] = 0, a.step[k].type = SD_ST_NOTE;
    b.scale = SD_SC_MAJOR;                      /* B, E major, the master: A's C Eb G D to B Eb F# C# */
    xkey_master = 1;
    xkey_notes(&e4, &a, &b, 0, 0, 1, 4, na, nb);
    xkey_master = 0;
    CHECK(na[0] == 59 && na[1] == 63 && na[2] == 66 && na[3] == 61, "IN KEY, B master in E major: A plays %u %u %u %u "
          "(B Eb F# C#)", na[0], na[1], na[2], na[3]);
    printf("in key: the other track pulled into the master's key (B's E3 to Eb3 in A's C minor; B master in E major: "
           "A's C Eb G D to B D# F# C#), CHROM as written\n");
}

/* the destinations in the lists' order (each once); ENV 1's DECAY and S TIME moved by the
 * matrix; the divisions fastest to slowest; ARP's KEEP: how many steps, what it played in order, a gap as rests,
 * the window ending at the nearest step, the ring from when ARP came on */
static void test_more(void)
{
    static SdEngine e6;
    static int32_t o[2u * 8820u];
    uint8_t seen[SD_MDSTS], nt[SD_PSTEPS], vl[SD_PSTEPS];
    uint32_t i, ok, got;
    double d0, d1;
    memset(seen, 0, sizeof seen);
    for (i = 0; i < SD_MDSTS; i++) if (SD_MD_ORDER[i] < SD_MDSTS) seen[SD_MD_ORDER[i]]++;
    for (ok = 1, i = 0; i < SD_MDSTS; i++) ok &= seen[i] == 1u;
    CHECK(ok, "SD_MD_ORDER holds each of the %u destinations once", SD_MDSTS);
    for (ok = 1, i = 1; i < SD_SDIVS; i++) {
        uint32_t a = SD_SDIV_ORDER[i - 1u], b = SD_SDIV_ORDER[i];
        ok &= SD_SDIV_NUM[a] * SD_SDIV_DEN[b] < SD_SDIV_NUM[b] * SD_SDIV_DEN[a];
    }
    CHECK(ok, "SD_SDIV_ORDER: the divisions not fastest to slowest");
    CHECK(sd_arp_keep_len(2) == 16u && sd_arp_keep_len(6) == 64u && sd_arp_keep_len(1) == 24u &&
          sd_arp_keep_len(10) == 16u && sd_arp_keep_len(11) == 8u && sd_arp_keep_len(8) == 32u &&
          sd_arp_keep_len(9) == 12u && sd_arp_keep_len(5) == 8u,
          "KEEP's lengths: 1/16 %u, 1/64 %u, 1/16T %u, 1/8D %u, 1/2 %u, 1/16D %u, 1/4T %u, 1/4 %u", sd_arp_keep_len(2),
          sd_arp_keep_len(6), sd_arp_keep_len(1), sd_arp_keep_len(10), sd_arp_keep_len(11), sd_arp_keep_len(8),
          sd_arp_keep_len(9), sd_arp_keep_len(5));
    {   /* ENV 1's DECAY: a short one, then the wheel at full through +100 % to E1 DECAY: the note 200 ms on louder */
        SdPatch p = T_GLASS;
        p.e1_a = 0; p.e1_d = 40; p.e1_s = 0; p.e1_r = 40;
        p.mod[0] = (SdModSlot){SD_MS_WHEEL, SD_MD_E1D, 32767}; p.mod[1] = (SdModSlot){0, 0, 0};
        mod_init(&e6, &p);
        e6.wheel = 0;
        run_ms(&e6, 5);
        sd_engine_note(&e6, 60, 120);
        run(&e6, o, 8820u, SD_SUB);
        d0 = rms_db(o, 6615u, 8820u);
        mod_init(&e6, &p);
        e6.wheel = 127;
        run_ms(&e6, 5);
        sd_engine_note(&e6, 60, 120);
        run(&e6, o, 8820u, SD_SUB);
        d1 = rms_db(o, 6615u, 8820u);
        CHECK(d1 > d0 + 12.0, "E1 DECAY by the wheel: 150..200 ms %.1f dB, without %.1f dB", d1, d0);
        sd_mod_restore(&e6);
        CHECK(e6.patch.e1_d == 40u, "E1 DECAY: the restore misses it (%u)", e6.patch.e1_d);
    }
    {   /* L1 RATE: LFO 1 slow (free), the wheel at full through +50 % to its RATE: it turns many times as often */
        SdPatch p = T_GLASS;
        uint32_t w, flips[2], t;
        p.lfo_shape[0] = SD_LS_SQR; p.lfo_mode[0] = 0; p.lfo_rate[0] = 20000;
        p.mod[0] = (SdModSlot){SD_MS_WHEEL, SD_MD_L1RATE, 16384}; p.mod[1] = (SdModSlot){SD_MS_LFO1, SD_MD_XM, 100};
        for (w = 0; w < 2u; w++) {
            int32_t last = 0;
            mod_init(&e6, &p);
            e6.wheel = w ? 127u : 0u;
            for (flips[w] = 0, t = 0; t < 1378u; t++) {   /* a second of ticks */
                run_ms(&e6, 0); mod_run(&e6, &p, 1);
                if (e6.lfo_out[0] != last) flips[w]++;
                last = e6.lfo_out[0];
            }
        }
        CHECK(flips[1] > 4u * flips[0] + 4u, "L1 RATE by the wheel: LFO 1 turned %u times, without %u", flips[1], flips[0]);
        printf("more: L1 RATE by the wheel, LFO 1's square %u flips a second (%u without)\n", flips[1], flips[0]);
    }
    /* KEEP: C E G UP on 16ths at 120 BPM (125 ms), a bar of it; then a gap of four steps, two more notes */
    sd_engine_init(&e6); sd_engine_patch(&e6, &T_GLASS);
    e6.arp_on = 1; e6.arp_oct = 1; e6.arp_mode = SD_AM_UP; e6.arp_div = 2; e6.bpm = 120;
    run_ms(&e6, 5);
    sd_engine_note(&e6, 48, 100); sd_engine_note(&e6, 52, 100); sd_engine_note(&e6, 55, 100);
    run_ms(&e6, 16u * 125u - 20u);              /* 16 steps begun, the last 105 ms ago: the window ends after it */
    got = sd_arp_keep(&e6, 16, nt, vl);
    for (ok = 1, i = 0; i < 16u; i++) ok &= nt[i] == (i % 3u == 0u ? 48u : i % 3u == 1u ? 52u : 55u);
    CHECK(ok && got == 16u, "KEEP a bar: %u notes, %u %u %u .. %u", got, nt[0], nt[1], nt[2], nt[15]);
    run_ms(&e6, 30);                            /* step 17 begun 10 ms ago: not in it yet */
    got = sd_arp_keep(&e6, 16, nt, vl);
    CHECK(nt[0] == 48u && nt[15] == 48u && got == 16u, "KEEP at the one: the bar that ended (%u .. %u)", nt[0], nt[15]);
    sd_engine_note(&e6, 48, 0); sd_engine_note(&e6, 52, 0); sd_engine_note(&e6, 55, 0);
    run_ms(&e6, 4u * 125u + 100u);              /* a gap */
    sd_engine_note(&e6, 60, 90);
    run_ms(&e6, 2u * 125u - 60u);               /* two more steps of C4 */
    sd_engine_note(&e6, 60, 0);
    got = sd_arp_keep(&e6, 16, nt, vl);
    CHECK(nt[15] == 60u && nt[14] == 60u && nt[13] == 0u && nt[10] == 0u && nt[9] != 0u && vl[15] == 90u,
          "KEEP across a gap: ..%u %u %u %u | %u %u (vel %u)", nt[9], nt[10], nt[12], nt[13], nt[14], nt[15], vl[15]);
    e6.arp_on = 0; run_ms(&e6, 10); e6.arp_on = 1; run_ms(&e6, 10);
    CHECK(sd_arp_keep(&e6, 16, nt, vl) == 0u, "KEEP: ARP on again starts a new ring");
    printf("more: %u destinations in the chain's order, E1 DECAY by the wheel: %.0f dB at 150..200 ms (%.0f without); "
           "%u divisions; KEEP a bar, at the one, a gap as rests\n", SD_MDSTS, d1, d0, SD_SDIVS);
}

/* what is switched on while the master plays comes in at its one (or the master's choice: A or B): B ON at A's
 * step 2 silent till A's one, then
 * its step 1 on the same sub-block; ORBIT on there plays its step 1 from the one, not before; MASTER B: A ON waits for
 * B's one, ORBIT steps at B's ones */
static uint32_t cue_note(const SdEngine *e, uint32_t lo, uint32_t hi)   /* a voice with a gate on lo..hi: its note */
{
    uint32_t i;
    for (i = 0; i < e->nvoices; i++)
        if (e->voice[i].gate && e->voice[i].note >= lo && e->voice[i].note <= hi) return e->voice[i].note;
    return 0;
}
/* a pattern PRESETS loads while it plays (pat_wait, orb_wait): the old one heard to the master's one, then the new
 * from its step 1, A's ORBIT with it; the other track (B) at the master's one too, from its step 1; an edit (no wait)
 * at the next step */
static void test_pat_one(void)
{
    static SdEngine e6;
    static int32_t o[2u * SD_SUB];
    SdPattern pa, pb;
    SdOrbit ob;
    uint32_t i, f, a_was, m, a_n[4], b_at_one = 0, b_step = 0xFF, early = 0;
    sd_pattern_default(&pa); sd_pattern_default(&pb);
    for (i = 0; i < SD_PSTEPS; i++) {
        pa.step[i].type = pb.step[i].type = SD_ST_NOTE;
        pa.step[i].note = 72; pb.step[i].note = 36; pa.step[i].gate = pb.step[i].gate = 50;
    }
    pa.len = 4; pb.len = 3; pa.seg_count = pb.seg_count = 1;
    sd_engine_init(&e6); sd_engine_patch(&e6, &T_GLASS);
    e6.mode = SD_MODE_DUO;
    run_ms(&e6, 5);
    sd_engine_pattern_to(&e6, 0, &pa); sd_engine_pattern_to(&e6, 1, &pb);
    e6.seqb = 1; e6.bpm = 120; e6.seq_run = 1;
    run_ms(&e6, 500 + 125 + 60);                /* a loop on, A on its step 2 */
    CHECK(e6.t[0].seq_shown == 1u, "pattern at the one: A not on step 2 (%u)", e6.t[0].seq_shown);
    for (i = 0; i < SD_PSTEPS; i++) { pa.step[i].note = 74; pb.step[i].note = 38; }
    pa.step[0].note = 76;
    memset(&ob, 0, sizeof ob);
    ob.on = 1; ob.len = 2; ob.xa[0] = 5; ob.xa[1] = 7;
    e6.t[0].pat_wait = 1; e6.t[1].pat_wait = 1; e6.orb_wait = 1;
    sd_engine_orbit(&e6, &ob);
    sd_engine_pattern_to(&e6, 0, &pa); sd_engine_pattern_to(&e6, 1, &pb);
    m = 0; a_was = e6.t[0].seq_shown;
    for (f = 0; f < 2u * SD_FS && m < 4u; f += SD_SUB) {   /* A's notes at steps 3, 4, 1, 2 */
        uint32_t bn;
        memset(o, 0, sizeof o);
        sd_engine_render(&e6, o, SD_SUB);
        bn = cue_note(&e6, 30, 40);
        if (e6.t[0].seq_shown != a_was) {
            a_was = e6.t[0].seq_shown;
            a_n[m++] = cue_note(&e6, 60, 90);
            if (!a_was && !b_at_one) { b_at_one = bn; b_step = e6.t[1].seq_shown; }
        }
        if (bn == 38u && !b_at_one) early = 1;
    }
    CHECK(m == 4u && a_n[0] == 72u && a_n[1] == 72u && a_n[2] == 81u && a_n[3] == 79u,
          "a pattern loaded while it plays: the old to the one, then the new and its ORBIT (A: %u %u %u %u, want 72 72 "
          "81 79)", a_n[0], a_n[1], a_n[2], a_n[3]);
    CHECK(!early && b_at_one == 38u && b_step == 0u && !e6.t[0].pat_wait && !e6.t[1].pat_wait && !e6.orb_wait,
          "B's pattern loaded while it plays: at A's one from its step 1 (early %u, B %u on step %u)", early, b_at_one,
          b_step);
    for (i = 0; i < SD_PSTEPS; i++) pa.step[i].note = 62;   /* an edit: at the next step */
    sd_engine_pattern_to(&e6, 0, &pa);
    a_was = e6.t[0].seq_shown;
    for (f = 0; f < SD_FS && e6.t[0].seq_shown == a_was; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e6, o, SD_SUB); }
    CHECK(cue_note(&e6, 60, 90) == 62u + 5u, "an edit: at the next step, ORBIT still on its step 1 (%u)", cue_note(&e6, 60, 90));
    printf("pattern at the one: A 72 72 | 81 79 (the new and its ORBIT from the one), B from its step 1 there\n");
}

/* A LENGTH changed while it plays (the tracks resync):
 * the master's loop goes back on its LENGTH's grid from START, the other track to the master's next one, from its
 * step 1. A and B at 4: B to 3 for a while and back, then A to 3 and back: after each, the two in step again, and A's
 * step 1 on a multiple of 4 steps from START */
static uint32_t len_apart(SdEngine *e, uint32_t steps, uint32_t *a_off)   /* steps played, B's step not A's */
{
    static int32_t o[2u * SD_SUB];
    uint32_t f, n = 0, apart = 0, was = e->t[0].seq_count;
    for (f = 0; f < 8u * SD_FS && n < steps; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(e, o, SD_SUB);
        if (e->t[0].seq_count != was) {
            was = e->t[0].seq_count;
            n++;
            apart += e->t[1].seq_shown != e->t[0].seq_shown;
            if (a_off && e->t[0].seq_shown == 0u && e->t[0].seq_count % 4u) (*a_off)++;
        }
    }
    return apart;
}
static void test_len_resync(void)
{
    static SdEngine e9;
    SdPattern pa, pb;
    uint32_t i, before, after_b, after_a, a_off = 0;
    sd_pattern_default(&pa); sd_pattern_default(&pb);
    for (i = 0; i < SD_PSTEPS; i++) {
        pa.step[i].type = pb.step[i].type = SD_ST_NOTE;
        pa.step[i].note = 72; pb.step[i].note = 36; pa.step[i].gate = pb.step[i].gate = 50;
    }
    pa.len = pb.len = 4; pa.seg_count = pb.seg_count = 1;
    sd_engine_init(&e9); sd_engine_patch(&e9, &T_GLASS);
    e9.mode = SD_MODE_DUO;
    run_ms(&e9, 5);
    sd_engine_pattern_to(&e9, 0, &pa); sd_engine_pattern_to(&e9, 1, &pb);
    e9.seqb = 1; e9.bpm = 120; e9.seq_run = 1;
    before = len_apart(&e9, 8, 0);
    pb.len = 3; sd_engine_pattern_to(&e9, 1, &pb);     /* B to 3: 5 steps, then back to 4 */
    len_apart(&e9, 5, 0);
    pb.len = 4; sd_engine_pattern_to(&e9, 1, &pb);
    len_apart(&e9, 4, 0);                               /* (its master's next one) */
    after_b = len_apart(&e9, 8, 0);
    pa.len = 3; sd_engine_pattern_to(&e9, 0, &pa);     /* the master to 3: 5 steps, then back to 4 */
    len_apart(&e9, 5, 0);
    pa.len = 4; sd_engine_pattern_to(&e9, 0, &pa);
    len_apart(&e9, 8, 0);                               /* (its grid's next one, then the other's) */
    after_a = len_apart(&e9, 8, &a_off);
    CHECK(!before && !after_b && !after_a && !a_off,
          "LENGTH while it plays: in step again (B apart: %u before, %u after B's change, %u after A's; A's step 1 off "
          "the grid %u times)", before, after_b, after_a, a_off);
    printf("LENGTH while it plays: B back on the master's one, the master back on its grid from START\n");
}

/* RESYNC (SETUP): the tracks back to step 1 at a set length.
 * MASTER: A 4 steps, B 3: B on its step 1 at each of A's ones (OFF: not always). 1 BAR: A 12, B 5: both on step 1 at
 * every 16th step from START, A's own one between; ORBIT counts both kinds of one. 2 BAR, A on 1/16D: its first step
 * after each line (steps 22, 43, 64). Notes: B on 1/8 under A's 3-step MASTER cut in its steps' middles, with TIEs,
 * SLIDEs, a HOLD chord and RATCHETs: never a voice of B's sounding a note B does not hold, none after STOP. Tracks
 * already in step (A 16 steps, B 8, a TIE into step 1, a HOLD, SWING): the sound the same, sample for sample, under
 * every RESYNC. ARP's notes and RADAR's steps on the same sub-blocks with 1 BAR as with OFF (A 12 steps) */
static SdPattern rs_pat(uint32_t len, uint32_t note, uint32_t div)
{
    SdPattern p;
    uint32_t i;
    sd_pattern_default(&p);
    for (i = 0; i < SD_PSTEPS; i++) { p.step[i].type = SD_ST_NOTE; p.step[i].note = (uint8_t)note; p.step[i].gate = 50; }
    p.len = (uint8_t)len; p.div = (uint8_t)div; p.seg_count = 1;
    return p;
}
static void rs_go(SdEngine *e, const SdPattern *pa, const SdPattern *pb, uint32_t mode, uint32_t rs, const SdPatch *pt)
{
    sd_engine_init(e); sd_engine_patch(e, pt ? pt : &T_GLASS);
    e->mode = (uint8_t)mode; e->rs_mode = (uint8_t)rs;
    run_ms(e, 5);
    sd_engine_pattern_to(e, 0, pa); sd_engine_pattern_to(e, 1, pb);
    e->seqb = 1; e->bpm = 120; e->seq_run = 1;
}
static uint32_t rs_stray(const SdEngine *e)    /* a voice of B's sounding a note B does not hold now */
{
    uint32_t i, j, bad = 0;
    const SdSeqT *t = &e->t[1];
    for (i = 0; i < e->nvoices; i++) {
        const SdVoice *v = &e->voice[i];
        if (!v->gate || v->src != SD_SRC_B) continue;
        for (j = 0; j < t->seq_nn && j < 4u && t->seq_note[j] != v->note; j++) {}
        if (!t->seq_note_on || j == t->seq_nn) bad++;
    }
    return bad;
}
static void test_resync(void)
{
    static SdEngine er, eq;
    static int32_t o[2u * SD_SUB], q[2u * SD_SUB];
    SdPattern pa, pb;
    uint32_t f, m, was, ones, b_off, off_apart, lines, a_ok, orb4, dot[3], nd, stray, b_cut, b_on1, gated, diff, r;
    /* MASTER: B at each of A's ones (and OFF, for contrast) */
    for (m = 0; m < 2u; m++) {
        pa = rs_pat(4, 72, 2); pb = rs_pat(3, 36, 2);
        rs_go(&er, &pa, &pb, SD_MODE_DUO, m ? SD_RS_MASTER : SD_RS_OFF, 0);
        was = 0xFFFFFFFFu; ones = b_off = 0;
        for (f = 0; f < 4u * SD_FS; f += SD_SUB) {
            memset(o, 0, sizeof o);
            sd_engine_render(&er, o, SD_SUB);
            if (er.t[0].seq_count == was) continue;
            was = er.t[0].seq_count;
            if (!was || er.t[0].seq_shown) continue;
            ones++;
            b_off += er.t[1].seq_shown != 0u;
        }
        if (m) CHECK(ones >= 7u && !b_off, "RESYNC MASTER: B off its step 1 at %u of A's %u ones", b_off, ones);
        else off_apart = b_off;
    }
    CHECK(off_apart > 0u, "RESYNC OFF: B on its step 1 at every one of A's (a free loop of 3 under 4?)");
    /* 1 BAR: both at every 16th step, A's own one between; ORBIT at each */
    {
        SdOrbit ob;
        pa = rs_pat(12, 72, 2); pb = rs_pat(5, 36, 2);
        rs_go(&er, &pa, &pb, SD_MODE_DUO, SD_RS_BAR1, 0);
        memset(&ob, 0, sizeof ob);
        ob.on = 1; ob.len = 16;
        sd_engine_orbit(&er, &ob);
        was = 0xFFFFFFFFu; lines = a_ok = 0; orb4 = 0xFFu;
        for (f = 0; f < 17u * SD_FS / 2u; f += SD_SUB) {
            uint32_t c;
            memset(o, 0, sizeof o);
            sd_engine_render(&er, o, SD_SUB);
            if (er.t[0].seq_count == was) continue;
            was = c = er.t[0].seq_count;
            if (c % 16u == 0u) { lines++; a_ok += er.t[0].seq_shown == 0u && er.t[1].seq_shown == 0u; }
            else a_ok += er.t[0].seq_shown == c % 16u % 12u && er.t[1].seq_shown == c % 16u % 5u;
            if (c == 32u) orb4 = er.orb_shown;
        }
        CHECK(lines >= 4u && a_ok == was + 1u, "RESYNC 1 BAR: A or B off their steps (%u of %u right, %u lines)", a_ok,
              was + 1u, lines);
        CHECK(orb4 == 4u, "RESYNC 1 BAR: ORBIT on its step %u at the second line (want 4: A's ones at 12 16 28 32)", orb4);
    }
    /* 2 BAR on a dotted DIV: the first step after each line */
    pa = rs_pat(64, 72, 8); pb = rs_pat(64, 36, 8);
    rs_go(&er, &pa, &pb, SD_MODE_DUO, SD_RS_BAR2, 0);
    was = 0xFFFFFFFFu; nd = 0;
    for (f = 0; f < 14u * SD_FS && nd < 3u; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&er, o, SD_SUB);
        if (er.t[0].seq_count == was) continue;
        was = er.t[0].seq_count;
        if (was && !er.t[0].seq_shown) dot[nd++] = was;
    }
    CHECK(nd == 3u && dot[0] == 22u && dot[1] == 43u && dot[2] == 64u,
          "RESYNC 2 BAR on 1/16D: A's step 1 at steps %u %u %u (want 22 43 64)", nd > 0u ? dot[0] : 0u,
          nd > 1u ? dot[1] : 0u, nd > 2u ? dot[2] : 0u);
    /* the notes: B (1/8, TIEs, a SLIDE, a HOLD chord, RATCHETs) cut by A's ones in its steps' middles */
    pa = rs_pat(3, 72, 2); pb = rs_pat(6, 40, 4);
    pb.step[1].type = SD_ST_TIE;
    pb.step[2].type = SD_ST_SLIDE; pb.step[2].note = 43; pb.step[2].gate = 100;
    pb.step[3].chord[0] = 3; pb.step[3].chord[1] = 7; pb.step[3].gate = 100;
    pb.step[4].chord[0] = 3; pb.step[4].chord[1] = 8; pb.step[4].prob |= SD_HOLD; pb.step[4].gate = 100;
    pb.step[5].ratchet = 3; pb.step[5].gate = 100;
    pb.step[0].gate = 100;
    rs_go(&er, &pa, &pb, SD_MODE_POLY, SD_RS_MASTER, 0);
    was = 0xFFFFFFFFu; stray = b_cut = b_on1 = 0;
    for (f = 0; f < 6u * SD_FS; f += SD_SUB) {
        uint32_t bpos = er.t[1].seq_pos_q8, bstep = er.t[1].seq_step_q8;
        memset(o, 0, sizeof o);
        sd_engine_render(&er, o, SD_SUB);
        stray += rs_stray(&er);
        if (er.t[0].seq_count == was) continue;
        was = er.t[0].seq_count;
        if (!was || er.t[0].seq_shown) continue;
        b_on1 += er.t[1].seq_shown == 0u;
        b_cut += bpos + 2u * (SD_SUB << 8) < bstep;   /* (B was in a step's middle) */
    }
    er.seq_run = 0;
    run_ms(&er, 30);
    for (gated = 0, r = 0; r < er.nvoices; r++) gated += er.voice[r].gate;
    CHECK(!stray && !gated && b_cut >= 5u && b_on1 >= 15u,
          "RESYNC's cuts: %u sub-blocks with a note of B's not held, %u voices on after STOP (B cut %u times, on its "
          "step 1 at %u of A's ones)", stray, gated, b_cut, b_on1);
    /* in step already: the same sound under every RESYNC */
    pa = rs_pat(16, 69, 2); pb = rs_pat(8, 45, 2);
    pa.swing = pb.swing = 62;
    pa.step[0].type = SD_ST_TIE; pa.step[15].gate = 100;
    pa.step[5].chord[0] = 4; pa.step[5].gate = 100; pa.step[6].chord[0] = 3; pa.step[6].prob |= SD_HOLD;
    pb.step[0].type = SD_ST_TIE; pb.step[7].gate = 100;
    pb.step[2].type = SD_ST_SLIDE; pb.step[2].note = 47; pb.step[3].ratchet = 2;
    for (diff = 0, r = SD_RS_MASTER; r < SD_RSS; r++) {
        rs_go(&er, &pa, &pb, SD_MODE_DUO, SD_RS_OFF, 0);
        rs_go(&eq, &pa, &pb, SD_MODE_DUO, r, 0);
        for (f = 0; f < 9u * SD_FS; f += SD_SUB) {
            memset(o, 0, sizeof o); memset(q, 0, sizeof q);
            sd_engine_render(&er, o, SD_SUB);
            sd_engine_render(&eq, q, SD_SUB);
            if (memcmp(o, q, sizeof o)) { diff++; break; }
        }
    }
    CHECK(!diff, "RESYNC: tracks already in step sound different under %u of its five", diff);
    /* ARP and RADAR on the grid: with 1 BAR as with OFF */
    {
        static SdPatch pr;
        uint32_t arp_d = 0, tur_d = 0, steps = 0, k;
        pr = T_GLASS;
        pr.tur_set = (uint8_t)(0x80u | 50u);
        pa = rs_pat(12, 72, 2); pb = rs_pat(5, 36, 2);
        rs_go(&er, &pa, &pb, SD_MODE_POLY, SD_RS_OFF, &pr);
        rs_go(&eq, &pa, &pb, SD_MODE_POLY, SD_RS_BAR1, &pr);
        er.arp_on = eq.arp_on = 1;
        er.arp_div = eq.arp_div = 2;
        for (k = 0; k < 2u; k++) { sd_engine_note(&er, 60 + 7 * k, 100); sd_engine_note(&eq, 60 + 7 * k, 100); }
        for (f = 0; f < 6u * SD_FS; f += SD_SUB) {
            uint32_t ao = er.arp_playing, aq = eq.arp_playing, to = er.tur_count, tq = eq.tur_count;
            memset(o, 0, sizeof o); memset(q, 0, sizeof q);
            sd_engine_render(&er, o, SD_SUB);
            sd_engine_render(&eq, q, SD_SUB);
            arp_d += (er.arp_playing && !ao) != (eq.arp_playing && !aq);
            tur_d += (er.tur_count != to) != (eq.tur_count != tq);
            steps += eq.tur_count != tq;
        }
        CHECK(!arp_d && !tur_d && steps > 20u && eq.arp_n == 2u,
              "RESYNC 1 BAR: ARP's notes %u, RADAR's steps %u sub-blocks off OFF's (%u RADAR steps)", arp_d, tur_d, steps);
    }
    printf("RESYNC: MASTER B at A's ones (OFF: off at %u); 1 BAR both at each line, ORBIT %u at the second; 1/16D at "
           "%u %u %u; B cut %u times, no note left; in step the same sound; ARP and RADAR on the grid\n", off_apart, orb4,
           dot[0], dot[1], dot[2], b_cut);
}

/* ORBIT as the song: each step's patterns (the saved ones, e->pats) at the master's one from their step 1, a step's
 * LOOPS, 0 leaving a track as it plays; END STOP stops PLAY at the end; an edit stays till the song moves on */
static void test_song(void)
{
    static SdEngine e7;
    static int32_t o[2u * SD_SUB];
    static SdPattern bank[32];
    SdPattern pa, pb;
    SdOrbit ob;
    uint32_t i, f, a_was = 0xFF, n = 0, an[12], bn[12], stopped_at = 0;
    for (i = 0; i < 3u; i++) {
        sd_pattern_default(&bank[i]);
        bank[i].len = 4; bank[i].seg_count = 1;
    }
    for (i = 0; i < SD_PSTEPS; i++) {
        bank[0].step[i].type = bank[1].step[i].type = bank[2].step[i].type = SD_ST_NOTE;
        bank[0].step[i].note = 60; bank[1].step[i].note = 64; bank[2].step[i].note = 40;
        bank[0].step[i].gate = bank[1].step[i].gate = bank[2].step[i].gate = 50;
    }
    pa = bank[0]; pb = bank[2];
    for (i = 0; i < SD_PSTEPS; i++) { pa.step[i].note = 72; pb.step[i].note = 36; }
    pb.len = 3;
    memset(&ob, 0, sizeof ob);
    ob.on = 1; ob.len = 3;
    ob.pat[0][0] = 1;                           /* step 1: A P01, B as it plays, a loop */
    ob.pat[0][1] = 2; ob.pat[1][1] = 3; ob.loops[1] = 2;   /* step 2: A P02, B P03, two loops */
    /* step 3: both as they play, a loop */
    sd_engine_init(&e7); sd_engine_patch(&e7, &T_GLASS);
    e7.mode = SD_MODE_DUO;
    e7.pats = bank; e7.pats_used = 7u;
    run_ms(&e7, 5);
    sd_engine_pattern_to(&e7, 0, &pa); sd_engine_pattern_to(&e7, 1, &pb);
    sd_engine_orbit(&e7, &ob);
    e7.seqb = 1; e7.bpm = 120; e7.seq_run = 1;
    for (f = 0; f < 12u * SD_FS && n < 9u; f += SD_SUB) {   /* each of A's loops: A's note and B's at A's step 1 */
        memset(o, 0, sizeof o);
        sd_engine_render(&e7, o, SD_SUB);
        if (e7.t[0].seq_shown != a_was) {
            a_was = e7.t[0].seq_shown;
            if (!a_was) { an[n] = cue_note(&e7, 55, 90); bn[n] = cue_note(&e7, 30, 45); n++; }
        }
        if (n == 6u && e7.t[0].seq_shown == 2u && e7.t[0].pat.step[0].note != 62) {   /* an edit, in the song's
                                                   step 2: it stays through its second loop and step 3 (as it plays),
                                                   till step 1 loads P01 again */
            SdPattern ed = bank[1];
            for (i = 0; i < SD_PSTEPS; i++) ed.step[i].note = 62;
            sd_engine_pattern_to(&e7, 0, &ed);
        }
    }
    CHECK(n == 9u && an[0] == 60u && an[1] == 64u && an[2] == 64u && an[3] == 64u && an[4] == 60u && an[5] == 64u &&
          an[6] == 62u && an[7] == 62u && an[8] == 60u,
          "the song, A: %u %u %u %u | %u %u %u %u | %u (want 60 64 64 64 | 60 64 62 62 | 60)", an[0], an[1], an[2], an[3],
          an[4], an[5], an[6], an[7], an[8]);
    CHECK(bn[0] == 36u && bn[1] == 40u && bn[2] == 40u && bn[3] == 40u && bn[4] == 40u,
          "the song, B: %u %u %u %u %u (want 36 40 40 40 40)", bn[0], bn[1], bn[2], bn[3], bn[4]);
    CHECK(e7.t[0].song_n == 1u && e7.t[1].song_n == 3u && e7.t[0].song_seq >= 4u, "the song's loads: A P%02u (%u), B P%02u",
          e7.t[0].song_n, e7.t[0].song_seq, e7.t[1].song_n);
    ob.end = SD_OE_STOP;                        /* END STOP: four loops (1 + 2 + 1), then PLAY stops */
    e7.seq_run = 0; run_ms(&e7, 50);
    sd_engine_orbit(&e7, &ob);
    e7.seq_run = 1;
    for (f = 0; f < 6u * SD_FS && !stopped_at; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e7, o, SD_SUB);
        if (!e7.seq_run) stopped_at = f;
    }
    run_ms(&e7, 50);
    CHECK(stopped_at > 19u * SD_FS / 10u && stopped_at < 2u * SD_FS + SD_FS / 20u && !cue_note(&e7, 30, 90),
          "END STOP: PLAY stopped at %u ms (4 loops of 500 ms each: 2000 ms), a note left %u",
          (uint32_t)((uint64_t)stopped_at * 1000u / SD_FS), cue_note(&e7, 30, 90));
    printf("song: A P01 | P02 x2 | as it plays, B from P03 at A's one; an edit stays till the song moves on; END STOP "
           "at %u ms\n", (uint32_t)((uint64_t)stopped_at * 1000u / SD_FS));
}

static void test_cue(void)
{
    static SdEngine e4;
    static int32_t o[2u * SD_SUB];
    SdPattern pa, pb;
    SdOrbit ob;
    uint32_t i, f, a_was, one_f, b_f, early, a_n[4], m;
    sd_pattern_default(&pa); sd_pattern_default(&pb);
    for (i = 0; i < SD_PSTEPS; i++) {
        pa.step[i].type = pb.step[i].type = SD_ST_NOTE;
        pa.step[i].note = 72; pb.step[i].note = 36; pa.step[i].gate = pb.step[i].gate = 50;
    }
    pa.len = 4; pb.len = 3; pa.seg_count = pb.seg_count = 1;
    sd_engine_init(&e4); sd_engine_patch(&e4, &T_GLASS);
    e4.mode = SD_MODE_DUO;
    run_ms(&e4, 5);
    sd_engine_pattern_to(&e4, 0, &pa); sd_engine_pattern_to(&e4, 1, &pb);
    e4.t[1].mute = 1;
    e4.seqb = 1; e4.bpm = 120; e4.seq_run = 1;
    run_ms(&e4, 125 + 60);                      /* A on its step 2 (125 ms a 16th) */
    CHECK(e4.t[0].seq_shown == 1u, "A not on step 2 (%u)", e4.t[0].seq_shown);
    e4.t[1].mute = 0;                           /* B ON: in at A's one, 315 ms on */
    a_was = e4.t[0].seq_shown; one_f = b_f = 0; early = 0;
    for (f = 0; f < SD_FS && !(one_f && b_f); f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e4, o, SD_SUB);
        if (!one_f && a_was && !e4.t[0].seq_shown) one_f = f + 1u;
        if (cue_note(&e4, 30, 40)) { if (!b_f) b_f = f + 1u; if (!one_f) early = 1; }
        a_was = e4.t[0].seq_shown;
    }
    CHECK(!early && one_f && b_f == one_f && e4.t[1].seq_shown == 0u && e4.t[1].in,
          "SEQ B ON: in at A's one (%u frames on), its first note at %u, B's step %u", one_f, b_f, e4.t[1].seq_shown);
    CHECK(one_f > 5000u, "SEQ B ON: A's one came too soon (%u frames)", one_f);
    /* ORBIT on at A's step 2: A's notes as they were till the one, then ORBIT's step 1 (+7), a loop on its step 2 (+5) */
    memset(&ob, 0, sizeof ob);
    ob.len = 2; ob.xa[0] = 7; ob.xa[1] = 5;
    run_ms(&e4, 125 + 60);
    CHECK(e4.t[0].seq_shown == 1u, "ORBIT: A not on step 2 (%u)", e4.t[0].seq_shown);
    ob.on = 1;
    sd_engine_orbit(&e4, &ob);
    m = 0; a_was = e4.t[0].seq_shown;
    for (f = 0; f < 2u * SD_FS && m < 4u; f += SD_SUB) {   /* A's notes at steps 3, 4, 1 and 1 a loop on */
        static const uint8_t WANT[4] = {2, 3, 0, 0};
        memset(o, 0, sizeof o);
        sd_engine_render(&e4, o, SD_SUB);
        if (e4.t[0].seq_shown != a_was) {
            a_was = e4.t[0].seq_shown;
            if (a_was == WANT[m]) a_n[m++] = cue_note(&e4, 60, 90);
        }
    }
    CHECK(m == 4u && a_n[0] == 72u && a_n[1] == 72u && a_n[2] == 79u && a_n[3] == 77u && e4.orb_live,
          "ORBIT on: in at A's one (steps 3, 4, 1, 1 a loop on: %u %u %u %u)", a_n[0], a_n[1], a_n[2], a_n[3]);
    ob.on = 0;
    sd_engine_orbit(&e4, &ob);
    run_ms(&e4, 5);
    CHECK(!e4.orb_live && !e4.t[0].orb_x, "ORBIT off: not at once");
    /* MASTER B (3 steps, 375 ms a loop): A ON at B's step 2 silent till B's one, then its step 1 there; ORBIT's steps
       at B's ones; back to A */
    run_ms(&e4, 500);
    e4.master = 1;
    e4.t[0].mute = 1;
    run_ms(&e4, 20);
    while (e4.t[1].seq_shown != 1u) run_ms(&e4, 5);
    run_ms(&e4, 30);
    e4.t[0].mute = 0;
    a_was = e4.t[1].seq_shown; one_f = b_f = 0; early = 0;
    for (f = 0; f < SD_FS && !(one_f && b_f); f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e4, o, SD_SUB);
        if (!one_f && a_was && !e4.t[1].seq_shown) one_f = f + 1u;
        if (cue_note(&e4, 60, 90)) { if (!b_f) b_f = f + 1u; if (!one_f) early = 1; }
        a_was = e4.t[1].seq_shown;
    }
    CHECK(!early && one_f && b_f == one_f && e4.t[0].seq_shown == 0u && e4.t[0].in && e4.lead == 1u,
          "MASTER B, SEQ A ON: in at B's one (%u frames on), its first note at %u, A's step %u", one_f, b_f, e4.t[0].seq_shown);
    ob.on = 1;
    sd_engine_orbit(&e4, &ob);
    m = 0; a_was = e4.orb_shown;
    for (f = 0; f < 2u * SD_FS && m < 3u; f += SD_SUB) {   /* ORBIT's next steps: each at B's one */
        memset(o, 0, sizeof o);
        sd_engine_render(&e4, o, SD_SUB);
        if (e4.orb_live && e4.orb_shown != a_was) {
            a_was = e4.orb_shown;
            a_n[m++] = e4.t[1].seq_shown;
        }
        if (!e4.orb_live) a_was = 0xFFu;
    }
    CHECK(m == 3u && !a_n[0] && !a_n[1] && !a_n[2] && f < SD_FS * 3u / 2u,
          "MASTER B: ORBIT's steps at B's ones (B's step %u %u %u, %u frames for three)", a_n[0], a_n[1], a_n[2], f);
    e4.master = 0;
    run_ms(&e4, 5);
    CHECK(e4.lead == 0u && e4.t[0].in && e4.t[1].in, "MASTER A again: not at once");
    printf("cue: SEQ B ON in at A's one, its step 1 there; ORBIT on from A's one, its step 1; MASTER B: A ON in at B's "
           "one (%u frames on), ORBIT's steps at B's ones\n", one_f);
}

/* RADAR to PITCH, quantized to SEQ A's key first: a held A3 under RADAR (CHANGE 50, its own
 * DEST PITCH at 60 %, and a MOD slot RADAR -> PITCH): every tick the oscillators sit a whole number of semitones from
 * the same engine without it, on a note of A minor (A's default pattern), several of them; an off-scale key (A#3)
 * lands in the scale too; CHROM: whole semitones */
static void test_tq(void)
{
    static SdEngine eq, er;
    static int32_t o[2u * SD_SUB];
    SdPatch pt = T_GLASS, pr;
    uint32_t f, k, seen = 0, ticks = 0, out = 0, sc, notes;
    double worst = 0;
    for (sc = 0; sc < 2u; sc++) {               /* A minor; then CHROM */
        for (k = 0; k < 2u; k++) {              /* A3, then A#3 */
            uint32_t key = k ? 58u : 57u;
            SdPattern a;
            sd_pattern_default(&a);
            if (sc) a.scale = SD_SC_CHROM;
            pt = T_GLASS;
            memset(pt.mod, 0, sizeof pt.mod);
            pt.tur_set = 0x80u | 50u; pt.tur_ld = 8u; pt.tur_dst = SD_MD_PITCH; pt.tur_amt = 60;
            pt.mod[0] = (SdModSlot){SD_MS_TUR, SD_MD_PITCH, 8000};
            pr = pt; pr.tur_amt = 0; pr.mod[0].amt = 0;   /* (the same RADAR, nothing to PITCH) */
            sd_engine_init(&eq); sd_engine_init(&er);
            sd_engine_patch(&eq, &pt); sd_engine_patch(&er, &pr);
            sd_engine_pattern(&eq, &a); sd_engine_pattern(&er, &a);
            run_ms(&eq, 5); run_ms(&er, 5);
            sd_engine_note(&eq, key, 100); sd_engine_note(&er, key, 100);
            for (f = 0; f < 3u * SD_FS; f += SD_SUB) {
                double st, d;
                int32_t n;
                memset(o, 0, sizeof o); sd_engine_render(&eq, o, SD_SUB);
                memset(o, 0, sizeof o); sd_engine_render(&er, o, SD_SUB);
                if (!eq.bank[0].osc[0].inc || !er.bank[0].osc[0].inc) continue;
                st = 12.0 * log2((double)eq.bank[0].osc[0].inc / er.bank[0].osc[0].inc);
                n = (int32_t)lround(st);
                d = fabs(st - n);
                if (d > worst) worst = d;
                n += (int32_t)key;
                if (!sc && !(SD_SCALE_MASK[SD_SC_MINOR] >> (uint32_t)((n - 45 + 120) % 12) & 1u)) out++;
                if (n >= 30 && n < 62) seen |= 1u << (n - 30);
                ticks++;
            }
        }
    }
    for (notes = 0, k = 0; k < 32u; k++) notes += seen >> k & 1u;
    CHECK(ticks > 10000u && worst < 0.01 && !out && notes >= 5u,
          "RADAR to PITCH: %u ticks, %.4f semitones off a whole one at worst, %u off A minor, %u notes", ticks, worst, out, notes);
    printf("tq: RADAR to PITCH quantized: %u ticks on whole semitones (%.4f off at worst), all in A minor (off-scale A#3 "
           "too), %u notes; CHROM whole semitones\n", ticks, worst, notes);
}

/* ARP on the grid (not from the moment the keys went down, up to half a step off the beat): while SEQ A plays,
 * every ARP note within a sub-block of the grid from START at 1/16,
 * 1/16T, 1/16D and 1/64, after 60 s too and after a new hand (whose first may come late, as played, by under a
 * quarter of a step); a hand just after a point plays at once, a later one waits for the next point; at 1/16 each
 * of SEQ A's steps has ARP's note in the same sub-block */
static void test_arp_grid(void)
{
    static SdEngine ea;
    static int32_t o[2u * SD_SUB];
    static const uint8_t DV[4] = {2, 1, 8, 6};
    uint32_t c, f, worst = 0, first_now = 0, first_wait = 0, a_hits = 0, a_steps = 0;
    for (c = 0; c < 5u; c++) {
        uint32_t d = DV[c < 4u ? c : 0u], was = 0, wasa = 0, first = 1,
                 press = (c == 4u ? 22050u + 3000u : 22050u + 600u) / SD_SUB * SD_SUB,   /* (600 frames after a
                                                   16th: under a quarter of one; 3000: over) */
                 again = (20u * SD_FS + 7777u) / SD_SUB * SD_SUB;
        uint64_t step = (uint64_t)1411200u * SD_SDIV_NUM[d] / SD_SDIV_DEN[d];   /* x 256 frames: 120 BPM (5512.5 a 16th) */
        SdPattern p;
        sd_engine_init(&ea); sd_engine_patch(&ea, &T_GLASS);
        ea.mode = SD_MODE_POLY; ea.bpm = 120;
        sd_pattern_default(&p); sd_engine_pattern(&ea, &p);
        ea.arp_div = d; ea.arp_on = 1; ea.arp_gate = 50;
        run_ms(&ea, 20);
        ea.seq_run = 1;
        for (f = 0; f < 62u * SD_FS; f += SD_SUB) {
            uint32_t k;
            if (f == press || f == again) for (k = 0; k < 3u; k++) sd_engine_note(&ea, 60 + 4 * k, 100);
            if (f == (again - SD_FS / 2u) / SD_SUB * SD_SUB) for (k = 0; k < 3u; k++) sd_engine_note(&ea, 60 + 4 * k, 0);
            memset(o, 0, sizeof o);
            sd_engine_render(&ea, o, SD_SUB);
            {
                uint32_t on = ea.arp_playing && !was;
                if (on) {                       /* a note on: where on the grid (START at this run's frame 0) */
                    uint64_t r = ((uint64_t)f * 256u) % step;
                    uint32_t off = (uint32_t)((r > step / 2u ? step - r : r) >> 8);
                    if (first) { if (c == 4u) first_wait = f - press; else if (!c) first_now = f - press; first = 0; }   /* (1/16:
                                                   600 frames is under a quarter step; at 1/64 it is not) */
                    else if (f != again) { if (off > worst) worst = off; }   /* (a new hand's first may come late,
                                                   as played, by under a quarter of a step: by design) */
                }
                if (c == 0u && ea.t[0].seq_count != wasa) {   /* A's step: ARP's note in the same sub-block */
                    wasa = ea.t[0].seq_count;
                    if (f >= press + 2u * SD_SUB && f < again - SD_FS / 2u) { a_steps++; a_hits += on; }
                }
                was = ea.arp_playing;
            }
        }
    }
    CHECK(worst <= SD_SUB, "ARP off the grid by %u frames", worst);
    CHECK(first_now <= SD_SUB, "a hand just after a grid point waited %u frames", first_now);
    CHECK(first_wait > 1000u, "a hand far from the grid played at once (%u frames)", first_wait);
    CHECK(a_hits * 10u > a_steps * 9u, "ARP's notes not with A's steps: %u of %u", a_hits, a_steps);
    printf("arp grid: every note within %u frames of the grid (1/16, 1/16T, 1/16D, 1/64, 60 s, a new hand); a hand just "
           "after a point at once (%u frames), a later one at the next point (%u frames on); %u of A's %u steps with ARP's\n",
           worst, first_now, first_wait, a_hits, a_steps);
}

/* ARP with A's steps through tempo changes: the grid
 * counted samples, so a tempo that moved left it off A's steps for good; now the master sets it at each pair. 1/16
 * both, TEMPO 120 -> 97 at 7.3 s -> 133 at 15.1 s -> 104.5 (a MIDI clock's drift, as it were) at 22.9 s: A's steps
 * from a second after each change, ARP's note in the same sub-block */
static void test_arp_tempo(void)
{
    static SdEngine ea;
    static int32_t o[2u * SD_SUB];
    static const uint32_t AT[3] = {7300u, 15100u, 22900u}, BPM[3] = {97u, 133u, 104u};
    uint32_t f, k, was = 0, wasa = 0, hits = 0, steps = 0, after = 0xFFFFFFFFu;
    SdPattern p;
    sd_engine_init(&ea); sd_engine_patch(&ea, &T_GLASS);
    ea.mode = SD_MODE_POLY; ea.bpm = 120;
    sd_pattern_default(&p); sd_engine_pattern(&ea, &p);
    ea.arp_div = 2; ea.arp_on = 1; ea.arp_gate = 50;
    run_ms(&ea, 20);
    ea.seq_run = 1;
    for (k = 0; k < 3u; k++) sd_engine_note(&ea, 60 + 4 * k, 100);
    for (f = 0; f < 30u * SD_FS; f += SD_SUB) {
        uint32_t on, ms = (uint32_t)((uint64_t)f * 1000u / SD_FS);
        for (k = 0; k < 3u; k++)
            if (ms == AT[k] || (ms > AT[k] && (uint32_t)((uint64_t)(f - SD_SUB) * 1000u / SD_FS) < AT[k])) {
                ea.bpm = (uint16_t)BPM[k];
                after = f + SD_FS;
            }
        memset(o, 0, sizeof o);
        sd_engine_render(&ea, o, SD_SUB);
        on = ea.arp_playing && !was;
        if (ea.t[0].seq_count != wasa) {        /* A's step: ARP's note in the same sub-block */
            wasa = ea.t[0].seq_count;
            if (after != 0xFFFFFFFFu && f >= after) { steps++; hits += on; }
        }
        was = ea.arp_playing;
    }
    CHECK(steps > 100u && hits * 20u >= steps * 19u, "ARP off A's steps after a tempo change: %u of %u with them", hits, steps);
    printf("arp tempo: through 120 -> 97 -> 133 -> 104 BPM, %u of A's %u steps with ARP's note\n", hits, steps);
}

/* RADAR switched on while it plays: its place in the step was where
 * it had stopped; now it takes the master's grid, each of its 16ths with SEQ A's step, in the same sub-block */
static void test_radar_on_in_play(void)
{
    static SdEngine er;
    static int32_t o[2u * SD_SUB];
    SdPatch p = SD_PATCH[0];
    SdPattern pt;
    uint32_t f, a0, c0, steps = 0, hits = 0, mine = 0;
    p.tur_set = 50u; p.tur_ld = 0;              /* (off; DIV 1/16) */
    sd_engine_init(&er); sd_engine_patch(&er, &p); er.bpm = 120;
    sd_pattern_default(&pt); sd_engine_pattern(&er, &pt);
    er.seq_run = 1;
    run_ms(&er, 1337);                          /* (in the middle of a step) */
    p.tur_set |= 0x80u; sd_engine_patch(&er, &p);   /* on, in PLAY */
    run_ms(&er, 40);
    for (f = 0; f < 4u * SD_FS; f += SD_SUB) {
        a0 = er.t[0].seq_count; c0 = er.tur_count;
        memset(o, 0, sizeof o);
        sd_engine_render(&er, o, SD_SUB);
        mine += er.tur_count != c0;
        if (er.t[0].seq_count != a0) { steps++; hits += er.tur_count != c0; }
    }
    CHECK(steps >= 30u && hits == steps && mine == steps, "RADAR on in PLAY: %u of A's %u steps with its own (%u of its)",
          hits, steps, mine);
    printf("radar on in play: %u of A's %u steps with RADAR's, none between\n", hits, steps);
}

/* The looper with the tempo moved and LENGTH turned while it loops (at 4 BAR the head played a small part of the
 * marked area): the clock set its grid back at each
 * line while the head went on at its own pace, so a loop taken at another tempo played a piece of each bar. Now a loop
 * taken at 120 BPM (LENGTH 4 bars: 8 s, halved to 2 to fit its memory) follows 224 as a tape (pitch with it): its head
 * never jumps, round in the clock's two bars; LENGTH turned to a bar while it loops takes it at once */
static void test_looper_tempo(void)
{
    static SdEngine el;
    static SdSpaceMem lsm;
    static uint8_t lmem[24576];
    SdPatch p = SD_PATCH[0];
    SdPattern pt;
    uint32_t i, prev, step, smin = 4096u, smax = 0, back = 0, wraps = 0, ln2, ln1, smin1 = 4096u, smax1 = 0;
    p.s_dlevel = 20000; p.s_rlevel = 20000;
    sd_engine_init(&el); el.sm = &lsm; sd_engine_looper_borrow(&el, lmem, sizeof lmem); sd_engine_patch(&el, &p);
    el.bpm = 120; sd_pattern_default(&pt); sd_engine_pattern(&el, &pt);
    el.lp_len = SD_LPDIV(14u); el.lp_lvl = 65535; el.lp_arm = 1; el.seq_run = 1;
    el.lp_tape = 1;                             /* (TAPE: the head at the tempo's pace; BEATS: test_looper_beats) */
    run_ms(&el, 9000); el.lp_on = 1; run_ms(&el, 1500);
    ln2 = el.sp.pln;
    el.bpm = 224; run_ms(&el, 1500);            /* (the new tempo: a line's correction once) */
    prev = el.lp_at;
    for (i = 0; i < 200u; i++) {                /* 10 s, a look each 50 ms: 2 bars at 224 are 2.14 s, 96 a look */
        run_ms(&el, 50);
        step = (el.lp_at - prev) & 4095u;
        if (step > 2048u) back++;
        else { smin = step < smin ? step : smin; smax = step > smax ? step : smax; }
        if (el.lp_at < prev) wraps++;
        prev = el.lp_at;
    }
    el.lp_len = SD_LPDIV(12u);                  /* LENGTH turned to a bar */
    run_ms(&el, 500);
    ln1 = el.sp.pln;
    prev = el.lp_at;
    for (i = 0; i < 40u; i++) {                 /* 2 s: a bar at 224 is 1.07 s, 191 a look */
        run_ms(&el, 50);
        step = (el.lp_at - prev) & 4095u;
        if (step > 2048u) back++;
        else { smin1 = step < smin1 ? step : smin1; smax1 = step > smax1 ? step : smax1; }
        prev = el.lp_at;
    }
    CHECK(!back && smin >= 80u && smax <= 112u && wraps >= 4u && wraps <= 5u,
          "the looper at a new tempo: %u steps back, %u .. %u a look (96), round %u times in 10 s (4.7)", back, smin, smax, wraps);
    CHECK(ln1 * 2u >= ln2 - 1024u && ln1 * 2u <= ln2 + 1024u && smin1 >= 160u && smax1 <= 225u,
          "LENGTH turned while it loops: %u of the two bars' %u, %u .. %u a look (191)", ln1, ln2, smin1, smax1);
    printf("looper, the tempo 120 -> 224 as it loops: no step back, %u .. %u a look of 96, round %u times in 10 s; LENGTH "
           "turned to a bar: half the two bars (%u of %u), %u .. %u a look\n", smin, smax, wraps, ln1, ln2, smin1, smax1);
}

/* BEATS and TAPE (LOOPER's TOOLS K4: the loop's pitch with the BPM or not): a bar's loop taken
 * at 120, the tempo then 90. BEATS: the head at its own speed (its pitch), taken to the grid at each of the loop's 16ths,
 * never more than a third of one off it (120 / 90 - 1), round with the clock (and at 160: a quarter, 1 - 120 / 160);
 * TAPE: the head at 3/4 of its speed, on the grid all the while */
static void test_looper_beats(void)
{
    static SdEngine el;
    static SdSpaceMem lsm;
    static uint8_t lmem[24576];
    SdPatch p = SD_PATCH[0];
    SdPattern pt;
    static const uint8_t BPM2[3] = {90, 90, 160}, TAPE[3] = {0, 1, 0};
    uint32_t mode, i, own[3], ticks[3], jumps[3], rounds[3], far[3], sl[3], was, prev;
    p.s_dlevel = 20000; p.s_rlevel = 20000;
    for (mode = 0; mode < 3u; mode++) {
        sd_engine_init(&el); el.sm = &lsm; sd_engine_looper_borrow(&el, lmem, sizeof lmem); sd_engine_patch(&el, &p);
        el.bpm = 120; sd_pattern_default(&pt); sd_engine_pattern(&el, &pt);
        el.lp_len = SD_LPDIV(12u); el.lp_lvl = 65535; el.lp_arm = 1; el.seq_run = 1; el.lp_tape = TAPE[mode];
        run_ms(&el, 6000); el.lp_on = 1; run_ms(&el, 1000);
        el.bpm = BPM2[mode]; run_ms(&el, 3000); /* (the new tempo: the clock's line once) */
        own[mode] = ticks[mode] = jumps[mode] = rounds[mode] = far[mode] = 0;
        sl[mode] = el.sp.pln / 16u;
        was = el.sp.pbl; prev = el.lp_at;
        for (i = 0; i < 1600u; i++) {           /* 8 s, a look each 5 ms: 48 16ths at 90, 3 rounds (85 and 5 at 160) */
            uint32_t hd;
            int32_t d;
            run_ms(&el, 5);
            hd = el.sp.pbl ? el.sp.pk1 : el.sp.pk;
            d = sd_lp_near(el.sp.pG[1], hd, el.sp.pln);
            d = d < 0 ? -d : d;
            if ((uint32_t)d > far[mode]) far[mode] = (uint32_t)d;
            ticks[mode]++;
            if (el.sp.lt.adv == (TAPE[mode] ? 3072 : 4096)) own[mode]++;
            if (el.sp.pbl && !was) jumps[mode]++;
            was = el.sp.pbl;
            if (prev > 3072u && el.lp_at < 1024u) rounds[mode]++;
            prev = el.lp_at;
        }
    }
    CHECK(own[0] * 10u >= ticks[0] * 9u && jumps[0] >= 40u && jumps[0] <= 52u && far[0] * 5u < sl[0] * 2u && rounds[0] == 3u,
          "BEATS at a new tempo: the head at its own speed %u of %u looks, %u slices taken (48), at most %u off the grid "
          "(a 16th %u: 1/3 of it, 120 / 90 - 1), round %u times (3)", own[0], ticks[0], jumps[0], far[0], sl[0], rounds[0]);
    CHECK(own[1] * 10u >= ticks[1] * 9u && jumps[1] == 0u && far[1] < 1024u && rounds[1] == 3u,
          "TAPE at a new tempo: the head at 3/4 %u of %u looks, %u slices taken (none), at most %u off the grid, round %u "
          "times (3)", own[1], ticks[1], jumps[1], far[1], rounds[1]);
    CHECK(own[2] * 10u >= ticks[2] * 9u && jumps[2] >= 78u && jumps[2] <= 88u && far[2] * 10u < sl[2] * 3u && rounds[2] == 5u,
          "BEATS at a faster tempo: the head at its own speed %u of %u looks, %u slices taken (85), at most %u off the grid "
          "(a 16th %u: a quarter of it), round %u times (5)", own[2], ticks[2], jumps[2], far[2], sl[2], rounds[2]);
    printf("looper, 120 -> 90 BPM: BEATS its pitch kept, %u slices taken in 8 s, never %u%% of a 16th off the grid, round "
           "%u times; TAPE at 3/4, no slice, round %u times; BEATS at 160: %u slices, %u%% at most, round %u times\n",
           jumps[0], far[0] * 100u / sl[0], rounds[0], rounds[1], jumps[2], far[2] * 100u / sl[2], rounds[2]);
}

/* DISTROY's loop let go when nothing plays (overtones left feeding in DIST): its
 * FDBK at the top on COLOSSUS (driven bands, PHAT) rings on by itself; a second after the last voice it is gone, and the
 * next note has the loop back */
static int32_t dl_peak(SdEngine *e, uint32_t ms)  /* the output's largest |sample| over the next ms */
{
    static int32_t o[2u * 256u];
    uint32_t f, i;
    int32_t pk = 0;
    for (f = 0; f < ms * (SD_FS / 1000u); f += 256u) {
        memset(o, 0, sizeof o);
        sd_engine_render(e, o, 256u);
        for (i = 0; i < 512u; i++) { int32_t a = o[i] < 0 ? -o[i] : o[i]; if (a > pk) pk = a; }
    }
    return pk;
}
static void test_distroy_letgo(void)
{
    static SdEngine ed;
    SdPatch p = SD_PATCH[SD_P_COLOSSUS];
    int32_t ring, gone, back;
    p.d_fb = 65535; p.s_rlevel = 0; p.s_dlevel = 0; p.r_mix = 0; p.sub_lvl = 0;   /* (DISTROY alone after the voice) */
    sd_engine_init(&ed); sd_engine_patch(&ed, &p);
    sd_engine_note(&ed, 43, 120); run_ms(&ed, 400); sd_engine_note(&ed, 43, 0);
    while (!sd_engine_silent(&ed)) run_ms(&ed, 10);
    ring = dl_peak(&ed, 300);                   /* the voice gone: the loop still rings (as it may) */
    run_ms(&ed, 900);
    gone = dl_peak(&ed, 500);
    sd_engine_note(&ed, 43, 120); run_ms(&ed, 50);
    back = ed.d.fb;
    CHECK(gone < 8 && back > 0, "DISTROY's loop after the voices: %d ringing, %d a second on (want under 8), FB %d with "
          "the next note", ring, gone, back);
    printf("distroy let go: the loop %d just after the last voice, %d a second on, its FB back with a note\n", ring, gone);
}

/* DISTROY after SPACE: with SPACE off where it stands
 * changes nothing, bit for bit; with SPACE on the reverb goes into it (another sound); after the release it never rests
 * while SPACE's tail sounds (its input), and both rest in the end */
static uint32_t dlp_next, dlp_bad;
static int dlp_post(void *ev, uint32_t b)       /* (the plate's hand-over hook: run at once, the blocks counted) */
{
    dlp_bad += b != dlp_next;
    dlp_next = b + 1u;
    sd_plate_job((SdEngine *)ev, b);
    return 1;
}
static int dlp_join(void *ev) { (void)ev; return 0; }
static void test_distroy_last(void)
{
    static SdEngine ex;
    static int32_t a[SD_FS], b[SD_FS], o[2u * SD_SUB];
    SdPatch p = SD_PATCH[SD_P_COLOSSUS];
    uint32_t i, t, k, gap = 0;
    double dif = 0, tot = 0;
    p.r_mix = 0; p.sub_lvl = 0; p.d_fb = 0; p.s_dlevel = 0; p.s_rlevel = 0;
    for (k = 0; k < 4u; k++) {                  /* 0, 1: SPACE off, before and last; 2, 3: SPACE on */
        if (k == 2u) {
            for (i = 0; i < SD_FS; i++) if (a[i] != b[i]) break;
            CHECK(i == SD_FS, "DISTROY last with SPACE off changed the sound (frame %u)", i / 2u);
            p.s_time = 9000; p.s_mode = 0; p.s_fb = 30000; p.s_dtone = 65535; p.s_dlevel = 40000;   /* (as SPACE's rest
                                                   test: COLOSSUS's own TONE parks its echoes' filter at -8, a floor) */
            p.s_size = 65535; p.s_decay = 30000; p.s_rtone = 50000; p.s_rlevel = 40000;
        }
        memset(&tsm, 0, sizeof tsm);
        sd_engine_init(&ex); ex.sm = &tsm;
        p.d_xover = (uint8_t)((p.d_xover & SD_DX_LR4) | (k & 1u ? SD_DX_LAST : 0u));
        sd_engine_patch(&ex, &p); sd_engine_note(&ex, 45, 110);
        run(&ex, k & 1u ? b : a, SD_FS / 2u, 256);
    }
    for (i = 0; i < SD_FS; i++) { double d = (double)a[i] - b[i]; dif += d * d; tot += (double)a[i] * a[i]; }
    CHECK(10 * log10(dif / tot + 1e-12) > -40, "DISTROY last sounds as before it: %.1f dB apart", 10 * log10(dif / tot + 1e-12));
    sd_engine_note(&ex, 45, 0);                 /* (last, SPACE on) */
    for (t = 0; t < 30000u && !(ex.d.rest && ex.sp.rest); t++) {
        memset(o, 0, sizeof o);
        sd_engine_render(&ex, o, SD_SUB);
        gap += ex.d.rest && ex.sp.on && !ex.sp.rest;
    }
    CHECK(!gap && ex.d.rest && ex.sp.rest, "DISTROY last: %u sub-blocks resting while SPACE sounded; at rest %d %d",
          gap, ex.d.rest, ex.sp.rest);
    for (k = 0; k < 2u; k++) {                  /* the plate's blocks handed over after DISTROY (last: the second
                                                   core's half of it first): in order, none skipped, the same sound */
        memset(&tsm, 0, sizeof tsm);
        sd_engine_init(&ex); ex.sm = &tsm;
        if (k) { ex.pl_post = dlp_post; ex.pl_join = dlp_join; dlp_next = dlp_bad = 0; }
        sd_engine_patch(&ex, &p); sd_engine_note(&ex, 45, 110);
        run(&ex, k ? b : a, SD_FS / 2u, 100);   /* (calls of 100 frames: sub-blocks split) */
    }
    for (i = 0; i < SD_FS; i++) if (a[i] != b[i]) break;
    CHECK(i == SD_FS && !dlp_bad && dlp_next >= 80u, "DISTROY last, the plate handed over after it: frame %u differs, "
          "%u blocks out of order, %u handed over", i / 2u, dlp_bad, dlp_next);
    printf("distroy last: the same with SPACE off, %.1f dB apart with it on; both rest %.1f s after the release, "
           "DISTROY never before SPACE\n", 10 * log10(dif / tot + 1e-12), t * SD_SUB / (double)SD_FS);
}

/* STOP stops ARP (it went on playing): a held list silent while
 * stopped, again at START; a key put down while stopped plays it */
static uint32_t arp_ons(SdEngine *e, uint32_t ms)  /* ARP's notes begun in the next ms */
{
    static int32_t o[2u * SD_SUB];
    uint32_t f, n = 0, was = e->arp_playing;
    for (f = 0; f < ms * (SD_FS / 1000u); f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(e, o, SD_SUB);
        n += e->arp_playing && !was;
        was = e->arp_playing;
    }
    return n;
}
/* ARP and the transport: a held list (HOLD) plays on through STOP, in time on the FM-1's own tempo (each note a
 * step after the one before, to a sub-block, across STOP), and START puts its first note on the one (that sub-block),
 * then on in steps; a key while stopped plays from the key */
static uint32_t ao_at[96], ao_note[96], ao_n;
static void arp_times(SdEngine *e, uint32_t ms, uint32_t *f0)   /* ARP's notes begun in the next ms: when (frames), which */
{
    static int32_t o[2u * SD_SUB];
    uint32_t f, ages;
    for (f = 0; f < ms * (SD_FS / 1000u); f += SD_SUB) {
        ages = e->ages;
        memset(o, 0, sizeof o);
        sd_engine_render(e, o, SD_SUB);
        if (e->ages != ages && e->voice[e->m_last].src == SD_SRC_ARP && ao_n < 96u) {
            ao_at[ao_n] = *f0; ao_note[ao_n++] = e->arp_cur;
        }
        *f0 += SD_SUB;
    }
}
static void test_arp_stop(void)
{
    static SdEngine ea;
    SdPattern p;
    uint32_t k, f0 = 0, i0, i1, i2, fs, step, bad = 0, worst = 0, key;
    sd_engine_init(&ea); sd_engine_patch(&ea, &T_GLASS);
    ea.mode = SD_MODE_POLY; ea.bpm = 120;
    sd_pattern_default(&p); sd_engine_pattern(&ea, &p);
    ea.arp_div = 2; ea.arp_on = 1; ea.arp_gate = 50; ea.arp_hold = 1;
    run_ms(&ea, 20);
    ea.seq_run = 1;
    for (k = 0; k < 3u; k++) sd_engine_note(&ea, 60 + 4 * k, 100);
    run_ms(&ea, 30);
    for (k = 0; k < 3u; k++) sd_engine_note(&ea, 60 + 4 * k, 0);   /* (HOLD: the list stays) */
    ao_n = 0;
    arp_times(&ea, 1000, &f0);
    i0 = ao_n;
    ea.seq_run = 0;                             /* STOP */
    arp_times(&ea, 1000, &f0);
    i1 = ao_n;
    ea.seq_run = 1;                             /* START */
    fs = f0;
    arp_times(&ea, 1000, &f0);
    i2 = ao_n;
    step = ea.arp_step_q8 >> 8;
    for (k = 1; k < i2; k++) {                  /* a step apart, each (START's first: wherever it falls) */
        uint32_t d = ao_at[k] - ao_at[k - 1u], e = d > step ? d - step : step - d;
        if (k == i1) continue;
        if (e > SD_SUB) bad++;
        if (e > worst) worst = e;
    }
    ea.seq_run = 0; run_ms(&ea, 20);
    ea.arp_hold = 0; sd_engine_let(&ea); run_ms(&ea, 20);
    sd_engine_note(&ea, 67, 100);               /* a key, stopped: it plays from the key */
    key = arp_ons(&ea, 1000);
    printf("arp stop: %u notes a second playing, %u after STOP, %u after START (its first at %d frames of the one, "
           "note %u), %u from a key stopped; each a step (%u frames) after the one before, %u frames off at most\n",
           i0, i1 - i0, i2 - i1, i2 > i1 ? (int)(ao_at[i1] - fs) : -1, i2 > i1 ? ao_note[i1] : 0u, key, step, worst);
    CHECK(i0 >= 6u && i1 - i0 >= 6u && i2 - i1 >= 6u && key >= 6u,
          "ARP and STOP: %u notes a second playing, %u stopped, %u after START, %u from a key stopped", i0, i1 - i0,
          i2 - i1, key);
    CHECK(!bad, "ARP through STOP and START: %u notes off their step (by %u frames at most)", bad, worst);
    CHECK(i2 > i1 && ao_at[i1] == fs && ao_note[i1] == 60u,
          "START: ARP's first note at %d frames of the one, note %u (not its first, 60)",
          i2 > i1 ? (int)(ao_at[i1] - fs) : -1, i2 > i1 ? ao_note[i1] : 0u);
}

/* MIDI clock out (the app sends clko_*): 24 a quarter while the FM-1 keeps the tempo, a START with the master's
 * one (its pulse the first), none while a clock comes in */
static void test_clock_out(void)
{
    static SdEngine ec;
    static int32_t o[2u * SD_SUB];
    SdPattern p;
    uint32_t f, n0, s0, n1, bpm;
    sd_engine_init(&ec); sd_engine_patch(&ec, &T_GLASS);
    sd_pattern_default(&p); sd_engine_pattern(&ec, &p);
    for (bpm = 90; bpm <= 150u; bpm += 30u) {
        ec.bpm = (uint16_t)bpm; ec.seq_run = 0;
        for (f = 0; f < SD_FS / 10u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&ec, o, SD_SUB); }
        n0 = ec.clko_n; s0 = ec.clko_starts;
        ec.seq_run = 1;
        for (f = 0; f < 4u * SD_FS; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&ec, o, SD_SUB); }
        n1 = ec.clko_n - n0;
        CHECK(ec.clko_starts - s0 == 1u, "clock out at %u BPM: %u STARTs for one PLAY", bpm, ec.clko_starts - s0);
        CHECK(n1 + 1u >= bpm * 24u * 4u / 60u && n1 <= bpm * 24u * 4u / 60u + 2u,
              "clock out at %u BPM: %u pulses in 4 s, %u due", bpm, n1, bpm * 24u * 4u / 60u);
        printf("clock out: %u BPM, %u pulses in 4 s (24 a quarter: %u), one START\n", bpm, n1, bpm * 24u * 4u / 60u);
    }
    ec.clk_on = 1;                              /* following a clock: none out */
    n0 = ec.clko_n;
    for (f = 0; f < SD_FS / 2u; f += SD_SUB) { ec.clk_on = 1; ec.clk_since = 0; memset(o, 0, sizeof o); sd_engine_render(&ec, o, SD_SUB); }
    CHECK(ec.clko_n == n0, "clock out while a clock comes in: %u pulses", ec.clko_n - n0);
}

/* REC writes what is heard (never back in another octave): a key under a transpose
 * (GLO's and ORBIT's, -24..+24 in all) goes in so the step plays that key again; CHROM every note, IN KEY every note
 * of A's scale (C minor), on both tracks; no transpose: the key as it is */
static void test_rec_note(void)
{
    static SdEngine e5;                         /* (zeroed: only the tracks' transposes and A's pattern are read) */
    static const int32_t SPLIT[3][2] = {{1, 0}, {0, 1}, {2, -1}};   /* x as GLO's, ORBIT's, both */
    uint32_t trk, key, n, bad = 0, tried = 0;
    int32_t x, s;
    sd_pattern_default(&e5.t[0].pat);
    e5.t[0].pat.step[0].note = 60; e5.t[0].pat.scale = SD_SC_MINOR;
    for (key = 0; key < 2u; key++)
        for (trk = 0; trk < 2u; trk++)
            for (x = -24; x <= 24; x++)
                for (s = 0; s < 3; s++) {
                    SdSeqT *t = &e5.t[trk];
                    int32_t xa = s == 2 ? x / 2 : x * SPLIT[s][0], xb = x - xa;
                    e5.xkey = (uint8_t)key;
                    t->xpose = (int8_t)xa; t->orb_x = (int8_t)xb; t->tur_deg = 0;
                    for (n = 36; n <= 96u; n++) {
                        if (key && sd_scale_note(60, SD_SC_MINOR, sd_scale_degree(60, SD_SC_MINOR, n)) != n) continue;
                        tried++;
                        if (sd_seq_xn(&e5, t, sd_seq_rec_note(&e5, t, n)) != n) bad++;
                    }
                }
    e5.t[0].xpose = 0; e5.t[0].orb_x = 0;
    CHECK(bad == 0, "REC under a transpose: %u of %u notes play back as another", bad, tried);
    CHECK(sd_seq_rec_note(&e5, &e5.t[0], 61) == 61, "REC, no transpose: the key as it is");
    e5.xkey = 0; e5.t[1].xpose = 12; e5.t[1].orb_x = 0;
    CHECK(sd_seq_rec_note(&e5, &e5.t[1], 72) == 60, "REC on B an octave up (CHROM): C5 goes in as C4");
    printf("rec: under every transpose -24..+24 (GLO's, ORBIT's, both; IN KEY and CHROM; A and B) the step plays the "
           "key (%u notes)\n", tried);
}

/* ORBIT: the steps on SEQ A's ones, XPOSE A moving the line, a lane to XM jumping or gliding, a macro's
 * change, nothing when it is off, the pattern never rewritten */
static void orbit_run(SdEngine *e, const SdPattern *p, const SdOrbit *o, uint32_t loops, uint8_t *notes, int32_t *xm,
                      int32_t *xm_mid)
{   /* each loop of A (4 steps): the note at its first step, XM there and half way through it */
    static int32_t out[2u * SD_SUB];
    uint32_t n = 0, f = 0, last = 0xFFFFFFFFu;
    SdPatch pt = T_GLASS;
    pt.xm = 30000;
    sd_engine_init(e);
    sd_engine_patch(e, &pt);
    sd_engine_pattern(e, p);
    if (o) sd_engine_orbit(e, o);
    e->bpm = 120;
    e->seq_run = 1;
    while (n < loops && f < 60u * SD_FS) {
        memset(out, 0, sizeof out);
        sd_engine_render(e, out, SD_SUB);
        f += SD_SUB;
        if (e->t[0].seq_on && e->t[0].seq_count != last) {
            last = e->t[0].seq_count;
            if (e->t[0].seq_shown == 0u) { notes[n] = e->voice[e->m_last].note; xm[n] = e->patch.xm; }
            if (e->t[0].seq_shown == 2u) xm_mid[n++] = e->patch.xm;
        }
    }
}
static void test_orbit(void)
{
    static SdEngine e3;
    SdPattern p, p0;
    SdOrbit o;
    uint8_t nt[16];
    int32_t xm[16], xmm[16];
    uint32_t k;
    sd_pattern_default(&p);
    p.len = 4;
    p.seg_count = 1;
    for (k = 0; k < 4u; k++) { p.step[k].note = 60; p.step[k].type = SD_ST_NOTE; }
    p0 = p;
    memset(&o, 0, sizeof o);
    CHECK(!o.on && SD_ORB_LEN(&o) == 4u && SD_ORB_LOOPS(&o, 0) == 1u && SD_ORB_LOOPS(&o, 15) == 1u,
          "ORBIT's zero: off, 4 steps, a loop each");
    o.len = 3;                                  /* off: the line as it is */
    o.xa[1] = 5; o.xa[2] = 7;
    orbit_run(&e3, &p, &o, 7, nt, xm, xmm);
    CHECK(nt[0] == 60 && nt[1] == 60 && nt[2] == 60 && nt[3] == 60, "ORBIT off moved the notes (%u %u %u)", nt[0], nt[1], nt[2]);
    o.on = 1;                                   /* on: C, F, G, C ... a loop each */
    orbit_run(&e3, &p, &o, 7, nt, xm, xmm);
    CHECK(nt[0] == 60 && nt[1] == 65 && nt[2] == 67 && nt[3] == 60 && nt[4] == 65 && nt[6] == 60,
          "ORBIT XPOSE A: %u %u %u %u %u %u %u", nt[0], nt[1], nt[2], nt[3], nt[4], nt[5], nt[6]);
    CHECK(!memcmp(&e3.t[0].pat, &p0, sizeof p0), "ORBIT rewrote the pattern");
    for (k = 0; k < SD_ORB_STEPS; k++) o.loops[k] = 2;   /* two loops a step */
    orbit_run(&e3, &p, &o, 6, nt, xm, xmm);
    CHECK(nt[0] == 60 && nt[1] == 60 && nt[2] == 65 && nt[3] == 65 && nt[4] == 67, "ORBIT LOOPS 2: %u %u %u %u %u",
          nt[0], nt[1], nt[2], nt[3], nt[4]);
    memset(o.loops, 0, sizeof o.loops);         /* a lane to XM, jumping: 0, +50 %, -50 % */
    o.xa[1] = o.xa[2] = 0;
    o.dst[0] = SD_MD_XM; o.lane[0][1] = 50; o.lane[0][2] = -50;
    orbit_run(&e3, &p, &o, 4, nt, xm, xmm);
    CHECK(xm[0] == 30000 && xm[1] > 30000 + 10000 && xm[2] < 30000 - 10000 && xmm[0] == xm[0],
          "ORBIT lane, jumping: XM %d %d %d (mid %d)", xm[0], xm[1], xm[2], xmm[0]);
    o.glide = SD_OG_L1;                         /* gliding: half way through step 1, half way to +50 % */
    orbit_run(&e3, &p, &o, 4, nt, xm, xmm);
    CHECK(xmm[0] > 30000 + 4000 && xmm[0] < xm[1], "ORBIT lane, gliding: XM %d, half way %d, then %d", xm[0], xmm[0], xm[1]);
    o.glide = 0; o.dst[0] = 0;                  /* MUTATE +99 on step 2: XM up there */
    o.mac[0][1] = 99;
    orbit_run(&e3, &p, &o, 4, nt, xm, xmm);
    CHECK(xm[0] == 30000 && xm[1] > 30000 + 5000 && xm[2] == 30000, "ORBIT MUTATE: XM %d %d %d", xm[0], xm[1], xm[2]);
    printf("orbit: off by default; XPOSE A C F G a loop each, two with LOOPS 2; a lane jumping and gliding; MUTATE a "
           "step's; the pattern untouched\n");
}

/* SUB (a sub oscillator that follows A, B or the root, an octave under): off, the engine as it
 * was, sample for sample; on, a tone an octave under the note (and none at the note's own octave from it); under a
 * chord its lowest note; ROOT the key's root under the note; B silent where only A plays; it dies away with the note;
 * SHAPE TRI adds its third harmonic; clean after the FX */
static double sub_bin(const int32_t *x, uint32_t n, double hz)   /* a frequency's level in the left channel, dBFS */
{
    double c = 2.0 * cos(2.0 * M_PI * hz / SD_FS), s0, s1 = 0, s2 = 0;
    uint32_t i;
    for (i = 0; i < n; i++) { s0 = x[2u * i] / 32768.0 + c * s1 - s2; s2 = s1; s1 = s0; }
    return 10.0 * log10((s1 * s1 + s2 * s2 - c * s1 * s2) * 4.0 / ((double)n * n) + 1e-20);
}
static void test_sub(void)
{
    static SdEngine e1;
    static int32_t a[2u * SD_FS], b[2u * SD_FS];
    SdPatch p = SD_PATCH_SINE;
    uint32_t i, n = SD_FS / 2u, same = 1;
    double f60 = 440.0 * pow(2.0, (60 - 69) / 12.0), on, off, low, tri3, sin3, root, bsil, tail;
    p.lv = 1;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, a, n, 256);
    p.sub_shape = 100; p.sub_src = SD_SUB_ROOT;  /* (all but LEVEL: still off) */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
    for (i = 0; i < 2u * n; i++) same &= a[i] == b[i];
    CHECK(same, "SUB at LEVEL 0 changed the sound");
    off = sub_bin(a + SD_FS / 4u, n / 2u, f60 / 2.0);
    p.sub_shape = 0; p.sub_src = SD_SUB_KEYS; p.sub_lvl = 65535;   /* (the keys: A and B their tracks' only since
                                                   2026-11-25) */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
    on = sub_bin(b + SD_FS / 4u, n / 2u, f60 / 2.0);
    sin3 = sub_bin(b + SD_FS / 4u, n / 2u, f60 * 1.5);
    CHECK(on > -16.0 && on - off > 40.0, "SUB on: %.1f dBFS an octave under C4 (off %.1f)", on, off);
    p.fx_off = SD_FX_SUB;                       /* EDIT off: its settings kept, silent */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
    CHECK(sub_bin(b + SD_FS / 4u, n / 2u, f60 / 2.0) < off + 3.0, "SUB switched off still sounds");
    p.fx_off = 0;
    p.sub_shape = 100;                          /* TRI: its third harmonic up */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
    tri3 = sub_bin(b + SD_FS / 4u, n / 2u, f60 * 1.5);
    CHECK(tri3 > sin3 + 6.0, "SUB TRI: its third harmonic %.1f dBFS, the sine's %.1f", tri3, sin3);
    p.sub_shape = 0;
    e1.mode = SD_MODE_POLY;                     /* a chord: under its lowest note */
    sd_engine_init(&e1); e1.mode = SD_MODE_POLY; sd_engine_patch(&e1, &p); run_ms(&e1, 30);
    sd_engine_note(&e1, 67, 100); sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 64, 100); run(&e1, b, n, 256);
    low = sub_bin(b + SD_FS / 4u, n / 2u, f60 / 2.0);
    CHECK(low > on - 6.0 && sub_bin(b + SD_FS / 4u, n / 2u, 440.0 * pow(2.0, (55 - 69) / 12.0)) < low - 20.0,
          "SUB under a chord: %.1f dBFS under C4, its lowest (G2 too?)", low);
    p.sub_src = SD_SUB_ROOT;                    /* ROOT: the key's root at or under E4, an octave under */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 64, 100); run(&e1, b, n, 256);
    {
        uint32_t rp = sd_pat_key(sd_key_pat(&e1)) % 12u, r = 64u - (64u + 12u - rp) % 12u - 12u;
        root = sub_bin(b + SD_FS / 4u, n / 2u, 440.0 * pow(2.0, ((int)r - 69) / 12.0));
        CHECK(root > -16.0, "SUB ROOT: %.1f dBFS at MIDI %u (the key's root under E4, an octave down)", root, r);
    }
    p.sub_src = SD_SUB_B;                       /* B: SEQ B's, silent under the keys */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
    bsil = sub_bin(b + SD_FS / 4u, n / 2u, f60 / 2.0);
    CHECK(bsil < off + 3.0, "SUB on B sounds under the keys' note: %.1f dBFS", bsil);
    {                                           /* who SUB follows (SUB on A lay under the
                                                   keys' notes too): A while SEQ A plays its notes only (and the
                                                   keys REC writes into it), stopped the keys too; KEYS, ARP */
        SdVoice v;
        uint32_t ok = 1;
        memset(&v, 0, sizeof v);
        sd_engine_init(&e1);
        v.src = SD_SRC_HAND; ok &= (uint32_t)sd_sub_hears(&e1, SD_SUB_A, &v);   /* stopped: the keys, as before */
        e1.seq_run = 1; e1.t[0].seq_on = 1;
        ok &= (uint32_t)!sd_sub_hears(&e1, SD_SUB_A, &v);   /* A playing: not the keys */
        e1.rec_trk = 0; ok &= (uint32_t)sd_sub_hears(&e1, SD_SUB_A, &v);   /* but the keys REC writes into A */
        e1.rec_trk = 0xFF; v.src = SD_SRC_A; ok &= (uint32_t)sd_sub_hears(&e1, SD_SUB_A, &v);
        ok &= (uint32_t)!sd_sub_hears(&e1, SD_SUB_KEYS, &v);
        v.src = SD_SRC_ARP; ok &= (uint32_t)(!sd_sub_hears(&e1, SD_SUB_A, &v) && sd_sub_hears(&e1, SD_SUB_ARP, &v));
        v.src = SD_SRC_HAND; ok &= (uint32_t)(sd_sub_hears(&e1, SD_SUB_KEYS, &v) && !sd_sub_hears(&e1, SD_SUB_B, &v) &&
                                             !sd_sub_hears(&e1, SD_SUB_ARP, &v));
        CHECK(ok, "SUB follows the wrong voices (A while SEQ A plays, KEYS, ARP)");
    }
    p.sub_src = SD_SUB_KEYS;                    /* the note let go: it dies away with it */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run_ms(&e1, 300);
    sd_engine_note(&e1, 60, 0); run_ms(&e1, 2000); run(&e1, b, n / 4u, 256);
    tail = sub_bin(b, n / 4u, f60 / 2.0);
    CHECK(tail < on - 40.0, "SUB 2 s after its note: %.1f dBFS (on %.1f)", tail, on);
    {                                           /* OCTAVE (+/- 3): three
                                                   under, one over; past 4 kHz down till it is not */
        double d3, u1, u0, hi, hi0;
        p.sub_oct = -2;
        sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
        d3 = sub_bin(b + SD_FS / 4u, n / 2u, f60 / 8.0);
        CHECK(d3 > -16.0 && d3 - sub_bin(a + SD_FS / 4u, n / 2u, f60 / 8.0) > 40.0, "SUB OCTAVE -3: %.1f dBFS at C1", d3);
        p.sub_oct = 2;
        sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 60, 100); run(&e1, b, n, 256);
        u1 = sub_bin(b + SD_FS / 4u, n / 2u, f60 * 2.0); u0 = sub_bin(a + SD_FS / 4u, n / 2u, f60 * 2.0);
        CHECK(u1 > -16.0 && u1 - u0 > 30.0, "SUB OCTAVE +1: %.1f dBFS at C5 (without it %.1f)", u1, u0);
        p.sub_oct = 4;                          /* +3 over C8: 33 kHz, down to C7 (2.1 kHz) */
        sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 108, 100); run(&e1, b, n, 256);
        hi = sub_bin(b + SD_FS / 4u, n / 2u, 440.0 * pow(2.0, (96 - 69) / 12.0));
        p.sub_lvl = 0;
        sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 108, 100); run(&e1, b, n, 256);
        hi0 = sub_bin(b + SD_FS / 4u, n / 2u, 440.0 * pow(2.0, (96 - 69) / 12.0));
        CHECK(hi > -20.0 && hi - hi0 > 30.0, "SUB OCTAVE +3 over C8: %.1f dBFS at C7, under 4 kHz (without it %.1f)", hi, hi0);
        p.sub_lvl = 65535; p.sub_oct = 0;
        printf("sub: OCTAVE -3 %.1f dBFS at C1, +1 %.1f at C5, +3 over C8 down to C7 %.1f\n", d3, u1, hi);
    }
    printf("sub: off the same sample for sample; on %.1f dBFS an octave under C4, TRI's third %.1f over the sine's, a "
           "chord's lowest, ROOT, B silent under A, gone with its note\n", on, tri3 - sin3);
}

/* REACTOR's stage count (a sound locked to one stage without copying it to all six): at one stage POS and the
 * stage clock change nothing; at
 * two POS's whole turn spans stages 1 and 2 (its top end is stage 2, not 6) */
static void test_reactor_stages(void)
{
    static SdEngine e1;
    static int32_t a[SD_FS], b[SD_FS], c[SD_FS];
    SdPatch p = SD_DPATCH[SD_D_VOWEL];
    uint32_t i, n = SD_FS / 2u, same = 1, diff = 0, two = 1;
    p.lv = 1; p.r_div = 0; p.r_slew = 0;
    p.r_track = (uint8_t)((p.r_track & 0x8Fu) | 1u << 4);   /* one stage */
    p.r_pos = 0;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 57, 100); run(&e1, a, n, 256);
    p.r_pos = 1535;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 57, 100); run(&e1, b, n, 256);
    for (i = 0; i < 2u * n && i < SD_FS; i++) same &= a[i] == b[i];
    p.r_pos = 0; p.r_div = 1;                   /* the clock at every step: nowhere to go */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 57, 100); run(&e1, b, n, 256);
    for (i = 0; i < 2u * n && i < SD_FS; i++) same &= a[i] == b[i];
    CHECK(same, "REACTOR at one stage: POS or its clock still moved it");
    p.r_div = 0; p.r_pos = 1535;                /* six: POS at its top is stage 6 */
    p.r_track &= 0x8Fu;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 57, 100); run(&e1, b, n, 256);
    for (i = 0; i < 2u * n && i < SD_FS; i++) diff += a[i] != b[i];
    CHECK(diff > 1000u, "REACTOR at six stages: POS at its top sounds as stage 1 (%u samples differ)", diff);
    p.r_track = (uint8_t)((p.r_track & 0x8Fu) | 2u << 4);   /* two: POS's top is stage 2, as POS on stage 2 of six */
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 57, 100); run(&e1, b, n, 256);
    p.r_track &= 0x8Fu; p.r_pos = 256;
    sd_engine_init(&e1); sd_engine_patch(&e1, &p); sd_engine_note(&e1, 57, 100); run(&e1, c, n, 256);
    for (i = 0; i < 2u * n && i < SD_FS; i++) two &= b[i] == c[i];
    CHECK(two, "REACTOR at two stages: POS at its top is not stage 2");
    printf("reactor stages: one stage, POS and the clock change nothing; two, POS's top is stage 2; six as before\n");
}

/* The gain staging (no big jumps in level as knobs shape the sound, nor hard ducking on the master, the rise in
 * intensity kept), on tools/sd_loud.h's phrase and
 * meter (tools/sd_gain.c: every knob on every patch). DISTROY's DRIVE adds a little, never a jump (+7 .. +15 dB before);
 * the Reactor's DRIVE past 1x and BP6's RES likewise; a patch from before moved onto the make-ups sounds as it did; the
 * factory patches as loud as each other (their loudest 400 ms at -11 LUFS; the percussive three, PLUCKS, STARDUST
 * and PRISM, lower, their attacks under the limiter), the output limiter and DISTROY's safety idle on them as they are */
static void test_gain_staging(void)
{
    static SdEngine e3;
    static SdSpaceMem m3;
    static const SdPatch *const DP[3] = {&SD_PATCH[SD_P_DISTROY], &SD_DPATCH[SD_D_SPLIT], &SD_DPATCH[SD_D_COMET]};
    static const char *const DPN[3] = {"DISTROY", "SPLIT", "COMET"};
    uint32_t i, k;
    double lo = 99, hi = -99, grx = 0, dlx = 0, dr[3];
    for (i = 0; i < 3u; i++) {                  /* DISTROY's DRIVE, all four bands, 0 -> 100 % */
        SdPatch p = *DP[i];
        Meas a, b;
        sd_patch_levels(&p);
        for (k = 0; k < 4u; k++) p.d_gain[k] = 0;
        a = sd_loud(&e3, &m3, &p);
        for (k = 0; k < 4u; k++) p.d_gain[k] = 65535;
        b = sd_loud(&e3, &m3, &p);
        dr[i] = b.lufs - a.lufs;
        CHECK(dr[i] > 0.5 && dr[i] < 9.0, "gain staging: %s's DRIVE 0 -> 100 %% %+.1f dB (want +0.5 .. +9: more, no jump)",
              DPN[i], dr[i]);
    }
    {                                           /* the Reactor's DRIVE 1x -> 4x (CHORDS, BP12); BP6's RES 0 -> 100 % */
        SdPatch p = SD_DPATCH[SD_D_CHORDS];
        Meas a, b;
        sd_patch_levels(&p);
        p.r_drive = 16384; a = sd_loud(&e3, &m3, &p);
        p.r_drive = 65535; b = sd_loud(&e3, &m3, &p);
        CHECK(b.lufs - a.lufs > -1.0 && b.lufs - a.lufs < 4.0, "gain staging: the Reactor's DRIVE 1x -> 4x %+.1f dB "
              "(want -1 .. +4)", b.lufs - a.lufs);
        p = SD_DPATCH[SD_D_ORBITAL];
        sd_patch_levels(&p);
        p.r_res = 0; a = sd_loud(&e3, &m3, &p);
        p.r_res = 65535; b = sd_loud(&e3, &m3, &p);
        CHECK(b.lufs - a.lufs > 0.5 && b.lufs - a.lufs < 12.5, "gain staging: ORBITAL's RES 0 -> 100 %% (BP6) %+.1f dB "
              "(want +0.5 .. +12.5; +16 before: a resonance building up is its sound too)", b.lufs - a.lufs);
    }
    {                                           /* a patch from before (lv 0) moved: each band where it sounded */
        SdPatch p = SD_PATCH[SD_P_DISTROY], q = p;
        sd_patch_levels(&q);
        for (k = 0; k < 4u; k++) {
            double was = sd_law(p.d_level[k]), now = sd_law(q.d_level[k]) * sd_dbq14(sd_dmk(q.d_type[k], q.d_gain[k], k)) / 16384.0;
            CHECK(fabs(now / was - 1.0) < 0.025, "gain staging: DISTROY's band %u moved to %.3f of its level (want within "
                  "0.2 dB: the dB steps' grain)", k + 1u, now / was);
        }
        CHECK(q.lv == 1u && p.lv == 0u, "gain staging: the factory's patches are from before (lv %u), moved to lv %u", p.lv, q.lv);
        p = SD_PATCH[SD_P_STRINGS]; sd_patch_levels(&p);
        q = SD_DPATCH[SD_D_ORBITAL]; sd_patch_levels(&q);
        CHECK(p.lv == 3u && q.lv == 1u, "gain staging: STRINGS keeps RES as it was (lv %u, its stage levels at the top), "
              "ORBITAL takes the make-up (lv %u)", p.lv, q.lv);
    }
    for (i = 0; i < SD_PATCHES; i++) {          /* the factory's, as they are */
        Meas m = sd_loud(&e3, &m3, &SD_PATCH[i]);
        int perc = i == SD_P_PLUCKS || i == SD_P_STARDUST || i == SD_P_TICKER;
        if (!perc) { lo = m.mmax < lo ? m.mmax : lo; hi = m.mmax > hi ? m.mmax : hi; }
        grx = m.gr_max > grx ? m.gr_max : grx;
        dlx = m.dlim_max > dlx ? m.dlim_max : dlx;
        CHECK(perc ? m.mmax > -23.0 && m.mmax < -10.0 : m.mmax > -12.5 && m.mmax < -9.5, "gain staging: %s at %.1f LUFS "
              "(its loudest 400 ms; want -11 +-1.5, the percussive -23 .. -10)", SD_PATCH_NAME[i], m.mmax);
        CHECK(m.gr_max < 4.5 && m.dlim_max < 1.0, "gain staging: %s as it is: the output limiter %.1f dB deep, DISTROY's "
              "safety %.1f", SD_PATCH_NAME[i], m.gr_max, m.dlim_max);
    }
    printf("gain staging: DRIVE 0 -> 100 %% %+.1f %+.1f %+.1f dB (DISTROY SPLIT COMET); the factory's %.1f .. %.1f LUFS "
           "(the percussive three lower), the output limiter at most %.1f dB deep, DISTROY's safety %.1f\n", dr[0], dr[1],
           dr[2], lo, hi, grx, dlx);
}

/* The output's limiter (STRINGS' POLY chord at velocity 127 flattened 9 % of its samples, the macros and
 * slots at full up to a fifth of them on 20 patches): the chord now never past its ceiling, a quiet note untouched (the
 * gain open, the output the input 64 frames later). Since the make-ups and TRIM (2026-11-21) STRINGS no longer reaches
 * it: the chord here at TRIM's top (+18 dB) */
static void test_limiter(void)
{
    static SdEngine e2;
    static int32_t o[2u * 2048u];
    uint32_t t, i, flat = 0;
    int32_t pk = 0, gmin = 32768, g1;
    sd_engine_init(&e2);
    {
        SdPatch hot = SD_PATCH[SD_P_STRINGS];
        hot.trim = SD_TRIM_HI;
        sd_engine_patch(&e2, &hot);
    }
    e2.mode = SD_MODE_POLY;
    run_ms(&e2, 20);
    sd_engine_note(&e2, 48, 127); sd_engine_note(&e2, 55, 127); sd_engine_note(&e2, 60, 127); sd_engine_note(&e2, 63, 127);
    for (t = 0; t < 60u; t++) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e2, o, 2048u);
        for (i = 0; i < 2u * 2048u; i++) { int32_t a = abs(o[i]); if (a > pk) pk = a; flat += a >= 32767; }
        if (e2.lim_own < gmin) gmin = e2.lim_own;
    }
    CHECK(pk <= SD_LIM_T + SD_LIM_T / 100 && !flat && gmin < 32768, "the limiter: STRINGS' chord at %d (ceiling %d), %u "
          "samples flat, its gain down to %d", pk, SD_LIM_T, flat, gmin);
    g1 = gmin;
    sd_engine_init(&e2);
    sd_engine_patch(&e2, &T_GLASS);
    run_ms(&e2, 20);
    sd_engine_note(&e2, 60, 60);
    for (t = 0, gmin = 32768; t < 20u; t++) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e2, o, 2048u);
        if (e2.lim_own < gmin) gmin = e2.lim_own;
    }
    CHECK(gmin == 32768, "the limiter acted on a quiet note (gain %d)", gmin);
    printf("limiter: STRINGS' POLY chord at velocity 127 peaks %.3f x full scale, none flat (the gain down to %.1f dB); "
           "a quiet note untouched\n", pk / 32768.0, 20.0 * log10(g1 / 32768.0));
}

/* RADAR: a modulation source in the patch. Off by default; CHANGE 0 a locked loop of LENGTH steps;
 * DEST XM moves the patch's XM in steps; NOTES moves SEQ A's notes in the scale and never rewrites the pattern */
/* DISTROY at the rate (d.lite, 2026-11-21: the FM-1 with one core left): every patch with DISTROY that sounds, a
 * chord held, about as loud as at twice the rate, inside full scale, as late (the onset within four frames, 0.1 ms: a
 * fixed threshold crossed by a slightly other signal; GROWL 3 dB up by its TRIM crosses it 3 apart), and some not the same signal (those shaping their top bands at the
 * rate: SOFT HARD FOLD; NONE and CRUSH were at the rate already); lite 0 is the engine as ever */
static void test_distroy_lite(void)
{
    static SdEngine e1, e2;
    static int32_t a[2u * SD_FS], b[2u * SD_FS];
    uint32_t pi, i, n = SD_FS, tested = 0, differ = 0;
    for (pi = 0; pi < SD_PATCHES; pi++) {
        SdPatch p = SD_PATCH[pi];
        double ea = 0, eb = 0, dd = 0;
        int32_t pk = 0;
        uint32_t fa = 0, fb = 0;
        if (p.fx_off & SD_FX_DISTROY || !p.d_mix) continue;
        sd_engine_init(&e1); sd_engine_init(&e2);
        sd_engine_patch(&e1, &p); sd_engine_patch(&e2, &p);
        e2.d.lite = 1;
        sd_engine_note(&e1, 45, 120); sd_engine_note(&e2, 45, 120);
        sd_engine_note(&e1, 57, 100); sd_engine_note(&e2, 57, 100);
        run(&e1, a, n, 256);
        run(&e2, b, n, 256);
        for (i = 0; i < 2u * n; i++) {
            int32_t v = b[i] < 0 ? -b[i] : b[i];
            if (v > pk) pk = v;
            if (!fa && (a[i] > 300 || a[i] < -300)) fa = i / 2u + 1u;
            if (!fb && (b[i] > 300 || b[i] < -300)) fb = i / 2u + 1u;
            if (i >= n / 2u) { ea += (double)a[i] * a[i]; eb += (double)b[i] * b[i]; dd += (double)(a[i] - b[i]) * (a[i] - b[i]); }
        }
        CHECK(pk <= 32767, "DISTROY lite, %s: peak %d past full scale", SD_PATCH_NAME[pi], pk);
        if (ea < 1e9) continue;                 /* (a patch quiet on this chord: nothing to compare) */
        CHECK(eb > ea * 0.5 && eb < ea * 2.0, "DISTROY lite, %s: %.2f of the energy at x2 (want 0.5 .. 2)",
              SD_PATCH_NAME[pi], eb / ea);
        CHECK(fa + 4u >= fb && fb + 4u >= fa, "DISTROY lite, %s: the onset at frame %u, at x2 %u (not as late)",
              SD_PATCH_NAME[pi], fb, fa);
        differ += dd > 0;
        tested++;
    }
    CHECK(tested >= 5u && differ >= 3u, "DISTROY lite: %u patches compared, %u of them changed", tested, differ);
}

static void test_radar(void)
{
    static SdEngine e1;
    static int32_t o[2u * SD_SUB];
    SdPatch pt = T_GLASS;
    SdPattern p, p0;
    uint32_t k, f, last, xmax = 0, xmin = 65535;
    int32_t vals[64];
    uint8_t notes[64];
    CHECK(!SD_TUR_ON(&pt) && SD_TUR_LEN(&pt) == 16u && SD_TUR_DIV(&pt) == 2u, "RADAR's zero: off, LENGTH 16, 1/16");
    /* a locked loop: CHANGE 0, LENGTH 5, every 16th: the output repeats every 5 steps (once the 8 bits it reads are
       all the loop's: 3 steps in) */
    pt.tur_set = 0x80u; pt.tur_ld = 5u; pt.tur_dst = SD_MD_XM; pt.tur_amt = 50; pt.xm = 32768;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &pt);
    e1.bpm = 120;
    for (k = 0, f = 0, last = e1.tur_count; k < 40u && f < 20u * SD_FS; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.tur_count != last) { last = e1.tur_count; vals[k++] = e1.tur_out; }
        if (e1.patch.xm > xmax) xmax = e1.patch.xm;
        if (e1.patch.xm < xmin) xmin = e1.patch.xm;
    }
    CHECK(k == 40u, "RADAR stepped %u times in 20 s", k);
    {
        uint32_t same = 1, varied = 0;
        for (k = 8; k < 40u; k++) same &= vals[k] == vals[k - 5u];
        for (k = 4; k < 8u; k++) varied |= vals[k] != vals[3];
        CHECK(same && varied, "CHANGE 0: not a loop of 5 (same %u, varied %u)", same, varied);
    }
    CHECK(xmax > 32768u + 3000u && xmin < 32768u - 3000u, "DEST XM at 50 %%: XM moved only %u .. %u", xmin, xmax);
    /* CHANGE 100: locked as at 0 (2026-11-21; it was the inverse each pass, a loop of twice LENGTH) */
    pt.tur_set = 0x80u | 100u;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &pt);
    for (k = 0, f = 0, last = e1.tur_count; k < 40u && f < 20u * SD_FS; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.tur_count != last) { last = e1.tur_count; vals[k++] = e1.tur_out; }
    }
    {
        uint32_t same = 1;
        for (k = 8; k < 40u; k++) same &= vals[k] == vals[k - 5u];
        CHECK(same, "CHANGE 100: not locked, a loop of 5");
    }
    /* locked, STOP and PLAY: from START the same loop from its 1 again (LOCK let go after STOP
       and PLAY; it came round from wherever it had stopped) */
    {
        int32_t v1[10], v2[10];
        uint32_t n1, n2, same = 1;
        pt.tur_set = 0x80u;
        sd_engine_init(&e1);
        sd_engine_patch(&e1, &pt);
        e1.bpm = 120;
        e1.seq_run = 1;
        for (n1 = 0, f = 0, last = e1.tur_count; n1 < 10u && f < 10u * SD_FS; f += SD_SUB) {
            memset(o, 0, sizeof o);
            sd_engine_render(&e1, o, SD_SUB);
            if (e1.tur_count != last) { last = e1.tur_count; v1[n1++] = e1.tur_out; }
        }
        for (k = 0, f = 0; k < 7u && f < 10u * SD_FS; f += SD_SUB) {   /* 17 steps in all: not where it began */
            memset(o, 0, sizeof o);
            sd_engine_render(&e1, o, SD_SUB);
            if (e1.tur_count != last) { last = e1.tur_count; k++; }
        }
        e1.seq_run = 0;
        for (f = 0; f < SD_FS / 2u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
        e1.seq_run = 1;
        last = e1.tur_count;
        for (n2 = 0, f = 0; n2 < 10u && f < 10u * SD_FS; f += SD_SUB) {
            memset(o, 0, sizeof o);
            sd_engine_render(&e1, o, SD_SUB);
            if (e1.tur_count != last) { last = e1.tur_count; v2[n2++] = e1.tur_out; }
        }
        for (k = 3; k < 10u && k < n1 && k < n2; k++) same &= v1[k] == v2[k];   /* (from its 4th: the 8 bits read all
                                                   the loop's, as above) */
        if (!same) for (k = 0; k < 10u; k++) printf("  %u: %d %d\n", k, v1[k], v2[k]);
        CHECK(n1 == 10u && n2 == 10u && same, "LOCK: after STOP and PLAY not the same loop from its 1 (%u, %u steps)", n1, n2);
    }
    /* CHANGE 60 and 40: the same chance (the middle the most) */
    pt.tur_set = 0x80u | 60u;
    CHECK(SD_TUR_FLIP(&pt) == 40u && (pt.tur_set = 0x80u | 40u, SD_TUR_FLIP(&pt) == 40u), "SEARCH 60 and 40: not both 40 %%");
    /* off: nothing moves */
    pt.tur_set = 25u;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &pt);
    last = e1.tur_count;
    for (f = 0; f < 2u * SD_FS; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
    CHECK(e1.tur_count == last && e1.patch.xm == e1.base.xm, "RADAR off still stepped or moved XM");
    /* NOTES: SEQ A's notes move in the scale (C minor), the pattern stays as written */
    sd_pattern_default(&p);
    for (k = 0; k < 16u; k++) { p.step[k].note = 60; p.step[k].type = SD_ST_NOTE; }
    p.scale = SD_SC_MINOR;
    p0 = p;
    pt.tur_set = 0x80u | 30u; pt.tur_ld = 16u; pt.tur_dst = SD_TD_NOTES; pt.tur_amt = 50;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &pt);
    sd_engine_pattern(&e1, &p);
    e1.bpm = 120;
    e1.seq_run = 1;
    for (k = 0, f = 0, last = 0xFFFFFFFFu; k < 48u && f < 30u * SD_FS; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.t[0].seq_on && e1.t[0].seq_count != last) { last = e1.t[0].seq_count; notes[k++] = e1.voice[e1.m_last].note; }
    }
    {
        uint32_t moved = 0, inscale = 1;
        for (k = 0; k < 48u; k++) {
            moved += notes[k] != 60u;
            inscale &= (SD_SCALE_MASK[SD_SC_MINOR] >> ((notes[k] + 12u - 60u % 12u) % 12u)) & 1u;
            CHECK(notes[k] >= 60u - 14u && notes[k] <= 60u + 14u, "NOTES at 50 %%: %u is past +-6 degrees", notes[k]);
        }
        CHECK(moved > 10u && inscale, "NOTES: %u of 48 steps moved, in the scale %u", moved, inscale);
    }
    CHECK(!memcmp(&e1.t[0].pat, &p0, sizeof p0), "NOTES rewrote the pattern");
    printf("radar: off by default; CHANGE 0 a loop of LENGTH, 100 of twice it; DEST XM %u .. %u; NOTES in the scale, "
           "the pattern untouched\n", xmin, xmax);
}

/* RADAR 1 (the first of RADAR 1-4): the bit as a source; its own DESTs on its 1s (AMOUNT +) or 0s (-):
   RESTART, NEXT, SEQ A/B and ARP playing only there, the looper's REPEAT */
static void radar1_run(SdEngine *e1, const SdPatch *pt, const SdPattern *p, uint32_t arp)
{
    sd_engine_init(e1);
    sd_engine_patch(e1, pt);
    if (p) sd_engine_pattern(e1, p);
    e1->bpm = 120;
    if (arp) { e1->arp_on = 1; e1->arp_div = 2; e1->arp_gate = 50; e1->arp_oct = 1; }
    e1->seq_run = 1;
}
/* The softer brake (2026-11-23): an interrupt past its period (e.shed) lets the voice heard least go, a released one
   before a held one, in a short release; one voice alone is never let go */
/* ARP's four new orders (2026-11-23): C E G B held, one octave: IN from both ends in, OUT from the middle out, PEDAL
   the lowest between each, UPx2 each twice */
static void test_arp_orders(void)
{
    static SdEngine e1;
    static int32_t o[2u * SD_SUB];
    static const uint8_t WANT[4][8] = {{60, 71, 64, 67, 60, 71, 64, 67}, {67, 64, 71, 60, 67, 64, 71, 60},
                                       {60, 64, 60, 67, 60, 71, 60, 64}, {60, 60, 64, 64, 67, 67, 71, 71}};
    static const uint8_t MODE[4] = {SD_AM_IN, SD_AM_OUT, SD_AM_PEDAL, SD_AM_UP2};
    uint32_t m, f, n, was, ok = 1;
    for (m = 0; m < 4u; m++) {
        uint8_t got[8] = {0};
        sd_engine_init(&e1);
        e1.mode = SD_MODE_POLY;
        sd_engine_patch(&e1, &T_GLASS);
        for (f = 0; f < SD_FS / 20u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
        e1.arp_on = 1; e1.arp_mode = MODE[m]; e1.arp_div = 2; e1.arp_gate = 50; e1.arp_oct = 1; e1.bpm = 120;
        sd_engine_note(&e1, 60, 100); sd_engine_note(&e1, 64, 100); sd_engine_note(&e1, 67, 100); sd_engine_note(&e1, 71, 100);
        for (f = 0, n = 0, was = 0; f < 3u * SD_FS && n < 8u; f += SD_SUB) {
            memset(o, 0, sizeof o);
            sd_engine_render(&e1, o, SD_SUB);
            if (e1.arp_playing && !was) got[n++] = e1.arp_cur;
            was = e1.arp_playing;
        }
        if (memcmp(got, WANT[m], 8)) {
            ok = 0;
            printf("  ARP %u: %u %u %u %u %u %u %u %u\n", m, got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
        }
    }
    CHECK(ok, "ARP's IN, OUT, PEDAL and UPx2 not in their orders");
    printf("arp orders: IN, OUT, PEDAL and UPx2 as written\n");
}
static void test_shed(void)
{
    static SdEngine e1;
    static int32_t o[2u * SD_SUB];
    SdPatch pt = T_GLASS;
    uint32_t f, i, quiet = SD_VOICES, held = 0;
    pt.e1_a = 0; pt.e1_s = 110; pt.e1_r = 110;  /* (a long release: the released voice would ring for seconds) */
    sd_engine_init(&e1);
    e1.mode = SD_MODE_POLY;
    sd_engine_patch(&e1, &pt);
    for (f = 0; f < SD_FS / 20u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }   /* (POLY in) */
    sd_engine_note(&e1, 57, 100);
    sd_engine_note(&e1, 60, 100);
    sd_engine_note(&e1, 64, 100);
    for (f = 0; f < SD_FS / 4u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
    sd_engine_note(&e1, 60, 0);                 /* C4 released: ringing on */
    for (f = 0; f < SD_FS / 10u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
    for (i = 0; i < SD_VOICES; i++) if (e1.voice[i].note == 60 && e1.voice[i].env1.stage == SD_ENV_RELEASE) quiet = i;
    CHECK(quiet < SD_VOICES, "shed: the released voice not found ringing");
    e1.shed = 1;
    for (f = 0; f < SD_FS / 10u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
    for (i = 0; i < SD_VOICES; i++) held += e1.voice[i].gate && e1.voice[i].env1.stage != SD_ENV_OFF;
    CHECK(quiet < SD_VOICES && e1.voice[quiet].env1.stage == SD_ENV_OFF && held == 2u && e1.shed_n == 1u,
          "shed: the released voice not gone in 100 ms (stage %u), or a held one went (%u held, %u let go)",
          quiet < SD_VOICES ? e1.voice[quiet].env1.stage : 9u, held, e1.shed_n);
    sd_engine_note(&e1, 57, 0);
    e1.shed = 1;                                /* E4 alone now held, A3 released: A3 goes */
    for (f = 0; f < SD_FS / 10u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
    e1.shed = 1;                                /* E4 alone: kept */
    for (f = 0; f < SD_FS / 10u; f += SD_SUB) { memset(o, 0, sizeof o); sd_engine_render(&e1, o, SD_SUB); }
    for (i = 0, held = 0; i < SD_VOICES; i++) held += e1.voice[i].gate && e1.voice[i].env1.stage != SD_ENV_OFF;
    CHECK(held == 1u && e1.shed_n == 2u, "shed: the last voice let go (%u held, %u let go)", held, e1.shed_n);
    printf("shed: on an overrun the released voice goes in 100 ms, the held ones stay, the last one is kept\n");
}
/* TRIG: what restarts each envelope of a note held besides its note (SD_ET_*: RADAR's 1s, a 16th, 8th, 4th, the bar).
   Every factory patch: NOTE for all three (the byte MACRO 4's kind was, zeroed); a held note at 120: ENV 1 on 1/8 four
   restarts a second from where it is, ENV 2 on NOTE none, ENV 3 on BAR one every 2 s; released, none; RADAR: on its 1s
   only */
static void test_env_trig(void)
{
    static SdEngine e1;
    static int32_t o[2u * SD_SUB];
    SdPatch pt = T_GLASS, c;
    uint32_t i, f, n1, n2, n3, low, bad, was1, was2, was3, last;
    for (i = 0, bad = 0; i < SD_PATCHES; i++) {
        c = SD_PATCH[i];
        sd_patch_levels(&c);
        sd_patch_macros(&c);
        bad += c.env_trig != 0u || SD_ETRIG(&c, 0u) || SD_ETRIG(&c, 1u) || SD_ETRIG(&c, 2u);
    }
    CHECK(!bad, "TRIG: every factory patch NOTE (%u not)", bad);
    c = pt; c.lv &= ~4u; c.mac4 = SD_M4_AIR;    /* (one from before: its MACRO 4 moved, the byte NOTE after) */
    sd_patch_macros(&c);
    CHECK(c.env_trig == 0u, "TRIG: a patch from before HOME's MORE reads NOTE (%u)", c.env_trig);
    c.env_trig = sd_etrig_set(sd_etrig_set(sd_etrig_set(0, 0, SD_ET_8), 1, SD_ET_NOTE), 2, SD_ET_BAR);
    CHECK(SD_ETRIG(&c, 0u) == SD_ET_8 && SD_ETRIG(&c, 1u) == SD_ET_NOTE && SD_ETRIG(&c, 2u) == SD_ET_BAR,
          "TRIG: the three in one byte (%u %u %u)", SD_ETRIG(&c, 0u), SD_ETRIG(&c, 1u), SD_ETRIG(&c, 2u));
    pt.lv |= 4u;
    pt.env_trig = c.env_trig;
    pt.e1_a = 40; pt.e1_d = 30; pt.e1_s = 30;   /* (a pluck over SUS 30, its attack 18 ms: each restart heard, from where it
                                                   is: high, not 0) */
    pt.e2_a = 2; pt.e2_d = 30; pt.e2_s = 0;
    pt.e3_a = 2; pt.e3_d = 30; pt.e3_s = 0;
    sd_engine_init(&e1);
    sd_engine_patch(&e1, &pt);
    e1.bpm = 120;
    e1.seq_run = 0;                             /* (stopped: the grid runs on, the key held alone) */
    sd_engine_note(&e1, 60, 100);
    for (f = 0, n1 = n2 = n3 = low = 0, was1 = was2 = was3 = 1; f < 4u * SD_FS; f += SD_SUB) {
        const SdVoice *v = &e1.voice[e1.m_last];
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (f < SD_FS / 4u) { was1 = v->env1.stage == SD_ENV_ATTACK; was2 = v->env2.stage == SD_ENV_ATTACK;
                              was3 = v->env3.stage == SD_ENV_ATTACK; continue; }
        if (v->env1.stage == SD_ENV_ATTACK && !was1) { n1++; low += v->env1.lvl >= SD_ONE / 8; }
        n2 += v->env2.stage == SD_ENV_ATTACK && !was2;
        n3 += v->env3.stage == SD_ENV_ATTACK && !was3;
        was1 = v->env1.stage == SD_ENV_ATTACK; was2 = v->env2.stage == SD_ENV_ATTACK; was3 = v->env3.stage == SD_ENV_ATTACK;
    }
    CHECK(n1 >= 14u && n1 <= 16u && !n2 && n3 >= 1u && n3 <= 2u && low == n1,
          "TRIG held, 3.75 s at 120: ENV 1 on 1/8 %u restarts (15), %u from where it was (not 0), ENV 2 on NOTE %u (0), "
          "ENV 3 on BAR %u (1..2)", n1, low, n2, n3);
    sd_engine_note(&e1, 60, 0);
    for (f = 0, n1 = 0, was1 = 0; f < SD_FS; f += SD_SUB) {
        const SdVoice *v = &e1.voice[e1.m_last];
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        n1 += v->env1.stage == SD_ENV_ATTACK;
    }
    CHECK(!n1, "TRIG released: no restart (%u ticks in ATTACK)", n1);
    /* RADAR: ENV 1 on its 1s, a locked loop of 5, every 16th */
    pt.env_trig = sd_etrig_set(0, 0, SD_ET_RADAR);
    pt.tur_set = 0x80u; pt.tur_ld = 5u;
    radar1_run(&e1, &pt, 0, 0);
    e1.seq_run = 0;
    sd_engine_note(&e1, 60, 100);
    for (f = 0, n1 = n2 = bad = 0, last = e1.tur_count; f < 4u * SD_FS; f += SD_SUB) {
        const SdVoice *v = &e1.voice[e1.m_last];
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.tur_count == last) continue;
        last = e1.tur_count;
        if (f < SD_FS / 2u) continue;
        if (e1.tur_reg & 1u) { n1++; bad += v->env1.stage != SD_ENV_ATTACK; }
        else { n2++; bad += v->env1.stage == SD_ENV_ATTACK; }
    }
    CHECK(n1 > 5u && n2 > 5u && !bad, "TRIG RADAR: %u steps on a 1, %u on a 0, %u wrong", n1, n2, bad);
    pt.tur_set = 0;                             /* RADAR off: TRIG RADAR does nothing */
    radar1_run(&e1, &pt, 0, 0);
    e1.seq_run = 0;
    sd_engine_note(&e1, 60, 100);
    for (f = 0, n1 = 0, was1 = 1; f < 2u * SD_FS; f += SD_SUB) {
        const SdVoice *v = &e1.voice[e1.m_last];
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        n1 += v->env1.stage == SD_ENV_ATTACK && !was1;
        was1 = v->env1.stage == SD_ENV_ATTACK;
    }
    CHECK(!n1, "TRIG RADAR with RADAR off: %u restarts (0)", n1);
}
static void test_radar1(void)
{
    static SdEngine e1;
    static int32_t o[2u * SD_SUB];
    SdPatch pt = T_GLASS;
    SdPattern p;
    uint32_t k, f, last, n1, n0, bad, s;
    pt.tur_set = 0x80u; pt.tur_ld = 5u;         /* a locked loop of 5, every 16th */
    pt.mod[0] = (SdModSlot){SD_MS_TUR1, SD_MD_XM, 32767}; pt.xm = 16384;
    /* the source: full on a 1, none on a 0, once its ~6 ms are past */
    radar1_run(&e1, &pt, 0, 0);
    for (f = 0, n1 = n0 = bad = 0; f < 4u * SD_FS; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.tur_pos_q8 >> 8 < 300u) continue;
        if (e1.tur_reg & 1u) { n1++; bad += e1.patch.xm < 16384u + 30000u; }
        else { n0++; bad += e1.patch.xm != 16384u; }
    }
    CHECK(n1 > 100u && n0 > 100u && !bad, "RADAR 1 to XM: %u sub-blocks on a 1, %u on a 0, %u wrong", n1, n0, bad);
    /* SEQ A on its 1s: every note it plays on a 1, none on a 0; AMOUNT - the other way; SEQ B's DEST leaves A alone */
    sd_pattern_default(&p);
    for (k = 0; k < 16u; k++) { p.step[k].note = 60; p.step[k].type = SD_ST_NOTE; p.step[k].gate = 50; }
    for (s = 0; s < 3u; s++) {
        uint32_t on1 = 0, on0 = 0, rest1 = 0, rest0 = 0;
        pt.mod[0] = (SdModSlot){SD_MS_TUR1, (uint8_t)(SD_TD_TRIG + (s == 2u ? SD_TG_SEQB : SD_TG_SEQA)), (int16_t)(s == 1u ? -32767 : 32767)};
        radar1_run(&e1, &pt, &p, 0);
        for (f = 0, last = 0xFFFFFFFFu; f < 6u * SD_FS; f += SD_SUB) {
            memset(o, 0, sizeof o);
            sd_engine_render(&e1, o, SD_SUB);
            if (!e1.t[0].seq_on || e1.t[0].seq_count == last) continue;
            last = e1.t[0].seq_count;
            if (e1.t[0].seq_note_on) { if (e1.tur_reg & 1u) on1++; else on0++; }
            else if (e1.tur_reg & 1u) rest1++; else rest0++;
        }
        if (s == 0u) CHECK(on1 > 10u && !on0 && rest0 > 10u && !rest1, "SEQ A ON 1: %u notes on a 1, %u on a 0, rests %u / %u", on1, on0, rest1, rest0);
        if (s == 1u) CHECK(on0 > 10u && !on1 && rest1 > 10u && !rest0, "SEQ A ON 0: %u notes on a 0, %u on a 1, rests %u / %u", on0, on1, rest0, rest1);
        if (s == 2u) CHECK(on0 > 10u && on1 > 10u && !rest0 && !rest1, "SEQ B's DEST moved A: %u / %u notes, rests %u / %u", on1, on0, rest1, rest0);
    }
    /* ARP on its 1s */
    pt.mod[0] = (SdModSlot){SD_MS_TUR1, SD_TD_TRIG + SD_TG_ARP, 32767};
    radar1_run(&e1, &pt, 0, 1);
    sd_engine_note(&e1, 60, 100);
    sd_engine_note(&e1, 64, 100);
    for (f = 0, n1 = n0 = 0, last = 0; f < 6u * SD_FS; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.arp_playing && !last) { if (e1.tur_reg & 1u) n1++; else n0++; }
        last = e1.arp_playing;
    }
    CHECK(n1 > 10u && !n0, "ARP ON 1: %u notes on a 1, %u on a 0", n1, n0);
    /* RESTART: a held note's envelopes from where they are at each 1 (an 18 ms attack, a 16th 125 ms) */
    pt.mod[0] = (SdModSlot){SD_MS_TUR1, SD_TD_TRIG + SD_TG_ENV, 32767};
    pt.e1_a = 40; pt.e1_s = 100;
    radar1_run(&e1, &pt, 0, 0);
    e1.seq_run = 0;                             /* (stopped: RADAR runs on, the key held alone) */
    sd_engine_note(&e1, 60, 100);
    for (f = 0, n1 = n0 = bad = 0, last = e1.tur_count; f < 4u * SD_FS; f += SD_SUB) {
        const SdVoice *v = &e1.voice[e1.m_last];
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.tur_count == last) continue;
        last = e1.tur_count;
        if (f < SD_FS / 2u) continue;
        if (e1.tur_reg & 1u) { n1++; bad += v->env1.stage != SD_ENV_ATTACK || v->env1.lvl < SD_ONE / 4; }
        else { n0++; bad += v->env1.stage == SD_ENV_ATTACK; }
    }
    CHECK(n1 > 5u && n0 > 5u && !bad, "RESTART ON 1: %u steps on a 1, %u on a 0, %u wrong (from where it is, not 0)", n1, n0, bad);
    /* NEXT: the Reactor's stage a step at each 1, its DIV 0 */
    pt.mod[0] = (SdModSlot){SD_MS_TUR1, SD_TD_TRIG + SD_TG_RNEXT, 32767};
    pt.r_div = 0; pt.r_min = 0; pt.r_max = 5; pt.r_cmode = SD_RC_FWD;
    radar1_run(&e1, &pt, 0, 0);
    for (f = 0, n1 = n0 = bad = 0, last = e1.tur_count, s = e1.r.stage; f < 4u * SD_FS; f += SD_SUB) {
        memset(o, 0, sizeof o);
        sd_engine_render(&e1, o, SD_SUB);
        if (e1.tur_count == last) continue;
        last = e1.tur_count;
        if (e1.tur_reg & 1u) { n1++; bad += e1.r.stage == s; } else { n0++; bad += e1.r.stage != s; }
        s = e1.r.stage;
    }
    CHECK(n1 > 5u && n0 > 5u && !bad && e1.tur_rn, "NEXT ON 1: %u steps on a 1, %u on a 0, %u wrong", n1, n0, bad);
    /* AMOUNT 50: about half of the 1s */
    pt.mod[0] = (SdModSlot){SD_MS_TUR1, SD_TD_TRIG + SD_TG_ENV, 16384};
    e1.patch = pt;
    e1.tur_reg |= 1u;
    for (k = 0, n1 = 0; k < 2000u; k++) { e1.tur_count = k; n1 += sd_tg_side(&e1, SD_TG_ENV) == 1u; }
    CHECK(n1 > 800u && n1 < 1200u, "AMOUNT 50: %u of 2000 1s", n1);
    /* REPEAT: on a 1 the slice of the step before again, on and on; at the 0 after, back where the loop had come to */
    {
        SdSpace *sp = &e1.sp;
        uint32_t ln = 44100u * 256u, line, t0;
        pt.mod[0] = (SdModSlot){SD_MS_TUR1, SD_TD_TRIG + SD_TG_LREP, 32767};
        sd_engine_init(&e1);
        e1.patch = e1.base = pt;                /* (as a render would have taken it) */
        e1.seq_run = 0; e1.seq_started = 0; e1.lp_speed = 0; e1.lp_mtq = 0; e1.lp_orb = 0; e1.lp_mfree = 0;
        sp->loop = 1; sp->pon = 1; sp->pln = ln; sp->pr = 32768; sp->psp = 0; sp->pgn = sp->pgN = 0; sp->ppend = 0;
        sp->lrev = sp->pdir = 0; sp->pbl = 0; sp->pnud = 0; sp->plev = 16384; sp->prun = 0;
        sp->pk = 1000u * 256u; sp->pG[0] = sp->pk; sp->panc[0] = sp->panc[1] = 0; sp->pW = 0;
        sp->prseen = e1.tur_count = 4u; e1.tur_reg = 0;
        t0 = sp->pk;
        #define LP_TICKS(n) for (k = 0; k < (n); k++) sd_lp_plan(&e1, sp, 0u)
        e1.tur_count = 5u; LP_TICKS(1u);        /* a 0: the slice starts here */
        CHECK(sp->prk0 == t0 && !sp->pbl && !sp->prep, "REPEAT: a 0 moved the head (%u %u)", sp->prk0, sp->pbl);
        LP_TICKS(99u);
        line = t0 + 100u * 2048u;               /* (the loop's own place: 2048 a tick at x 1) */
        e1.tur_count = 6u; e1.tur_reg = 1u; LP_TICKS(1u);   /* a 1: back to the slice */
        CHECK(sp->prep && sp->pbl && sp->pk1 == t0 + 2048u && sp->prt == line + 2048u,
              "REPEAT ON 1: the head to %u (want %u), the loop's place %u (want %u)", sp->pk1, t0 + 2048u, sp->prt, line + 2048u);
        LP_TICKS(99u);
        e1.tur_count = 7u; e1.tur_reg = 3u; LP_TICKS(1u);   /* a 1 again: the same slice, a stutter */
        CHECK(sp->prep && sp->pbl && sp->pk1 == t0 + 2048u, "REPEAT: the second 1 not the same slice (%u)", sp->pk1);
        LP_TICKS(99u);
        line = t0 + 300u * 2048u;
        e1.tur_count = 8u; e1.tur_reg = 6u; LP_TICKS(1u);   /* a 0: back to the loop's own place, in sync */
        CHECK(!sp->prep && sp->pbl && sp->pk1 == line + 2048u, "REPEAT off: the head to %u, the loop at %u", sp->pk1, line + 2048u);
        LP_TICKS(40u);
        CHECK(!sp->pbl && sp->pk == sp->pG[0], "REPEAT off: not in sync after (%u, the grid %u)", sp->pk, sp->pG[0]);
        #undef LP_TICKS
    }
    printf("radar 1: the bit a source; SEQ A/B, ARP on its 1s or 0s; RESTART, NEXT, REPEAT on them; AMOUNT the chance\n");
}

int main(void)
{
#if SD_DRUM_ONLY                                  /* (the drums alone: FIRST CONTACT's, SD_DRUMS 1) */
    test_drums();
    printf(fails ? "sd_test: %d FAILED\n" : "sd_test: the drums passed\n", fails);
    return fails ? 1 : 0;
#endif
    test_lut();
    test_identity();
    test_warp();
    test_fold();
    test_extremes();
    test_pm();
    test_routing();
    test_patch_lock();
    test_nav();
    test_course();
    test_course_round();
    test_lfo_beat_panic();
    test_modes();
    test_stereo();
    test_alias();
    test_nowhere();
    test_radar();
    test_radar1();
    test_env_trig();
    test_shed();
    test_arp_orders();
    test_distroy_lite();
    test_gain_staging();
    test_sub();
    test_reactor_stages();
    test_limiter();
    test_orbit();
    test_xkey();
    test_rec_note();
    test_note_move();
    test_headroom();
    test_more();
    test_cue();
    test_pat_one();
    test_len_resync();
    test_resync();
    test_song();
    test_tq();
    test_plate();
    test_plate_jobs();
    test_plate_pitch();
    test_freeze_room();
    test_freeze_quiet();
    test_bank_live();
    test_freeze_room_tail();
    test_freeze_into_room();
    test_c1_halves();
    test_arp_grid();
    test_arp_tempo();
    test_arp_stop();
    test_distroy_letgo();
    test_distroy_last();
    test_looper_tempo();
    test_looper_beats();
    test_radar_on_in_play();
    test_clock_out();
    test_pingpong();
    test_clock();
    test_gen();
    test_reactor_bypass();
    test_reactor_response();
    test_reactor_pos();
    test_reactor_clock();
    test_reactor_extremes();
    test_reactor_kp();
    test_reactor_ap();
    test_reactor_rest();
    test_reactor_makeup();
    test_reactor_saturation();
    test_distroy();
    test_dynamics();
    test_reactor_r4();
    test_feedback();
    test_space();
    test_rest_all();
    test_looper();
    test_looper_wishes();
    test_pan();
    test_seq_src_off();
    test_mod();
    test_split_through();
    test_seq();
    test_seq_hold();
    test_poly_level();
    test_filter_seq_arp();
    test_names();
    test_switches();
    test_hand();
    test_hand_hold();
    test_edge();
    test_env();
    test_silence();
    test_chunking();
    test_timing();
    test_clicks();
#if SD_DRUMS
    test_drums();
#else
    test_blast();
    test_blast_impact();
    test_blast_kick();
    test_blast_steps();
    test_noise();
    test_bl_track();
#endif
    printf(fails ? "sd_test: %d FAILED\n" : "sd_test: all passed\n", fails);
    return fails ? 1 : 0;
}
