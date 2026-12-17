/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The work kept as it goes (stardistroyer.c's WorkRec, the store's work_*), in two starts. WK_PHASE=1
 * (tests/scripts/wk1.txt): the patch's CUTOFF turned, the tempo, ARP on, nothing saved with SAVE; a record is written
 * once it has settled, and it is the state at the end. WK_PHASE=2 (wk2.txt): the next start, from that record
 * (WORK_FILE carries it from the first): the state is the record's, byte for byte. WK_PHASE=3 (wk3.txt): PLAY, then
 * CUTOFF turned, and again ten seconds on, still playing: each in the store once settled, the second as well, before
 * any STOP. Run by tests/run_tests.sh */
#include <stdlib.h>
#include <unistd.h>
#include "stardistroyer.c"
static uint32_t phase(void) { const char *e = getenv("WK_PHASE"); return e ? (uint32_t)atoi(e) : 0u; }
__attribute__((constructor)) static void work_in(void)
{
    const char *f = getenv("WORK_FILE");
    FILE *fp;
    if (phase() != 2u || !f || !(fp = fopen(f, "rb"))) return;
    if (fread(host_work, 1, sizeof host_work, fp) != sizeof host_work) host_work[0] = 0;
    fclose(fp);
}
__attribute__((destructor)) static void work_check(void)
{
    const char *f = getenv("WORK_FILE");
    static WorkRec now;
    const WorkRec *rec = (const WorkRec *)(host_work + 4);
    uint32_t len = (uint32_t)(host_work[1] | host_work[2] << 8 | host_work[3] << 16), same;
    FILE *fp;
    work_fill();
    now = *(const WorkRec *)work_buf();
    same = host_work[0] && len == sizeof now && !memcmp(rec, &now, sizeof now);
    if (phase() == 1u) {
        uint32_t edited = memcmp(&rec->pat, &pat_ref, sizeof pat) != 0;
        if (!same || !edited || rec->st[1] != 127u || !rec->arp || save_pending || (upat.used & 1u)) {
            printf("FAIL  the work kept as it goes: a record %u (%u B, the state's %u), the patch edited %u, tempo %u, ARP "
                   "%u\n", host_work[0], len, same, edited, rec->st[1], rec->arp);
            fflush(stdout);
            _exit(1);
        }
        if (!f || !(fp = fopen(f, "wb")) || fwrite(host_work, 1, sizeof host_work, fp) != sizeof host_work) {
            printf("FAIL  the work: cannot keep it in %s\n", f ? f : "(WORK_FILE unset)");
            fflush(stdout);
            _exit(1);
        }
        fclose(fp);
        printf("ok    the work kept as it goes: CUTOFF, the tempo (127), ARP on, in the store once settled, unsaved\n");
    } else if (phase() == 2u) {
        if (!wk.ok || !same || set.bpm != 127u || !eng.arp_on || !pat_edited()) {
            printf("FAIL  the work at the next start: found %u, the state the record's %u, tempo %u, ARP %u, edited %u\n",
                   wk.ok, same, set.bpm, eng.arp_on, pat_edited());
            fflush(stdout);
            _exit(1);
        }
        printf("ok    the work at the next start: as it was left (the patch edited over its place's, 127, ARP on)\n");
    } else if (phase() == 3u) {
        if (!same || !eng.seq_run || memcmp(&rec->pat, &pat_ref, sizeof pat) == 0) {
            printf("FAIL  the work while it plays: a record %u, the state's %u, playing %u\n", host_work[0], same, eng.seq_run);
            fflush(stdout);
            _exit(1);
        }
        printf("ok    the work while it plays: each change in the store once settled, no STOP needed\n");
    }
}
