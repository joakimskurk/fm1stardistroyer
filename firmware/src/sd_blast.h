/* sd_blast.h -- BLAST: one kick on the master's grid (ARP's third page). Included by sd_engine.h: its struct
 * (SdBlast) before the engine's, its code after the helpers it uses (SD_BLAST_CODE).
 *
 * The sound: a sine falling PUNCH semitones into its TUNE over SWEEP, its SUB an octave down, a click of noise
 * (CLICK), DRIVE into a soft clip that keeps a full sine as loud at any DRIVE; BOOM a macro over them (deeper, longer,
 * more SUB and DRIVE, less click). An accent full, any other hit at 78 %. The knobs keep it a kick, deep at the hit:
 * PUNCH 3 octaves at most, its fall over within ~120 ms (to -40 dB), so the low arrives at once; a fall long and high
 * (a zap, a laser) only through the matrix (B PUNCH, B SWEEP).
 * IMPACT: NOISE a burst of debris at the hit (60 .. 130 ms), COLOR its tone (dark rumble .. white .. a bright crack),
 * RING the hull ringing where it is struck (50 .. 400 ms): two modes, the first three octaves over the kick's note (in
 * tune with it, FOLLOW too), the second a metal's 2.76 x it dying twice as fast; all of it into DRIVE with the rest.
 * SCATTER: each hit its own angle and point on the hull (an accent comes straight). A steep hit punches harder and
 * falls sooner, a glancing one punches less and scrapes (more NOISE); near the nose (thin plating) it rings higher and
 * brighter, with more click, its RING an octave up and longer; aft (the heavy hull) deeper, with more SUB and DECAY,
 * its RING an octave down and shorter (RING at 0: none, wherever it strikes). At 0 every hit the same.
 * SEND: DIST, D-SEND, R-SEND copies of it into DISTROY's input (and what follows DISTROY in the patch), TIME's delay,
 * SPACE's reverb. Up to DIST's middle the dry kick stays whole; past it the dry fades, and at 100 all of the kick goes
 * through DISTROY. A send does nothing while its engine is off in the patch (DISTROY off: the dry stays whole).
 * FIRE, what strikes it while PLAY runs: its 16 steps (off, on, accent) on the master's grid with the master's SWING,
 * each quarter (the bar's one accented), each eighth (the quarters accented), RADAR's 1s, the notes SEQ A or SEQ B
 * plays (a track OFF too: a silent track as its trigger). FOLLOW, its pitch from a track's: ROOT A, B the track's
 * transpose (GLO + a key, ORBIT's XPOSE), so a kick tuned to a bass line moves with it; NOTE A, B at each hit the
 * note the track plays. Either way the pitch class only, in the octave nearest TUNE (-6 .. +5 semitones), so the kick
 * stays deep; B TUNE after it.
 * Where: on the first core. The hits and the step at the tick, before TRIG and the matrix, which read them
 * (sd_blast_fire); a hit's scatter and the values from the knobs, BOOM and the matrix (sd_bl_hit, sd_bl_params, in
 * the flash: at a hit and every eighth tick); its pitch and envelopes after the matrix each tick (sd_blast_tick); its
 * frames at the start of each render call, before the engines, so the sends have them (sd_blast_run); the dry after
 * VOLUME (sd_blast_mix), so the synth's VOLUME and DUCK never move it, at the inverse
 * of the patch's TRIM (the limiter's gain), so a patch's loudness never moves it either. The sends go in at that
 * inverse too, and through VOLUME and DUCK with the synth.
 * In the matrix: BLAST (its envelope) and PUMP (DUCK's curve: up at each hit, held, let go) as sources; B BOOM, B DECAY,
 * B PUNCH, B DRIVE, B LEVEL, B TUNE, B SWEEP and B NOISE as destinations (TUNE whole semitones in the master key, set at each
 * hit; PUNCH and SWEEP past the knobs' kick: up to 5 octaves, a fall to ~1 s); an ENV's TRIG and an LFO's ONE CYCLE on its
 * hits; DUCK, the synth under each hit */
#ifndef SD_BLAST_H
#define SD_BLAST_H

enum { SD_BF_STEPS, SD_BF_4, SD_BF_8, SD_BF_RADAR, SD_BF_SEQA, SD_BF_SEQB, SD_BFS };   /* FIRE */
enum { SD_BW_OFF, SD_BW_ROOTA, SD_BW_ROOTB, SD_BW_NOTEA, SD_BW_NOTEB, SD_BWS };   /* FOLLOW */
enum { SD_BL_TUNE, SD_BL_DECAY, SD_BL_PUNCH, SD_BL_BOOM, SD_BL_SWEEP, SD_BL_CLICK, SD_BL_DRIVE, SD_BL_SUB };   /* v[] */
enum { SD_BI_NOISE, SD_BI_COLOR, SD_BI_RING, SD_BI_SCATTER, SD_BI_DIST, SD_BI_DSEND, SD_BI_RSEND, SD_BIS };   /* x[] */
enum { SD_BO_PUNCH, SD_BO_SWEEP, SD_BO_CENTS, SD_BO_COLOR, SD_BO_CLICK, SD_BO_SUB, SD_BO_NOISE, SD_BO_DECAY,
       SD_BOS };                                /* a hit's scatter, so[] */
