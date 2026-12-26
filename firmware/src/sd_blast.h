/* sd_blast.h -- BLAST: one kick on the master's grid (ARP's third page). Included by sd_engine.h: its struct
 * (SdBlast) before the engine's, its code after the helpers it uses (SD_BLAST_CODE).
 *
 * The sound: a sine falling PUNCH semitones into its TUNE over SWEEP, its SUB an octave down, a click of noise
 * (CLICK), DRIVE into a soft clip that keeps a full sine as loud at any DRIVE; BOOM a macro over them (deeper, longer,
 * more SUB and DRIVE, less click). An accent full, any other hit at 78 %. The knobs keep it a kick, deep at the hit:
 * PUNCH 3 octaves at most, its fall over within ~120 ms (to -40 dB), so the low arrives at once; a fall long and high
 * (a zap, a laser) only through the matrix (B PUNCH, B SWEEP).
 * HIT: RING the hull ringing where it is struck (50 .. 400 ms): two modes, the first three octaves over the kick's note (in
 * tune with it, FOLLOW too), the second a metal's 2.76 x it dying twice as fast; all of it into DRIVE with the rest.
 * SCATTER: each hit its own angle and point on the hull (an accent comes straight). A steep hit punches harder and
 * falls sooner, a glancing one punches less and scrapes (more of a linked NOISE); near the nose (thin plating) it rings higher and
 * brighter, with more click, its RING an octave up and longer; aft (the heavy hull) deeper, with more SUB and DECAY,
 * its RING an octave down and shorter (RING at 0: none, wherever it strikes). At 0 every hit the same.
 * SEND: DIST, D-SEND, R-SEND copies of it into DISTROY's input (and what follows DISTROY in the patch), TIME's delay,
 * SPACE's reverb. Up to DIST's middle the dry kick stays whole; past it the dry fades, and at 100 all of the kick goes
 * through DISTROY. A send does nothing while its engine is off in the patch (DISTROY off: the dry stays whole).
 * FIRE, what strikes it while PLAY runs: its steps (off, on, accent) on the master's grid with the master's SWING, LENGTH
 * (1..16) and DIV its own as SEQ's (sd_bl_grid: a round of 5 against the bar's 16; RESYNC's bars: step 1 again),
 * each quarter (the bar's one accented), each eighth (the quarters accented), RADAR's 1s, the notes SEQ A or SEQ B
 * plays (a track OFF too: a silent track as its trigger). FOLLOW, its pitch from a track's: ROOT A, B the track's
 * transpose (GLO + a key, ORBIT's XPOSE), so a kick tuned to a bass line moves with it; NOTE A, B at each hit the
 * note the track plays. Either way the pitch class only, in the octave nearest TUNE (-6 .. +5 semitones), so the kick
 * stays deep; B TUNE after it.
 * NOISE, the debris (ARP's fourth page): one voice of noise, DECAY its time, COLOR its tone (dark rumble .. white ..
 * bright), LEVEL. Its FIRE says whose it is. LINK: the kick's, struck with it, through its DRIVE, its sends and its PAN.
 * Any other (its own 16 steps, each eighth or sixteenth, RADAR's 1s, SEQ A's or B's notes): a voice beside the kick,
 * whether BLAST is on or not, with its own sends and PAN; short and bright a hat, longer and darker a snare. Each
 * step its VEL, DECAY, COLOR and ROLL, so both fit one row (its LENGTH and DIV its own); a hit takes over from the one before (one voice: a snare
 * cuts a hat). Its COLOR past the middle a highpass twice as steep as a linked one's. It never ducks the synth, and
 * the matrix's BLAST and PUMP, TRIG and ONE CYCLE are the kick's alone. Its hits and values in the flash (sd_ns_*), its
 * frames, tick and mix beside the kick's.
 * Where: on the first core. The hits and the step at the tick, before TRIG and the matrix, which read them
 * (sd_blast_fire); a hit's scatter and the values from the knobs, BOOM and the matrix (sd_bl_hit, sd_bl_params, in
 * the flash: at a hit and every eighth tick); its pitch and envelopes after the matrix each tick (sd_blast_tick); its
 * frames at the start of each render call, before the engines, so the sends have them (sd_blast_run); the dry after
 * VOLUME (sd_blast_mix), so the synth's VOLUME and DUCK never move it, at the inverse
 * of the patch's TRIM (the limiter's gain), so a patch's loudness never moves it either. The sends go in at that
 * inverse too, and through VOLUME and DUCK with the synth.
 * In the matrix: BLAST (its envelope) and PUMP (DUCK's curve: up at each hit, held, let go) as sources; B BOOM, B DECAY,
 * B PUNCH, B DRIVE, B LEVEL, B TUNE, B SWEEP, N LEVEL, N DECAY and N COLOR as destinations (TUNE whole semitones in the master key, set at each
 * hit; PUNCH and SWEEP past the knobs' kick: up to 5 octaves, a fall to ~1 s); an ENV's TRIG and an LFO's ONE CYCLE on its
 * hits; DUCK, the synth under each hit */
