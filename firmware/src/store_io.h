/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 zvenson (the store, from OberVave's: platform.c's until 2026-11-20); joakimskurk (the two copies) */
/* The store's reads and writes on the device (platform.c; tests/store_test.c runs them on a simulated flash). Star
 * Distroyer's, 2026-11-20: before, each save had one place, and a cut in the middle of one (the power, a restart) lost
 * all of it, every patch or every pattern.
 *
 * A copy: [magic][length][crc32], the bytes, then its number as ~n (an erased word reads 0: a save from before the
 * copies, which still loads). Each save has two places, A and B (store.h). A save erases and writes the place that does
 * not hold the newest whole copy, the header last (a cut save stays invalid), then reads it back (a part that did not
 * take it never says done: its header is erased again, -7). A load takes the newest copy whose bytes check, else the
 * other. So at any cut one whole copy stays: the old save or the new one.
 *
 * It needs, before the #include: st_read, fl_erase4k, fl_write (its source in RAM), fm1_wdt_feed, flash_ok, memcmp,
 * and store.h (fm1_ticks and FM1_TICKS_PER_US, if there, time the work's pieces). */
#define ST_HEAD 12u
#ifndef ST_US
#ifdef FM1_TICKS_PER_US
#define ST_US() (fm1_ticks() / FM1_TICKS_PER_US)
#else
#define ST_US() 0u
#endif
#endif

/* the work's record as the app fills it and as it is written (work_*, below), and where the log stands; its buffer is
 * sector_load's as well (the settings, at the start) */
#define WORK_PART 128u                          /* a change record holds the parts that differ, this many bytes each */
#define WORK_NPART ((WORK_MAX + WORK_PART - 1u) / WORK_PART)
_Static_assert(WORK_NPART < 32u, "store_io.h: the work's parts, a bit each in a word");
static struct {
    uint8_t b[WORK_MAX];
    uint32_t part[WORK_NPART];                  /* each part's crc as the flash holds it (the newest whole record and
                                                   the changes after it), when ok */
    uint32_t num;                               /* the highest record number seen or given (0: none) */
    uint32_t blank;                             /* the ring's sectors known erased (read or erased this run), a bit each */
    uint32_t wcrc, wnum, us, dh[2];             /* the record being written: its crc, its number; the slowest piece
                                                   written, us; a change's head [the record's length][its parts] */
    uint16_t end, wo, off, len, saves;          /* where the next record goes in sector at (0x1000: none fits); the one
                                                   being written: where in its sector, how far, its bytes (0: none);
                                                   the records written since the start */
    uint8_t at, base, ws, ok, kind, stage;      /* the sector the log ends in; the newest whole record's (WORK_SECT:
                                                   none); the one being written: its sector; 1: a whole one found or
                                                   written (part[] the flash's); being written: WK_WHOLE or WK_CHANGE,
                                                   0 its bytes, 1 its head, 2 its magic, 3 read back */
} st_mem __attribute__((aligned(4)));

static uint32_t crc32_more(uint32_t c, const uint8_t *p, uint32_t n)
{
    uint32_t k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return c;
}
static uint32_t crc32(const uint8_t *p, uint32_t n) { return ~crc32_more(0xFFFFFFFFu, p, n); }
static uint32_t st_foot(uint32_t at, uint32_t n) { return at + ST_HEAD + ((n + 3u) & ~3u); }

/* the copy at `at` (0: none), its data up to max bytes (max: its room less the header, as SLOT_MAX): 0 if its header
 * reads right (want: that length; 0: any), its length and number out; with check its bytes' crc too */
static int st_copy(uint32_t at, uint32_t max, uint32_t magic, uint32_t want, int check, uint32_t *len, uint32_t *num)
{
    uint32_t h[3], f, c = 0xFFFFFFFFu, o;
    uint8_t b[256];
    if (!at || st_read(at, h, sizeof h) || h[0] != magic || h[1] + STORE_FOOT > max || (want && h[1] != want) ||
        st_read(st_foot(at, h[1]), &f, sizeof f))
        return -1;
    *len = h[1];
    *num = ~f;
    if (!check)
        return 0;
    for (o = 0; o < h[1]; o += sizeof b) {
        uint32_t k = h[1] - o > sizeof b ? sizeof b : h[1] - o;
        if (st_read(at + ST_HEAD + o, b, k))
            return -1;
        c = crc32_more(c, b, k);
    }
    return ~c == h[2] ? 0 : -1;
}