#define SD_BL_STEPS 16u
#define SD_BL_STEP(st, i) ((uint32_t)((st) >> (((i) & 15u) * 2u)) & 3u)   /* a step: 0 off, 1 on (2: on, an accent
                                                   where its VEL is 0, the engine's own) */
#define SD_BL_VN 78u                            /* a hit's velocity, % (100 an accent: the full hit) */
#define SD_BL_SET(st, i, x) (((st) & ~(3u << (((i) & 15u) * 2u))) | ((uint32_t)(x) & 3u) << (((i) & 15u) * 2u))
#define SD_LV_EB 16u                            /* SdPatch.lv's bits 4..6: ENV 1..3's TRIG is BLAST's hits
                                                   (env_trig's byte holds six choices for three, no seventh) */
static const int16_t SD_BL_MIN[8] = {21, 50, 0, -100, 20, 0, 0, 0};    /* (notes: 21 = 27.5 Hz; times as SD_ENV_MS) */
static const int16_t SD_BL_MAX[8] = {45, 115, 36, 100, 66, 100, 100, 100};
static const int16_t SD_BL_DEF[8] = {30, 81, 28, 20, 58, 18, 22, 25};  /* (its first sound: 46 Hz, ~350 ms, its
                                                   fall ~70 ms) */
static const uint8_t SD_BI_DEF[SD_BIS] = {0, 35, 0, 0, 0, 0, 0};       /* (IMPACT, SEND: none; COLOR a dark debris) */
#define SD_BL_LEVEL0 62u                         /* (at 1/4 about as loud as a factory patch's phrase: under its
                                                   loudest, the limiter left alone) */
#define SD_BL_PANV(p) ((int32_t)(p) * 32767 / 99)   /* PAN -99..99 as sd_pan_gains' -32767..32767 */

typedef struct {
    int16_t v[8];                               /* the main loop's (sd_engine_blast): TUNE DECAY PUNCH BOOM SWEEP
                                                   CLICK DRIVE SUB, in SD_BL_MIN .. SD_BL_MAX */
    uint32_t steps;                             /* its 16 steps, 2 bits each (SD_BL_STEP) */
    uint8_t level, duck, fire, on;              /* LEVEL 0..100; DUCK 0..100; FIRE (SD_BF_*); EDIT */
    uint8_t x[SD_BIS];                          /* NOISE COLOR RING SCATTER DIST D-SEND R-SEND, 0..100 */
    uint8_t follow;                             /* FOLLOW (SD_BW_*) */
    int8_t pan;                                 /* PAN -99 .. 99 (a balance, sd_pan_gains) */
    uint8_t svel[SD_BL_STEPS], smiss[SD_BL_STEPS], srol[SD_BL_STEPS];   /* each step's VEL (1..100 %; 0: by its
                                                   bits, SD_BL_VN or an accent), its PROB as the chance it is missed
                                                   (0..100 %, 0 always), its ROLL (0, 1 once; 2..4 its hits) */
    int8_t spit[SD_BL_STEPS];                   /* each step's PITCH, semitones from TUNE */
    uint8_t sq;                                 /* the tracks' notes this tick (bit k: track k, sd_seq_on) */
    uint8_t req;                                /* the main loop's: a hit now at this velocity (1..100 %), at the
                                                   PITCH rqp: a knob turned, a step set, while it does not play */
    int8_t rqp, stp;                            /* the request's PITCH; this hit's (its step's, sd_bl_step) */
    uint8_t rn, rv;                             /* ROLL: its hits to come in this 16th, their velocity */
    uint32_t rg, rd, prnd;                      /* ROLL: the grid at its next hit, between them; PROB's draws */
    uint8_t hit, acc;                           /* struck this tick (TRIG, the LFOs, DUCK); the last hit an accent */
    uint8_t step, live, dup;                    /* the 16th heard (0xFF: not playing); sounding; DUCK's hold */
    uint8_t slow, feed, nhp, pend;              /* ticks to sd_bl_params at most; a send live (DISTROY and SPACE
                                                   awake); COLOR a highpass; a knob changed (the main loop's) */
    int8_t tn;                                  /* B TUNE at the hit: semitones, in the key */
    int8_t sa, sp;                              /* the hit's angle (0 straight, +-100 glancing from above / below) and
                                                   point (-100 the nose .. 100 aft): the screen's too */
    int8_t so[SD_BOS];                          /* the hit's scatter on the values */
    uint16_t cnt;                               /* hits counted (the screen's) */
    union { int16_t mod[8]; uint32_t modw[4]; };   /* the matrix's: B BOOM, B DECAY, B PUNCH, B DRIVE, B LEVEL,
                                                   B TUNE, B SWEEP, B NOISE (modw: two a word, for the tick's look) */
    union { int16_t pm[6]; uint32_t pmw[3]; };  /* the first four, B SWEEP and B NOISE as sd_bl_params last took them
                                                   (modw[0], [1], [3]) */
    int16_t envq, pumpq;                        /* its envelope, PUMP (DUCK's curve): the matrix's sources (Q15) */
    int16_t panv, kd;                           /* PAN as it glides; DRIVE's gain (nrm's) */
    uint8_t dci, swi, nix, tix;                 /* the envelopes' times (SD_ENV_MS): DECAY, SWEEP, NOISE, RING */
    uint32_t ph, ph2, inc, nrnd, srnd;
    int32_t env, envs, sub, subs, cl, cls, pe;  /* the envelopes (Q30) and their steps a frame; the pitch's fall */
    int32_t no, nos, tt, ta, tas;               /* NOISE's envelope; RING's (tt as it decays, ta following it a
                                                   sub-block on: no click at a hit) */
    int32_t bc, pu;                             /* the pitch: cents, PUNCH's semitones */
    int32_t subg, clg, drv, nrm, g;             /* SUB's and CLICK's levels, DRIVE (Q8) and its make-up (Q12), the
                                                   level (Q15, LEVEL and B LEVEL) */
    int32_t nk, nog, nf, tgl;                   /* NOISE's filter (Q14) and level (Q14), its state; RING's level (Q15) */
    int32_t rk[2], rx[2], ry[2];                /* RING's two modes: 2 sin(w / 2) (Q16) and their states (a shear each
                                                   way: invertible whatever the rounding, so a mode neither dies nor
                                                   grows; ry the sine) */
    int32_t gs[3];                              /* DIST, D-SEND, R-SEND: their gains at the inverse of TRIM (Q13) */
    int32_t pit;                                /* the inverse of TRIM sd_bl_params last took */
    int32_t fol;                                /* DUCK's follower */
    int32_t dkd[2];                             /* DUCK's dip where the kick joins DISTROY (DIST): at this sub-block's
                                                   start and end (Q15, 0 none) */
    int32_t bb[32];                             /* its frames this call (mono, at its LEVEL: the sends', the dry's) */
} SdBlast;