#ifndef SD_BLAST_H
#define SD_BLAST_H

enum { SD_BF_STEPS, SD_BF_4, SD_BF_8, SD_BF_RADAR, SD_BF_SEQA, SD_BF_SEQB, SD_BFS };   /* FIRE */
enum { SD_BW_OFF, SD_BW_ROOTA, SD_BW_ROOTB, SD_BW_NOTEA, SD_BW_NOTEB, SD_BWS };   /* FOLLOW */
enum { SD_NF_LINK, SD_NF_STEPS, SD_NF_8, SD_NF_16, SD_NF_RADAR, SD_NF_SEQA, SD_NF_SEQB, SD_NFS };   /* NOISE's FIRE */
enum { SD_BL_TUNE, SD_BL_DECAY, SD_BL_PUNCH, SD_BL_BOOM, SD_BL_SWEEP, SD_BL_CLICK, SD_BL_DRIVE, SD_BL_SUB };   /* v[] */
enum { SD_BI_NOISE, SD_BI_COLOR, SD_BI_RING, SD_BI_SCATTER, SD_BI_DIST, SD_BI_DSEND, SD_BI_RSEND, SD_BIS };   /* x[]
                                                   (the first two NOISE's LEVEL and COLOR) */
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
static const uint8_t SD_BI_DEF[SD_BIS] = {0, 35, 0, 0, 0, 0, 0};       /* (none; COLOR a dark debris) */
#define SD_NL_MIN 28                            /* NOISE's DECAY, a place in SD_ENV_MS: 8 ms .. 0.8 s; a step's */
#define SD_NL_MAX 92                            /* +-31 on it */
#define SD_NL_DEF 56                            /* (as the kick's debris was at NOISE 0) */
#define SD_BL_LEVEL0 62u                         /* (at 1/4 about as loud as a factory patch's phrase: under its
                                                   loudest, the limiter left alone) */
#define SD_BL_PANV(p) ((int32_t)(p) * 32767 / 99)   /* PAN -99..99 as sd_pan_gains' -32767..32767 */

