/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* SETUP's MIDI (2026-11-28) on the host with tests/scripts/midi2.txt: CH IN (ALL, one channel), CH OUT (a channel,
 * OFF), CLK OUT OFF (no clock out), CLK IN OFF (a clock not followed), and the layer's place (ALGORITHM +2). Run by
 * tests/run_tests.sh */
#include <unistd.h>
#include <string.h>
#define HOST_POLL_HOOK mi_poll
#include "stardistroyer.c"
enum { MI_N = 9 };
static const uint32_t MI_AT[MI_N] = {1950, 2050, 2350, 2550, 2850, 3100, 3300, 3650, 4500};
static struct { uint32_t lay, gates, ci, cho, co, sync, clocks, qw, last, clk_on, ch, took; } mi[MI_N];
static void mi_poll(void)
{
    uint32_t i, v, g;
    for (i = 0; i < MI_N; i++)
        if (fm1_ms == MI_AT[i]) {
            for (g = 0, v = 0; v < eng.nvoices; v++) g += eng.voice[v].gate;
            mi[i].lay = lay(); mi[i].gates = g; mi[i].ci = set.midi_ci; mi[i].cho = set.midi_cho; mi[i].co = set.midi_co;
            mi[i].sync = set.sync_int; mi[i].clocks = midi_clocks_out; mi[i].qw = ma_w;
            mi[i].last = ma_w ? mo_app[(ma_w - 1u) % MO_APP] : 0u; mi[i].clk_on = eng.clk_on;
            mi[i].ch = mi_note_ch; mi[i].took = mi_note_took;
        }
}
#define MI_CHECK(c, ...) do { if (!(c)) { printf("FAIL  MIDI: " __VA_ARGS__); printf("\n"); bad = 1; } } while (0)
__attribute__((destructor)) static void mi_check(void)
{
    uint32_t bad = 0;
    MI_CHECK(page == PAGE_SETUP && mi[0].lay == LU_MIDI, "ALGORITHM +2 on SETUP: page %u layer %u, not MIDI", page, mi[0].lay);
    MI_CHECK(mi[1].gates == 1u && mi[1].ch == 10u && mi[1].took, "CH IN ALL: channel 10's note (%u voices on, CH %u, taken %u)",
             mi[1].gates, mi[1].ch, mi[1].took);
    MI_CHECK(mi[2].ci == 1u && !mi[2].gates && mi[2].ch == 10u && !mi[2].took, "CH IN 1: channel 10 heard (%u voices, taken %u)",
             mi[2].gates, mi[2].took);
    MI_CHECK(mi[3].gates == 1u && mi[3].ch == 1u && mi[3].took, "CH IN 1: channel 1 not heard (%u voices)", mi[3].gates);
    MI_CHECK(mi[4].cho == 2u && (mi[4].last & 0xFFu) == 0x92u, "CH OUT 3: the key went out as %02X", mi[4].last & 0xFFu);
    MI_CHECK(mi[5].cho == 16u && mi[5].qw == mi[4].qw + 1u, "CH OUT OFF: %u notes queued after (1 the key-up before)",
             mi[5].qw - mi[4].qw);
    MI_CHECK(mi[3].clocks > mi[0].clocks, "CLK OUT ON: no clock out (%u, %u)", mi[0].clocks, mi[3].clocks);
    MI_CHECK(mi[6].co && mi[7].clocks == mi[6].clocks, "CLK OUT OFF: %u clocks went out", mi[7].clocks - mi[6].clocks);
    MI_CHECK(mi[8].sync && !mi[8].clk_on, "CLK IN OFF: the clock followed (CLK IN %u, following %u)", mi[8].sync, mi[8].clk_on);
    if (bad) { fflush(stdout); _exit(1); }
    printf("ok    SETUP's MIDI: CH IN ALL and one channel, CH OUT a channel and OFF, CLK OUT OFF, CLK IN OFF\n");
}