#endif

#ifdef SD_BLAST_CODE
#undef SD_BLAST_CODE
SD_INLINE int32_t sd_bl_sin(uint32_t ph)        /* sin(2 pi ph / 2^32), Q15 (within 0.1 %): a parabola refined */
{
    int32_t x = (int32_t)ph >> 16, a = x < 0 ? -x : x, y = (x * (32768 - a)) >> 13;
    return y + ((((y * (y < 0 ? -y : y)) >> 15) - y) * 7373 >> 15);
}
SD_INLINE int32_t sd_bl_clip(int32_t y) { return (sd_cubic(y * 171) * 3) >> 9; }   /* 1.5 cubic(y / 1.5), Q15 */
SD_INLINE int32_t sd_bl_cl(int32_t v, int32_t lo, int32_t hi)   /* (the top first: in range, the chip's way on is
                                                   straight, a max inside it) */
{
    return v > hi ? hi : v < lo ? lo : v;
}
SD_INLINE int32_t sd_bl_cub(int32_t u)          /* sd_cubic's u - u^3 / 3 (Q23, clamped at +-1), its last step one
                                                   shift (to an LSB) */
{
    int32_t u15;
    u = sd_bl_cl(u, -8388608, 8388608);
    u15 = u >> 8;
    return u - (((((u15 * u15) >> 15) * u15 >> 15) * 10923) >> 7);
}
SD_INLINE uint32_t sd_bl_inc(int32_t cents)     /* a phase increment for a pitch in cents (MIDI x 100) */
{
    uint32_t n, f;
    cents = cents < 0 ? 0 : cents > 12700 ? 12700 : cents;
    n = (uint32_t)cents / 100u; f = (uint32_t)cents % 100u;
    return (uint32_t)(((uint64_t)(SD_INC_C9[n % 12u] >> (10u - n / 12u)) * SD_CENTS[99u + f]) >> 16);
}

/* the values from the knobs, BOOM and the matrix, the hit's scatter on them (in the flash: at a hit, and while it
   sounds when a knob, the matrix's B BOOM .. B DRIVE or TRIM moved, every eighth tick at most) */