typedef struct {                                /* a row's clock (BLAST's steps, NOISE's): */
    uint32_t lo, w, len;                        /* the grid where its step now began, that step's length, the 16th's as
                                                   both were worked out (0: work them out) */
    uint32_t n, d;                              /* its step's number from PLAY, at this DIV (SD_SDIV index) */
} SdBlRow;
typedef struct {
    int16_t v[8];                               /* the main loop's (sd_engine_blast): TUNE DECAY PUNCH BOOM SWEEP
                                                   CLICK DRIVE SUB, in SD_BL_MIN .. SD_BL_MAX */
    uint32_t steps;                             /* its 16 steps, 2 bits each (SD_BL_STEP) */
    uint8_t level, duck, fire, on;              /* LEVEL 0..100; DUCK 0..100; FIRE (SD_BF_*); EDIT */
    uint8_t x[SD_BIS];                          /* NOISE COLOR RING SCATTER DIST D-SEND R-SEND, 0..100 */
    uint8_t follow;                             /* FOLLOW (SD_BW_*) */
    uint8_t rlen[2], rdiv[2];                   /* BLAST's and NOISE's LENGTH (1..16 steps; 0: 16) and DIV (SD_SDIV
                                                   index + 1; 0: 1/16) */
    int8_t pan;                                 /* PAN -99 .. 99 (a balance, sd_pan_gains) */
    uint8_t svel[SD_BL_STEPS], smiss[SD_BL_STEPS], srol[SD_BL_STEPS];   /* each step's VEL (1..100 %; 0: by its
                                                   bits, SD_BL_VN or an accent), its PROB as the chance it is missed
                                                   (0..100 %, 0 always), its ROLL (0, 1 once; 2..4 its hits) */
    int8_t spit[SD_BL_STEPS];                   /* each step's PITCH, semitones from TUNE */
    uint8_t non, nfire, nlen, nsx[3];           /* NOISE (the main loop's): ON, its FIRE (SD_NF_*), DECAY (SD_NL_*),
                                                   its own DIST, D-SEND, R-SEND, 0..100 (LEVEL and COLOR: x[]) */
    int8_t npan;                                /* its own PAN */
    uint16_t nst;                               /* its 16 steps, a bit each */
    uint32_t nroll;                             /* each step's ROLL, 2 bits (0..3: 1..4 hits) */
    uint8_t nvel[SD_BL_STEPS];                  /* each step's VEL (1..100 %; 0: SD_BL_VN) */
    int8_t nsl[SD_BL_STEPS], nsc[SD_BL_STEPS];  /* each step's DECAY (places) and COLOR (%), on the knobs' */
    uint8_t nreq, nrqs;                         /* the main loop's: a hit now at this velocity, as step nrqs (0xFF none) */
    uint8_t nown, nlive, nfeed, npend, nslow;   /* a voice of its own (not LINK); sounding; a send live; a knob changed;
                                                   ticks to sd_ns_params at most */
    uint8_t nrn, nrv, ni;                       /* ROLL's: its hits to come, their velocity; the step it plays (0xFF: a
                                                   hit no step made) */
    uint8_t ncl, hst;                           /* its COLOR now, 0..100 (the screen's; nix its DECAY); the step BLAST's
                                                   last hit fell in (the screen's; 0xFF: not playing) */
    uint16_t ncnt;                              /* its hits counted (the screen's) */
    uint32_t nrg, nrd, nrnd2;                   /* ROLL's: the grid at its next hit, between them; its noise */
    int32_t nf2, npit, ngs[3];                  /* its highpass's second pole; TRIM's inverse sd_ns_params last took; its
                                                   sends' gains (Q13) */
    uint32_t nmw;                               /* N DECAY and N COLOR as sd_ns_params last took them (modw[4]) */
    int16_t nml, npanv;                         /* N LEVEL the same (mod[7]); its PAN as it glides */
    uint8_t sq;                                 /* the tracks' notes this tick (bit k: track k, sd_seq_on) */
    uint8_t req;                                /* the main loop's: a hit now at this velocity (1..100 %), at the
                                                   PITCH rqp: a knob turned, a step set, while it does not play */
    int8_t rqp, stp;                            /* the request's PITCH; this hit's (its step's, sd_bl_step) */
    uint8_t rn, rv;                             /* ROLL: its hits to come in this 16th, their velocity */
    uint32_t rg, rd, prnd;                      /* ROLL: the grid at its next hit, between them; PROB's draws */
    uint8_t hit, acc;                           /* struck this tick (TRIG, the LFOs, DUCK); the last hit an accent */
    uint8_t step, live, dup;                    /* its step now (0xFF: not playing); sounding; DUCK's hold */
    uint8_t nstep;                              /* NOISE's step now, a voice of its own (0xFF: not playing) */
    SdBlRow row[2];                             /* the two rows' clocks */
    uint8_t slow, feed, nhp, pend;              /* ticks to sd_bl_params at most; a send live (DISTROY and SPACE
                                                   awake); COLOR a highpass; a knob changed (the main loop's) */
    int8_t tn;                                  /* B TUNE at the hit: semitones, in the key */
    int8_t sa, sp;                              /* the hit's angle (0 straight, +-100 glancing from above / below) and
                                                   point (-100 the nose .. 100 aft): the screen's too */
    int8_t so[SD_BOS];                          /* the hit's scatter on the values */
    uint16_t cnt;                               /* hits counted (the screen's) */
    union { int16_t mod[10]; uint32_t modw[5]; };   /* the matrix's: B BOOM, B DECAY, B PUNCH, B DRIVE, B LEVEL,
                                                   B TUNE, B SWEEP, N LEVEL, N DECAY, N COLOR (modw: two a word, for
                                                   the tick's look) */
    union { int16_t pm[8]; uint32_t pmw[4]; };  /* the first four, B SWEEP and NOISE's three as sd_bl_params last took
                                                   them (modw[0], [1], [3], [4]; NOISE its own voice: B SWEEP) */
    int16_t envq, pumpq;                        /* its envelope, PUMP (DUCK's curve): the matrix's sources (Q15) */
    int16_t panv, kd;                           /* PAN as it glides; DRIVE's gain (nrm's) */
    uint8_t dci, swi, nix, tix;                 /* the envelopes' times (SD_ENV_MS): DECAY, SWEEP, NOISE, RING */
    uint32_t ph, ph2, inc, nrnd, srnd;
    int32_t env, envs, sub, subs, cl, cls, pe;  /* the envelopes (Q30) and their steps a frame; the pitch's fall */
    int32_t no, nos, tt, ta, tas;               /* NOISE's envelope (the kick's, or its own voice's); RING's (tt as it decays, ta following it a
                                                   sub-block on: no click at a hit) */
    int32_t bc, pu;                             /* the pitch: cents, PUNCH's semitones */
    int32_t subg, clg, drv, nrm, g;             /* SUB's and CLICK's levels, DRIVE (Q8) and its make-up (Q12), the
                                                   level (Q15, LEVEL and B LEVEL) */
    int32_t nk, nog, nf, tgl;                   /* NOISE's filter (Q14) and level (Q14; its own voice's: its bus's
                                                   gain), its state; RING's level (Q15) */
    int32_t rk[2], rx[2], ry[2];                /* RING's two modes: 2 sin(w / 2) (Q16) and their states (a shear each
                                                   way: invertible whatever the rounding, so a mode neither dies nor
                                                   grows; ry the sine) */
    int32_t gs[3];                              /* DIST, D-SEND, R-SEND: their gains at the inverse of TRIM (Q13) */
    int32_t pit;                                /* the inverse of TRIM sd_bl_params last took */
    int32_t fol;                                /* DUCK's follower */
    int32_t dkd[2];                             /* DUCK's dip where the kick joins DISTROY (DIST): at this sub-block's
                                                   start and end (Q15, 0 none) */
    int32_t bb[32];                             /* its frames this call (mono, at its LEVEL: the sends', the dry's) */
    int32_t nb[32];                             /* NOISE's, a voice of its own (the same) */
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

/* NOISE's filter for a COLOR, its make-up and time: a one-pole lowpass from ~150 Hz (COLOR 0) to none (50), then its
   highpass up to ~4 kHz (100); the dark made up (x 4 at 0, none from 35 on: a lowpassed noise is quieter), Q12 */
SD_HOT static int32_t sd_ns_set(SdBlast *b, int32_t col, int32_t len)
{
    b->ncl = (uint8_t)col;
    b->nhp = col > 50;
    b->nk = col > 50 ? (col - 50) * (col - 50) * 4 : 350 + col * col * 32 / 5;
    b->nix = (uint8_t)sd_bl_cl(len, SD_NL_MIN, SD_NL_MAX);
    return 4096 + (col < 35 ? (35 - col) * (35 - col) * 10 : 0);
}
SD_INLINE int32_t sd_ns_len(const SdBlast *b) { return b->nlen + b->mod[8] * 55 / 32767; }   /* DECAY, N DECAY on it */
SD_INLINE int32_t sd_ns_mod(int32_t v, int32_t m) { return sd_bl_cl(v + m * 100 / 32767, 0, 100); }

/* the values from the knobs, BOOM and the matrix, the hit's scatter on them (in the flash: at a hit, and while it
   sounds when a knob, the matrix's B BOOM .. B DRIVE or TRIM moved, every eighth tick at most) */
SD_HOT static void sd_bl_params(SdEngine *e)
{
    SdBlast *b = &e->bl;
    const int8_t *o = b->so;
    int32_t m, v0, v5, v6, v7, kd, tl, it = e->itrim_q;
    b->pend = 0;
    b->pit = it;
    b->pmw[0] = b->modw[0]; b->pmw[1] = b->modw[1]; b->pmw[2] = b->modw[3]; b->pmw[3] = b->modw[4];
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
    if (b->non && !b->nfire) {                  /* NOISE linked: the kick's debris, longer with more of it, and
                                                   glancing (N LEVEL +-100) */
        int32_t x = b->x[SD_BI_NOISE], no = sd_bl_cl(x + o[SD_BO_NOISE] + b->mod[7] * 100 / 32767, 0, 100);
        int32_t mk = sd_ns_set(b, sd_ns_mod(b->x[SD_BI_COLOR] + o[SD_BO_COLOR], b->mod[9]),
                               sd_ns_len(b) + no / 10 - x / 10 + (b->sa < 0 ? -b->sa : b->sa) / 12);
        b->nog = (no * 82 * mk) >> 12;          /* (Q14: half full scale at 100 %, its make-up on it) */
    } else if (!b->nown) b->nog = 0;            /* (NOISE off) */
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
    b->env = b->sub = b->cl = b->tt = vel;
    if (!b->nown) b->no = vel;
    b->pe = SD_ONE;
    b->ph = b->ph2 = 0;
    if (!b->live) b->panv = (int16_t)SD_BL_PANV(b->pan);   /* (silent till now: at its place at once) */
    b->live = 1;
    b->hit = 1;
    b->acc = (uint8_t)acc;
    b->hst = b->step;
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

/* a row's step at the grid now (r 0 BLAST, 1 NOISE), as SEQ's: DIV a step's length, two a pair, the second late by
   SWING; its number from PLAY (lap: the grid's rounds of 48 16ths, a whole number of every DIV's pairs), LENGTH the
   steps a round. RESYNC's bars: step 1 again at the first step on or after each line. The DIV and the LENGTH only
   when its own steps play (own); else the bar's 16 16ths -> the step; *nw 1: one begins now */
SD_HOT static uint32_t sd_bl_grid(SdEngine *e, uint32_t r, uint32_t own, uint32_t *nw)
{
    SdBlast *b = &e->bl;
    SdBlRow *c = &b->row[r];
    const SdPattern *mp = &e->t[e->lead].pat;
    uint32_t was = r ? b->nstep : b->step, d = own && b->rdiv[r] && b->rdiv[r] <= SD_SDIVS ? b->rdiv[r] - 1u : 2u;
    uint32_t len = own && b->rlen[r] && b->rlen[r] < SD_BL_STEPS ? b->rlen[r] : SD_BL_STEPS;
    uint32_t num = SD_SDIV_NUM[d], den = SD_SDIV_DEN[d], pl = 2u * (e->seq_len_q8 * num / den), n, k, pos;
    uint32_t sw = mp->swing < 50u ? 50u : mp->swing > 75u ? 75u : mp->swing, th = pl / 100u * sw;
    k = e->grid_q8 / pl;
    pos = e->grid_q8 - k * pl;
    n = e->grid_lap * (48u * den / num) + 2u * k + (pos >= th);
    c->lo = k * pl + (pos >= th ? th : 0u);
    c->w = pos >= th ? pl - th : th;
    c->len = e->seq_len_q8;
    *nw = was == 0xFFu || d != c->d ? e->grid_q8 - c->lo < c->w / 4u : n != c->n;   /* (switched on, or a new DIV, late
                                                   in a step: from the next) */
    c->n = n;
    c->d = d;
    if (e->rs_mode >= SD_RS_BAR1) {             /* (in DEN-ths of a 16th: step i at i x NUM, a line each bars x 16) */
        uint32_t line = (16u << (e->rs_mode - SD_RS_BAR1)) * den;
        n -= (n * num / line * line + num - 1u) / num;
    }
    return n % len;
}
/* ROLL: n hits over the row's step now -> between them; *rg the grid at its second */
SD_INLINE uint32_t sd_bl_roll(const SdBlRow *c, uint32_t n, uint32_t *rg)
{
    uint32_t d = c->w / n;
    *rg = c->lo + d;
    return d;
}

/* a step begins (s): its hit's velocity (0: none). STEPS: the step's PROB (a draw), its PITCH, its ROLL (its other
   hits over the step, from the grid: sd_blast_fire strikes them); 1/4 and 1/8 theirs, the one or the quarters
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
    if (n > 1u) {
        n = n > 4u ? 4u : n;
        b->rd = sd_bl_roll(&b->row[0], n, &b->rg);
        b->rn = (uint8_t)(n - 1u);
        b->rv = (uint8_t)v;
    }
    return v;
}

/* NOISE, a voice of its own: its values from the knobs, its step's and the matrix (at a hit; while it sounds when one
   moved, every eighth tick at most) */
SD_HOT static void sd_ns_params(SdEngine *e)
{
    SdBlast *b = &e->bl;
    uint32_t i = b->ni, k;
    int32_t it = e->itrim_q, mk;
    b->npend = 0;
    b->npit = it;
    b->nml = b->mod[7]; b->nmw = b->modw[4];
    mk = sd_ns_set(b, sd_ns_mod(b->x[SD_BI_COLOR] + (i < SD_BL_STEPS ? b->nsc[i] : 0), b->mod[9]),
                   sd_ns_len(b) + (i < SD_BL_STEPS ? b->nsl[i] : 0));
    if (b->nhp) mk = (4096 << 14) / (16384 - b->nk);   /* (the highpass takes (1 - nk)^2 of it: half of that back,
                                                   so a bright hat is as loud as a white one) */
    b->nog = (((sd_ns_mod(b->x[SD_BI_NOISE], b->mod[7]) * 327 * 171) >> 8) * mk) >> 12;   /* (its bus's gain: 1 / 1.5
                                                   full scale at 100 %, x 4 at the darkest: a frame x it < 2^31) */
    for (k = 0; k < 3u; k++) {
        int32_t gk = (int32_t)(((int64_t)b->nsx[k] * 82 * it) >> 15);
        b->ngs[k] = gk > 32767 ? 32767 : gk;
    }
    b->nslow = 7u;
}
SD_HOT static void sd_ns_hit(SdEngine *e, uint32_t v, uint32_t i)   /* its hit: at v %, as step i's (0xFF: none's) */
{
    SdBlast *b = &e->bl;
    b->ni = (uint8_t)i;
    b->no = SD_ONE - SD_ONE / 100 * (100 - (int32_t)(v > 100u ? 100u : v));
    if (!b->nlive) b->npanv = (int16_t)SD_BL_PANV(b->npan);
    b->nlive = 1;
    b->ncnt++;
    sd_ns_params(e);
}
/* its tick's events: s its step playing (0xFF: not playing), nw one that begins now; sq the tracks' notes. 1/8 and
   1/16 the quarters full, the eighths at 78 %, the 16ths between at 55 */
SD_HOT static void sd_ns_fire(SdEngine *e, uint32_t t, uint32_t sq, uint32_t s, uint32_t nw)
{
    SdBlast *b = &e->bl;
    uint32_t h = b->nreq, i = b->nrqs, f = b->nfire;
    b->nreq = 0;
    if (s >= SD_BL_STEPS || nw) b->nrn = 0;
    if (s < SD_BL_STEPS) {
        if (f == SD_NF_STEPS) {
            if (nw && b->nst >> s & 1u) {
                uint32_t n = (b->nroll >> (2u * s) & 3u) + 1u;
                i = s;
                h = b->nvel[s] ? b->nvel[s] : SD_BL_VN;
                if (n > 1u) {
                    b->nrd = sd_bl_roll(&b->row[1], n, &b->nrg);
                    b->nrn = (uint8_t)(n - 1u);
                    b->nrv = (uint8_t)h;
                }
            } else if (b->nrn && (int32_t)(e->grid_q8 - b->nrg) >= 0) {
                b->nrg += b->nrd;
                b->nrn--;
                h = b->nrv;
                i = s;
            }
        } else if (f <= SD_NF_16 ? nw && (f == SD_NF_16 || !(s & 1u)) :
                   f == SD_NF_RADAR ? t >> SD_ET_RADAR & 1u : sq >> (f - SD_NF_SEQA) & 1u) {
            h = f > SD_NF_16 || (s & 3u) == 2u ? SD_BL_VN : s & 1u ? 55u : 100u;
            i = 0xFFu;
        }
    }
    if (h) sd_ns_hit(e, h, i);
}

/* row r's step (its last until the grid is past it: the rest once a step, in the flash) */
#define SD_BL_ROW(r, was, own, nw) (e->grid_q8 - b->row[r].lo < b->row[r].w && b->row[r].len == e->seq_len_q8 && (was) != 0xFFu ? \
                                    (was) : SD_FAR(sd_bl_grid)(e, r, own, &(nw)))
/* the tick's events (t: SD_ET_*'s bits, TRIG's grid) -> a hit or none (its velocity); the rows' steps */
SD_RAM(tick) static void sd_blast_fire(SdEngine *e, uint32_t t)
{
    SdBlast *b = &e->bl;
    uint32_t sq = b->sq, s = 0xFFu, ns = 0xFFu, h = b->req, nw = 0, nn = 0, own = b->non && b->nfire;
    b->sq = 0;
    b->hit = 0;
    b->req = 0;
    if (own != b->nown) {                       /* (NOISE: LINK and back, on or off: from silence) */
        b->nown = (uint8_t)own;
        b->no = b->nos = 0;
        b->nlive = b->nfeed = b->nrn = 0;
        b->pend = 1;
    }
    if (h) b->stp = b->rqp;                     /* (a ROLL's later hits keep their step's PITCH) */
    if ((b->on | own) && e->seq_run && e->seq_len_q8 && e->t[e->lead].seq_on) {
        if (own) ns = SD_BL_ROW(1, b->nstep, b->nfire == SD_NF_STEPS, nn);
        if (b->on) {
            s = SD_BL_ROW(0, b->step, b->fire == SD_BF_STEPS, nw);
            if (nw) h = SD_FAR(sd_bl_step)(e, s);
            else if (b->rn && (int32_t)(e->grid_q8 - b->rg) >= 0) {   /* ROLL: its next hit */
                b->rg += b->rd;
                b->rn--;
                h = b->rv;
            }
            if (b->fire == SD_BF_RADAR ? t >> SD_ET_RADAR & 1u :
                                         b->fire >= SD_BF_SEQA && sq >> (b->fire - SD_BF_SEQA) & 1u)
                h = SD_BL_VN, b->stp = 0;
        }
    }
    b->step = (uint8_t)s;
    b->nstep = (uint8_t)ns;
    if (!b->on || s == 0xFFu) b->rn = 0;
    if (h) SD_FAR(sd_bl_hit)(e, h);             /* (one a tick at most) */
    if (own) SD_FAR(sd_ns_fire)(e, t, sq, ns, nn);
}

SD_INLINE void sd_bl_env(int32_t *v, int32_t *st, int32_t idx)   /* a tick of a decay: its step a frame */
{
    int32_t to = sd_toward(*v, 0, SD_ENV_DEC[idx < 0 ? 0 : idx > 127 ? 127 : idx]);
    *st = (to - *v) >> SD_SUB_SHIFT;
}

/* NOISE's own voice after the matrix: its envelope's step, its PAN, its values when one moved */
SD_RAM(tick) static void sd_ns_tick(SdEngine *e)
{
    SdBlast *b = &e->bl;
    b->npanv = (int16_t)(b->npanv + sd_step_to(SD_BL_PANV(b->npan) - b->npanv, 3));
    if (b->nslow) b->nslow--;
    else if (b->npend || b->npit != e->itrim_q || b->nml != b->mod[7] || b->nmw != b->modw[4]) SD_FAR(sd_ns_params)(e);
    if (b->no < 1024) { b->no = b->nos = 0; b->nlive = b->nfeed = 0; return; }   /* (done) */
    sd_bl_env(&b->no, &b->nos, b->nix);
    b->nfeed = (b->ngs[0] | b->ngs[1] | b->ngs[2]) != 0;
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
             (b->nown ? b->pm[4] != b->mod[6] : b->pmw[2] != b->modw[3] || b->pmw[3] != b->modw[4])) {   /* (B LEVEL and B TUNE, modw[2], are the tick's and the hit's) */
        SD_FAR(sd_bl_params)(e);
        np = 1;
    }
    if (b->pe || np) {                          /* (the fall over and the values as they were: the pitch too) */
        b->inc = sd_bl_inc(b->bc + (int32_t)(((int64_t)b->pu * 100 * b->pe) >> 30));
        if (b->pe) b->pe = sd_toward(b->pe, 0, SD_ENV_DEC[b->swi]);
    }
    if (b->cl < 1024) b->cl = 0;               /* (the click and the debris done: to 0, so the noise's pass stops) */
    if (b->no < 1024 && !b->nown) b->no = 0;
    sd_bl_env(&b->env, &b->envs, b->dci);
    sd_bl_env(&b->sub, &b->subs, b->dci + 5);
    if (b->cl) sd_bl_env(&b->cl, &b->cls, 18); else b->cls = 0;   /* (done: no step to work out) */
    if (!b->nown) { if (b->no) sd_bl_env(&b->no, &b->nos, b->nix); else b->nos = 0; }
    if (b->tt) b->tt = sd_toward(b->tt, 0, SD_ENV_DEC[b->tix]);
    b->tas = sd_tz(b->tt - b->ta, SD_SUB_SHIFT);   /* (RING: to its envelope over the sub-block) */
    if (!b->nog && !b->nown) b->no = b->nos = 0;   /* (NOISE, RING at 0: their frames are not made, nor their envelopes
                                                   kept: none holds it live) */
    if (!b->tgl) b->tt = b->ta = b->tas = 0;
    {                                           /* the level: LEVEL, B LEVEL (to 0 at -100 %, x 1.5 at +100 %): in the
                                                   middle each side whole, as the kick it was */
        int32_t bus = sd_bl_cl(32767 + b->mod[4], 0, 49151);
        b->g = ((int32_t)(b->level > 100u ? 100u : b->level) * 327 * bus) >> 15;
    }
    if (b->env < 1024 && b->sub < 1024 && !b->cl && (b->nown || !b->no) && (!b->tgl || (b->tt < 65536 && b->ta < 65536))) {
                                                /* (RING: done at -84 dB) */
        b->live = 0;
        b->env = b->sub = b->cl = b->tt = b->ta = 0;
        b->envs = b->subs = b->cls = b->tas = 0;
    }
    b->feed = (uint8_t)(b->live && (b->gs[0] | b->gs[1] | b->gs[2]));
    b->envq = (int16_t)(b->env > 0 ? b->env >> 15 : 0);
}

