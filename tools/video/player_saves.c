/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 joakimskurk */
/* The player's saves for the video's live take (tools/video/take.py's singularity_live): what tools/sd_singularity.c
 * has the player save before its performance, put in an FM-1's flash as SAVE would have put it, so that the take
 * loads them with PRESETS: AURORA, VOWEL, DISTROY and BEACON wet (U01..U04, sd_demo_patches.h's, as the score makes
 * them), the patterns GLASS VA VB RIFF BASS (P01..P05) and the ORBIT song (S01). The store's format is the app's
 * (firmware/src/store_io.h's slot_save, its two copies; the structs as stardistroyer.c has them, their sizes checked
 * against the release's).
 *   player_saves BASE.bin OUT.bin    (BASE: the flash fm1-live leaves after a first run of the package, --flash;
 *                                     tools/video/make_video.sh does it all when the take asks for it) */
#define main sd_singularity_main
#include "sd_singularity.c"
#undef main
#include "store.h"

static uint8_t img[0x100000];
static uint8_t flash_ok = 1;
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    if (off > sizeof img || n > sizeof img - off) return -1;
    memcpy(dst, img + off, n);
    return 0;
}
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    *took = 0;
    if ((off & 0xFFFu) || !FL_RANGE_OK(off, 0x1000u)) { fprintf(stderr, "player_saves: an erase outside the store\n"); exit(1); }
    memset(img + off, 0xFF, 4096u);
    return 0;
}
static int fl_write(uint32_t off, const uint8_t *src, uint32_t n)   /* (a NOR write: bits cleared only) */
{
    uint32_t i;
    if (!FL_RANGE_OK(off, n)) { fprintf(stderr, "player_saves: a write outside the store\n"); exit(1); }
    for (i = 0; i < n; i++) img[off + i] &= src[i];
    return 0;
}
static void fm1_wdt_feed(void) {}
#include "store_io.h"

#define UPATCHES 32u                            /* (stardistroyer.c's) */
#define UPATTERNS 32u
#define USONGS 16u
typedef struct { uint32_t used; char name[UPATCHES][8]; SdPatch p[UPATCHES]; } UserPatches;
typedef struct { uint32_t used; SdPattern p[UPATTERNS]; } UserPatterns;
typedef struct { uint32_t used; SdOrbit o[USONGS]; } UserSongs;
#define USEQ_HALF ((uint32_t)__builtin_offsetof(UserPatterns, p[UPATTERNS / 2u]))
_Static_assert(sizeof(UserPatches) == 0x3fc4u, "the patches' slot as 0.5.1-beta has it");
_Static_assert(sizeof(UserPatterns) == 0x4b44u, "the patterns' slots as 0.5.1-beta has them");
_Static_assert(sizeof(UserSongs) == 0xdc4u, "the songs' slot as 0.5.1-beta has it");
static UserPatches up;
static UserPatterns uq;
static UserSongs us;

static void place(uint32_t k, const SdPatch *p, const char *n)   /* SAVE names a place after its source patch */
{
    uint32_t i;
    up.p[k] = *p;
    for (i = 0; i < 8u; i++) up.name[k][i] = *n ? *n++ : 0;
    up.used |= 1u << k;
}

int main(int argc, char **argv)
{
    FILE *f;
    int rc = 0;
    if (argc < 3) { fprintf(stderr, "usage: player_saves BASE.bin OUT.bin\n"); return 2; }
    f = fopen(argv[1], "rb");
    if (!f || fread(img, 1, sizeof img, f) != sizeof img) { fprintf(stderr, "player_saves: %s: not a flash image\n", argv[1]); return 1; }
    fclose(f);
    patterns();
    place(0, &U01, "AURORA");
    place(1, &U02, "VOWEL");
    place(2, &U03, "DISTROY");
    place(3, &U04, "BEACON");
    uq.p[0] = GLASS; uq.p[1] = VA; uq.p[2] = VB; uq.p[3] = RIFF; uq.p[4] = BASS;
    uq.used = 0x1Fu;
    us.o[0] = ORB;
    us.used = 1u;
    rc |= slot_save(0, &up, sizeof up);
    rc |= slot_save(1, &uq, USEQ_HALF);
    rc |= slot_save(2, (uint8_t *)&uq + USEQ_HALF, sizeof uq - USEQ_HALF);
    rc |= slot_save(3, &us, sizeof us);
    if (rc) { fprintf(stderr, "player_saves: a save failed (%d)\n", rc); return 1; }
    {
        static UserPatches c;                   /* (read back as the app's start reads them) */
        static UserPatterns d;
        static UserSongs s;
        if (slot_load(0, &c, sizeof c) || memcmp(&c, &up, sizeof c) || slot_load(1, &d, USEQ_HALF) ||
            slot_load(2, (uint8_t *)&d + USEQ_HALF, sizeof d - USEQ_HALF) || memcmp(&d, &uq, sizeof d) ||
            slot_load(3, &s, sizeof s) || memcmp(&s, &us, sizeof s)) { fprintf(stderr, "player_saves: not read back\n"); return 1; }
    }
    f = fopen(argv[2], "wb");
    if (!f || fwrite(img, 1, sizeof img, f) != sizeof img || fclose(f)) { fprintf(stderr, "player_saves: %s\n", argv[2]); return 1; }
    printf("player_saves: U01..U04 AURORA VOWEL DISTROY BEACON, P01..P05 GLASS VA VB RIFF BASS, S01 -> %s\n", argv[2]);
    return 0;
}