SD_HOT static void sd_bl_params(SdEngine *e)
{
    SdBlast *b = &e->bl;
    const int8_t *o = b->so;
    int32_t m, v0, v5, v6, v7, kd, no, col, tl, it = e->itrim_q;
    b->pend = 0;
    b->pit = it;
    b->pmw[0] = b->modw[0]; b->pmw[1] = b->modw[1]; b->pmw[2] = b->modw[3];
    m = sd_bl_cl(b->v[SD_BL_BOOM] + b->mod[0] * 100 / 32767, -100, 100);
    v0 = b->v[SD_BL_TUNE] + b->tn;              /* (the note: TUNE and the hit's; BOOM leaves it, so a kick in tune
                                                   stays in tune; past the range, an octave in, the same note) */
    if (v0 < 15) v0 += 12 * ((26 - v0) / 12);
    if (v0 > 69) v0 -= 12 * ((v0 - 58) / 12);
    b->bc = v0 * 100 + o[SD_BO_CENTS] * 2;      /* (the scatter: +-2 semitones at most, in cents; none with FOLLOW) */
    b->dci = (uint8_t)sd_bl_cl(b->v[SD_BL_DECAY] + m * 14 / 100 + b->mod[1] * 55 / 32767 + o[SD_BO_DECAY], 50, 122);
    /* PUNCH and SWEEP: the knobs, BOOM and the scatter a kick (3.3 octaves, ~150 ms at most), the matrix past it */
    b->pu = sd_bl_cl(sd_bl_cl(b->v[SD_BL_PUNCH] + m * 4 / 100 + o[SD_BO_PUNCH], 0, 40) + b->mod[2] * 48 / 32767, 0, 63);
    b->swi = (uint8_t)sd_bl_cl(sd_bl_cl(b->v[SD_BL_SWEEP] + m * 4 / 100 + o[SD_BO_SWEEP], 14, 70) +
                               b->mod[6] * 30 / 32767, 14, 96);
    v5 = sd_bl_cl(b->v[SD_BL_CLICK] * (200 - m) / 200 + o[SD_BO_CLICK], 0, 100);
    v6 = sd_bl_cl(b->v[SD_BL_DRIVE] + m * 15 / 100 + b->mod[3] * 100 / 32767, 0, 100);
    v7 = sd_bl_cl(b->v[SD_BL_SUB] + m * 40 / 100 + o[SD_BO_SUB], 0, 100);
    b->subg = v7 * 295;
    b->clg = v5 * 229;
    kd = 256 + v6 * 1536 / 100;
    if (kd != b->kd || !b->nrm) {               /* (DRIVE's make-up: a full sine as loud at any DRIVE) */
        b->kd = (int16_t)kd;
        b->nrm = (32767 << 12) / (sd_bl_clip(32767 * kd >> 8) | 1);
    }
    b->drv = kd;
    /* NOISE: a one-pole lowpass from ~150 Hz (COLOR 0) to none (50), then its highpass up to ~4 kHz (100); the dark
       made up (x 4 at 0, none from 35 on: a lowpassed noise is quieter); its time longer with more of it, and glancing */
    no = sd_bl_cl(b->x[SD_BI_NOISE] + o[SD_BO_NOISE] + b->mod[7] * 100 / 32767, 0, 100);   /* (B NOISE: +-100) */
    col = sd_bl_cl(b->x[SD_BI_COLOR] + o[SD_BO_COLOR], 0, 100);
    b->nhp = col > 50;
    b->nk = col > 50 ? (col - 50) * (col - 50) * 4 : 350 + col * col * 32 / 5;
    b->nog = (no * 82 * (4096 + (col < 35 ? (35 - col) * (35 - col) * 10 : 0))) >> 12;   /* (Q14: half full scale at
                                                   100 %, its make-up on it) */
    b->nix = (uint8_t)sd_bl_cl(56 + no / 10 + (b->sa < 0 ? -b->sa : b->sa) / 12, 50, 80);
    /* RING: its level, its time 50 .. 400 ms (the nose longer); its pitch the hit's (sd_bl_hit) */
    tl = b->x[SD_BI_RING];
    b->tgl = tl * (200 - tl) * 49 / 50;         /* (RING 100: its first mode 0.3 of the kick's full; 40 two thirds of
                                                   that, its time shorter: a curve, so the middle is heard) */
    b->tix = (uint8_t)sd_bl_cl(54 + tl * 28 / 100 - b->sp / 20, 50, 90);
    /* the sends: Q13 at the inverse of TRIM (x 4 at most: a frame x it fits 32 bits) */
    {
        int32_t k;
        for (k = 0; k < 3; k++) {
            int32_t gk = (int32_t)(((int64_t)b->x[SD_BI_DIST + k] * 82 * it) >> 15);
            b->gs[k] = gk > 32767 ? 32767 : gk;
        }
    }
    b->slow = 7u;
}

/* a hit: its velocity (v %: 100 an accent, straight in), its scatter (an angle and a point, each its own), its
   envelopes from the top, its pitch from PUNCH and its step's PITCH (in the flash: a hit at most a tick) */