/* NOISE's own voice: its frames this call, mono at its LEVEL, into nb. COLOR's highpass twice (a one-pole's 6 dB an
   octave leaves a hat's low in), its lowpass once; the bus soft as the kick's */
SD_RAM(render) static void sd_ns_run(SdBlast *b, uint32_t m)
{
    uint32_t i, nr = b->nrnd2;
    int32_t no = b->no, nos = b->nos, nf = b->nf, n2 = b->nf2, nk = b->nk, nog = b->nog, hm = b->nhp ? -1 : 0;
    for (i = 0; i < m; i++) {
        int32_t n, h;
        nr = nr * 1664525u + 1013904223u;
        n = (int32_t)nr >> 16;
        nf += sd_step_to((n - nf) * nk, 14);
        h = (n - nf) >> 1;                      /* (|h| < 2^15) */
        n2 += sd_step_to((h - n2) * nk, 14);
        h = (((h - n2) & hm) | ((nf >> 1) & ~hm)) * (no >> 16) >> 14;   /* (Q14: |h| < 2^16 highpassed, 2^14 lowpassed) */
        b->nb[i] = ((sd_bl_cub((h * nog) >> 6) >> 8) * 78642) >> 16;
        no += nos;
    }
    b->nrnd2 = nr; b->nf = nf; b->nf2 = n2; b->no = no;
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
    int own = b->nown, nz = (b->cl | b->cls | (b->nog && !own ? b->no | b->nos : 0) | (b->tgl ? b->ta | b->tas : 0)) != 0;
    if (nz) {
        uint32_t nr = b->nrnd;
        int32_t cl = b->cl, cls = b->cls, clg = b->clg, no = own ? 0 : b->no, nos = own ? 0 : b->nos, ta = b->ta, tas = b->tas;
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
        b->nrnd = nr;
        if (!own) { b->nf = nf; b->no = no; }
        b->rx[0] = x0; b->ry[0] = y0; b->rx[1] = x1; b->ry[1] = y1;
        b->cl = cl; b->ta = ta;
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

/* the dry (the kick's bb, NOISE's nb) into the output (after VOLUME, before the DC blocker and the limiter), at its PAN, at the inverse of TRIM.
   DIST (xd) past the middle fades it (100: all of the kick through DISTROY), while DISTROY is on to take it */
SD_RAM(render) static void sd_blast_mix(const SdEngine *e, int32_t *out, uint32_t m, const int32_t *bb, int32_t pv,
                                        int32_t xd)
{
    uint32_t i;
    int32_t dg = xd > 50 && e->d.on ? (100 - xd) * 655 : 32768;   /* (x 32768 / 50) */
    int32_t far = 32768 - (((pv < 0 ? -pv : pv) * 3) >> 2);   /* (sd_pan_gains: never one side) */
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

/* DIST: a copy (the kick's, NOISE's) into DISTROY's input (stereo, as the synth there), at the inverse of TRIM; what is there before it
   (the synth) at DUCK's dip first, so DUCK never takes the kick's own part (mod_tick: DIST moves the dip from the
   output to here), a ramp over the sub-block as VOLUME's */
SD_RAM(render) static void sd_blast_dist(const SdEngine *e, int32_t *d, uint32_t m, uint32_t pos)
{
    const int32_t *bb = e->bl.bb, *nb = e->bl.nb;
    int32_t gd = e->bl.live ? e->bl.gs[0] : 0, gn = e->bl.nlive ? e->bl.ngs[0] : 0, d0 = e->bl.dkd[0], dd = e->bl.dkd[1] - d0;
    int32_t ga = (32768 - d0) * (int32_t)SD_SUB - dd * (int32_t)pos;
    uint32_t i;
    for (i = 0; i < m; i++, ga -= dd) {
        int32_t y = ((bb[i] * gd) >> 13) + ((nb[i] * gn) >> 13), g = ga >> SD_SUB_SHIFT;
        d[2u * i] = (int32_t)(((int64_t)d[2u * i] * g) >> 15) + y;
        d[2u * i + 1u] = (int32_t)(((int64_t)d[2u * i + 1u] * g) >> 15) + y;
    }
}
#endif