static int st_take(uint32_t at, void *p, uint32_t n)   /* the copy's bytes into p, their crc checked */
{
    uint32_t h[3];
    if (st_read(at, h, sizeof h) || st_read(at + ST_HEAD, p, n))
        return -1;
    return crc32(p, n) == h[2] ? 0 : -1;
}

/* n bytes into p from the newest copy that checks (A's room amax, B's bmax; b 0: one place). On -1 p may hold rubbish */
static int area_load(uint32_t a, uint32_t amax, uint32_t b, uint32_t bmax, uint32_t magic, void *p, uint32_t n)
{
    uint32_t l, na = 0, nb = 0;
    int va, vb;
    if (!flash_ok || !n)
        return -1;
    va = !st_copy(a, amax, magic, n, 0, &l, &na);
    vb = !st_copy(b, bmax, magic, n, 0, &l, &nb);
    if (vb && (!va || nb > na)) {               /* B the newer */
        if (!st_take(b, p, n))
            return 0;
        return va ? st_take(a, p, n) : -1;
    }
    if (va && !st_take(a, p, n))
        return 0;
    return vb ? st_take(b, p, n) : -1;
}

/* n bytes from p (in RAM) to the place that does not hold the newest whole copy; 0: done and read back */
static int area_save(uint32_t a, uint32_t amax, uint32_t b, uint32_t bmax, uint32_t magic, const void *p, uint32_t n)
{
    uint32_t h[3] = {magic, n, 0}, l, na = 0, nb = 0, x, num = 0, to, k, sectors, took, f, o;
    uint8_t buf[256];
    int ga, gb, rc;
    if (!flash_ok || !n || n + STORE_FOOT > amax || (b && n + STORE_FOOT > bmax))
        return -1;
    if (!st_copy(a, amax, magic, 0, 0, &l, &x) && x > num) num = x;   /* (past every copy whose header reads) */
    if (!st_copy(b, bmax, magic, 0, 0, &l, &x) && x > num) num = x;
    ga = !st_copy(a, amax, magic, 0, 1, &l, &na);
    gb = !st_copy(b, bmax, magic, 0, 1, &l, &nb);
    to = b && ga && (!gb || na >= nb) ? b : a;  /* over the older (A newest on a tie, or none whole: A) */
    h[2] = crc32(p, n);
    f = ~(num + 1u);
    sectors = (ST_HEAD + ((n + 3u) & ~3u) + STORE_FOOT + 0xFFFu) >> 12;
    for (k = 0; k < sectors; k++) {
        fm1_wdt_feed();                         /* (~50 ms an erase) */
        if ((rc = fl_erase4k(to + k * 0x1000u, &took)) != 0)
            return rc;
    }
    if ((rc = fl_write(to + ST_HEAD, p, n)) != 0 || (rc = fl_write(st_foot(to, n), (const uint8_t *)&f, sizeof f)) != 0 ||
        (rc = fl_write(to, (const uint8_t *)h, sizeof h)) != 0)   /* the header last */
        return rc;
    for (o = 0; o < n; o += sizeof buf) {       /* read back */
        k = n - o > sizeof buf ? sizeof buf : n - o;
        if (st_read(to + ST_HEAD + o, buf, k) || memcmp(buf, (const uint8_t *)p + o, k))
            break;
    }
    if (o >= n && !st_copy(to, to == a ? amax : bmax, magic, n, 0, &l, &x) && x == num + 1u)
        return 0;
    fl_erase4k(to, &took);                      /* (its header gone: the other stays the newest) */
    return -7;
}

/* settings, blobs: a sector each, up to SECTOR_MAX - STORE_FOOT bytes (loaded: WORK_MAX at most, the buffer's); a
 * load that fails leaves p as it was. (Through the work's buffer: a work record being written is dropped) */