SD_HOT static void sd_bl_hit(SdEngine *e, uint32_t v)
{
    SdBlast *b = &e->bl;
    uint32_t acc = v >= 90u;
    int32_t vel = SD_ONE - SD_ONE / 100 * (100 - (int32_t)(v > 100u ? 100u : v)), t = b->mod[5];
    int32_t q = (t * 24 + (t < 0 ? -16383 : 16383)) / 32767;   /* B TUNE: whole semitones, the master key's */
    int32_t sc = b->x[SD_BI_SCATTER], a = 0, p = 0, g, f = 0;
    int8_t *o = b->so;
    if (b->follow && b->follow < SD_BWS) {      /* FOLLOW: SEQ A's or B's root as it plays now (its key, transposed
                                                   as its notes are: IN KEY, the master's key, RADAR's NOTES), or the
                                                   note it plays now (its step's, set before this in the tick), as a
                                                   pitch class nearest TUNE */
        const SdSeqT *tk = &e->t[(b->follow - 1u) & 1u];
        f = (int32_t)(b->follow >= SD_BW_NOTEA ? tk->seq_note[0] : sd_seq_xn(e, tk, sd_pat_key(&tk->pat))) -
            b->v[SD_BL_TUNE];
        f = ((f % 12) + 18) % 12 - 6;
    }
    f += b->stp;                                /* (its step's PITCH: B TUNE's key over it) */
    b->tn = (int8_t)(f + (q ? SD_FAR(sd_tq_snap)(e, (uint32_t)(b->v[SD_BL_TUNE] + f), q * 256) : 0));
    if (sc) {                                   /* (-128..127 each, x SCATTER) */
        b->srnd = b->srnd * 1664525u + 1013904223u;
        a = acc ? 0 : ((int32_t)(b->srnd >> 24 & 0xFFu) - 128) * sc / 128;
        p = ((int32_t)(b->srnd >> 16 & 0xFFu) - 128) * sc / 128;
    }
    b->sa = (int8_t)a;
    b->sp = (int8_t)p;
    g = a < 0 ? -a : a;                         /* glancing, 0..100 (50 the middle: as the knobs set it) */
    o[SD_BO_PUNCH] = (int8_t)((50 * sc / 100 - g) * 10 / 50);   /* steep: more PUNCH, sooner down; glancing: less */
    o[SD_BO_SWEEP] = (int8_t)((g - 50 * sc / 100) * 8 / 50);
    o[SD_BO_NOISE] = (int8_t)(g * 25 / 100);    /* glancing: it scrapes */
    o[SD_BO_CENTS] = (int8_t)(b->follow ? 0 : -p);   /* the nose higher, aft lower (x 2 cents); FOLLOW: the
                                                   track's note, whatever the point */
    o[SD_BO_COLOR] = (int8_t)(-p / 4);          /* the nose brighter */
    o[SD_BO_CLICK] = (int8_t)(-p * 3 / 10);
    o[SD_BO_SUB] = (int8_t)(p * 3 / 10);        /* aft: the heavy hull */
    o[SD_BO_DECAY] = (int8_t)(p / 25);
    b->env = b->sub = b->cl = b->no = b->tt = vel;
    b->pe = SD_ONE;
    b->ph = b->ph2 = 0;
    if (!b->live) b->panv = (int16_t)SD_BL_PANV(b->pan);   /* (silent till now: at its place at once) */
    b->live = 1;
    b->hit = 1;
    b->acc = (uint8_t)acc;
    b->cnt++;
    sd_bl_params(e);
    if (b->x[SD_BI_RING]) {                     /* RING struck: the first mode three octaves over the kick's note as
                                                   it strikes (the nose an octave up, aft one down; at most C8), the
                                                   second 2.76 x it (past 8 kHz an octave down); the pitch and the
                                                   modes' size set together, so a mode's size never drifts */
        int32_t rc = b->bc + 3600 + (b->sp < -40 ? 1200 : b->sp > 40 ? -1200 : 0);
        uint32_t i1, i2;
        while (rc > 10800) rc -= 1200;
        i1 = sd_bl_inc(rc);
        i2 = (i1 >> 2) * 11u;                   /* (2.75: a metal's 2.76 within 7 cents) */
        if (i2 > 779158000u) i2 >>= 1;          /* (8 kHz: 2^32 x 8000 / 44100) */
        b->rk[0] = sd_bl_sin(i1 >> 1) << 2;     /* (2 sin(w / 2), Q16: the shear's own frequency, exact) */
        b->rk[1] = sd_bl_sin(i2 >> 1) << 2;
        b->rx[0] = b->rx[1] = 16384;            /* (struck: at the top of its swing, its sine from 0) */
        b->ry[0] = b->ry[1] = 0;
    }
}

/* a 16th begins (s): its hit's velocity (0: none). STEPS: the step's PROB (a draw), its PITCH, its ROLL (its other
   hits over the 16th, from the grid: sd_blast_fire strikes them); 1/4 and 1/8 theirs, the one or the quarters
   accented */
SD_HOT static uint32_t sd_bl_step(SdEngine *e, uint32_t s)
{
    SdBlast *b = &e->bl;
    uint32_t v, n, st = SD_BL_STEP(b->steps, s);
    b->rn = 0;
    b->stp = 0;
    switch (b->fire) {
    case SD_BF_STEPS: break;
    case SD_BF_4: return s & 3u ? 0u : s ? SD_BL_VN : 100u;
    case SD_BF_8: return s & 1u ? 0u : s & 3u ? SD_BL_VN : 100u;
    default: return 0;
    }
    if (!st) return 0;
    if (b->smiss[s]) {
        b->prnd = b->prnd * 1664525u + 1013904223u;
        if ((b->prnd >> 16) % 100u < b->smiss[s]) return 0;
    }
    v = b->svel[s] ? (b->svel[s] > 100u ? 100u : b->svel[s]) : st >= 2u ? 100u : SD_BL_VN;
    b->stp = b->spit[s];
    n = b->srol[s];
    if (n > 1u) {                               /* (the 16th as the grid makes it: two a pair, the second late by
                                                   SWING) */
        const SdPattern *mp = &e->t[e->lead].pat;
        uint32_t pl = 2u * e->seq_len_q8, sw = mp->swing < 50u ? 50u : mp->swing > 75u ? 75u : mp->swing;
        uint32_t th = pl / 100u * sw, p0 = e->grid_q8 - e->grid_q8 % pl;
        n = n > 4u ? 4u : n;
        b->rd = (s & 1u ? pl - th : th) / n;
        b->rg = (s & 1u ? p0 + th : p0) + b->rd;
        b->rn = (uint8_t)(n - 1u);
        b->rv = (uint8_t)v;
    }
    return v;
}

/* the tick's events (t: SD_ET_*'s bits, TRIG's grid) -> a hit or none (its velocity); the 16th heard */
SD_RAM(tick) static void sd_blast_fire(SdEngine *e, uint32_t t)
{
    SdBlast *b = &e->bl;
    uint32_t sq = b->sq, s, h = b->req;
    b->sq = 0;
    b->hit = 0;
    b->req = 0;
    if (h) b->stp = b->rqp;                     /* (a ROLL's later hits keep their step's PITCH) */
    if (b->on && e->seq_run && e->seq_len_q8 && e->t[e->lead].seq_on) {
        {                                       /* the 16th at the grid: two a pair, the second late by SWING */
            const SdPattern *mp = &e->t[e->lead].pat;
            uint32_t pl = 2u * e->seq_len_q8, sw = mp->swing < 50u ? 50u : mp->swing > 75u ? 75u : mp->swing;
            uint32_t pos = e->grid_q8 % pl;
            s = (2u * (e->grid_q8 / pl) + (pos >= pl / 100u * sw ? 1u : 0u)) % SD_BL_STEPS;
        }
        if (s != b->step) {                     /* a 16th of its own begins (the first at PLAY: step 1) */
            b->step = (uint8_t)s;
            h = SD_FAR(sd_bl_step)(e, s);
        } else if (b->rn && (int32_t)(e->grid_q8 - b->rg) >= 0) {   /* ROLL: its next hit */
            b->rg += b->rd;
            b->rn--;
            h = b->rv;
        }
        if (b->fire == SD_BF_RADAR ? t >> SD_ET_RADAR & 1u : b->fire >= SD_BF_SEQA && sq >> (b->fire - SD_BF_SEQA) & 1u)
            h = SD_BL_VN, b->stp = 0;
    } else b->step = 0xFFu, b->rn = 0;
    if (h) SD_FAR(sd_bl_hit)(e, h);             /* (one a tick at most) */
}

SD_INLINE void sd_bl_env(int32_t *v, int32_t *st, int32_t idx)   /* a tick of a decay: its step a frame */
{
    int32_t to = sd_toward(*v, 0, SD_ENV_DEC[idx < 0 ? 0 : idx > 127 ? 127 : idx]);
    *st = (to - *v) >> SD_SUB_SHIFT;
}