static int sector_load(uint32_t a, uint32_t b, void *p, uint32_t n)
{
    st_mem.len = 0;
    if (n > sizeof st_mem.b || area_load(a, SECTOR_MAX, b, SECTOR_MAX, STORE_MAGIC, st_mem.b, n))
        return -1;
    memcpy(p, st_mem.b, n);
    return 0;
}
static int settings_load(void *p, uint32_t n) { return sector_load(SETTINGS_AT, SETTINGS_B_AT, p, n); }
static int settings_save(const void *p, uint32_t n) { return area_save(SETTINGS_AT, SECTOR_MAX, SETTINGS_B_AT, SECTOR_MAX, STORE_MAGIC, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < NBLOB ? sector_load(BLOBS_AT + i * 0x1000u, 0, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < NBLOB ? area_save(BLOBS_AT + i * 0x1000u, SECTOR_MAX, 0, 0, STORE_MAGIC, p, n) : -1; }
/* slot i: SLOT_SECT sectors, up to SLOT_MAX - STORE_FOOT bytes (slots 3, 4: SECTOR_MAX - STORE_FOOT, their second
 * copy a sector after the slots). slot_load reads straight into p (no buffer that big): on -1 p holds rubbish, start afresh */
#define SLOT_MAGIC 0x544F4C53u                  /* "SLOT" */
static int slot_load(uint32_t i, void *p, uint32_t n)
{
    return i < NSLOT && SLOT_OWN(i) ? area_load(SLOTS_AT + i * SLOT_SECT * 0x1000u, SLOT_MAX, SLOT_B_AT(i), SLOT_B_MAX(i),
                                                SLOT_MAGIC ^ STORE_MAGIC, p, n) : -1;
}
static int slot_save(uint32_t i, const void *p, uint32_t n)
{
    return i < NSLOT && SLOT_OWN(i) ? area_save(SLOTS_AT + i * SLOT_SECT * 0x1000u, SLOT_MAX, SLOT_B_AT(i), SLOT_B_MAX(i),
                                                SLOT_MAGIC ^ STORE_MAGIC, p, n) : -1;
}

/* ---- the work (Star Distroyer's): what is played and edited, saved or not, so a start after the power went off
 * finds it as it was (the app fills the record, n bytes). A log round a ring of WORK_SECT sectors (store.h): records
 * one after another in a sector, each [magic][kind << 24 | length][crc32][~number] and its bytes, the head written
 * after the bytes and the magic last, so a cut record never reads. A whole record (WK_WHOLE: the n bytes) or a change
 * (WK_CHANGE: [n][its parts, a bit each], then those parts: the WORK_PART-byte parts of the record that differ from
 * what the flash holds). A start takes the newest whole record whose crc checks, then each change after it in turn.
 * A knob turned is one part, so a sector holds many changes. The sectors ahead are erased while nothing plays
 * (work_prep), so a record written while it plays only programs, a piece at a time (WORK_PIECE bytes) between the
 * audio's blocks (the app says when), and the sound never holds; the sector before the newest whole record is kept
 * for the next whole one. While nothing plays and the changes reach past the whole record's sector, a whole record
 * starts the log anew and the sectors behind it are erased in turn: round the ring, each sector wears 1/WORK_SECT as
 * fast as one place would */
#define WORK_PIECE 32u
#define WK_HEAD 16u
#define WK_WHOLE 1u
#define WK_CHANGE 2u
static uint8_t *work_buf(void) { return st_mem.b; }
static uint32_t work_next(void)                 /* what work_put's next piece does: 0 no flash (none, or a new record
                                                   placed), 1 a read back, 2 a write */
{
    return !st_mem.len ? 0u : st_mem.stage < 3u ? 2u : 1u;
}
static int work_busy(void) { return st_mem.len != 0u; }
static uint32_t work_sec(uint32_t s) { return WORK_AT + s * 0x1000u; }
static uint32_t work_psize(uint32_t i, uint32_t n)   /* part i's bytes in a record of n */
{
    uint32_t a = i * WORK_PART;
    return a >= n ? 0u : n - a > WORK_PART ? WORK_PART : n - a;
}
static int work_blank(uint32_t at, uint32_t from)   /* 1: the sector at `at` reads erased from byte `from` on */
{
    uint32_t w[64], o, i, k;
    for (o = from; o < 0x1000u; o += k) {
        k = 0x1000u - o > sizeof w ? (uint32_t)sizeof w : 0x1000u - o;
        if (st_read(at + o, w, k)) return 0;
        for (i = 0; i < k / 4u; i++) if (w[i] != 0xFFFFFFFFu) return 0;
    }
    return 1;
}
static int work_head(uint32_t s, uint32_t o, uint32_t *h)   /* the record at sector s, byte o: 0 if its head reads */
{
    if (o + WK_HEAD > 0x1000u || st_read(work_sec(s) + o, h, WK_HEAD) || h[0] != WORK_MAGIC ||
        (h[1] & 0xFFFFFFu) > 0x1000u - WK_HEAD - o)
        return -1;
    return 0;
}
static uint32_t work_after(uint32_t o, const uint32_t *h) { return o + WK_HEAD + (((h[1] & 0xFFFFFFu) + 3u) & ~3u); }
static int work_crc_ok(uint32_t at, const uint32_t *h)   /* the record at `at`: its bytes' crc checks */
{
    uint8_t r[256];
    uint32_t o, k, n = h[1] & 0xFFFFFFu, c = 0xFFFFFFFFu;
    for (o = 0; o < n; o += k) {
        k = n - o > sizeof r ? (uint32_t)sizeof r : n - o;
        if (st_read(at + WK_HEAD + o, r, k)) return 0;
        c = crc32_more(c, r, k);
    }
    return ~c == h[2];
}
static void work_apply(uint32_t at, uint32_t len, uint32_t n)   /* a change's parts (its bytes at `at`) into b */
{
    uint32_t d[2], i, k, o = 8u;
    if (st_read(at, d, 8u) || d[0] != n) return;
    for (i = 0; i < WORK_NPART; i++) if (d[1] >> i & 1u) o += work_psize(i, n);
    if (o != len || d[1] >> WORK_NPART) return;
    for (i = 0, o = 8u; i < WORK_NPART; i++)
        if (d[1] >> i & 1u && (k = work_psize(i, n)) != 0u) {
            if (st_read(at + o, st_mem.b + i * WORK_PART, k)) return;
            o += k;
        }
}
/* the newest whole record of n bytes and the changes after it into work_buf(): 0; -1 none (or another size's:
 * another firmware's). Where the log ends, either way (the next record goes after it), and which sectors ahead read
 * erased (read only: a record written while it plays needs them, and nothing is erased while it plays) */
static int work_load(uint32_t n)
{
    uint32_t s, o, x, h[4], lim = 0xFFFFFFFFu, bn, bs = 0, bo = 0, i, found = 0;
    st_mem.num = 0; st_mem.ok = 0; st_mem.len = 0; st_mem.blank = 0;
    st_mem.at = (uint8_t)(WORK_SECT - 1u); st_mem.end = 0x1000u; st_mem.base = (uint8_t)WORK_SECT;
    if (!flash_ok || !n || n > WORK_MAX || n % 4u) return -1;
    for (s = 0; s < WORK_SECT; s++) {           /* the newest record: the log's end */
        fm1_wdt_feed();
        for (o = 0; !work_head(s, o, h); o = work_after(o, h))
            if ((x = ~h[3]) >= st_mem.num) { st_mem.num = x; st_mem.at = (uint8_t)s; st_mem.end = (uint16_t)work_after(o, h); }
    }
    if (st_mem.end < 0x1000u && !work_blank(work_sec(st_mem.at), st_mem.end)) st_mem.end = 0x1000u;   /* (a cut one after it) */
    for (;;) {                                  /* the newest whole one of n bytes whose crc checks, else the one before */
        bn = 0; found = 0;
        for (s = 0; s < WORK_SECT; s++)
            for (o = 0; !work_head(s, o, h); o = work_after(o, h))
                if (h[1] >> 24 == WK_WHOLE && (h[1] & 0xFFFFFFu) == n && (x = ~h[3]) < lim && x >= bn) { bn = x; bs = s; bo = o; found = 1; }
        if (!found) break;
        fm1_wdt_feed();
        if (!work_head(bs, bo, h) && !st_read(work_sec(bs) + bo + WK_HEAD, st_mem.b, n) && crc32(st_mem.b, n) == h[2]) break;
        found = 0;
        if (!(lim = bn)) break;
    }
    if (found) {                                /* then the changes after it, in turn, to where the numbers go back */
        uint32_t ps = bs, po = work_after(bo, h), seen = 0, last = bn;
        for (;;) {
            if (work_head(ps, po, h)) {
                if (++seen >= WORK_SECT) break;
                ps = (ps + 1u) % WORK_SECT; po = 0;
                fm1_wdt_feed();
                continue;
            }
            if ((x = ~h[3]) <= last) break;
            last = x;
            if (h[1] >> 24 == WK_CHANGE && work_crc_ok(work_sec(ps) + po, h))
                work_apply(work_sec(ps) + po + WK_HEAD, h[1] & 0xFFFFFFu, n);
            po = work_after(po, h);
        }
        st_mem.ok = 1; st_mem.base = (uint8_t)bs;
        for (i = 0; i < WORK_NPART; i++) st_mem.part[i] = crc32(st_mem.b + i * WORK_PART, work_psize(i, n));
    }
    if (flash_ok)
        for (i = 1; i < WORK_SECT; i++) {
            s = (st_mem.at + i) % WORK_SECT;
            fm1_wdt_feed();
            if (work_blank(work_sec(s), 0)) st_mem.blank |= 1u << s;
        }
    return found ? 0 : -1;
}
static const uint8_t *work_src(uint32_t off, uint32_t *k)   /* the record being written: its bytes from off, k in a row */
{
    uint32_t i, sz, n = st_mem.dh[0];
    if (st_mem.kind == WK_WHOLE) { *k = n - off; return st_mem.b + off; }
    if (off < 8u) { *k = 8u - off; return (const uint8_t *)st_mem.dh + off; }
    off -= 8u;
    for (i = 0; i < WORK_NPART; i++)
        if (st_mem.dh[1] >> i & 1u) {
            if (off < (sz = work_psize(i, n))) { *k = sz - off; return st_mem.b + i * WORK_PART + off; }
            off -= sz;
        }
    *k = 0;
    return st_mem.b;
}
/* the record in work_buf() (n bytes) into the log: the parts that differ from the flash's (a change), or all of it
 * (a whole record: none found yet, or while nothing plays when the changes reach past the whole one's sector). all:
 * all of it now, and the next sector erased first if it is not known erased (the sound holds a moment: for when
 * nothing plays); else the first call places it and each next writes one piece (WORK_PIECE bytes, the head, the magic,
 * or a part of the read-back), no erase. 0: written and read back, or the same as the flash's (nothing to write);
 * 1: more to come (work_buf() kept as it is till then); 2: no room ahead erased (work_prep's to do); <0: the flash
 * said no (the record unread; what the flash held stays) */
static int work_put(uint32_t n, int all)
{
    uint32_t to, k, t0, us, took, h[3], i, bits = 0, need, s;
    uint8_t r[64];
    const uint8_t *p;
    int rc = 0;
    if (!flash_ok || !n || n > WORK_MAX || n % 4u) return -1;
    if (!st_mem.len) {                          /* a new record: what goes in it and where (nothing written yet) */
        for (i = 0; i < WORK_NPART; i++)
            if ((k = work_psize(i, n)) != 0u && (!st_mem.ok || crc32(st_mem.b + i * WORK_PART, k) != st_mem.part[i]))
                bits |= 1u << i;
        st_mem.kind = (uint8_t)(!st_mem.ok || (all && st_mem.base != st_mem.at) ? WK_WHOLE : WK_CHANGE);
        if (st_mem.kind == WK_CHANGE && !bits) return 0;
        if (st_mem.kind == WK_WHOLE) bits = (1u << ((n + WORK_PART - 1u) / WORK_PART)) - 1u;
        st_mem.dh[0] = n; st_mem.dh[1] = bits;
        for (i = 0, k = st_mem.kind == WK_WHOLE ? n : 8u; st_mem.kind == WK_CHANGE && i < WORK_NPART; i++)
            if (bits >> i & 1u) k += work_psize(i, n);
        need = WK_HEAD + k;
        if (st_mem.end + need <= 0x1000u) s = st_mem.at;   /* after the newest, in its sector */
        else {
            s = (st_mem.at + 1u) % WORK_SECT;
            if (st_mem.kind == WK_CHANGE && (s + 1u) % WORK_SECT == st_mem.base) return 2;   /* (kept for a whole one) */
            if (!(st_mem.blank >> s & 1u)) {
                if (!all || s == st_mem.base) return 2;
                fm1_wdt_feed();                 /* (~50 ms an erase) */
                if ((rc = fl_erase4k(work_sec(s), &took)) != 0) return rc;
            }
            st_mem.blank &= ~(1u << s);         /* (written from here: not erased, whatever comes) */
            st_mem.end = 0;
        }
        st_mem.ws = (uint8_t)s; st_mem.wo = st_mem.end;   /* its room taken now: a record left half written stays
                                                   behind the next */
        st_mem.at = (uint8_t)s; st_mem.end = (uint16_t)(st_mem.end + need);
        st_mem.wnum = ++st_mem.num;
        st_mem.len = (uint16_t)k; st_mem.off = 0; st_mem.stage = 0;
        if (st_mem.kind == WK_WHOLE) st_mem.wcrc = crc32(st_mem.b, n);
        else {
            uint32_t c = crc32_more(0xFFFFFFFFu, (const uint8_t *)st_mem.dh, 8u);
            for (i = 0; i < WORK_NPART; i++) if (bits >> i & 1u) c = crc32_more(c, st_mem.b + i * WORK_PART, work_psize(i, n));
            st_mem.wcrc = ~c;
        }
        if (!all) return 1;
    }
    to = work_sec(st_mem.ws) + st_mem.wo;
    do {
        uint32_t prog = st_mem.stage < 3u;
        t0 = ST_US();
        if (st_mem.stage == 0u) {               /* the bytes */
            uint32_t at = to + WK_HEAD + st_mem.off, room = all ? 256u - (at & 0xFFu) : WORK_PIECE - at % WORK_PIECE;
            p = work_src(st_mem.off, &k);
            if (k > room) k = room;
            rc = fl_write(at, p, k);
            if ((st_mem.off = (uint16_t)(st_mem.off + k)) >= st_mem.len) st_mem.stage = 1;
        } else if (st_mem.stage == 1u) {        /* the head: kind and length, crc, ~number */
            h[0] = st_mem.len | (uint32_t)st_mem.kind << 24; h[1] = st_mem.wcrc; h[2] = ~st_mem.wnum;
            rc = fl_write(to + 4u, (const uint8_t *)h, sizeof h);
            st_mem.stage = 2;
        } else if (st_mem.stage == 2u) {        /* the magic, last: from here it reads */
            h[0] = WORK_MAGIC;
            rc = fl_write(to, (const uint8_t *)h, 4u);
            st_mem.stage = 3; st_mem.off = 0;
        } else {                                /* read back */
            p = work_src(st_mem.off, &k);
            if (k > sizeof r) k = sizeof r;
            rc = st_read(to + WK_HEAD + st_mem.off, r, k) || memcmp(r, p, k) ? -7 : 0;
            if (!rc && (st_mem.off = (uint16_t)(st_mem.off + k)) >= st_mem.len) {
                for (i = 0; i < WORK_NPART; i++)
                    if (st_mem.dh[1] >> i & 1u) st_mem.part[i] = crc32(st_mem.b + i * WORK_PART, work_psize(i, n));
                if (st_mem.kind == WK_WHOLE) st_mem.ok = 1, st_mem.base = st_mem.ws;
                st_mem.len = 0;
                st_mem.saves++;
                return 0;
            }
        }
        us = ST_US() - t0;
        if (prog && us > st_mem.us) st_mem.us = us;
        if (rc) { st_mem.len = 0; return rc; }
    } while (all);
    return 1;
}
/* while nothing plays: the next sector ahead of the log's end not known erased (up to the newest whole record's),
 * read, and erased if it is not (an erase holds the sound ~50 ms): one a call. 1: it did one; 0: each is erased;
 * 3: each is, and the changes reach past the whole record's sector (a whole record would free theirs: the app's to
 * write); <0: an erase the flash refused */
static int work_prep(void)
{
    uint32_t k, s, took;
    int rc;
    if (!flash_ok || st_mem.len) return 0;
    for (k = 1; k < WORK_SECT; k++) {
        s = (st_mem.at + k) % WORK_SECT;
        if (s == st_mem.base) break;
        if (st_mem.blank >> s & 1u) continue;
        if (!work_blank(work_sec(s), 0)) {
            fm1_wdt_feed();
            if ((rc = fl_erase4k(work_sec(s), &took)) != 0) return rc;
        }
        st_mem.blank |= 1u << s;
        return 1;
    }
    return st_mem.ok && st_mem.base != st_mem.at ? 3 : 0;
}
/* for the USB status page: the records written since the start | the sectors ahead erased << 16 | a whole one known
 * << 24 | one being written << 25 | the sectors the log holds from the whole one << 26; and the slowest piece, us */
static uint32_t work_info(uint32_t i)
{
    uint32_t k, e = 0, span = st_mem.ok ? (st_mem.at + WORK_SECT - st_mem.base) % WORK_SECT + 1u : 0u;
    for (k = 0; k < WORK_SECT; k++) e += st_mem.blank >> k & 1u;
    return i ? st_mem.us : (uint32_t)st_mem.saves | e << 16 | (uint32_t)st_mem.ok << 24 |
                           (uint32_t)(st_mem.len != 0u) << 25 | span << 26;
}