/* after the matrix: its pitch, its envelopes' steps, its level (the values every eighth tick, sd_bl_params) */
SD_RAM(tick) static void sd_blast_tick(SdEngine *e)
{
    SdBlast *b = &e->bl;
    int np;
    b->panv = (int16_t)(b->panv + sd_step_to(SD_BL_PANV(b->pan) - b->panv, 3));   /* (gliding: no click) */
    if (!b->live) { b->envq = 0; b->feed = 0; return; }
    np = 0;
    if (b->slow) b->slow--;
    else if (b->pend || b->pit != e->itrim_q || b->pmw[0] != b->modw[0] || b->pmw[1] != b->modw[1] ||
             b->pmw[2] != b->modw[3]) {         /* (B LEVEL and B TUNE, modw[2], are the tick's and the hit's) */
        SD_FAR(sd_bl_params)(e);
        np = 1;
    }
    if (b->pe || np) {                          /* (the fall over and the values as they were: the pitch too) */
        b->inc = sd_bl_inc(b->bc + (int32_t)(((int64_t)b->pu * 100 * b->pe) >> 30));
        if (b->pe) b->pe = sd_toward(b->pe, 0, SD_ENV_DEC[b->swi]);
    }
    if (b->cl < 1024) b->cl = 0;               /* (the click and the debris done: to 0, so the noise's pass stops) */
    if (b->no < 1024) b->no = 0;
    sd_bl_env(&b->env, &b->envs, b->dci);
    sd_bl_env(&b->sub, &b->subs, b->dci + 5);
    if (b->cl) sd_bl_env(&b->cl, &b->cls, 18); else b->cls = 0;   /* (done: no step to work out) */
    if (b->no) sd_bl_env(&b->no, &b->nos, b->nix); else b->nos = 0;
    if (b->tt) b->tt = sd_toward(b->tt, 0, SD_ENV_DEC[b->tix]);
    b->tas = sd_tz(b->tt - b->ta, SD_SUB_SHIFT);   /* (RING: to its envelope over the sub-block) */
    if (!b->nog) b->no = b->nos = 0;            /* (NOISE, RING at 0: their frames are not made, nor their envelopes
                                                   kept: none holds it live) */
    if (!b->tgl) b->tt = b->ta = b->tas = 0;
    {                                           /* the level: LEVEL, B LEVEL (to 0 at -100 %, x 1.5 at +100 %): in the
                                                   middle each side whole, as the kick it was */
        int32_t bus = sd_bl_cl(32767 + b->mod[4], 0, 49151);
        b->g = ((int32_t)(b->level > 100u ? 100u : b->level) * 327 * bus) >> 15;
    }
    if (b->env < 1024 && b->sub < 1024 && !b->cl && !b->no && (!b->tgl || (b->tt < 65536 && b->ta < 65536))) {
                                                /* (RING: done at -84 dB) */
        b->live = 0;
        b->env = b->sub = b->cl = b->no = b->tt = b->ta = 0;
        b->envs = b->subs = b->cls = b->nos = b->tas = 0;
    }
    b->feed = (uint8_t)(b->live && (b->gs[0] | b->gs[1] | b->gs[2]));
    b->envq = (int16_t)(b->env > 0 ? b->env >> 15 : 0);
}

/* its frames this call, mono at its LEVEL, into bb (at the call's start: the sends and the dry read them). The
   debris and the ring first (one noise, its pole, RING's two modes: only while they or the click sound), then the
   tone, the click, DRIVE and its bus */
SD_RAM(render) static void sd_blast_run(SdEngine *e, uint32_t m)
{
    SdBlast *b = &e->bl;
    int32_t *bb = b->bb;
    uint32_t i, ph = b->ph, ph2 = b->ph2, inc = b->inc, inc2 = inc >> 1;
    int32_t env = b->env, envs = b->envs, sub = b->sub, subs = b->subs;
    /* the constants folded: DRIVE and sd_bl_clip's 1 / 1.5 one gain (Q8 x 171 / 16); its 1.5 and the make-up
       another (Q12 x 3); the level and 1 / 1.5 a third; 1.5 and the bus's 0.8 the last (x 3 x 26214). |x| < 98304,
       each product < 2^31. The envelopes stay as they are, frame by frame: the same frames however a call is cut */
    int32_t subg = b->subg, kin = (b->drv * 171) >> 4, kout = 3 * b->nrm, kg = (b->g * 171) >> 8;
    int nz = (b->cl | b->cls | (b->nog ? b->no | b->nos : 0) | (b->tgl ? b->ta | b->tas : 0)) != 0;
    if (nz) {
        uint32_t nr = b->nrnd;
        int32_t cl = b->cl, cls = b->cls, clg = b->clg, no = b->no, nos = b->nos, ta = b->ta, tas = b->tas;
        int32_t nf = b->nf, nk = b->nk, nog = b->nog, tgl = b->tgl;
        int32_t k0 = b->rk[0], k1 = b->rk[1], x0 = b->rx[0], y0 = b->ry[0], x1 = b->rx[1], y1 = b->ry[1];
        int32_t hm = b->nhp ? -1 : 0;           /* (COLOR's highpass: n - nf; its lowpass: nf) */
        for (i = 0; i < m; i++) {
            int32_t n, y, a = ta >> 15;
            nr = nr * 1664525u + 1013904223u;
            n = (int32_t)nr >> 16;
            nf += sd_step_to((n - nf) * nk, 14);   /* (|n - nf| < 2^16, nk <= 2^14) */
            x0 -= (k0 * y0) >> 16; y0 += (k0 * x0) >> 16;   /* (|k| < 2^17, |x|, |y| < 2^15) */
            x1 -= (k1 * y1) >> 16; y1 += (k1 * x1) >> 16;
            y = ((((n * (cl >> 15)) >> 15) * clg) >> 15) +
                (((((n & hm) + ((nf ^ hm) - hm)) * (no >> 16)) >> 14) * nog >> 14) +
                (((((y0 * a) >> 14) + ((((y1 * a) >> 15) * a) >> 15)) * tgl) >> 15);
            bb[i] = y;
            cl += cls; no += nos; ta += tas;
        }
        b->nrnd = nr; b->nf = nf;
        b->rx[0] = x0; b->ry[0] = y0; b->rx[1] = x1; b->ry[1] = y1;
        b->cl = cl; b->no = no; b->ta = ta;
    }
    {
        volatile int32_t nv = nz ? -1 : 0;      /* (the noise's frames in, or none: one loop, the RAM code's room; read
                                                   once as a value the compiler cannot know, so the loop masks, not a
                                                   branch a frame: on the chip a branch taken costs ~6 instructions) */
        int32_t nm = nv;
        for (i = 0; i < m; i++) {
            int32_t x = ((sd_bl_sin(ph) * (env >> 15)) >> 15) + ((((sd_bl_sin(ph2) * (sub >> 15)) >> 15) * subg) >> 15) +
                        (bb[i] & nm);
            ph += inc; ph2 += inc2;
            env += envs; sub += subs;
            x = ((sd_bl_cub((sd_bl_cl(x, -98304, 98304) * kin) >> 4) >> 6) * kout) >> 15;
            bb[i] = ((sd_bl_cub((x * kg) >> 7) >> 8) * 78642) >> 16;   /* (its bus: soft at 0.8 of full scale) */
        }
    }
    b->ph = ph; b->ph2 = ph2;
    b->env = env; b->sub = sub;
}

/* the dry into the output (after VOLUME, before the DC blocker and the limiter), at its PAN, at the inverse of TRIM.
   DIST past the middle fades it (100: all of the kick through DISTROY), while DISTROY is on to take it */
SD_RAM(render) static void sd_blast_mix(const SdEngine *e, int32_t *out, uint32_t m)
{
    const int32_t *bb = e->bl.bb;
    uint32_t i;
    int32_t xd = e->d.on ? e->bl.x[SD_BI_DIST] : 0, dg = xd > 50 ? (100 - xd) * 655 : 32768;   /* (x 32768 / 50) */
    int32_t pv = e->bl.panv, far = 32768 - (((pv < 0 ? -pv : pv) * 3) >> 2);   /* (sd_pan_gains: never one side) */
    int32_t gl = (int32_t)(((int64_t)(pv > 0 ? far : 32768) * e->itrim_q) >> 17);   /* (Q13, x 4 at most: |bb| <
                                                   2^15, a frame x it fits 32 bits) */
    int32_t gr = (int32_t)(((int64_t)(pv < 0 ? far : 32768) * e->itrim_q) >> 17);
    gl = (gl > 32767 ? 32767 : gl) * dg >> 15;  /* (< 2^30) */
    gr = (gr > 32767 ? 32767 : gr) * dg >> 15;
    for (i = 0; i < m; i++) {
        out[2u * i] += (bb[i] * gl) >> 13;
        out[2u * i + 1u] += (bb[i] * gr) >> 13;
    }
}

/* DIST: a copy into DISTROY's input (stereo, as the synth there), at the inverse of TRIM; what is there before it
   (the synth) at DUCK's dip first, so DUCK never takes the kick's own part (mod_tick: DIST moves the dip from the
   output to here), a ramp over the sub-block as VOLUME's */
SD_RAM(render) static void sd_blast_dist(const SdEngine *e, int32_t *d, uint32_t m, uint32_t pos)
{
    const int32_t *bb = e->bl.bb;
    int32_t gd = e->bl.gs[0], d0 = e->bl.dkd[0], dd = e->bl.dkd[1] - d0;
    int32_t ga = (32768 - d0) * (int32_t)SD_SUB - dd * (int32_t)pos;
    uint32_t i;
    for (i = 0; i < m; i++, ga -= dd) {
        int32_t y = (bb[i] * gd) >> 13, g = ga >> SD_SUB_SHIFT;
        d[2u * i] = (int32_t)(((int64_t)d[2u * i] * g) >> 15) + y;
        d[2u * i + 1u] = (int32_t)(((int64_t)d[2u * i + 1u] * g) >> 15) + y;
    }
}
#endif
