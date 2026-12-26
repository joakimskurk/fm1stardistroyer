/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Joakim (joakimskurk) */
/* Star Distroyer: a starship FM synth with a morphing resonator and multiband destruction, for the M-VAVE FM-1.
 * Built on Dinghy 0.5 (platform.c: updates, the USB rescue, MIDI, keys, knobs, LEDs, the screen, flash).
 *
 * V3 (Sound Plan §6): four banks of four oscillators, in the sound engine
 * (sd_engine.h, 32-frame sub-blocks), the Reactor, DISTROY, SPACE, a lowpass a voice, the matrix, the macros, two
 * sequencer tracks, the arpeggiator.
 *
 * The controls, the same on every page (a knob, a button, EDIT and GLO do the same everywhere):
 *   a page button  the one of its pages it showed last (HOME: MACROS, the boot's too); again, the next (the top line
 *                  shows them, this one a red tab; FX's others in four letters, so its four fit):
 *                  HOME  MACROS -> SETUP   FX  REACTOR -> DISTROY -> TIME -> SPACE   ENV  NAV -> FILTER -> ENV -> SUB
 *                  (NAV HOME's second till 2026-11-21: the voice now on one button, HOME what you play with; each
 *                  button's pages in the sound's order since 2026-11-21: the filter before the amp, the delay into the
 *                  reverb)
 *                  LFO   LFO 1 -> LFO 2 -> RADAR -> MOD    ARP  ARP -> LOOPER -> BLAST -> NOISE   SEQ  SEQ A -> SEQ B
 *                  -> ORBIT   (ARP's four are the player's, kept apart from the patch)
 *   K1..K4     the four values in the row under the top line, left to right as the knobs: the layer's
 *   ALGORITHM  the knobs' layer, a row of buttons on the hint line, the one the knobs do lit: the first the page's
 *              main four, MORE the rest of its settings,
 *              TOOLS what acts and its switches (a turn acts; CLEAR asks, OCT+ yes); each page keeps its own; a page
 *              with one layer (SUB, RADAR, MOD) has no row
 *   GLO        what the keys do instead of playing (no knob layers since 2026-11-22): held, or a tap latches it, a
 *              tap again (or a page button) lets it go (GLO lit while it holds). On SEQ the keys transpose the track,
 *              at its one: IN KEY (the default: the root to the key pressed, in the master's key, its notes lit; the
 *              other track's notes pulled into it) or CHROM (from C4, as written), SETUP's XPOSE; GLO + OCT an octave
 *              more or less (-24..24), GLO + ALGORITHM the SCALE, GLO + SELECT the ROOT. On ORBIT, BLAST and NOISE the white
 *              keys the steps; on MACROS the switches. Elsewhere it neither latches nor
 *              lights (glo_here)
 *   EDIT       ON / OFF of what the page shows (the top line's right end; EDIT's light: on): COURSE, REACTOR, DISTROY,
 *              TIME, SPACE, FILTER, SUB (fx_off: the switch alone, the settings kept; no knob, macro or MOD slot
 *              switches one: sw_fix, first_do), ARP, a track (SEQ B: not in MONO), ORBIT, RADAR. While
 *              the master plays, the other track and ORBIT switched on come in at its one (ON blinks till then),
 *              from their step 1
 *   PRESETS    the patch (on SEQ the pattern, P01..P32): it turns a list, the sound as it is; EDIT loads, HOME not
 *              now
 *   SELECT     which one, where a page has them in a row (select_turn): SEQ's step (PARTS: the part), ORBIT's
 *              step, REACTOR's stage (STAGE, F1-F4), DISTROY's band, NAV's bank, MOD's slot, SETUP's
 *              freeze log, SAVE's place; elsewhere nothing      SEL the voices: MONO -> DUO -> POLY (lit: DUO or POLY);
 *              GLO + SEL HOLD (2026-11-27): the notes go on after the keys lift, the next hand once all are up starts
 *              anew; with ARP on its list (ARP's TOOLS' HOLD, the same switch); the status line says HOLD
 *   OCT- OCT+  the keys' octave, -3 .. +3, on every page, REC or not; a question (PRESETS' list, SAVE, CLEAR): OCT+ yes, OCT-
 *              no; on SEQ, GLO + OCT the track's transpose an octave (as GLO + a key); on LOOPER the loop's SPEED
 *              to the next octave (as till 2026-11-22, TOOLS' K3 between)
 *   PLAY       the patterns on / off (STOP stops SEQ A, B and ORBIT only: the loop, ARP, HOLD and RADAR play on, in
 *              time; PLAY puts them on the one; GLO + PLAY, PANIC, quiets all)   REC recording into the track SEQ edits
 *              (ENV a TIE, LFO a REST); what is heard is written: a key under the track's transpose (GLO + a key,
 *              ORBIT's XPOSE) goes in back by it, so the step plays the key's note (sd_seq_rec_note)
 *   SAVE       the patch (on SEQ the pattern) to a user place: ALGORITHM picks it, SAVE again (or OCT+) writes, HOME
 *              or OCT-: not now
 *   the keys   play; their lights show what they do (keys_lit). A key is a function only with GLO, and none is a
 *              page's tool (the tools are TOOLS' knobs)
 *   the voices MONO 1, DUO 2, POLY 4, the same sound in each (sd_engine.h's sd_voice_banks, vg), shared by quota (sd_plan): a playing track its widest chord, A first, then B,
 *              then ARP one, the keys the rest; no source turns off or takes another's note. ARP and SEQ B are refused
 *              where they do not fit (MONO with SEQ A playing: no ARP, no keys but REC's), and switched off when PLAY,
 *              SEL or a chord takes their room; a message says why. The status line shows the mode and who holds
 *              them (MONO A: A B the tracks, R ARP, - the keys), always (the CPU is on SETUP), and HOLD while on
 *   the screen  from the top: the patch (its name, the master's key, the battery's three bars, its place), the button's pages (EDIT's switch a
 *              lamp), K1..K4 (each on a printed scale, its pointer; grey while the engine is off), the picture (104
 *              rows: SEQ's steps in it), the hint (ALGORITHM's row of layers; where it is short, the page's other
 *              word on the right; GLO held on SEQ, ORBIT, BLAST: what GLO does), the status; a list (PRESETS, a DEST)
 *              seven names over the knobs and
 *              the picture; between a starship's screen and a synth's panel: boxes a
 *              pixel off each corner (cv_box), lamps, scales; red is the patch, where you are, what is on, what plays
 *              (the logo: the splash's)
 *
 * The pages' knobs (ALGORITHM's row: the layers, as LY_* name them):
 *   NAV     ENV's first page (HOME's second till 2026-11-21: the voice in its order, NAV ENV FILTER, on one
 *              button). TONE: XM WARP FOLD DETUNE (the Q page, 0..99); X/Y: X Y WIDTH, K4 a harmonic generator
 *              on the bank (ALL ODD RND CLUST, 14 chords, CPY; a list as it turns, each with the harmonics it sets);
 *              ROUTE: K1 the bank's roles (SSSC PSSC PPPC SCSC PPCC CSSC SCCC CCCC; a list as it turns: how many are
 *              heard, the routing), K2 the bank. SELECT the bank, A B C D. EDIT: COURSE OFF, ON (from each note), LOOP
 *              (round on its own, from START)
 *   MACROS     HOME's first (HOME: MACROS <-> SETUP since 2026-11-21). MUTATE MOVE BREAK CUTOFF (the synth's own,
 *              FILTER's K1, 2026-11-23); MORE: BODY AIR DROWN (each its own amount, where MACRO 4 was one of them)
 *              DARK (every cutoff down together, the player's: 0 open, kept as patches change). GLO + a key its switch.
 *              The picture: the switches as the keys that work them, each its key's lamp (pic_chain): on top the
 *              chain FILT REAC DIST TIME SPAC on the black keys F#3..D#4 (B1..B5), in its order; under it the players
 *              on the white keys under them, F3..F4, two rows: ARP SEQ A SEQ B ORBIT (what plays), SUB BLAST LOOP
 *              RADAR (beside them, and what is done to the sound): eight buttons
 *   SETUP      the FM-1's, kept: K1 TEMPO, 40..240 BPM (a MIDI clock's while one leads; MORE's K1 RESYNC, when the
 *              tracks go back to step 1: OFF MASTER 1 2 4 8 BAR, MASTER the default (sd_engine.h's SD_RS_*); K2
 *              CORES, K3 CLICK;
 *              MIDI (2026-11-28): K1 CLK IN, AUTO a MIDI clock leads when it comes, OFF not heard (MORE's SYNC till
 *              then), K2 CLK OUT ON / OFF, K3 CH IN ALL 1..16 OFF, K4 CH OUT 1..16 OFF, a lamp each), K2 XPOSE (IN KEY or
 *              CHROM), K3 MASTER (SEQ A or B: whose one leads); a turn right the second; K4 COLOUR, the screen's accent
 *              (RED, the default, ORANGE PINK MAGENTA VIOLET BLUE CYAN GREEN: a list as it turns, its band the
 *              colour; the whole screen at once, the splash too); the picture draws each under its knob (the MIDI
 *              clock into the tempo, the master's scale on an octave's keys, whose one leads; under COLOUR the CPU,
 *              a gauge, a lamp for each core: the second red once it gave up, dark if it never started; the worst
 *              since the start a mark on the gauge and MAX under it, or in red GAP n, the audio interrupts past their
 *              time, each a click (so a click heard can be told for what it was); MORE the
 *              battery's volts there). TOOLS, each asked (OCT+ yes, OCT- no): DEMO 1 (SINGULARITY), DEMO 2 (ARMADA),
 *              CLEAR, a start from scratch (SEQ A and B empty, ORBIT off and empty, the transposes 0;
 *              the sound, the key and the scale kept; clear_all); LOG the freeze log (as SELECT)
 *   REACTOR    REACT: POS RES SLEW DRIVE; TONE: FREQ MODEL DIV MIX; STAGE, what the stage SELECT picks holds (it
 *              opens on the one POS is on; SELECT takes POS along): K1 TYPE (13 vowels, 13 chords: a list) K2 PITCH K3 WIDTH K4 LEVEL; F1-F4
 *              its four; MORE: TRACK (OFF KEY HARM KEY+H), LOW, STAGES how many it uses, 1..6 (SD_R_NST: POS's turn
 *              and the clock across those; one for a plain monosynth). The keys play in every layer
 *              A patch with no stages starts from six vowels on POS, so it
 *              sounds (react_first). The picture: the filters as peaks across the width, under them the
 *              six stages as a piano roll (the one playing red)
 *   DISTROY    SELECT the band 1..4 (LOW LO-MID HI-MID TOP, its frame in the picture). BAND: TYPE (NONE SOFT HARD
 *              FOLD CRUSH) DRIVE, ALT by what it does for the type (KNEE SPACING DEPTH), LEVEL; SHAPE: BIAS PAN
 *              DYNAMIC (PHAT .. SHARP) BODY; MIX: the band's SPLIT, the whole's XOVER, MIX and AFTER (REACTOR, or
 *              SPACE: last in the chain); LOOP: FDBK TIME SPREAD TAME. A patch with no bands starts from four that sound (dest_first)
 *   SPACE      the reverb: PLATE: SIZE DECAY TONE R-LEVEL. On the second core a plate, on one core the room. FREEZE:
 *              K1 FREEZE (the player's, not saved: the plate's input closed, its tail held for ever), K2 PITCH (the
 *              player's: the frozen tail up or down, -12 .. 12 semitones, in and out over 50 ms; on the second core;
 *              0, or not frozen: the plate as ever). MORE: K1 SHIMMER (an octave up of the tail back into it,
 *              0..99, s_mode's top bits; not on FREEZE's layer: it does nothing while frozen)
 *   TIME       the delay: DELAY: TIME FDBK TONE D-LEVEL; MODE: K1 FREE or SYNC, K2 PING-PONG
 *   LOOPER     the looper (the player's, not the patch's; always recording what SPACE hears before the reverb):
 *              LOOPER: LOOP (it stops and plays its last LENGTH round, at its SPEED, +-12 semitones, at the level
 *              it was heard at whatever patch comes (its TRIM); into the reverb as the synth goes; the delay goes
 *              on) LENGTH (a division, synced whatever TIME's MODE) SPEED L-LEVEL; SEND:
 *              FILTER (a lowpass left, a highpass right, none in
 *              the middle), R-SEND, D-SEND, PAN. EDIT arms it, at any L-LEVEL (0: it records, silent), or turns it off with
 *              its loop KEPT (lp_hold: faded out, not recording, the same loop back when on; 2026-11-21). TOOLS: GLIDE
 *              (how long a new SPEED takes: OFF at once), REV (it plays it backwards), CLEAR (asked, OCT+ yes: the
 *              delay's line whole again), TEMPO (a new TEMPO under a loop: BEATS its pitch kept, TAPE with it). GLO + OCT: SPEED to the next octave down or up, over GLIDE (OFF: at once),
 *              the loop landing on its own grid (TOOLS' K3 OCTAVE from 2026-11-23 till 25). Armed, it borrows the delay
 *              line's second half (5.1 s with the RAM's last 24 KB, mono mu-law), the
 *              delay then 0.5 s. An engine off (EDIT), ARP or RADAR off, the LOOPER disarmed: its knobs grey, the
 *              hint line says OFF where the row leaves room (not SEQ's pages: a part is written while it is off).
 *              STOP leaves the loop playing on, in time on the FM-1's own tempo; PLAY puts its start on the
 *              master's one (LOOP ON THE ONE). PANIC (GLO + PLAY) turns LOOP and the LOOPER off, its loop kept
 *   ENV        ENV 1 (the level): ATTACK DECAY SUS RELEASE; ENV 2 (the FM's amount)
 *   FILTER     a lowpass on each voice: FILTER: CUTOFF RES ENV (ENV 3's depth) KEY; ENV 3; MORE: TYPE LP12 / LP24,
 *              VEL
 *   LFO 1, 2   one layer (2026-11-25): SHAPE RATE CLOCK (FREE or SYNC) CYCLE (LOOPS, NOTE: restarts each note,
 *              ONCE: one cycle a note, KICK SNARE RADAR 1 BAR: one cycle struck by it, synced); where it goes is MOD's
 *              (its DEST and AMOUNT here, its first slot's, till 2026-11-25, its MODE a second layer); the picture:
 *              where the matrix sends it
 *   RADAR      a loop of random steps (RADAR in the code: tur_*, SD_TUR_*), a modulation source of the patch: a
 *              loop of bits on the tempo. LFO's third tab (LFO 1, LFO 2, RADAR, MOD: its own tab, never hidden
 *              in MOD).
 *              K1 SEARCH (CHANGE in the code, 2 % a detent: the chance a bit flips as it comes round, SD_TUR_FLIP,
 *              the knob saying it), locked at both ends, LOCK in red there (the loop as it is); between them it
 *              drifts, most at 50 (50 %), less towards either end. K2 LENGTH (2..16
 *              steps, 16 at first), K3 OFFSET (its output's middle moved, as a MOD slot's OFFSET, for all it feeds),
 *              K4 DIV (its clock against the tempo, 1/32 .. 1/4). No DEST or AMOUNT on this page: where it goes is
 *              MOD's (this page the visuals): a slot with SOURCE RADAR, its DEST a
 *              matrix destination or one of RADAR's own three, and NOTES (SEQ A's notes moved in its scale, the pattern untouched; to PITCH quantized to SEQ A's key
 *              first, sd_tq_snap). An older patch's own RADAR DEST moves into a free slot as it loads (tur_slot).
 *              EDIT on / off (off by default; on the first time, sent nowhere yet: a free slot to XM, 30 %). The
 *              picture in two: the loop as a scope (pic_tur), each step held at its radius over its arc and a hard
 *              jump to the next (as it sounds), the sweep where it is, a gauge of the value now; beside it the loop's
 *              bits as a matrix of lamps, its 16 places in four rows (the 1 top left, the place now red, past LENGTH
 *              a dot, a bit CHANGE flipped this pass a red pip)
 *   MOD        the slot SELECT picks (1..12; eight rows shown, each numbered): SOURCE DEST AMOUNT. SOURCE (22, a list as it turns: by where each comes
 *              from, the envelopes, the LFOs and RADAR, NAV, the playing, the engines, BLAST). DEST (here and on
 *              ORBIT's lanes; from RADAR also NOTES at the list's end): 60, by
 *              the page their knob is on and its name there, in the pages' order (on each its layers' K1..K4): the
 *              voice, NAV, the envelopes, the filter, REACTOR, DISTROY (each band's DRIVE and SPLIT, one crossover
 *              through another; the loop), SPACE, TIME (the delay, the looper's SPEED: free, RADAR's in semitones),
 *              the LFOs' RATE, BLAST's, the synth's VOLUME; while it turns a list in the knobs' place, as PRESETS'
 *              (draw_dlist). The picture:
 *              the eight slots in the knobs' columns, each its source over its destination and its amount's bar
 *   ARP        ARP: MODE (UP DOWN UP-DN RND ORDER) RATE (1/64 .. 1/2, triplets, dotted) OCTAVES GATE; TOOLS: HOLD (as
 *              GLO + SEL: ARP off, the keys' own notes hold). The player's, not the patch's. REC there: KEEP, what
 *              it just played (the last bar at its RATE) as a SEQ track's pattern: into SEQ A if it is empty, else
 *              SEQ B if it is; both with notes, asked as SAVE's place (ALGO or SELECT picks, OCT+ or REC yes, OCT-
 *              no); the hint says which, KEEP IN A / B, or KEEP A/B? (asked); UNDO on SEQ (arp_keep). While the
 *              patterns play its steps fall on their grid from START (a hand under a quarter step late plays at
 *              once); stopped, from the key
 *   SEQ A, B   two tracks on the one sound, each its pattern and LENGTH (a melody and a bass line). ALGORITHM picks
 *              what the knobs do, a row of buttons on the hint line (no key has a job on SEQ):
 *              STEP the step SELECT picks, NOTE VEL GATE TYPE (NOTE HOLD SLIDE TIE REST SKIP); MORE its RATCHET PROB, and
 *              the note heard there: MOVE (a step earlier or later: a join stays a join, another note's place never
 *              taken) LENGTH (how many steps it holds, its TIEs; sd_note_move, sd_note_resize); TRACK LENGTH DIV SWING
 *              XPOSE; PARTS the pattern's parts (SELECT the part, framed, the rest dim): PARTS (how many, 1..6, even)
 *              REPEAT ORDER (FWD REV P-P RND, or SKIP) LENGTH (its end moved), the picture says how they play (PLAYS
 *              A B<x2 C); TOOLS RANDOM (a new line each detent) UNDO (the pattern before the last RANDOM, CLEAR, REC
 *              or KEEP, and back) CLEAR (asked: OCT+ yes) DUB (REC adds, takes nothing). Stopped, REC off: the step
 *              picked sounds (aud_step). The keys play; GLO + a key (every one) transposes, GLO + ALGORITHM the SCALE,
 *              GLO + SELECT the ROOT (the key's own, root_own; the notes as written). REC: keys held together, a
 *              chord; playing, a key held on writes a TIE into each step it is held over; keys within 70 ms of the
 *              chord's first its chord (REC_CHORD_MS), a new key while others are held a HOLD with them (MONO: the
 *              next note, legato), a chord's key let go a HOLD of the rest; DUB: a key on a step with a note joins
 *              its chord (as the voices allow), on an empty one it is the note
 *   ORBIT      the song: 1..16 steps on the white keys (GLO), each LOOPS loops of the master; the step SELECT (or GLO
 *              + its key) picks: SONG K1 SEQ A, K2 SEQ B (the pattern there), K4 LOOPS; PITCH XPOS A, XPOS B, LOOP and FREEZE (the loop's and the frozen
 *              tail's pitch, -12..12: sd_orb_tail, 2026-11-22); LANE DEST 1 LANE 1 DEST 2 LANE 2 (each lane its
 *              matrix DEST, a list, and its amount at the step, -100..100 %); MACRO the macros' changes (MUTATE MOVE
 *              BREAK CUTOFF, -99..99); the song's own: SETUP K1 LENGTH K2 END K3 GLIDE (the lanes that glide: JUMP
 *              LANE 1 LANE 2 BOTH) K4 MACROS (theirs, a button). EDIT on / off. Every value a change from where the player is (0
 *              none); saved as a song (S01..S16). The step picked (SELECT, a knob, GLO + a key) is held while it is
 *              edited (eng.orb_hold): 2 s after the last edit, GLO + its key again, or leaving ORBIT, on in time
 *   BLAST      the kick (sd_blast.h) on the master's grid, its SWING; EDIT on / off (kept). BODY K1..K4 TUNE DECAY
 *              PUNCH BOOM (BOOM a macro over the rest), TONE SWEEP CLICK DRIVE SUB, HIT RING SCATTER, DUCK (the synth
 *              under each hit, 0..100 %; with DIST, DISTROY's input dips before the kick joins it: never the kick) and
 *              LEVEL, SEND DIST D-SEND R-SEND PAN, TRACK LENGTH (1..16 steps) and DIV as SEQ's (from PLAY on, a round
 *              of its own; RESYNC's bars take it back to step 1), FIRE (what strikes it: its STEPS, each 1/4, each 1/8,
 *              RADAR's 1s, SEQ A's or SEQ B's notes), FOLLOW (its pitch
 *              class from SEQ A's or SEQ B's transpose, ROOT, or from the note it plays at the hit, NOTE; the octave
 *              nearest TUNE), STEP the step SELECT picks (framed): VEL (1..100 %, from 90 an accent), PITCH (-12..12),
 *              PROB (0..100 %), ROLL (1..4 hits in the step, on the swing). GLO + a white key: its step on / off,
 *              picked. A knob turned or a step set while it is on and does not play: a hit heard (off: silent). In MOD: BLAST (its
 *              hit) and PUMP (DUCK's curve) as sources, B TUNE B DECAY B PUNCH B BOOM B SWEEP B DRIVE B LEVEL as
 *              destinations; an ENV's TRIG and an LFO's CYCLE on its hits
 *   NOISE      a burst of noise, hat to snare (sd_blast.h), a voice of its own beside BLAST, or its debris; EDIT on / off
 *              (kept). NOISE K1..K4 DECAY COLOR LEVEL FIRE (what strikes it: LINK, with BLAST, through its sends and
 *              PAN; its STEPS, each 1/8, each 1/16, RADAR's 1s, SEQ A's or SEQ B's notes), SEND its own DIST D-SEND
 *              R-SEND PAN, TRACK its own LENGTH and DIV, STEP the step SELECT picks: VEL, its DECAY and COLOR on the
 *              knobs', ROLL (1..4 hits). GLO +
 *              a white key: its step on / off, picked. Heard as BLAST is while nothing plays. One voice: a hit cuts the
 *              one still ringing. DUCK is BLAST's alone. In MOD: N DECAY N COLOR N LEVEL as destinations
 *   MIDI in    notes from USB or the TRS jack, any channel (SETUP's MIDI CH IN: or one, or none)): they play as the keys do, on every page (ARP takes them
 *              while on), and REC writes them as the keys', at their velocity (midi_note); CC 1 the matrix's WHEEL,
 *              channel pressure its AFTER. A clock (24 a quarter) leads the tempo while it comes (SETUP's MIDI CLK IN:
 *              AUTO; OFF, not heard): the tracks, ARP, RADAR, the synced LFOs and MOVE move by its pulses
 *              (sd_clk_tick); START / CONTINUE play from step 1 at the next pulse, STOP stops the tracks; the status line shows
 *              its tempo, CLK
 *   MASTER     the volume (platform.c)
 *
 * CPU on the screen (SETUP, under COLOUR): the worst audio interrupt of the last second, in % of its period
 * (256 frames, 5.8 ms).
 * Dinghy's rule is under half (docs/RULES.md). On the host it reads 0: there tools/sd_render.c measures. */
#define APP_NAME "STAR DISTROYER"
static void app_idle(void);
#if !defined(DINGHY_HOST)
static void sd_diag_service(void);
#define APP_SYSEX_HOOK sd_diag_service          /* a read-only status over USB (below; tools/fm1_diag.c) */
#endif
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in (platform.c) */
#if !defined(DINGHY_HOST) && !defined(DINGHY_WEB)
static inline int midi_tick_due(void);
static inline int midi_tick_now(void);
static void midi_tick(void);
#define APP_USB_TICK() do { if (midi_tick_due()) midi_tick(); } while (0)   /* (platform.c: the timer's USB poll) */
#define APP_USB_TICK_NOW() midi_tick_now()     /* (platform.c, the poll nested in a render: a clock pulse due) */
static inline void key_stamp(void);
#define APP_KEY_TICK() key_stamp()              /* (platform.c: after each key scan, 10 kHz: REC's times) */
#endif
#define CV_MAX (240u * 120u)                    /* the splash in two halves; the nav panel (57.6 KB of the pool) */
#if !defined(DINGHY_HOST) && (defined(SD_TWO_CORES) ? SD_TWO_CORES : !BOARD_SMK37)
#define FM1_CPU1 1                              /* the second core (hal/fm1_cpu1.h): SPACE's plate runs there. The
                                                   FM-1's default; the SMK-37 one core (its stock supplies unknown).
                                                   An FM-1 crashed with two at the SPL's supplies
                                                   (1.26 / 1.40 V) and ran clean at M-VAVE's own (1.38 / 1.60 V), raised
                                                   at the boot before the second core starts (hal/fm1_sys.h; Sound Plan
                                                   6.8). SETUP (GLO K2) CORES 1: one core, the room, the supplies left.
                                                   A one-core build: DINGHY_DEFS=-DSD_TWO_CORES=0 */
static int app_cores(void);
#define APP_CORES app_cores                     /* (platform.c's boot asks, before the second core starts) */
#endif
#include "platform.c"
#if !defined(DINGHY_HOST) && !defined(SD_RAM_AUDIO)
#define SD_RAM_AUDIO 1                          /* the audio's hot code from RAM (sd_engine.h, app.ld's .ram_audio; a
                                                   test build from the flash: DINGHY_DEFS=-DSD_RAM_AUDIO=0) */
#endif
#include "sd_engine.h"
#include "sd_logo.h"

static SdEngine eng;
/* SPACE's memory, ~213 KB: the pool (as gfx.c's canvas; the host on macOS: Mach-O has no .pool section) */
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static SdSpaceMem space_mem;
#else
static SdSpaceMem space_mem __attribute__((section(".pool"), aligned(4)));   /* (aligned: eng_setup clears it a word at
                                                   a time; 16-bit inside, so the pool once put it at 2 mod 4 behind a
                                                   502-byte patch, and the FM-1 faulted at the boot, 2026-11-27) */
#endif
/* the room beside the frozen plate (SPACE's FREEZE: what is played over the held tail goes there; sd_engine.h's
   frm), 15 KB: on the FM-1 in .noinit, the RAM's last free place (the engine clears it as a freeze starts) */
#if defined(DINGHY_HOST)
static SdRoomMem frz_room;
#else
static SdRoomMem frz_room __attribute__((section(".noinit")));
#endif
/* the looper's memory (TIME's, borrowed from the delay): mono at half rate, a byte a sample (mu-law),
   in two pieces of one ring: the delay line's second half while the looper is armed (L-LEVEL above 0: the delay
   then has 0.5 s), and what is left of the RAM, 24 KB: 5.1 s. The test build DINGHY_DEFS=-DSD_RAM2=1 looks for a
   second RAM bank at boot (hal/fm1_ram2.h) and, found, gives the looper the largest of 512 KiB .. 4 MiB it holds
   there instead, the delay keeping its whole line. The SMK-37's build has less RAM left (its keys' velocities, pads
   and wheels): 23 KB there, 5.07 s */
#if BOARD_SMK37
#define SD_LP_INTB 23552u
#else
#define SD_LP_INTB 24576u
#endif
static uint8_t lp_mem[SD_LP_INTB];
#define LP_LENT ((uint8_t *)&space_mem.dl[2u * SD_SP_DHALF])   /* the delay line's second half */
#define LP_LENT_N (SD_SP_DHALF * 4u)
#if !defined(DINGHY_HOST) && defined(SD_RAM2) && SD_RAM2
#include "fm1_ram2.h"
#define RAM2_BYTES(k) ((512u << 10) << ((k) - 1u))   /* kind k (1 .. 4): 512 KiB .. 4 MiB */
#define RAM2_A ((uint8_t *)FM1_RAM2_BASE)
static uint8_t ram2_kind;                       /* 0: none; else what the looper has there */
static uint32_t ram2_size;
#endif

/* SPACE's plate on the second core (never on core 0: the room is the fallback there): a block a job, handed over at its
 * end in the audio interrupt and joined in the next (sd_plate_post, sd_plate_join). Its pointers are constants here,
 * as the core may read RAM wrong. When the core cannot run (barred since a failure, silent at the start) or gives
 * up, the block is dropped (sd_plate_drop: its tail fades out) and the room takes the plate's place (eng.sp_room).
 * On a computer (the host, the page's player) there are no hooks: the plate runs in the render */
#if !defined(DINGHY_HOST) && !FM1_CPU1
SD_HOT static int sd_c1_post(void *e, uint32_t b) { (void)e; (void)b; eng.sp_room = 1; return 0; }   /* (one core) */
SD_HOT static int sd_c1_join(void *e) { (void)e; eng.sp_room = 1; return -1; }
#endif
#if FM1_CPU1
static uint32_t c1_wait;                        /* this interrupt's ticks waiting for the second core (2026-11-21: a
                                                   late core 2 stalls the audio interrupt; SETUP's WAIT) */
volatile uint32_t sd_c1_load[3];                /* its jobs, timer ticks: the longest, all, how many (for fm1-emu's
                                                   --dump: tools/emu_cpu.sh) */
static uint32_t c1_plate_b;                     /* the block handed over (these not SD_HOT: once a block) */
static volatile uint32_t c1_plate_seen;         /* its last block done, + 1 (the second core's to write) */
SD_HOT static void sd_c1_plate(uint32_t b)
{
    uint32_t t0 = fm1_ticks(), dt;
#if defined(SD_RAM2) && SD_RAM2                 /* (the looper's memory, each kind's constants: the second core may
                                                   read ram2_kind wrong, and then has the RAM's own) */
    switch (ram2_kind) {
    case 1: sd_plate_job_at(&eng, space_mem.u.pl, RAM2_A, RAM2_BYTES(1), lp_mem, SD_LP_INTB, b); break;
    case 2: sd_plate_job_at(&eng, space_mem.u.pl, RAM2_A, RAM2_BYTES(2), lp_mem, SD_LP_INTB, b); break;
    case 3: sd_plate_job_at(&eng, space_mem.u.pl, RAM2_A, RAM2_BYTES(3), lp_mem, SD_LP_INTB, b); break;
    case 4: sd_plate_job_at(&eng, space_mem.u.pl, RAM2_A, RAM2_BYTES(4) - SD_LP_INTB, lp_mem, SD_LP_INTB, b); break;
    default: sd_plate_job_at(&eng, space_mem.u.pl, LP_LENT, LP_LENT_N, lp_mem, SD_LP_INTB, b); break;
    }
#else
    sd_plate_job_at(&eng, space_mem.u.pl, LP_LENT, LP_LENT_N, lp_mem, SD_LP_INTB, b);   /* (the looper, then the
                                                   plate) */
#endif
    SD_BARRIER();
    c1_plate_seen = b + 1u;                     /* (SPACE's: its block back) */
    dt = fm1_ticks() - t0;
    if (dt > sd_c1_load[0]) sd_c1_load[0] = dt;
    sd_c1_load[1] += dt;
    sd_c1_load[2]++;
}
/* the second core's half of each sub-block (sd_engine.h's sd_c1_share: banks 3 and 4, REACTOR's resonators 3 and
 * 4, DISTROY's right channel) beside the first core's; the engine's own buffers, so no pointer is read from RAM. Busy
 * with the plate, or retired: the first core does it. ON (on an FM-1 at M-VAVE's own supplies: an hour of SEQ A
 * and B, ARP, the looper and the drums in POLY, 21 million jobs, no misread, no fault; 63 % where one core's half
 * read 85). At the boot loader's low supplies the second core faulted inside it (its stack limit and a bus write, in
 * sd_bank_run, 12 s up; Sound Plan 6.8). A job each sub-block (1378
 * a second, not 172) and far more of the shared RAM read: where a core that misreads now and then (fm1_cpu1.h) meets
 * a pointer. Off (DINGHY_DEFS=-DSD_C1_HALVES=0), the first core renders every bank, the same sound */
#ifndef SD_C1_HALVES
#define SD_C1_HALVES 1
#endif
#if SD_C1_HALVES
SD_HOT static void sd_c1_half(uint32_t arg) { SD_FAR(sd_c1_share)(&eng, arg); }
SD_HOT static int sd_c1_hpost(void *e, uint32_t arg) { (void)e; return fm1_cpu1_run(sd_c1_half, arg); }
SD_HOT static int sd_c1_hjoin(void *e)
{
    uint32_t t0 = fm1_ticks();
    int r = fm1_cpu1_wait() ? -1 : 0;
    (void)e;
    c1_wait += fm1_ticks() - t0;
    return r;
}
#endif
SD_HOT static int sd_c1_post(void *e, uint32_t b)
{
    (void)e;
#if defined(SD_C1_NOPLATE) && SD_C1_NOPLATE     /* (a test build: the second core started, given no plate; the room
                                                   here. DINGHY_DEFS=-DSD_C1_NOPLATE=1, 2026-11-17's bisection) */
    (void)b;
#else
    {
        if (fm1_cpu1_mb.request != fm1_cpu1_mb.complete) {   /* (a job still out: its end; the halves are joined
                                                   before SPACE) */
            uint32_t t0 = fm1_ticks();
            (void)fm1_cpu1_wait();
            c1_wait += fm1_ticks() - t0;
        }
        c1_plate_b = b;
        SD_BARRIER();
        if (fm1_cpu1_run(sd_c1_plate, b)) return 1;
    }
#endif
    eng.sp_room = 1;
    return 0;
}
SD_HOT static int sd_c1_join(void *e)           /* the block back: its own mark, then the job's end, then gone */
{
    uint32_t t0 = fm1_ticks(), want = c1_plate_b + 1u;
    (void)e;
    for (;;) {
        fm1_cpu1_check();
        if (c1_plate_seen == want) { c1_wait += fm1_ticks() - t0; return 0; }
        if (!fm1_cpu1_on) break;
        if ((uint32_t)(fm1_ticks() - t0) >= 1500u * FM1_TICKS_PER_US) {
            if (fm1_cpu1_wait() == 0 && c1_plate_seen == want) { c1_wait += fm1_ticks() - t0; return 0; }
            break;
        }
    }
    c1_wait += fm1_ticks() - t0;
    eng.sp_room = 1;
    return -1;
}
SD_HOT static int sd_c1_lpjoin(void *e)         /* SPACE, before its frames: the job's first part (the looper's out, the
                                                   plate's way in: sp.lpq), handed over a fraction into the job; the
                                                   job itself is joined a block on (SD_PL_LAT). -1: not in time, or the
                                                   core gone: then sd_c1_join, the whole job (as before 2026-11-25) */
{
    uint32_t t0 = fm1_ticks();
    (void)e;
    for (;;) {
        fm1_cpu1_check();
        if (eng.sp.lpq == eng.sp.qpost) { c1_wait += fm1_ticks() - t0; return 0; }
        if (!fm1_cpu1_on || (uint32_t)(fm1_ticks() - t0) >= 1500u * FM1_TICKS_PER_US) break;
    }
    c1_wait += fm1_ticks() - t0;
    return -1;
}
#endif

/* ---- the audio's load: ticks of the timer (FM1_TICKS_PER_US a microsecond) per interrupt */
#ifdef DINGHY_HOST
static uint32_t sd_ticks(void) { return 0; }
#define SD_TICKS_PER_US 24u
#else
SD_HOT static uint32_t sd_ticks(void) { return fm1_ticks(); }
#define SD_TICKS_PER_US FM1_TICKS_PER_US
#endif
/* REC while it plays (so a note lands where it was heard, not a little behind): how far the
 * engine's clocks run ahead of the sound the player heard as they pressed, in frames. The interrupt renders the half
 * after the one playing (HALF_FRAMES), so just after it the engine stands two halves ahead of the speaker, one by the
 * next; a key counts after two scan frames and a pass sees it (~2 ms). A press is placed by what was heard, not by
 * where the engine already is (the steps had taken the press as it reached them: up to ~16 ms late, more for the
 * drums, a block ahead on the second core). In a browser: the frames its ring holds and the page's own latency */
static volatile uint32_t aud_at;                /* the last audio interrupt's start (ticks) */
#ifndef DINGHY_HOST
static volatile uint32_t aud_late;              /* how late it came, ticks (a flash transaction held it) */
static uint8_t aud_h0;                          /* the half it writes (fm1_audio_free_half at its start) */
static uint32_t aud_prev, aud_late_max, aud_late_n;   /* the one before's start; while it plays: the latest start, us,
                                                   and the blocks finished past the speaker's need (a click) */
#endif
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static volatile uint32_t aud_f0;
#else
static volatile uint32_t aud_f0 __attribute__((section(".pool"), aligned(4)));   /* its render's first frame
                                                   (eng.frames; set after aud_at: a timer between the two sees the
                                                   speaker a block back, never ahead; in the pool: RAM was full) */
#endif
#define REC_IN_FRAMES 88u                       /* (~2 ms: the key's two scan frames, the pass) */
static uint32_t rec_ahead(void)
{
#if defined(DINGHY_WEB)
    return web_ahead() + REC_IN_FRAMES;
#elif defined(DINGHY_HOST)
    return 3u * HALF_FRAMES / 2u + REC_IN_FRAMES;   /* (no clock: the FM-1's middle) */
#else
    uint32_t us = (sd_ticks() - aud_at) / SD_TICKS_PER_US, el = us < 5805u ? us * 441u / 10000u : HALF_FRAMES;
    return 2u * HALF_FRAMES - (el < HALF_FRAMES ? el : HALF_FRAMES) + REC_IN_FRAMES;
#endif
}
static uint32_t cpu_worst, cpu_frames;
static volatile uint32_t cpu_permille = 0xFFFFFFFFu;   /* the worst interrupt of the last second, 0.1 % (none yet) */
static volatile uint32_t cpu_max, cpu_over;     /* the worst since the start, 0.1 %; the interrupts past their period
                                                   (each a gap: a click), since the start (SETUP shows both, so a
                                                   click heard says what it was) */
#ifndef DINGHY_WEB                              /* (a browser has no chip to measure) */
static uint32_t wait_worst;
static volatile uint32_t wait_permille, wait_max;   /* the waiting for the second core inside it: the worst of the
                                                   last second, and since the start, 0.1 % */
#endif
#ifdef SD_CPU_LOG
static uint8_t cpu_log[288];                    /* (half seconds, ARMADA's 2:20; whole %: the RAM's tight) */
#endif

/* the engine's memory and the second core's hooks, after sd_engine_init: at the start, and around the demo (from the
 * audio interrupt: nothing else runs on the engine then). SPACE's lines, the frozen room and the looper's memory
 * cleared: the pool is not cleared at boot, and the demo starts from silence as its render did */
static void eng_setup(void)
{
    uint32_t i, *w = (uint32_t *)(void *)&space_mem;
    for (i = 0; i < sizeof space_mem / 4u; i++) w[i] = 0;
    for (i = 0; i < sizeof frz_room; i++) ((uint8_t *)&frz_room)[i] = 0;
    for (i = 0; i < SD_LP_INTB; i++) lp_mem[i] = 0;
    eng.frm = &frz_room;                        /* (the room beside the frozen plate; one core has the room in the
                                                   plate's place) */
#ifndef DINGHY_HOST
    eng.pl_post = sd_c1_post;                   /* (before SPACE has its memory: no block ever runs here) */
    eng.pl_join = sd_c1_join;
#if FM1_CPU1
    eng.lp_join = sd_c1_lpjoin;                 /* (SPACE: the job's first part, the looper's out) */
#if SD_C1_HALVES
    eng.c1_post = sd_c1_hpost;                 /* (the first core's half of each sub-block: beside it) */
    eng.c1_join = sd_c1_hjoin;
#endif
    eng.sp_room = !fm1_cpu1_on;                 /* (one core: the room from the start) */
#else
    eng.sp_room = 1;
#endif
#endif
    eng.sm = &space_mem;
    sd_engine_looper_borrow(&eng, lp_mem, SD_LP_INTB);   /* the looper's memory (before SPACE runs) */
}

/* ---- the demos (SINGULARITY on the FM-1, started where it makes sense: SETUP's ALGORITHM, then OCT+; a second,
 * ARMADA, with the drums: ALGORITHM turned on, DEMO 2). A performance recorded as what it
 * does to the engine (sd_demo.h, sd_demo2.h, tools/make_demo.sh) is played back here,
 * in the audio interrupt, each event before the render it came before: the render's sound sample for sample
 * (tests/demo_test.c), MASTER as the player turned it over the FM-1's own knob. It starts from a fresh engine and
 * silence; a key, a button or a knob stops it (a fade of 50 ms); after it, the engine fresh again and all the player had
 * there before handed back (the patch, the patterns, ORBIT, the scalars: demo_keep). The looper's tape is not kept */
#include "sd_demo_fmt.h"
#ifdef DINGHY_HOST
#define SD_DEMO_SECTION
#else
#define SD_DEMO_SECTION __attribute__((section(".text.sd_demo")))   /* (after the tables and the hot code: neither
                                                   moves for it) */
#endif
#include "sd_demo.h"
#include "sd_demo2.h"
typedef struct { const char *name; const uint8_t *ev; uint32_t len, bpm, settle, renders; } DemoSong;
static const DemoSong DEMOS[2] = {
    {SD_DEMO_NAME, SD_DEMO, SD_DEMO_LEN, SD_DEMO_BPM, SD_DEMO_SETTLE, SD_DEMO_RENDERS},
    {SD_DEMO2_NAME, SD_DEMO2, SD_DEMO2_LEN, SD_DEMO2_BPM, SD_DEMO2_SETTLE, SD_DEMO2_RENDERS}};
static uint8_t demo_k;                          /* the one playing (SETUP's DEMO 1, DEMO 2) */
enum { DEMO_OFF, DEMO_START, DEMO_PLAY, DEMO_TAIL, DEMO_FADE, DEMO_END, DEMO_RESTORE };
static volatile uint8_t demo_st;                /* the main loop asks START and FADE, takes RESTORE; the audio the rest */
static SdDemoPlay demo;                         /* the playback (the audio's) */
static volatile uint32_t demo_r;                /* the render about to run */
static uint32_t demo_quiet;
static int32_t demo_fade;                       /* FADE: Q12, down to 0 */
static int32_t demo_keep[SD_DEMO_NF];           /* the player's own engine state before it (the main loop's) */
SD_HOT static uint32_t demo_before(void)               /* before the render: 1 to render, 0 silence */
{
    switch (demo_st) {
    case DEMO_START:                            /* a fresh engine, as the performance's render had */
        sd_engine_init(&eng);
        eng_setup();
        sd_demo_begin(&demo, DEMOS[demo_k & 1u].ev, DEMOS[demo_k & 1u].len);
        demo_r = 0;
        demo_quiet = 0;
        demo_st = DEMO_PLAY;
        /* fall through */
    case DEMO_PLAY:
        if (sd_demo_events(&demo, &eng, demo_r)) demo_st = DEMO_TAIL;
        demo_r++;
        return 1;
    case DEMO_TAIL:
    case DEMO_FADE:
        demo_r++;
        return 1;
    case DEMO_END:                              /* done: the engine fresh, the main loop hands back the player's */
        sd_engine_init(&eng);
        eng_setup();
        demo_st = DEMO_RESTORE;
        return 0;
    default:
        return 0;
    }
}
SD_HOT static void demo_after(int32_t *out, uint32_t n)  /* MASTER as the player turned it; the end, quiet; a stop's fade */
{
    uint32_t i, pk = 0;
    int32_t g = demo.gain;
    for (i = 0; i < 2u * n; i++) { uint32_t a = (uint32_t)(out[i] < 0 ? -out[i] : out[i]); if (a > pk) pk = a; }
    if (demo_st == DEMO_TAIL) {                 /* after the score: on till it is quiet half a second, as the render */
        demo_quiet = pk < 16u ? demo_quiet + n : 0u;
        if (demo_quiet >= SD_FS / 2u) demo_st = DEMO_END;
    }
    if (demo_st == DEMO_FADE) {
        demo_fade -= 4096 / 9;
        if (demo_fade <= 0) { demo_fade = 0; demo_st = DEMO_END; }
        g = (g * demo_fade) >> 12;
    }
    for (i = 0; i < 2u * n; i++) {
        int32_t m = (out[i] * g) >> 12;
        out[i] = m > 32767 ? 32767 : m < -32767 ? -32767 : m;
    }
}

/* The brake. Past its period the audio interrupt
 * comes again at once and the main loop never runs: the screen, the keys and the watchdog's feed all stop, and 8 s
 * later the FM-1 restarts. One core (the second gave up, or CORES 1) at a heavy patch is enough: ARMADA's climax
 * read 139 % there. So after three interrupts past their period in a row, the next renders nothing (a block of
 * silence) and the main loop has it; while it stays over, every other one. A gap in the sound, said on the screen
 * (CORE OVERLOAD, draw_overload), never a freeze */
#ifndef DINGHY_WEB
static uint8_t aud_over_n;                      /* the interrupts past their period in a row */
#endif
static volatile uint32_t aud_held;              /* the blocks the brake held back, since the start */
/* CORE OVERLOAD: the brake held a block back (the audio past 100 %: a gap in the sound). 3 s over the picture
 * (draw_overload), the screen torn as it hits and in short flickers after (cv_glitch, each strip as it goes out) */
#define OVL_MS 3000u
static uint32_t ovl_at, ovl_n;                  /* when it came (0: never), how many times */
static uint32_t ovl_on(void) { return ovl_at && fm1_ms - ovl_at < OVL_MS; }
/* The last run's marks, kept through a restart (.noinit) and said at the next start when the watchdog made it (the
 * main loop stopped 8 s): the page, the buttons last pressed, where the main loop and the audio last were (the audio
 * on while the loop stood: it was starved, or stuck), the CPU, the brake's blocks, the second core */
#define LAST_RUN_MAGIC 0x4C415354u              /* "LAST" */
typedef struct {
    uint32_t magic, ms, isr_ms, page, btn, cpu, held, c1, at, stop_ms, play_ms;
    uint32_t st;                                /* (2026-11-22, the freeze log) the state: PLAY, REC, GLO latched, the
                                                   voices, SEQ's track and layer, ARP, the looper armed */
    uint32_t ev_n;                              /* the inputs since the start (ev_ring holds the last EV_N) */
    uint32_t pc_n, pc[4];                       /* the main loop stood a second: the PCs the audio interrupted, a
                                                   quarter second apart (where it is stuck) */
} LastRun;                                      /* (in a start's steps, LR_BOOT..LR_B_END, page is the step's progress,
                                                   btn the timer's last ms and pc[] the PCs the timer interrupted, a
                                                   second apart: a start that stands with the interrupts off leaves
                                                   btn where it stopped and no PC; one stuck in the audio, its PCs;
                                                   after the start btn is the flash's step, fm1_flash.h's FL_MARK) */
#if defined(DINGHY_HOST)
static LastRun last_run;
#else
static LastRun last_run __attribute__((section(".noinit")));
static volatile uint8_t lr_own __attribute__((section(".pool")));   /* 1: this run's marks (the interrupts run before
                                                   app_main has kept the last run's in boot_run: they leave it be) */
#define FRZ_FL_MAGIC 0x464C5354u                /* "FLST": a freeze record's crash[0] is btn, the flash's step */
#endif
static LastRun boot_run __attribute__((unused));                      /* the last run's, as the start found it (the USB diagnosis says it) */
static uint32_t boot_wd __attribute__((unused));                      /* 1: the watchdog made that start */
/* where the main loop is (last_run.at): kept through the restart, so the diagnosis says where it stood */
enum { LR_INPUT = 2, LR_DRAW = 50, LR_DRAWN = 51, LR_SAVE = 20, LR_SETTINGS = 30, LR_WORK = 31, LR_END = 99 };
#define LR_AT(x) (last_run.at = (x))
/* the start's own steps (last_run.at from LR_BOOT): the watchdog ending a start in one of them (it never reached the
 * main loop: something saved it could not get past) makes the next one a safe start: that step left out, the sound on
 * the boot patch (the saved ones kept, not loaded), nothing it left out saved over, and the freeze log says where */
enum { LR_BOOT = 60, LR_B_SET, LR_B_PATS, LR_B_SEQS, LR_B_SONGS, LR_B_BEATS, LR_B_SOUND, LR_B_LOG, LR_B_SPLASH, LR_B_WORK,
       LR_B_END };                              /* (in the start's order: WORK, SETTINGS .. BEATS, LOG, SOUND, SPLASH) */
static const char *const LR_B_NAME[LR_B_END - LR_BOOT - 1] = {"SETTINGS", "PATCHES", "PATTERNS", "SONGS", "BEATS",
                                                              "SOUND", "LOG", "SPLASH", "WORK"};
#if defined(DINGHY_HOST)
static uint32_t boot_safe, store_off;
#define BOOT_AT(x) ((void)0)
#else
static uint32_t boot_safe __attribute__((section(".pool")));   /* a safe start: the step the last start stood in (0: a
                                                   start as ever); in the pool (the RAM's .bss full), set at the start */
static uint32_t store_off __attribute__((section(".pool")));   /* what it left out, kept in the flash as it is
                                                   (save_pending's bits: 1 patches, 2 patterns, 4 songs, 8 beats; 16 the
                                                   settings; 32 the work) */
#ifdef SD_BOOT_HANG                             /* (a test build, DINGHY_DEFS=-DSD_BOOT_HANG=66: that step stands at a
                                                   start as ever, so the watchdog's restart is a safe start) */
static void boot_hang(uint32_t x) { volatile uint32_t z = 0; if (x == SD_BOOT_HANG && !boot_safe) for (;;) z++; }
#else
#define boot_hang(x) ((void)0)
#endif
#define BOOT_AT(x) (last_run.at = (x), last_run.ms = fm1_ms, last_run.page = 0, last_run.pc_n = 0, boot_hang(x))   /* (a step standing a
                                                   second: the timer samples where, LastRun's note) */
#endif
static char last_said[40];                      /* (said for 8 s after the splash) */
/* CLICK (SETUP's MORE; a metronome to record to, the drums being out): a tick on
 * each beat of the master's grid (sd_arp_tick's, 48 sixteenths from START), the bar's one higher; OFF, REC (while
 * SEQ records), PLAY (whenever it plays). Added after the whole sound, once a block: never in the looper, the FX or
 * a demo, and under -15 dBFS (the master's ceiling past it is hard) */
static volatile uint8_t click_want;             /* (the main loop's: SETUP's CLICK and REC as they stand) */
static uint32_t clk_left, clk_ph, clk_inc, clk_amp, clk_dec;   /* (a tick sounding: its frames left, phase, pitch,
                                                   level Q16 and its fall a frame) */
SD_HOT static void click_add(int32_t *out, uint32_t n)
{
    uint32_t L = 4u * eng.seq_len_q8, span = 48u * eng.seq_len_q8, w = n * 256u, i = 0, end, start, off;
    if (click_want && eng.seq_run && L && span > w && !demo_st) {
        end = eng.grid_q8 + eng.grid_adv;
        if (end >= span) end -= span;
        start = end >= w ? end - w : end + span - w;
        off = start % L ? L - start % L : 0u;   /* (the next beat from the block's start, clock time) */
        if (off < w) {                          /* a beat in this block: its tick from that frame */
            uint32_t one = ((start + off) % span) / L % 4u == 0u;
            i = off >> 8;
            clk_left = 600u; clk_ph = 0;        /* (13.6 ms) */
            clk_inc = one ? 214254000u : 146082000u;   /* (2.2 kHz the one, 1.5 kHz the others) */
            clk_amp = (one ? 5500u : 4000u) << 16;
            clk_dec = clk_amp / 600u;
        }
    }
    for (; i < n && clk_left; i++, clk_left--) {
        int32_t v = (int32_t)(((int64_t)sd_sine(clk_ph) * (int32_t)(clk_amp >> 16)) >> 15);
        out[2u * i] += v;
        out[2u * i + 1u] += v;
        clk_ph += clk_inc;
        clk_amp = clk_amp > clk_dec ? clk_amp - clk_dec : 0u;
    }
}
static volatile uint32_t con_until;             /* (sd_console.h: the console's frames, while on: fm1_ms they stop at) */
static void con_peak(const int32_t *out, uint32_t n);
SD_HOT static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t t0 = sd_ticks(), dt;
    aud_at = t0;                                /* (REC: where the speaker is, rec_ahead) */
    aud_f0 = eng.frames;                        /* (and the MIDI clock out's, co_due) */
#ifndef DINGHY_HOST
    {                                           /* how late it came: its start against the one before's and the
                                                   period, 8 us a block given for the clocks' small difference; a whole
                                                   period or more late, a half went by unwritten, and the next half is
                                                   the one it writes */
        uint32_t per = n * (10000u * SD_TICKS_PER_US) / 441u, l = aud_late + (t0 - aud_prev);
        aud_late = aud_prev && l > per + 8u * SD_TICKS_PER_US ? l - per - 8u * SD_TICKS_PER_US : 0u;
        if (aud_late >= per) aud_late %= per;
        aud_prev = t0;
        aud_h0 = (uint8_t)fm1_audio_free_half();
    }
    if (aud_over_n >= 3u) {                     /* (out is silence: the platform cleared it) */
        aud_over_n = 2u;
        aud_held++;
        return;
    }
#endif
#ifndef DINGHY_HOST
    {                                           /* the main loop stood a second (a freeze coming: the watchdog's in 8):
                                                   where it is, the PC this interrupt came in on, eight a quarter second
                                                   apart (the freeze log) */
        uint32_t stood = fm1_ms - last_run.ms;
        if (lr_own && last_run.magic == LAST_RUN_MAGIC && stood >= 1000u && last_run.pc_n < 4u && stood >= 1000u + 250u * last_run.pc_n &&
            !(last_run.at > LR_BOOT && last_run.at < LR_B_END))
            last_run.pc[last_run.pc_n++] = fm1_reti();
    }
#endif
    if (demo_st && !demo_before()) return;      /* (the demo: its events first; silence while it starts and ends) */
#if !defined(DINGHY_HOST) && FM1_CPU1
    if (!fm1_cpu1_on && !eng.d.lite) {          /* one core left (it gave up, or CORES 1): DISTROY at the rate, so
                                                   one core holds it all (103 % at twice it, a gap every few blocks:
                                                   2026-11-21); its x2 lines cleared (never read again) */
        uint32_t i;
        for (i = 0; i < SD_DOS_D; i++) eng.d.os[0][i] = eng.d.os[1][i] = 0;
        eng.d.lite = 1;
    }
#endif
    SD_FAR(sd_engine_render)(&eng, out, n);   /* (in RAM: sd_engine.h's SD_RAM) */
    if (demo_st) demo_after(out, n);
    click_add(out, n);
    if (con_until) con_peak(out, n);            /* (the console's output level, only while its frames run) */
    dt = sd_ticks() - t0;
    if (dt > cpu_worst) cpu_worst = dt;
#ifndef DINGHY_HOST
    {                                           /* done after the speaker needed it: the half it plays changed
                                                   meanwhile (a click). Else it was in time, and its start at most a
                                                   period less this render late: the estimate above held to that */
        uint32_t per = n * (10000u * SD_TICKS_PER_US) / 441u, late = fm1_audio_free_half() != aud_h0;
        if (!late && aud_late + dt > per) aud_late = per > dt ? per - dt : 0u;
        if (eng.seq_run && !demo_st) {          /* while it plays: how late at worst, and the late blocks */
            uint32_t l = aud_late / SD_TICKS_PER_US;
            if (l > aud_late_max) aud_late_max = l;
            aud_late_n += late;
        }
    }
#endif
#if !defined(DINGHY_HOST) && FM1_CPU1
    if (c1_wait > wait_worst) wait_worst = c1_wait;
    c1_wait = 0;
#endif
#ifdef SD_CPU_LOG                               /* a measure, never shipped (DINGHY_DEFS=-DSD_CPU_LOG=1): the demo's
                                                   worst interrupt each half second of it, 1 % (read from the RAM) */
    if (demo_st == DEMO_PLAY && demo_r / 86u < sizeof cpu_log / sizeof cpu_log[0]) {
        uint32_t pm = dt * 1000u / (n * 1000u / 441u * SD_TICKS_PER_US * 10u);
        pm = (pm + 9u) / 10u;
        if (pm > cpu_log[demo_r / 86u]) cpu_log[demo_r / 86u] = (uint8_t)(pm > 255u ? 255u : pm);
    }
#endif
    cpu_frames += n;
#ifndef DINGHY_WEB                              /* (in a browser there is no chip to measure: CPU --) */
    if (dt > n * 1000u / 441u * SD_TICKS_PER_US * 10u) {   /* (past its period: a gap) */
        if (!demo_st) cpu_over++;
#ifndef DINGHY_HOST
        eng.shed = 1;                           /* (a voice let go at the next sub-block, before the brake must
                                                   hold a block back: sd_shed) */
#endif
        if (aud_over_n < 3u) aud_over_n++;
    } else aud_over_n = 0;
    if (cpu_frames >= SD_FS) {                  /* once a second: the worst, against one interrupt's period */
        uint32_t period = n * 1000u / 441u * SD_TICKS_PER_US * 10u;   /* n frames in ticks: n * 22.68 us */
        cpu_permille = period ? cpu_worst * 1000u / period : 0u;
        last_run.cpu = cpu_permille; last_run.isr_ms = fm1_ms; last_run.held = aud_held;   /* (the last run's marks) */
        wait_permille = period ? wait_worst * 1000u / period : 0u;
        if (cpu_permille > cpu_max && cpu_permille != 0xFFFFFFFFu && !demo_st) cpu_max = cpu_permille;
        if (wait_permille > wait_max && !demo_st) wait_max = wait_permille;
        cpu_worst = 0;
        wait_worst = 0;
        cpu_frames = 0;
    }
#endif
}

/* ---- the screen's palette: near black, ice-white lines, red accents */
#define C_BG RGB(6, 8, 12)
#define C_ICE RGB(205, 230, 240)                /* lines, text */
#define C_ICE_D RGB(84, 104, 116)               /* dim text, outlines */
#define C_GRID RGB(24, 32, 40)                  /* empty cells, grids */
/* the accent (SETUP's COLOUR, RED the default): accents, the playing step, a held key (C_RED); dark, a half (C_RED_D);
   the nav's mix, filled, a quarter (C_FILL); an LED's glint, toward white (C_GLINT). One setting: every page draws
   with these four */
#define SD_ACCENTS 8u
static const char *const ACC_NAME[SD_ACCENTS] = {"RED", "ORANGE", "PINK", "MAGENTA", "VIOLET", "BLUE", "CYAN", "GREEN"};
static const uint16_t ACC[SD_ACCENTS][4] = {
    {RGB(235, 28, 28), RGB(118, 14, 14), RGB(58, 6, 8), RGB(255, 140, 140)},
    {RGB(255, 120, 20), RGB(127, 60, 10), RGB(64, 30, 5), RGB(255, 194, 149)},
    {RGB(255, 90, 170), RGB(127, 45, 85), RGB(64, 22, 42), RGB(255, 181, 217)},
    {RGB(225, 40, 215), RGB(112, 20, 107), RGB(56, 10, 54), RGB(242, 158, 237)},
    {RGB(150, 80, 255), RGB(75, 40, 127), RGB(38, 20, 64), RGB(208, 176, 255)},
    {RGB(40, 120, 255), RGB(20, 60, 127), RGB(10, 30, 64), RGB(158, 194, 255)},
    {RGB(0, 200, 230), RGB(0, 100, 115), RGB(0, 50, 58), RGB(140, 230, 244)},
    {RGB(40, 215, 90), RGB(20, 107, 45), RGB(10, 54, 22), RGB(158, 237, 181)}};
static uint16_t c_acc[4] = {RGB(235, 28, 28), RGB(118, 14, 14), RGB(58, 6, 8), RGB(255, 140, 140)};
static void accent_set(uint32_t a) { uint32_t k; for (k = 0; k < 4u; k++) c_acc[k] = ACC[a % SD_ACCENTS][k]; }
#define C_RED c_acc[0]
#define C_RED_D c_acc[1]
#define C_FILL c_acc[2]
#define HX_BEAT RGB(36, 47, 57)                 /* a step's box on the beat (BLAST, NOISE) */
#define C_OFF RGB(48, 60, 70)                   /* an engine off: its knobs' names, their bars */
#define C_GLINT c_acc[3]
#define KEY0 53u                                /* key 0 = F3 */
#define OCT_MAX 3                               /* OCT- OCT+: the keys -3 .. +3 octaves, F0 .. G8 */
static int black(uint32_t note) { return (0x54Au >> (note % 12u)) & 1u; }

static void cv_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)   /* c over the canvas at a / 7 */
{
    uint32_t i, e, r, g, b;
    y += cv_oy;                                 /* (a strip's offset, as cv_pset's) */
    if (x < 0 || y < 0 || (uint32_t)x >= cv_w || (uint32_t)y >= cv_h || !a) return;
    i = (uint32_t)y * cv_w + (uint32_t)x;
    e = swap16(cv_px[i]);
    r = e >> 11; g = e >> 5 & 63u; b = e & 31u;
    r += (((c >> 11) - r) * a * 37u) >> 8;      /* (c - e) * a / 7, unsigned wrap undone by the mask below */
    g += (((c >> 5 & 63u) - g) * a * 37u) >> 8;
    b += (((c & 31u) - b) * a * 37u) >> 8;
    cv_px[i] = swap16((uint16_t)((r & 31u) << 11 | (g & 63u) << 5 | (b & 31u)));
}

static void draw_logo(const SdLogo *l, int32_t x, int32_t y)   /* into the canvas, blended (sd_logo.h) */
{
    uint32_t r, c, stride = (l->w + 1u) / 2u;
    for (r = 0; r < l->h; r++)
        for (c = 0; c < l->w; c++) {
            uint32_t v = l->px[r * stride + c / 2u] >> (c & 1u ? 0 : 4) & 15u;
            if (v) cv_blend(x + (int32_t)c, y + (int32_t)r, v & 8u ? C_RED : C_ICE, v & 7u);
        }
}

static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* a panel: corners cut */
{
    cv_line(x + 3, y, x + w - 4, y, c); cv_line(x + 3, y + h - 1, x + w - 4, y + h - 1, c);
    cv_line(x, y + 3, x, y + h - 4, c); cv_line(x + w - 1, y + 3, x + w - 1, y + h - 4, c);
    cv_line(x, y + 3, x + 3, y, c); cv_line(x + w - 4, y, x + w - 1, y + 3, c);
    cv_line(x, y + h - 4, x + 3, y + h - 1, c); cv_line(x + w - 4, y + h - 1, x + w - 1, y + h - 4, c);
}

static void cv_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* a filled box, a pixel off each corner
                                                   (as a key's edge: the boxes of the panel, not the graphs) */
{
    if (w < 3 || h < 3) { cv_rect(x, y, w, h, c); return; }
    cv_rect(x + 1, y, w - 2, 1, c);
    cv_rect(x, y + 1, w, h - 2, c);
    cv_rect(x + 1, y + h - 1, w - 2, 1, c);
}
static void cv_edge(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* cv_box's outline, a pixel off
                                                   each corner (a button the same shape lit or not, the straighter
                                                   one, as the page's tabs) */
{
    if (w < 3 || h < 3) { cv_rect(x, y, w, h, c); return; }
    cv_rect(x + 1, y, w - 2, 1, c);
    cv_rect(x + 1, y + h - 1, w - 2, 1, c);
    cv_rect(x, y + 1, 1, h - 2, c);
    cv_rect(x + w - 1, y + 1, 1, h - 2, c);
}
static int32_t ink_col(const char *s, uint32_t last)   /* FONT_S: the text's first inked column from its pen, or
                                                   (last) its last: a word centred by what shows, not by its advance */
{
    const felucca_font_t *f = &FONT_S;
    const char *p = s;
    const uint8_t *gd;
    int32_t pen = 0, gx, gy, w, bpr, step;
    uint32_t gi;
    if (!*s) return 0;
    if (last) { while (p[1]) pen += f->adv[glyph(f, (uint8_t)*p++)]; }
    gi = glyph(f, (uint8_t)*p);
    w = f->bw[gi]; bpr = (w + 1) / 2; gd = f->data + f->off[gi];
    step = last ? -1 : 1;
    for (gx = last ? w - 1 : 0; gx >= 0 && gx < w; gx += step)
        for (gy = 0; gy < (int32_t)f->h; gy++) {
            uint32_t v = gd[gy * bpr + gx / 2];
            if ((gx & 1) ? (v & 15u) : (v >> 4)) return pen + gx - f->pad;
        }
    return last ? pen + f->adv[gi] - 1 : pen;   /* (a space: its advance) */
}
static void btn_text(int32_t x, int32_t y, int32_t w, const char *nm, uint16_t c)   /* a button's word, its ink in
                                                   the middle: the capitals 3 rows from the box's top and bottom */
{
    cv_text(x + (w - 1 - ink_col(nm, 0) - ink_col(nm, 1)) / 2, y + 1, &FONT_S, nm, c);
}
static uint8_t bk_led[11];                      /* the black keys' function lights, as keys_lit set them last: 0
                                                   dark, 1 a glow, 2 full (a blink: between the two) */
static int32_t btn(int32_t x, int32_t y, int32_t w, const char *nm, uint32_t st)   /* a panel button:
                                                   its name in the middle, st 0 out (an
                                                   outline), 1 lit (red), 2 lit but its engine off (a dark red); the
                                                   x after it. 16 rows, as ALGORITHM's: the same shape lit or not */
{
    if (st) cv_box(x, y, w, 16, st == 1u ? C_RED : C_RED_D);
    else cv_edge(x, y, w, 16, C_ICE_D);
    btn_text(x, y, w, nm, st == 1u ? C_BG : C_ICE_D);
    return x + w;
}
static void cv_quad_fill(const int32_t *px, const int32_t *py, uint16_t c)   /* a convex quad, by rows */
{
    int32_t y, ymin = py[0], ymax = py[0], k;
    for (k = 1; k < 4; k++) { if (py[k] < ymin) ymin = py[k]; if (py[k] > ymax) ymax = py[k]; }
    for (y = ymin; y <= ymax; y++) {
        int32_t lo = 9999, hi = -9999;
        for (k = 0; k < 4; k++) {
            int32_t a = k, b = (k + 1) & 3, x;
            if ((py[a] <= y && py[b] >= y) || (py[b] <= y && py[a] >= y)) {
                x = py[a] == py[b] ? px[a] : px[a] + (px[b] - px[a]) * (y - py[a]) / (py[b] - py[a]);
                if (x < lo) lo = x;
                if (x > hi) hi = x;
                if (py[a] == py[b]) { if (px[b] < lo) lo = px[b]; if (px[b] > hi) hi = px[b]; }
            }
        }
        if (lo <= hi) cv_rect(lo, y, hi - lo + 1, 1, c);
    }
}


static char *put(char *p, const char *a) { while (*a) *p++ = *a++; return p; }
static char *put_u(char *p, uint32_t v)
{
    char t[10];
    uint32_t i = 0;
    do { t[i++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (i) *p++ = t[--i];
    return p;
}


/* The splash: the logo, stars streaming past behind it and now and then one shooting across. 1.5 s, drawn in two
 * halves a frame; the main loop's platform_poll keeps USB and MIDI alive meanwhile. (In a browser, web/app/, the
 * main loop draws its frames a pass at a time: splash_begin, then splash_draw.) The stars drift as the page's sky
 * does (web/index.html): each at a depth z, 6 .. 96 px a second as z squared, its trail 1 .. 23 px, the near ones
 * brighter. Spread even: one in each cell of a grid of 7 x 8, somewhere in it, so no part of the sky is empty */
#define SPLASH_MS 1500u
#define STARS 56u
static int32_t sx[STARS];                       /* (1/1024 px) */
static int16_t sy[STARS], sv[STARS];
static uint8_t sz[STARS];
static void splash_begin(void)
{
    uint32_t seed = 0x5D15u, i;
    for (i = 0; i < STARS; i++) {
        seed = seed * 1103515245u + 12345u;
        sx[i] = (int32_t)(((i % 7u) * (240u << 10) + (seed >> 8 & 0xFFFFFFu) % (240u << 10)) / 7u);
        seed = seed * 1103515245u + 12345u; sy[i] = (int16_t)((i / 7u) * 30u + (seed >> 8 & 0xFFFFu) % 30u);
        seed = seed * 1103515245u + 12345u; sz[i] = (uint8_t)(seed >> 8 & 0xFFu);   /* the depth, 0 .. 255 */
        sv[i] = (int16_t)(6 + sz[i] * sz[i] * 92 / 65025);   /* 1/1024 px a ms: 0.006 .. 0.096 px (the page's) */
    }
}
static void splash_draw(uint32_t now);
static void splash(void)
{
    uint32_t t0 = fm1_ms, last = ~0u;
    splash_begin();
    while (fm1_ms - t0 < SPLASH_MS) {
        uint32_t now = fm1_ms - t0;
        platform_poll();
        if (now / 33u == last) continue;        /* ~30 frames a second */
        last = now / 33u;
        splash_draw(now);
    }
}
static void splash_draw(uint32_t now)           /* a frame, now ms in */
{
    uint32_t i, half;
    {
        for (half = 0; half < 2u; half++) {
            int32_t y0 = (int32_t)half * 120;
            cv_begin(240, 120, C_BG);
            for (i = 0; i < STARS; i++) {       /* drifting right to left, the near ones long and bright */
                int32_t x = (sx[i] - sv[i] * (int32_t)now) % (240 << 10), len = 1 + sz[i] * sz[i] * 22 / 65025;
                uint32_t a = (uint32_t)(1 + sz[i] * 5 / 255);
                if (x < 0) x += 240 << 10;
                x >>= 10;
                if (sy[i] < y0 || sy[i] >= y0 + 120) continue;
                cv_blend(x, sy[i] - y0, C_ICE, a > 7u ? 7u : a);
                for (int32_t k = 1; k <= len; k++) cv_blend(x + k, sy[i] - y0, C_ICE, (a * (uint32_t)(len - k + 1)) / (uint32_t)(len + 2));
            }
            {                                   /* the shooting star: top right to lower left, 0.2 .. 1.1 s */
                int32_t f = (int32_t)now - 200;
                if (f >= 0 && f < 900) {
                    int32_t hx = 270 - f * 330 / 900, hy = 14 + f * 165 / 900, k;
                    for (k = 70; k >= 0; k--) { /* its trail, fading: ice near the head, red behind */
                        int32_t x = hx + k * 2, y = hy - k;
                        uint32_t a = (uint32_t)(7 - k * 6 / 70);
                        uint16_t c = k < 18 ? C_ICE : C_RED;
                        cv_blend(x, y - y0, c, a);
                        cv_blend(x + 1, y - y0, c, a);
                        cv_blend(x, y + 1 - y0, c, a / 2u);
                    }
                    for (k = -2; k <= 2; k++) { /* the head, a small glow */
                        cv_blend(hx + k, hy - y0, C_ICE, 7u - (uint32_t)(k < 0 ? -k : k));
                        cv_blend(hx, hy + k - y0, C_ICE, 7u - (uint32_t)(k < 0 ? -k : k) * 2u);
                    }
                }
            }
            if (!half) {
                draw_logo(&SD_LOGO_STAR, (240 - SD_LOGO_DISTROYER.w) / 2, 120 - SD_LOGO_STAR.h - 9);   /* (the lines
                                                   start together, 9 + 2 px apart) */
            } else {
                draw_logo(&SD_LOGO_DISTROYER, (240 - SD_LOGO_DISTROYER.w) / 2, 2);
                cv_text((240 - text_w(&FONT_S, "FM-1 EDITION")) / 2, 40, &FONT_S, "FM-1 EDITION", C_ICE_D);
            }
            cv_blit(0, (uint32_t)y0);
        }
    }
}

/* ---- K1..K4 on the FM-1: a fast turn goes further. Slow, a step a detent; faster, more a detent, till a fast
 * spin (60 detents a second and up) crosses a value's whole range in about ENC_FAR_DET detents. enc_take keeps each
 * knob's pace (the detents' interval, smoothed; still for ENC_FAR_REST ms or turned back: a step a detent again) and
 * leaves the last take's in enc_fr; enc_far(e, n) scales a take for a value n detents long. knob_q and the long
 * values take it; a list, a note, a semitone's transpose or a step stays a detent each, and so do SELECT, ALGORITHM and
 * PRESETS. In a browser (DINGHY_HOST) the knobs keep their own feel: a detent a step */
#define ENC_FAR_DET 24u
#define ENC_FAR_REST 100u
static uint8_t enc_fr;                          /* the last take's pace: 0 (slow, or not K1..K4) .. 64 (a fast spin) */
#if !defined(DINGHY_HOST)
static uint32_t kn_at[4];                       /* K1..K4: the last take's time, ms */
static uint8_t kn_iv[4];                        /* the detents' interval, smoothed, ms (0: from rest) */
static int8_t kn_dir[4];
static void enc_pace(uint32_t e, int32_t v)
{
    uint32_t k = e - (uint32_t)ENC_KNOB1, n = (uint32_t)(v < 0 ? -v : v), i, s;
    enc_fr = 0;
    if (k >= 4u) return;
    i = (fm1_ms - kn_at[k]) / n;
    kn_at[k] = fm1_ms;
    if (i > ENC_FAR_REST || (v < 0) != (kn_dir[k] < 0)) kn_iv[k] = 0;   /* from rest, or back: fine again */
    else {
        if (!i) i = 1;
        kn_iv[k] = (uint8_t)(kn_iv[k] ? (kn_iv[k] * 3u + i + 2u) >> 2 : i);
        s = 1000u / kn_iv[k];                   /* detents a second: 12 and under none, 60 and up all */
        enc_fr = (uint8_t)(s <= 12u ? 0u : s >= 60u ? 64u : (s - 12u) * 4u / 3u);
    }
    kn_dir[k] = (int8_t)(v < 0 ? -1 : 1);
}
#endif
static int32_t enc_far(int32_t e, uint32_t n)
{
    uint32_t top = n > ENC_FAR_DET ? n * 64u / ENC_FAR_DET : 64u;
    return e * (int32_t)((64u + (top - 64u) * enc_fr / 64u + 32u) / 64u);
}

/* ---- the patch: the Q page's four knobs, endless, 0..99 (a detent a step, slow) */
static uint32_t q99(uint32_t v) { return (v * 99u + 32767u) / 65535u; }
static uint16_t knob_q(uint16_t v, int32_t e)
{
    int32_t n = (int32_t)q99(v) + enc_far(e, 99u);
    n = n < 0 ? 0 : n > 99 ? 99 : n;
    return (uint16_t)((uint32_t)n * 65535u / 99u);
}

/* ---- MIDI in: from the main loop, and from app_idle while the screen draws (idle_ok) */
typedef struct { uint8_t vel : 7, on : 1, prob, pit : 5, roll : 2; } BlStep;   /* BLAST's step: VEL 1..100 %, ON, PROB
                                                   0..100 %, PITCH + 12 (-12..12), ROLL - 1 (1..4) */
typedef struct { uint8_t vel : 7, on : 1, len : 6, roll : 2; int8_t col; } NsStep;   /* NOISE's: DECAY + 32 (-31..31
                                                   places), COLOR (-100..100 %), both on the knobs' */
typedef struct {                                /* BLAST's and NOISE's settings (their FIRE and EDIT: bl_fire, bl_on) */
    int8_t v[8];                                /* TUNE DECAY PUNCH BOOM SWEEP CLICK DRIVE SUB */
    uint8_t x[SD_BIS], level;                   /* NOISE's LEVEL and COLOR, then RING SCATTER DIST D-SEND R-SEND; LEVEL */
    int8_t pan;
    uint8_t duck, follow : 4, len : 4;          /* DUCK 0..100; FOLLOW (SD_BW_*); BLAST's LENGTH - 1 (1..16 steps) */
    BlStep st[SD_BL_STEPS];
    uint8_t non : 1, nfire : 3, ndiv : 4, nlen, nx[3];   /* NOISE's EDIT, FIRE (SD_NF_*) and DIV (SD_SDIV index), DECAY,
                                                   its own DIST D-SEND R-SEND */
    int8_t npan;
    NsStep ns[SD_BL_STEPS];
    uint8_t nln : 4, div : 4;                   /* NOISE's LENGTH - 1; BLAST's DIV */
} SetBl;
typedef struct { SdDrumKit dkit; SdDrumPat dpat; SdDrumMore dmore; } BlOld;   /* the old drums' bytes, where BLAST's were
                                                   till NOISE had its own (bl_from: which was where) */
_Static_assert(sizeof(BlStep) == 3u && sizeof(NsStep) == 3u && sizeof(SetBl) <= sizeof(BlOld),
               "BLAST's and NOISE's settings in the old drums' bytes: the record keeps its size");
static struct { uint8_t oct, bpm, patch, mode, pattern, amode, adiv, aoct, agate, ahold, xchrom, sync_int, master, accent,
                one_core, song, bl_fire, bl_on; union { BlOld old; SetBl bl; }; uint8_t bl_mark, click, rec_poly, nfac,
                midi_co, midi_ci, midi_cho, resync; } set =
    {.bpm = 120, .patch = SD_PATCH_WORST, .mode = SD_MODE_MONO, .amode = SD_AM_UP, .adiv = 2, .aoct = 1, .agate = 50,
     .nfac = SD_PATCHES};   /* (xchrom: the transposes
                                                   in semitones; 0, the default, IN KEY: in SEQ A's scale. sync_int: a
                                                   MIDI clock not heard; 0, the default, AUTO: one leads when it
                                                   comes. master: the track whose one leads, 0 A, 1 B. one_core:
                                                   SETUP's CORES 1, read at the next start; 0, the default, two. song:
                                                   ORBIT's, the place it was loaded from or saved to. BLAST's and
                                                   NOISE's: bl_fire BLAST's FIRE, bl_on its EDIT, bl the rest
                                                   (SetBl), in the bytes the old drums had before them (BlOld: a
                                                   record from before loads whole); bl_mark which of the two layouts
                                                   those bytes are (BL_MARK now; bl_fix)
                                                   click: SETUP's CLICK, 0 OFF, 1 REC, 2 PLAY (2026-11-23, in the
                                                   pad byte: a record from before has it OFF). rec_poly: SEQ's REC
                                                   (TOOLS' K4), 0 MONO (the default: one note a
                                                   step, a plain line), 1 POLY (chords, HOLD, the window).
                                                   nfac: the factory's patches when it was saved (2026-11-27, SKURK
                                                   the 30th: 0 in a record from before, 29), so patch, the place it
                                                   loads, stays the same place of the player's. midi_co, midi_ci,
                                                   midi_cho: SETUP's MIDI (2026-11-28): the clock out ON (0) or OFF;
                                                   the channel notes come in on, 0 ALL, 1..16, 17 OFF; the channel the
                                                   keys go out on, 0..15 (1..16), 16 OFF (0 each: as before). resync:
                                                   SETUP's RESYNC, 1 + SD_RS_* (OFF MASTER 1 2 4 8 BAR), in the pad
                                                   byte after midi_cho: 0, none saved or a record from before it,
                                                   is the default, MASTER (app_main) */
                                                /* kept in flash; DISTROY first: the costliest patch, so fm1-emu
                                                   measures it. patch: the factory's SD_PATCHES, then the player's */
_Static_assert(sizeof set + STORE_FOOT <= SECTOR_MAX, "a sector holds the settings (and its copy's number)");
_Static_assert(__builtin_offsetof(__typeof__(set), resync) + 1u == sizeof set, "RESYNC in the pad byte: the record "
               "keeps its size, so one saved before it loads whole");

#if FM1_CPU1
static int app_cores(void)                      /* SETUP's CORES as saved: 1 or 2 (none saved: 2) */
{
    __typeof__(set) s = set;
    if (settings_load(&s, sizeof s) && settings_load(&s, (uint32_t)(&s.bl_fire - &s.oct)) &&
        settings_load(&s, (uint32_t)(&s.song - &s.oct))) return 2;   /* (as saved before the drums or the songs, or
                                                   none) */
    return s.one_core == 1u ? 1 : 2;
}
#endif

/* ---- what the player saves (SAVE): 32 patches in slot 0, 32 patterns in slots 1 and 2, 16 songs (ORBIT) in slot 3,
 * in the pool (no RAM). A change of a struct's size reads as nothing saved (store.h's length check): the factory and
 * defaults then, unless the start moves the old size over (the patches before OFFSET, the ORBITs before songs) */
#define UPATCHES 32u
#define UPATTERNS 32u
typedef struct { uint32_t used; char name[UPATCHES][8]; SdPatch p[UPATCHES]; } UserPatches;
typedef struct { uint32_t used; SdPattern p[UPATTERNS]; } UserPatterns;
/* the patterns in two slots (1, 2): 32 of them, with their chords, pass one slot's 16 KB */
#define USEQ_HALF ((uint32_t)__builtin_offsetof(UserPatterns, p[UPATTERNS / 2u]))
_Static_assert(sizeof(UserPatches) + STORE_FOOT <= SLOT_MAX, "a slot holds them (and its copy's number, store.h)");
_Static_assert(sizeof(UserPatterns) / 2u + sizeof(SdPattern) + STORE_FOOT <= SLOT_MAX, "two slots hold the patterns");
#define USONGS 16u
typedef struct { uint32_t used; SdOrbit o[USONGS]; } UserSongs;   /* ORBIT, the songs, in slot 3 */
_Static_assert(sizeof(UserSongs) + STORE_FOOT <= SLOT_B_MAX(3), "slot 3 holds the songs (its second copy a blob)");
typedef struct {                                /* ORBIT as saved till 2026-11-19, a pattern's (SEQ A's): 8 steps, one
                                                   RATE (0 1 2: 1, 2, 4 loops) for all */
    uint8_t on, len, rate, glide, dst[2], pad[2];
    int8_t xa[8], xb[8], lane[2][8], mac[4][8];
} SdOrbitV1;
#define UORB_V1 (4u + UPATTERNS * (uint32_t)sizeof(SdOrbitV1))   /* (its slot's size then: 2308 B) */
_Static_assert(UORB_V1 <= sizeof(UserSongs), "the old ORBITs read into the songs' place");
#define UORB_V2 (4u + USONGS * ((uint32_t)sizeof(SdOrbit) - SD_ORB_STEPS - SD_ORB_TAIL_B))   /* (the songs before
                                                   their drums, 2026-11-19) */
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static UserPatches upat;
static UserPatterns useq;
static UserSongs usong;
#else
static UserPatches upat __attribute__((section(".pool")));
static UserPatterns useq __attribute__((section(".pool")));
static UserSongs usong __attribute__((section(".pool")));
#endif
/* ---- ALGORITHM's row: the knobs' layers, each page's own, as SEQ's. The row of buttons on the hint line names
 * them, the one the knobs do lit; ALGORITHM turns it, round. The first layer the page's main four, MORE the rest
 * of its settings, TOOLS what acts (a turn: RANDOM, UNDO; CLEAR asked, OCT+ yes) and its switches. GLO hides no
 * knobs any more: it is what the keys do instead of playing (SEQ: the transposes, its key; ORBIT, BLAST, NOISE: the steps;
 * MACROS: the switches). A page keeps its layer while the FM-1 runs; a page with one layer (SUB, RADAR, MOD) has no
 * row */
#define PAGES 17u                               /* the pages (PAGE_*, 0..16) */
static uint8_t pg_lay[PAGES];                   /* each page's layer (SEQ's: seq_layer) */
enum { LN_XY, LN_BANK, LN_TONE, LN_COURSE, LN_TOOLS };   /* NAV */
enum { LR_REACT, LR_TONE, LR_STAGE, LR_FREQ, LR_MORE };   /* REACTOR */
enum { LD_BAND, LD_SHAPE, LD_MIX, LD_LOOP };    /* DISTROY */
enum { LF_FILT, LF_ENV, LF_MORE };              /* FILTER */
enum { LE_ENV1, LE_ENV2, LE_MORE };             /* ENV (MORE: TRIG 1, TRIG 2; ENV 3's TRIG on FILTER's MORE) */
enum { LL_LOOPER, LL_SLICE, LL_SEND, LL_TOOLS };   /* LOOPER (SLICE: START and GRID, 2026-11-26) */
enum { LO_SONG, LO_PITCH, LO_LANE, LO_MACRO, LO_SETUP };   /* ORBIT */
enum { LB_SOUND, LB_TONE, LB_IMPACT, LB_SEND, LB_TRACK, LB_STEP };   /* BLAST (IMPACT: its row's HIT) */
enum { LZ_NOISE, LZ_SEND, LZ_TRACK, LZ_STEP };  /* NOISE */
enum { LU_SETUP, LU_MORE, LU_MIDI, LU_TOOLS };   /* SETUP */
#define lay_is(pg, l) (pg_lay[pg] == (l))
static SdOrbit orbp;                            /* ORBIT, the song, as the knobs left it */
static uint32_t orb_cur;                        /* the step SELECT (or GLO + its key) picked */
#define orb_setup lay_is(PAGE_ORB, LO_SETUP)    /* (the song's own: LENGTH END GLIDE) */
#define orb_more lay_is(PAGE_ORB, LO_MACRO)          /* (the step's macros) */
#define ORB_HOLD_MS 2000u
static uint32_t orb_hold_at;                    /* the last edit that held ORBIT's step (held only
                                                   while it is edited; after it, the page shows ORBIT in time) */
static void orb_hold_step(uint32_t s)           /* the step edited: held, heard, till ORB_HOLD_MS after the last edit */
{
    eng.orb_hold = (uint8_t)(s + 1u);
    orb_hold_at = fm1_ms;
}
static void orb_push(void) { sd_engine_orbit(&eng, &orbp); }
static void orb_load(uint32_t i)                /* song i (none saved, or USONGS: off, 4 steps) */
{
    if (i < USONGS && usong.used >> i & 1u) orbp = usong.o[i];
    else { uint8_t *z = (uint8_t *)&orbp; uint32_t k; for (k = 0; k < sizeof orbp; k++) z[k] = 0; }
    if (orb_cur >= SD_ORB_LEN(&orbp)) orb_cur = 0;
    orb_push();
}
/* the ORBITs saved with the patterns till 2026-11-19 (slot 3 as it was: 32 of them, 8 steps, one RATE) into songs:
 * each that changes something, in order, a song of its own (16 at most), its pattern SEQ A's on its step 1, its
 * RATE each step's LOOPS (as it played). The slot keeps the old ones till a song is saved. None: no songs */
/* ---- the work: what is played and edited, saved with SAVE or not, kept in the flash as it goes (store_io.h's
 * work_*: a ring of its own), so the next start finds it as it was left, the power cut or not: the settings, the
 * patch as the knobs left it (its place's saved one stays COMPARE's), SEQ A's and B's patterns, ORBIT's song, ARP and
 * the tracks on or off. A record 2 s after the last change, playing or not: the parts of it that changed (a knob, a
 * step: a part or two), at once while nothing plays, and while it plays a piece between the audio's blocks (nothing
 * erased, so the sound never holds). The looper's recording and FREEZE are the moment's, not kept */
#define WORK_VER 1u
typedef struct {
    uint32_t ver;                               /* WORK_VER (another firmware's record: its length differs, not loaded) */
    uint8_t st[sizeof set];                     /* the settings */
    SdPatch pat;
    SdPattern a, b;                             /* SEQ A's, SEQ B's */
    SdOrbit orb;
    uint8_t trk, arp, mute[2];                  /* the track SEQ edits; ARP on; each track off */
} WorkRec;
_Static_assert(sizeof(WorkRec) <= WORK_MAX && sizeof(WorkRec) + 12u + STORE_FOOT <= 0x1000u,
               "a work record fits store.h's WORK_MAX, and a sector with its header and number");
static struct {
    uint32_t seen, t, chk, done, wsum;          /* the record's sum when last looked at (once a second), when it last
                                                   changed, when looked (0: not yet: the first look is what the start
                                                   left, not to keep), the sum of the newest written, the sum of the
                                                   one being written */
    uint8_t ok, want;                           /* 1: the start found one (the work as it was left); 1: a record in
                                                   the store's buffer, to write when the moment comes */
} wk;
static int set_load(void *p, uint32_t n)        /* (the work's settings, if the start found one) */
{
    if (boot_safe == LR_B_SET) return -1;
    if (wk.ok && n == sizeof set) { memcpy(p, ((const WorkRec *)work_buf())->st, n); return 0; }
    return settings_load(p, n);
}
static int sl_load(uint32_t i, void *p, uint32_t n)   /* the start's: a slot the safe start leaves out reads as none */
{
    static const uint8_t STEP[5] = {LR_B_PATS, LR_B_SEQS, LR_B_SEQS, LR_B_SONGS, LR_B_BEATS}, BIT[5] = {1, 2, 2, 4, 8};
    if (i < 5u && boot_safe == STEP[i]) { store_off |= BIT[i]; return -1; }
    return slot_load(i, p, n);
}
static void song_migrate(void)
{
    uint8_t *z = (uint8_t *)&usong, from[USONGS];
    uint32_t i, k, m = 0, used;
    if (sl_load(3, &usong, UORB_V1)) { for (k = 0; k < sizeof usong; k++) z[k] = 0; return; }
    used = usong.used;
    for (i = 0; i < UPATTERNS && m < USONGS; i++) {   /* those with something in them to the front (in the old
                                                   size: a place at or below where each was) */
        const uint8_t *s = z + 4u + i * (uint32_t)sizeof(SdOrbitV1);
        const SdOrbitV1 *o = (const SdOrbitV1 *)s;
        uint32_t any = o->on;
        if (!(used >> i & 1u)) continue;
        for (k = 0; k < 8u; k++)
            any |= (uint32_t)(o->xa[k] | o->xb[k] | o->lane[0][k] | o->lane[1][k] | o->mac[0][k] | o->mac[1][k] |
                              o->mac[2][k] | o->mac[3][k]);
        if (!any) continue;
        if (m != i) { uint8_t *d = z + 4u + m * (uint32_t)sizeof(SdOrbitV1); for (k = 0; k < sizeof(SdOrbitV1); k++) d[k] = s[k]; }
        from[m++] = (uint8_t)i;
    }
    for (i = m; i-- > 0u;) {                    /* then each to its new place, the last first (the new places lie
                                                   above the old ones, and each is read before it is written over) */
        SdOrbitV1 v = *(const SdOrbitV1 *)(z + 4u + i * (uint32_t)sizeof(SdOrbitV1));
        SdOrbit *d = &usong.o[i];
        uint8_t *dz = (uint8_t *)d;
        for (k = 0; k < sizeof *d; k++) dz[k] = 0;
        d->on = v.on; d->len = v.len; d->end = SD_OE_LOOP; d->glide = v.glide;
        d->dst[0] = v.dst[0]; d->dst[1] = v.dst[1];
        for (k = 0; k < 8u; k++) {
            d->xa[k] = v.xa[k]; d->xb[k] = v.xb[k];
            d->lane[0][k] = v.lane[0][k]; d->lane[1][k] = v.lane[1][k];
            d->mac[0][k] = v.mac[0][k]; d->mac[1][k] = v.mac[1][k]; d->mac[2][k] = v.mac[2][k]; d->mac[3][k] = v.mac[3][k];
            d->loops[k] = (uint8_t)(1u << (v.rate > 2u ? 2u : v.rate));
        }
        if (useq.used >> from[i] & 1u) d->pat[0][0] = (uint8_t)(from[i] + 1u);
    }
    for (k = 4u + m * (uint32_t)sizeof(SdOrbit); k < sizeof usong; k++) z[k] = 0;
    usong.used = m ? (1u << m) - 1u : 0u;
}
#define NPATCHES (SD_PATCHES + UPATCHES)
static uint32_t save_mode, save_to, save_pending, save_at, saved_at, save_kind;   /* SAVE: picking (1 patch, 2
                                                   pattern, 3 song, 4 beat), where, what waits to be written (bits 1,
                                                   2, 4 and 8: the patches', the patterns', the songs', the beats'),
                                                   the time it waits from, when it was saved (the screen's 1.5 s),
                                                   what */
static uint32_t save_places(uint32_t kind)
{
    return kind == 3u ? USONGS : kind == 2u ? UPATTERNS : UPATCHES;
}
static uint32_t pat_waiting;                    /* the pattern + 1 PRESETS loaded while it plays, till the one (a
                                                   song: 0x100 more) */

static const char *patch_name(uint32_t i)       /* the factory's name, or the player's (the one it was saved from) */
{
    static char n[9];
    uint32_t k;
    if (i < SD_PATCHES) return SD_PATCH_NAME[i];
    if (i >= NPATCHES) return "INIT";
    for (k = 0; k < 8u; k++) n[k] = upat.name[i - SD_PATCHES][k];
    n[8] = 0;
    return n;
}
static uint32_t patch_ok(uint32_t i) { return i < SD_PATCHES || (i < NPATCHES && upat.used >> (i - SD_PATCHES) & 1u); }
static void tur_slot(SdPatch *p)                /* RADAR's own DEST (a patch from before 2026-11-21) into the first
                                                   free MOD slot: to the matrix AMOUNT x 327, the engine's own sum; to
                                                   RADAR's own three the knob's number, as the engine reads it there; so
                                                   it sounds the same (none free: it stays, the engine still plays it) */
{
    uint32_t i;
    if (!p->tur_dst) return;
    for (i = 0; i < SD_MODS; i++)
        if (!p->mod[i].src && !p->mod[i].dst) {
            p->mod[i].src = SD_MS_TUR;
            p->mod[i].dst = p->tur_dst;
            p->mod[i].amt = (int16_t)(p->tur_dst >= SD_MDSTS ? p->tur_amt * 32767 / 99 : p->tur_amt * 327);
            p->mod_off[i] = 0;
            p->tur_dst = 0;
            p->tur_amt = 0;
            return;
        }
}
static void patch_fix(SdPatch *p);
#define LV_SW 8u                                /* (lv's bit 3: sw_fix, at the end) */
static void sw_fix(SdPatch *p);
static void patch_load(uint32_t i, SdPatch *p)
{
    *p = i < SD_PATCHES ? SD_PATCH[i] : upat.p[i - SD_PATCHES];
    patch_fix(p);
}
static void patch_fix(SdPatch *p)               /* a patch as loaded: one from before brought up to now */
{
    tur_slot(p);
    sd_patch_levels(p);                         /* (one from before the make-ups, 2026-11-21: onto them, as it sounded) */
    sd_patch_macros(p);                         /* (one from before HOME's MORE, 2026-11-23: its MACRO 4 to its knob) */
    if (p->f_type == SD_FT_OFF && !p->f_cut && !p->f_res && !p->f_env && !p->f_vel && !p->f_key) {   /* the filter never
                                                   set: on, at 12 kHz, as good as open (the engine runs it once it is
                                                   heard), so its knobs work at once */
        p->f_type = SD_FT_LP12;
        p->f_cut = SD_FCUT_OPEN;
    }
    sw_fix(p);
}
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static SdPatch pat;                             /* the patch as the knobs left it (not saved: PRESETS reloads it) */
#else
static SdPatch pat __attribute__((section(".pool"), aligned(4)));   /* (in the pool since 2026-11-25: twelve MOD slots, the RAM's
                                                   .bss full) */
#endif
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static SdPatch pat_ref;                         /* the patch as loaded or saved: COMPARE's, and the dot's */
#else
static SdPatch pat_ref __attribute__((section(".pool"), aligned(4)));
#endif
static uint8_t cmp_on;                          /* COMPARE (GLO + SAVE, 2026-11-27): the saved one heard, yours kept */
static uint8_t pat_init;                        /* INIT loaded (PRESETS' NEW): the place it came over is not its own */
#define INIT_P NPATCHES                         /* (PRESETS' list: INIT after the last place, one turn left of P01) */
static void push_pat(void) { sd_engine_patch(&eng, cmp_on ? &pat_ref : &pat); }   /* (the engine's: COMPARE's) */
static void pat_took(void) { pat_ref = pat; cmp_on = 0; }
static uint32_t pat_edited(void) { return memcmp(&pat, &pat_ref, sizeof pat) != 0; }
static void init_sound(void)                    /* INIT (a place to start): one sine
                                                   on A1 in every bank, the filter open, every engine and FX off */
{
    pat = SD_PATCH_SINE;
    patch_fix(&pat);
    pat_init = 1;
    pat_took();
}
static uint32_t ebank, gen = 0xFFFFFFFFu, gen_seed = 1;   /* the edited bank; the last generator (TOOLS' K1) */
static uint32_t eosc, ecell;                    /* NAV: the oscillator SELECT is on in the bank; COURSE's point */
static uint32_t page = 5u;                      /* 0 NAV, 1 REACTOR, 2 DISTROY, 3 SPACE, 4 MOD, 5 HOME (the macros:
                                                   the boot's page), 6 SEQ, 7 ENV, 8 FILTER, 9 ARP: each its button's */
#define PAGE_SEQ 6u
#define PAGE_ENV 7u
#define PAGE_FILT 8u
#define PAGE_ARP 9u
#define PAGE_ORB 10u                            /* SEQ's third: ORBIT */
#define PAGE_TIME 11u                           /* FX's fourth: TIME, the delay */
#define PAGE_LOOP 12u                           /* ARP's second: LOOPER, the looper (the player's, not the patch's) */
#define PAGE_SETUP 13u                          /* HOME's second: SETUP, the FM-1's settings (kept in flash; its third
                                                   till 2026-11-21, NAV between) */
#define PAGE_SUB 15u                            /* ENV's fourth: SUB, the sub oscillator (2026-11-21) */
#define PAGE_BLAST 14u                          /* ARP's third: BLAST, the kick (sd_blast.h) */
#define PAGE_NOISE 16u                          /* ARP's fourth: NOISE, its debris or a voice of its own */
static uint32_t fx_last = 1u, env_last = 0u, arp_last = PAGE_ARP, seq_last;   /* the page buttons: each the page it
                                                   showed last, where it comes back to (ENV: NAV at first; SEQ: 0 SEQ A,
                                                   1 SEQ B, 2 ORBIT; LFO: dmod) */
/* the screen's rows (the frame, below) */
#define Y_NAV 24u                               /* (the patch's line on top: the logo is the splash's) */
#ifndef UI_V2
#define UI_V2 1                                 /* the UI round: the knobs' row
                                                   tighter, the picture 120 rows, every page redrawn; 0 the look
                                                   before, kept for a while to compare */
#endif
#if UI_V2                                       /* (the UI round: the knobs' rows tighter, the picture 16 taller) */
#define Y_KNOB 43u                              /* (the same room between the tabs, a knob's name, its
                                                   value and its bar: 5 rows each) */
#define H_KNOB 37u
#define Y_PIC 82u
#define H_PIC 120u
#else
#define Y_KNOB 46u
#define H_KNOB 50u
#define Y_PIC 98u
#define H_PIC 104u                              /* (the steps' row gone, 2026-11-15: the picture took its room) */
#endif
#if UI_V2
#define H_PIC_TUR 140u                          /* (the UI round: down to the status; no message over its foot) */
#else
#define H_PIC_TUR 122u
#endif
#define TUR_FOOT (UI_V2 && H_PIC_TUR > CV_MAX / 240u)   /* RADAR's picture a second strip, over the hint's row */
#define H_PIC_TUR_X 0                          /* RADAR's: down to the status (the hint's row under it, drawn over its
                                                   foot only while it has something to say: draw_frame) */
#define Y_HINT 204u
#define Y_STAT 222u
#define H_LIST (Y_PIC + H_PIC - Y_KNOB)         /* PRESETS' list, a DEST's: over the knobs and the picture */
static uint32_t dslot;                          /* the MOD slot last picked (RADAR is not one: its own tab,
                                                   LFO's third) */
static uint32_t seq_trk;                        /* the track SEQ edits: 0 A, 1 B */
static SdPattern seqp, seq_undo;                /* the pattern as the keys left it; the one before the last RND, CLR,
                                                   or one not saved that a load or the song replaced */
static uint8_t seq_undo_trk;                    /* (the track UNDO gives it back to) */
static uint32_t seq_has_undo, seq_cur, seq_bank, seq_dseg, seq_rec, seq_clr_at;
/* SEQ's layers: what the knobs do, picked with ALGORITHM from a row of buttons on the hint line, as on the other
   pages. No key has a job on SEQ: they play, and with GLO every one of them transposes */
enum { SL_STEP, SL_MORE, SL_TRACK, SL_PARTS, SL_TOOLS, SL_N };
static const char *const SL_NAME[SL_N] = {"STEP", "MORE", "TRACK", "PARTS", "TOOLS"};
static uint32_t seq_layer;                      /* STEP: NOTE VEL GATE TYPE; MORE: RATCHET PROB MOVE LENGTH; TRACK:
                                                   LENGTH DIV SWING XPOSE; PARTS: PARTS REPEAT ORDER LENGTH (SELECT the
                                                   part); TOOLS: RANDOM UNDO CLEAR REC (MONO POLY DUB) */
#define seq_segmode (seq_layer == SL_PARTS)     /* (read only: the parts' layer) */
#define seq_more (seq_layer == SL_MORE)         /* (read only: the step's second layer) */
static uint8_t seq_dub;                         /* TOOLS' DUB: REC adds to the steps, takes nothing (the player's) */
static uint32_t seq_roll_at, seq_back_at;       /* TOOLS: the last RANDOM, UNDO (a turn's detents one roll's undo, one
                                                   UNDO) */
static uint32_t seq_rng = 0x5D5Du;

/* ---- the freeze log: every freeze, kept. A freeze is the main
 * loop stopped: the screen, the keys and the watchdog's feed with it, and 8 s later the watchdog restarts the FM-1.
 * What it leaves, kept through that restart (.noinit): the last EV_N inputs (ev_ring: each button, key and knob, its
 * time and page), last_run (where the main loop stood, the page, PLAY, REC, the CPU) and, once the loop has stood a
 * second, where it is stuck (last_run.pc: app_audio samples the PC it interrupted). The start after it (or after a
 * crash's screen) writes all of it into the log, LOG_SECT sectors of its own after the store's copies (store.h):
 * FRZ_RECS records, the oldest written over. SETUP shows them, SELECT the newest first (a photo of the screen is the
 * report); tools/fm1_diag -l reads them whole over USB. Turned off before the watchdog's 8 s, nothing is kept */
#define EV_N 24u                                /* (the restart's RAM, NOINIT, has room for so many: 2026-11-22) */
typedef struct { uint16_t t8; uint8_t kc; int8_t val; } SdEv;   /* t8: fm1_ms / 8 (its low 16 bits: 8 minutes round);
                                                   kc: the kind << 5 | the button, key or encoder; val: a knob's turn */
enum { EV_BTN = 1, EV_BTN_UP, EV_KEY, EV_KEY_UP, EV_ENC };
#if defined(DINGHY_HOST)
static SdEv ev_ring[EV_N];
#else
static SdEv ev_ring[EV_N] __attribute__((section(".noinit")));   /* (last_run.ev_n counts them) */
#endif
static void ev_put(uint32_t kind, uint32_t code, int32_t val)
{
    SdEv *v = &ev_ring[last_run.ev_n++ % EV_N];
    v->t8 = (uint16_t)(fm1_ms >> 3); v->kc = (uint8_t)(kind << 5 | (code & 31u));
    v->val = (int8_t)(val < -128 ? -128 : val > 127 ? 127 : val);
}
#define FRZ_MAGIC 0x534C4F47u                   /* "SLOG" */
#define FRZ_RECS 16u                            /* 512 bytes each, 8 a sector */
enum { FRZ_FREEZE = 1, FRZ_CRASH = 2 };
typedef struct {
    uint32_t magic, seq, kind, crc;             /* (the crc: of what follows) */
    char ver[16];                               /* the firmware it ran (APP_VER) */
    LastRun run;                                /* as the start found it */
    uint32_t crash[16];                         /* a crash: fm1_crash, as its screen showed it */
    uint32_t ev_n;                              /* the inputs in that run (the last EV_N below, oldest first) */
    SdEv ev[EV_N];
} FrzRec;
_Static_assert(sizeof(FrzRec) <= 512u, "a freeze record: 512 bytes, 8 a sector");
static uint32_t frz_n, frz_top;                 /* the records kept; the newest's number */
static uint32_t setup_log;                      /* SETUP's SELECT: 0 the settings; k the freeze log's k-th newest */
#ifndef DINGHY_HOST
_Static_assert(FRZ_RECS == LOG_SECT * 8u, "the freeze log: 8 records a sector");
static uint32_t frz_crc(const FrzRec *r) { return crc32((const uint8_t *)r + 16, sizeof *r - 16u); }
/* the log's reads in a start's step: st_read's, each stage marked in last_run, so a start that stands in one says
 * which (the status page: the last run's core 2, STOP and PLAY words). c1: 10 the gate, 11 the read (20..25 inside
 * it: fm1_flash.h's FL_MARK), 12 the way back, 13 done; stop_ms: fl_gate_state as the gate left the second core;
 * play_ms: the gate's wait, us */
static int frz_st_read(uint32_t off, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    if (!(last_run.at > LR_BOOT && last_run.at < LR_B_END)) return st_read(off, dst, n);
    while (n) {
        uint32_t k = n > 256u ? 256u : n, f, t0 = fm1_ticks();
        int rc;
        last_run.c1 = 10u;
        f = irq_save();
        last_run.play_ms = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
        last_run.stop_ms = fl_gate_state();
        last_run.c1 = 11u;
        fl_mark = &last_run.c1;
        rc = FL_FAR(fl_read_ram)(off, d, k);
        fl_mark = 0;
        last_run.c1 = 12u;
        irq_restore(f);
        last_run.c1 = 13u;
        if (rc) return rc;
        off += k;
        d += k;
        n -= k;
    }
    return 0;
}
static int frz_read(uint32_t i, FrzRec *r)      /* place i: 0 if a whole record */
{
    if (!flash_ok || frz_st_read(LOG_AT + i * 512u, r, sizeof *r)) return -1;
    return r->magic == FRZ_MAGIC && r->crc == frz_crc(r) ? 0 : -1;
}
static void frz_write(FrzRec *r)                /* at its number's place; a sector erased when its first place comes,
                                                   or when the place is not blank (another firmware's bytes) */
{
    uint32_t i = r->seq % FRZ_RECS, at = LOG_AT + i * 512u, w[16], k, j, blank = 1, took;
    r->magic = FRZ_MAGIC;
    r->crc = frz_crc(r);
    if (!flash_ok) return;
    last_run.page = 101u;                       /* (a start's progress: the place read, erased, written) */
    for (k = 0; k < 512u && blank; k += sizeof w)
        if (frz_st_read(at + k, w, sizeof w)) blank = 0;
        else for (j = 0; j < 16u; j++) blank &= w[j] == 0xFFFFFFFFu;
    last_run.page = 102u;
    if (i % 8u == 0u || !blank) fl_erase4k(LOG_AT + (i / 8u) * 0x1000u, &took);
    last_run.page = 103u;
    fl_write(at, (const uint8_t *)r, sizeof *r);
    last_run.page = 104u;
}
#else
static FrzRec frz_host[FRZ_RECS];               /* (on a computer, in a browser: in RAM, for the tests) */
static int frz_read(uint32_t i, FrzRec *r) { *r = frz_host[i % FRZ_RECS]; return r->magic == FRZ_MAGIC ? 0 : -1; }
static void frz_write(FrzRec *r) { r->magic = FRZ_MAGIC; frz_host[r->seq % FRZ_RECS] = *r; }
#endif
static void frz_scan(void)                      /* the start: how many, the newest's number */
{
    FrzRec r;
    uint32_t i;
    frz_n = frz_top = 0;
    for (i = 0; i < FRZ_RECS; i++)
        if (last_run.page = 1u + i, !frz_read(i, &r)) { if (!frz_n || (int32_t)(r.seq - frz_top) > 0) frz_top = r.seq; frz_n++; }
}
static int frz_get(uint32_t k, FrzRec *r)       /* the k-th newest (0: the newest) */
{
    return k < frz_n && !frz_read((frz_top - k) % FRZ_RECS, r) && r->seq == frz_top - k ? 0 : -1;
}
static void frz_add(uint32_t kind, const LastRun *run, const uint32_t *crash)   /* what the last run left, the
                                                   inputs oldest first */
{
    FrzRec r;
    uint32_t i, n = run->magic == LAST_RUN_MAGIC ? run->ev_n : 0u;
    const char *v = APP_VER;
    uint8_t *z = (uint8_t *)&r;
    for (i = 0; i < sizeof r; i++) z[i] = 0;
    r.seq = frz_n ? frz_top + 1u : 0u;
    r.kind = kind;
    for (i = 0; i < 15u && v[i]; i++) r.ver[i] = v[i];
    r.run = *run;
    if (crash) for (i = 0; i < 16u; i++) r.crash[i] = crash[i];
    r.ev_n = n;
    if (n) for (i = 0; i < EV_N; i++) r.ev[i] = ev_ring[(n + i) % EV_N];   /* (fewer than EV_N: blanks first) */
    if (n && n < EV_N) for (i = 0; i < EV_N - n; i++) r.ev[i].kc = 0;
    frz_write(&r);
    frz_top = r.seq;
    if (frz_n < FRZ_RECS) frz_n++;
}
#ifdef DINGHY_WEB
static const char *const STYPE_NAME[SD_STYPES] = {"NOTE", "SLIDE", "TIE", "REST", "SKIP"};   /* (the lab's: web_lab.h) */
#endif
static const char *const TYPE_SHOWN[SD_STYPES + 1u] = {"NOTE", "HOLD", "SLIDE", "TIE", "REST", "SKIP"};   /* (TYPE's
                                                   knob: HOLD a NOTE with SD_HOLD, after NOTE) */
static uint32_t type_shown(const SdStep *s) { return s->type == SD_ST_NOTE ? (s->prob & SD_HOLD ? 1u : 0u) : s->type % SD_STYPES + 1u; }
static const char *const SORDER_NAME[SD_SORDERS] = {"FWD", "REV", "P-P", "RND"};
static const char *const SORDER_GLYPH[SD_SORDERS] = {"", "<", "<>", "?"};
static const char *const SDIV_NAME[SD_SDIVS] = {"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4", "1/64", "1/32T",
                                                "1/16D", "1/4T", "1/8D", "1/2"};
static const char *const CLICK_NAME[3] = {"OFF", "REC", "PLAY"};   /* (SETUP's CLICK: never, while SEQ records,
                                                   whenever it plays) */
static const char *const RSY_NAME[SD_RSS] = {"OFF", "MASTER", "1 BAR", "2 BAR", "4 BAR", "8 BAR"};   /* (SETUP's
                                                   RESYNC, SD_RS_*'s order) */
static const char *const SLIDE_NAME[SD_SLIDES] = {"30 MS", "60 MS", "100 MS", "150 MS", "250 MS", "400 MS", "600 MS",
                                                  "1 S"};   /* (a SLIDE step's TIME, on MORE's K1) */
static const char *const SCALE_NAME[SD_SCALES] = {"MINOR", "MAJOR", "DORIAN", "PHRYG", "PENTA-", "PENTA+", "CHROM",
                                                  "LYDIAN", "MIXO", "HMINOR", "PHRDOM", "DBLHRM", "WHOLE", "HIRA",
                                                  "BLUES"};
static uint32_t dmod = SD_MODS;                 /* LFO's page: slots 0..7 and 10 RADAR (RADAR: MOD's, ALGORITHM picks
                                                   round the nine), 8 LFO 1, 9 LFO 2 (LFO 1 first) */
#define DMOD_TUR (SD_MODS + 2u)
static const char *const SRC_NAME[SD_MSRCS] = {"OFF", "ENV1", "ENV2", "LFO1", "LFO2", "NAV X", "NAV Y", "VEL", "KEY",
                                               "WHEEL", "AFTER", "RAND", "STEP", "SEGMENT", "D LOW",
                                               "D TOP", "R STAGE", "ECHO", "ENV3", "RADAR", "BLAST", "PUMP",
                                               "SEQ A", "SEQ B", "RADAR 1"};
/* the destinations, in the enum's order (SD_MD_*). In the list (draw_dlist): the page the knob is on (DG_*) and its
   name there; on a knob (7 characters) and in the LFOs' pictures the name alone, with the FX page's letter where
   another page has a knob of that name (R REACTOR, the band's or LP the loop on DISTROY; as the pages' R-LEVEL,
   D-LEVEL and L-LEVEL, R- the reverb on SPACE, D- the delay and L- the looper on TIME); in ORBIT's lanes three
   letters */
static const char *const DST_NAME[SD_MDSTS] = {
    "OFF", "PITCH", "XM", "WARP", "FOLD", "DETUNE", "NAV X", "NAV Y", "WIDTH", "R POS", "R FREQ", "R RES", "R DRIVE",
    "R MIX", "DRV ALL", "BIAS", "LP FDBK", "LP TAME", "LP MIX", "D-FDBK", "D-LEVEL", "R-LEVEL", "R-DECAY", "DRV TOP",
    "SPL HM", "CUTOFF", "F RES", "E1 ATK", "E1 DEC", "E1 SUS", "E1 REL", "E2 ATK", "E2 DEC", "E2 SUS", "E2 REL",
    "E3 ATK", "E3 DEC", "E3 SUS", "E3 REL", "F ENV", "R SLEW", "LP TIME", "LP SPRD", "D-TIME", "D-TONE", "R-SIZE",
    "R-TONE", "L1 RATE", "L2 RATE", "L-SPEED", "SPL LOW", "SPL LM", "DRV LOW", "DRV LM", "DRV HM", "B BOOM", "B DECAY",
    "B PUNCH", "B DRIVE", "B LEVEL", "VOLUME", "B TUNE", "FRZ PCH", "FREEZE", "FRZ LVL", "SHIMMER", "L-LEVEL", "L FILT",
    "L RSEND", "L DSEND", "R LOW", "LVL LOW", "LVL LM", "LVL HM", "LVL TOP", "PAN LOW", "PAN LM", "PAN HM",
    "PAN TOP", "ALT LOW", "ALT LM", "ALT HM", "ALT TOP", "DYN ALL", "BDY ALL", "F KEY", "SUB LVL", "SUB SHP",
    "SEARCH", "RDR OFS", "MUTATE", "MOVE", "BREAK", "M BODY", "M AIR", "DROWN", "GATE", "AMT 1", "AMT 2", "AMT 3",
    "AMT 4", "AMT 5", "AMT 6", "AMT 7", "AMT 8", "AMT 9", "AMT 10", "AMT 11", "AMT 12", "D-LOCUT", "R-LOCUT",
    "L-START", "PAN", "L PAN", "B SWEEP", "N LEVEL", "N DECAY", "N COLOR"};
/* the destinations' list (as PRESETS' list: easier to see and hit): each its page and its knob's name there, in
   SD_MD_ORDER (the pages' order, and on each its knobs': K1..K4, then GLO's) */
enum { DG_NONE, DG_VOICE, DG_NAV, DG_ENV1, DG_ENV2, DG_FILT, DG_ENV3, DG_REACT, DG_DEST, DG_SPACE, DG_TIME, DG_LFO1,
       DG_LFO2, DG_SEQ, DG_DRUM, DG_SYNTH, DG_SUB, DG_LOOP, DG_RADAR, DG_MOD, DG_MACRO, DG_ARP, DG_NOISE };
static const char *const DG_NAME[] = {"", "VOICE", "NAV", "ENV 1", "ENV 2", "FILTER", "ENV 3", "REACTOR", "DISTROY",
                                      "SPACE", "TIME", "LFO 1", "LFO 2", "SEQ A", "BLAST", "SYNTH", "SUB", "LOOPER",
                                      "RADAR", "MOD", "MACROS", "ARP", "NOISE"};
static const uint8_t DST_GRP[SD_MDSTS] = {
    DG_NONE, DG_VOICE, DG_NAV, DG_NAV, DG_NAV, DG_NAV, DG_NAV, DG_NAV, DG_NAV, DG_REACT, DG_REACT, DG_REACT,
    DG_REACT, DG_REACT, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_TIME, DG_TIME, DG_SPACE, DG_SPACE, DG_DEST,
    DG_DEST, DG_FILT, DG_FILT, DG_ENV1, DG_ENV1, DG_ENV1, DG_ENV1, DG_ENV2, DG_ENV2, DG_ENV2, DG_ENV2, DG_ENV3,
    DG_ENV3, DG_ENV3, DG_ENV3, DG_FILT, DG_REACT, DG_DEST, DG_DEST, DG_TIME, DG_TIME, DG_SPACE, DG_SPACE, DG_LFO1,
    DG_LFO2, DG_LOOP, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DRUM, DG_DRUM, DG_DRUM, DG_DRUM, DG_DRUM,
    DG_SYNTH, DG_DRUM, DG_SPACE, DG_SPACE, DG_SPACE, DG_SPACE, DG_LOOP, DG_LOOP, DG_LOOP, DG_LOOP, DG_REACT, DG_DEST,
    DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST, DG_DEST,
    DG_DEST, DG_FILT, DG_SUB, DG_SUB, DG_RADAR, DG_RADAR, DG_MACRO, DG_MACRO, DG_MACRO, DG_MACRO, DG_MACRO, DG_MACRO,
    DG_ARP, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD, DG_MOD,
    DG_TIME, DG_SPACE, DG_LOOP, DG_SYNTH, DG_LOOP, DG_DRUM, DG_NOISE, DG_NOISE, DG_NOISE};
static const char *const DST_PARAM[SD_MDSTS] = {
    "OFF", "PITCH", "XM", "WARP", "FOLD", "DETUNE", "X", "Y", "WIDTH", "POS", "FREQ", "RES", "DRIVE", "MIX",
    "ALL DRIVE", "ALL BIAS", "LOOP FDBK", "LOOP TAME", "LOOP MIX", "FDBK", "D-LEVEL", "R-LEVEL", "DECAY",
    "TOP DRIVE", "HI-MID SPLIT", "CUTOFF", "RES", "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "ATTACK", "DECAY",
    "SUSTAIN", "RELEASE", "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "ENV", "SLEW", "LOOP TIME", "LOOP SPREAD", "TIME",
    "TONE", "SIZE", "TONE", "RATE", "RATE", "LOOP SPEED", "LOW SPLIT", "LO-MID SPLIT", "LOW DRIVE", "LO-MID DRIVE",
    "HI-MID DRIVE", "BOOM", "DECAY", "PUNCH", "DRIVE", "LEVEL", "VOLUME", "TUNE",
    "FREEZE PITCH", "FREEZE GATE", "FREEZE LEVEL", "SHIMMER", "L-LEVEL", "FILTER", "R-SEND", "D-SEND", "LOW",
    "LOW LEVEL", "LO-MID LEVEL", "HI-MID LEVEL", "TOP LEVEL", "LOW PAN", "LO-MID PAN", "HI-MID PAN", "TOP PAN",
    "LOW ALT", "LO-MID ALT", "HI-MID ALT", "TOP ALT", "ALL DYNAMIC", "ALL BODY", "KEY", "LEVEL", "SHAPE", "SEARCH",
    "OFFSET", "MUTATE", "MOVE", "BREAK", "BODY", "AIR", "DROWN", "GATE", "AMOUNT 1", "AMOUNT 2", "AMOUNT 3",
    "AMOUNT 4", "AMOUNT 5", "AMOUNT 6", "AMOUNT 7", "AMOUNT 8", "AMOUNT 9", "AMOUNT 10", "AMOUNT 11", "AMOUNT 12",
    "LO CUT", "LO CUT", "START", "PAN", "PAN", "SWEEP", "LEVEL", "DECAY", "COLOR"};
/* RADAR 1's own DESTs (SD_TG_*): on a knob and in MOD's table; in the list each its page and what it does there */
static const char *const TG_NAME[SD_TGS] = {"RESTART", "R NEXT", "SEQ A", "SEQ B", "ARP", "REPEAT"};
static const char *const TG_GRP[SD_TGS] = {"ENV 1 2 3", "REACTOR", "SEQ A", "SEQ B", "ARP", "LOOPER"};
static const char *const TG_PARAM[SD_TGS] = {"RESTART ON 1", "NEXT STAGE ON 1", "PLAYS ON 1", "PLAYS ON 1",
                                             "PLAYS ON 1", "REPEATS ON 1"};
#define TG_IS(d) ((d) >= SD_TD_TRIG && (d) < SD_TD_TRIG + SD_TGS)
static const char *tdest_name(uint32_t d)       /* RADAR's DEST: a matrix destination, or NOTES, or RADAR 1's */
{
    return d == SD_TD_NOTES ? "NOTES" : TG_IS(d) ? TG_NAME[d - SD_TD_TRIG] : d < SD_MDSTS ? DST_NAME[d] : "OFF";
}
static const char *const LSHAPE_NAME[SD_LSHAPES] = {"SINE", "TRI", "SAW", "RAMP", "SQUARE", "S&H"};
#define LMODES 11u
static const char *const LMODE_SAY[LMODES] = {"FREE RUNNING", "SYNC TO THE TEMPO", "FREE, RESTARTS EACH NOTE",
                                             "SYNC, RESTARTS EACH NOTE", "FREE, ONE CYCLE A NOTE",
                                             "SYNC, ONE CYCLE A NOTE", "ONE CYCLE ON BLAST", "ONE CYCLE ON SNARE",
                                             "ONE CYCLE ON RADAR 1", "ONE CYCLE EACH BAR",
                                             "ONE CYCLE EACH BEAT"};   /* (on the hint line:
                                                   what each does) */
static const char *const LCYC_NAME[8] = {"LOOPS", "NOTE", "ONCE", "BLAST", "SNARE", "RADAR 1", "BAR", "BEAT"};   /* MODE's
                                                   K2, CYCLE: it loops on, restarts each note, one cycle a note, one
                                                   struck by BLAST, RADAR's 1, the bar, the beat (those synced; SNARE's
                                                   place kept, never in the turn) */
static const uint8_t LMODE_BITS[LMODES] = {0, SD_LM_SYNC, SD_LM_KEY, SD_LM_SYNC | SD_LM_KEY, SD_LM_ONE,
                                           SD_LM_SYNC | SD_LM_ONE, SD_LM_SYNC | SD_LM_ONE | 1u << 3,
                                           SD_LM_SYNC | SD_LM_ONE | 2u << 3, SD_LM_SYNC | SD_LM_ONE | 3u << 3,
                                           SD_LM_SYNC | SD_LM_ONE | 4u << 3, SD_LM_SYNC | SD_LM_ONE | 5u << 3};   /* ONE: one cycle a note (or a KICK, a
                                                   SNARE, RADAR's 1, the bar: 2026-11-20, an envelope struck by the
                                                   beat), held at its end */
static uint32_t lmode_of(uint32_t bits) { uint32_t i; for (i = 0; i < LMODES; i++) if (LMODE_BITS[i] == (bits & 0x3Fu)) return i; return 0; }
static uint32_t lcyc_of(uint32_t m) { return m < 6u ? m / 2u : m - 3u; }   /* a mode's CYCLE (LCYC_NAME) */
static uint32_t lmode_at(uint32_t cyc, uint32_t sync) { return cyc < 3u ? cyc * 2u + (sync ? 1u : 0u) : cyc + 3u; }
static const char *const LDIV_NAME[SD_LFO_DIVS] = {"1/16", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1/2D", "1 BAR",
                                                   "1.5 BAR", "2 BAR", "3 BAR", "4 BAR"};
static const char *const DIV_NAME[SD_LP_NDIV] = {"1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D",
                                                 "1/4", "1/2T", "1/4D", "1/2", "1 BAR", "2 BAR", "4 BAR"};   /* (the
                                                   last three the looper's LENGTH only) */
static const char *const SUB_NAME[SD_SUBS] = {"A", "B", "ROOT", "KEYS", "ARP"};   /* (what SUB follows) */
static const uint8_t SUB_ORDER[SD_SUBS] = {SD_SUB_A, SD_SUB_B, SD_SUB_KEYS, SD_SUB_ARP, SD_SUB_ROOT};   /* (as shown) */
/* each page's layers (pg_lay), in its row's order */
static const char *const LY_NAV[5] = {"X/Y", "BANK", "TONE", "COURSE", "TOOLS"}, *const LY_REAC[5] = {"REACT", "TONE", "STAGE", "F1-F4", "MORE"},
                         *const LY_DIST[4] = {"BAND", "SHAPE", "MIX", "LOOP"}, *const LY_SPACE[3] = {"PLATE", "FREEZE", "MORE"},
                         *const LY_TIME[2] = {"DELAY", "MODE"}, *const LY_FILT[3] = {"FILTER", "ENV 3", "MORE"},
                         *const LY_ENV[3] = {"ENV 1", "ENV 2", "MORE"},
                         *const LY_ARP[2] = {"ARP", "TOOLS"}, *const LY_LOOP[4] = {"LOOPER", "SLICE", "SEND", "TOOLS"},
                         *const LY_ORB[5] = {"SONG", "PITCH", "LANE", "MACRO", "SETUP"},
                         *const LY_BLAST[6] = {"BODY", "TONE", "HIT", "SEND", "TRACK", "STEP"},
                         *const LY_NOISE[4] = {"NOISE", "SEND", "TRACK", "STEP"},
                         *const LY_MAC[2] = {"MACROS", "MORE"}, *const LY_SET[4] = {"SETUP", "MORE", "MIDI", "TOOLS"};
static const char *const CH_NAME[18] = {"ALL", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                        "15", "16", "OFF"};   /* SETUP's MIDI: CH IN 0 ALL .. 17 OFF; CH OUT n + 1 */
static uint32_t lay_names(const char *const **nm)   /* the page's layers: how many (1: no row), their names */
{
    switch (page) {
    case 0: *nm = LY_NAV; return 5;
    case 1: *nm = LY_REAC; return 5;
    case 2: *nm = LY_DIST; return 4;
    case 3: *nm = LY_SPACE; return 3;
    case 4: break;                              /* (the LFOs, RADAR, MOD: one each; an LFO's MODE on its K3 K4 since
                                                   2026-11-25, its DEST and AMOUNT MOD's) */
    case 5: *nm = LY_MAC; return 2;
    case 6: *nm = SL_NAME; return SL_N;
    case 7: *nm = LY_ENV; return 3;
    case 8: *nm = LY_FILT; return 3;
    case 9: *nm = LY_ARP; return 2;
    case 10: *nm = LY_ORB; return 5;
    case 11: *nm = LY_TIME; return 2;
    case 12: *nm = LY_LOOP; return 4;
    case 13: *nm = LY_SET; return 4;
    case 14: *nm = LY_BLAST; return 6;
    case PAGE_NOISE: *nm = LY_NOISE; return 4;
    default: break;                             /* (SUB) */
    }
    *nm = 0;
    return 1;
}
static uint32_t lay(void) { return page == 6u ? seq_layer : pg_lay[page]; }   /* the layer the knobs do here */
static uint32_t dband;                         /* DISTROY's band SELECT picks, 0..3 (LOOP: a layer since 2026-11-22,
                                                   ALGORITHM's fifth band before) */
#define d_loop lay_is(2u, LD_LOOP)
static const char *const SHAPE_NAME[SD_DSHAPES] = {"NONE", "SOFT", "HARD", "FOLD", "CRUSH"};
/* DISTROY's page: what ALT does for each type, the bands' names */
static const char *const ALT_NAME[SD_DSHAPES] = {"--", "KNEE", "KNEE", "SPACING", "DEPTH"};
static const char *const BAND_NAME[4] = {"LOW", "LO-MID", "HI-MID", "TOP"};
static const char *const MODEL_NAME[SD_RMODELS] = {"BP6", "BP12", "VBP", "KP", "AP1", "AP2"};
static const char *const MODE_NAME[SD_MODES] = {"MONO", "DUO", "POLY"};
static const char *const AMODE_NAME[SD_AMODES] = {"UP", "DOWN", "UP-DN", "RND", "ORDER", "IN", "OUT", "PEDAL", "UPx2"};
#include "sd_gen.h"

static void roles_of(const SdPatch *p, char *s)  /* "SSSC": oscillators 1..4, left to right */
{
    uint32_t k;
    for (k = 0; k < SD_OPS; k++) {
        uint32_t r = p->bank[ebank].osc[k].role;
        s[k] = r == SD_ROLE_S ? 'S' : r == SD_ROLE_P ? 'P' : 'C';
    }
    s[SD_OPS] = 0;
}

static uint32_t algo_of(const SdPatch *p)       /* the roles as SD_ALGO's index, or SD_ALGOS when none matches */
{
    char r[SD_OPS + 1u];
    uint32_t a, k;
    roles_of(p, r);
    for (a = 0; a < SD_ALGOS; a++) {
        for (k = 0; k < SD_OPS && SD_ALGO[a][k] == r[k]; k++) {}
        if (k == SD_OPS) return a;
    }
    return SD_ALGOS;
}

static uint32_t step_mod(uint32_t v, int32_t e, uint32_t n)   /* v + e detents, round a list of n */
{
    int32_t t = ((int32_t)v + e % (int32_t)n + (int32_t)n) % (int32_t)n;
    return (uint32_t)t;
}
static uint32_t step_lim(uint32_t v, int32_t e, uint32_t n)   /* v + e detents, held at 0 .. n - 1 */
{
    int32_t t = (int32_t)v + e;
    return (uint32_t)(t < 0 ? 0 : t > (int32_t)n - 1 ? (int32_t)n - 1 : t);
}
static const char *slot_dname(const SdModSlot *m)   /* a MOD slot's DEST as the knob says it (RADAR's own three) */
{
    return m->dst >= SD_MDSTS ? tdest_name(m->dst) : DST_NAME[m->dst];
}
#define N_SRC SD_MSRCS                          /* the sources' list */
#define N_DST SD_MDSTS                          /* the destinations' */
static uint32_t dst_rank(uint32_t d)            /* its place in the list */
{
    uint32_t r = 0;
    while (r < SD_MDSTS - 1u && SD_MD_ORDER[r] != d) r++;
    return r;
}
static uint32_t tdst_rank(uint32_t d)           /* RADAR's list: the matrix's, then NOTES last (so a turn down from OFF
                                                   is NOTES) */
{
    return d == SD_TD_NOTES ? N_DST : dst_rank(d % SD_MDSTS);
}
#define N_TDST (N_DST + 1u)                     /* (RADAR's list: the matrix's, NOTES) */
static uint32_t tdst_of(uint32_t r) { return r < N_DST ? SD_MD_ORDER[r] : SD_TD_NOTES; }
#define N_T1DST (N_DST + SD_TGS)                /* (RADAR 1's list: the matrix's, then its own) */
static uint32_t t1dst_rank(uint32_t d) { return TG_IS(d) ? N_DST + d - SD_TD_TRIG : dst_rank(d % SD_MDSTS); }
static uint32_t t1dst_of(uint32_t r) { return r < N_DST ? SD_MD_ORDER[r] : SD_TD_TRIG + (r - N_DST) % SD_TGS; }
static uint32_t dst_ok(uint32_t src, uint32_t d)   /* a DEST a slot from src may have (RADAR's and RADAR 1's own:
                                                   theirs only) */
{
    return d < SD_MDSTS || (src == SD_MS_TUR && d == SD_TD_NOTES) ||
           (src == SD_MS_TUR1 && TG_IS(d));
}
static uint32_t dst_step(uint32_t d, int32_t e, uint32_t src)   /* the next in the list (src RADAR or RADAR 1: with
                                                   its own at its end) */
{
    if (src == SD_MS_TUR) return tdst_of(step_mod(tdst_rank(d), e, N_TDST));
    if (src == SD_MS_TUR1) return t1dst_of(step_mod(t1dst_rank(d), e, N_T1DST));
    return SD_MD_ORDER[step_mod(dst_rank(d % SD_MDSTS), e, N_DST)];
}
static uint32_t sdiv_step(uint32_t d, int32_t e)   /* a division, e detents slower (+) or faster (-) */
{
    uint32_t r = 0;
    while (r < SD_SDIVS - 1u && SD_SDIV_ORDER[r] != d) r++;
    return SD_SDIV_ORDER[step_lim(r, e, SD_SDIVS)];
}

static uint32_t idle_ok;
static uint32_t mi_clk_at, mi_note_at, mo_note_at, co_beat_at;   /* SETUP's MIDI lamps (2026-11-28): a clock in, a note
                                                   in, a note out, a beat of the clock out, when last (ms; 0 never) */
static uint8_t mi_note_ch, mi_note_took;        /* the last note in: its channel (1..16), played (CH IN let it) */
static uint32_t led_at;                         /* the key and button lights: when last set */

/* GLO: what the keys do instead of playing, held, or latched by a tap (down and up within GL_TAP_MS, nothing else
   done meanwhile: a button, a key, a knob); a tap again lets it go. Only where it does something (2026-11-22, the
   knobs' layers on ALGORITHM: SEQ, ORBIT, BLAST, NOISE, MACROS); elsewhere it neither latches nor lights. (SEL, BTN_SEL: the
   voices, MONO DUO POLY) */
#define GL_TAP_MS 400u
static uint8_t gl_latch, gl_used;
static uint32_t gl_at;
static uint32_t glo_here(void) { return page == 5u || page == 6u || page == 10u || page == 14u || page == PAGE_NOISE || page == PAGE_LOOP; }
                                                /* (LOOPER: GLO + OCT the loop's octave, again since 2026-11-25) */
static uint32_t shift(void) { return glo_here() && (gl_latch || (fm1_in.buttons >> BTN_GLO & 1u)); }
static uint32_t dlist_at, dlist_enc = 0xFFu;    /* the knobs' list (draw_dlist): when it opened, the encoder it is on */
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
#define SD_POOLED                               /* (a small state of the screen's in the pool: the RAM's .bss is full) */
#else
#define SD_POOLED __attribute__((section(".pool")))
#endif
static const char *kn_why[4];                   /* a knob greyed (what is not available greyed, and why
                                                   said when you try): why it is not heard now. It still sets
                                                   its value; a turn says why (knobs_of sets it, kgrey) */
static char kn_said[32] SD_POOLED;              /* (what a turn said: a copy, msg keeps the pointer, knobs_of
                                                   rewrites its own) and the knob's; gone once that knob's why is
                                                   (hint_body: EDIT turned RADAR on, the video showed RADAR OFF) */
static uint8_t kn_said_k;
static void msg(const char *t);
static void first_do(uint32_t edit);
static int32_t enc_take(uint32_t e)             /* an encoder's detents: one turned while GLO is down makes it no tap;
                                                   another than the list's closes the list; the pace (enc_far) */
{
    int32_t v = fm1_enc_take(e);
    if (!v) return 0;
    ev_put(EV_ENC, e, v);                       /* (the freeze log) */
    if (cmp_on) { cmp_on = 0; push_pat(); msg("COMPARE OFF: YOURS"); }   /* (a turn: on yours, heard) */
    if (e >= (uint32_t)ENC_KNOB1 && e <= (uint32_t)ENC_KNOB4) first_do(0);   /* (a part never set: from what it
                                                   shows, before the turn reads it) */
#if !defined(DINGHY_HOST)
    enc_pace(e, v);
#endif
    if (v && (fm1_in.buttons >> BTN_GLO & 1u)) gl_used = 1;
    if (v && dlist_at && e != dlist_enc) dlist_at = 0;
    if (e >= (uint32_t)ENC_KNOB1 && e <= (uint32_t)ENC_KNOB4 && kn_why[e - (uint32_t)ENC_KNOB1]) {
        const char *w = kn_why[e - (uint32_t)ENC_KNOB1];
        uint32_t i;
        for (i = 0; w[i] && i < sizeof kn_said - 1u; i++) kn_said[i] = w[i];
        kn_said[i] = 0;
        kn_said_k = (uint8_t)(e - (uint32_t)ENC_KNOB1);
        msg(kn_said);
    }
    return v;
}
static uint8_t sp_frz;                          /* SPACE's FREEZE (its FREEZE layer's K1): the player's, not the patch's */
#define FRZ_SHOWN (sp_frz || eng.sp_mfz)        /* (FREEZE as heard: the player's, or a MOD slot's gate, 2026-11-25) */
static int8_t sp_pitch;                         /* its PITCH (K2 there), -12 .. 12: the frozen tail's; the player's */
/* LOOPER, the player's (not saved with the patch): LOOP and REVERSE (TOOLS), LENGTH (a division, synced whatever
   TIME's MODE: 2026-11-24), its speed (semitones x 256), its level */
static uint8_t lp_on, lp_rev;
static uint8_t lp_tape;                         /* TOOLS' K4 (2026-11-25): a new TEMPO under a loop, BEATS (0: its pitch
                                                   kept, its 16ths taken on the new tempo's) or TAPE (its pitch with it) */
static uint8_t lp_arm;                          /* armed (EDIT on LOOPER): it records, whatever L-LEVEL (a
                                                   loop taken at the bottom, then faded in) */
static uint8_t lp_hold;                         /* switched off, its loop kept (eng.lp_hold): EDIT (or HOME's LOOP)
                                                   brings it back; TOOLS' CLEAR clears it, asked (2026-11-21) */
static uint32_t lp_clr_at;                      /* TOOLS' CLEAR on LOOPER asked: CLEAR THE LOOP? OCT+ yes */
static uint32_t keep_ask_at;                    /* REC on ARP, SEQ A and B both with notes: which one asked, as SAVE's
                                                   place (draw_keep), keep_to the one picked (into an
                                                   empty SEQ by itself, else a choice: never over a sequence unasked) */
static uint8_t keep_to;
static void msg(const char *t);
static void lp_switch(void)                     /* EDIT on LOOPER, HOME's LOOP: on, or off with its loop kept */
{
    if (lp_arm) { lp_arm = 0; lp_hold = 1; msg("LOOPER OFF: ITS LOOP KEPT"); }
    else { lp_arm = 1; lp_hold = 0; msg(eng.lp_borrow ? "LOOPER ON: DELAY 0.5 S" : "LOOPER ON"); }
}
static void cmp_toggle(void)                    /* GLO + SAVE: COMPARE, the saved one heard while yours is kept (a turn,
                                                   or GLO + SAVE again, or OCT-: yours; OCT+ keeps the saved one) */
{
    if (!cmp_on && !pat_edited()) { msg("NOTHING CHANGED TO COMPARE"); return; }
    cmp_on = (uint8_t)!cmp_on;
    push_pat();
    msg(cmp_on ? "SAVED: OCT+ KEEPS, OCT- YOURS" : "COMPARE OFF: YOURS");
}
static void panic(void)                         /* GLO + PLAY (everything that sounds, quiet at
                                                   once): STOP, every voice out, ARP's held list and what the keys'
                                                   HOLD held let go (the engine's), LOOP off and the LOOPER off (its
                                                   loop kept, as EDIT leaves it), FREEZE off, the echoes and the
                                                   reverb out and emptied; the sound itself as it is */
{
    eng.panic_req = 1;
    eng.seq_run = 0;
    lp_on = 0;
    if (lp_arm) { lp_arm = 0; lp_hold = 1; }
    sp_frz = 0;
    msg("PANIC: ALL QUIET");
}
static void lp_clear(void)                      /* the loop let go: the memory back to the delay */
{
    lp_arm = 0; lp_hold = 0; lp_on = 0; lp_clr_at = 0;
    msg(eng.lp_borrow ? "LOOP CLEARED: DELAY 1 S" : "LOOP CLEARED");
}
static uint16_t lp_len = (uint16_t)(5u * 65536u / SD_LP_NDIV + 100u), lp_lvl = 52300u;   /* (1/8;
                                                   L-LEVEL 79: only its level now, EDIT arms it) */
static uint16_t home_filt;                      /* HOME's DARK (MORE's K4; FILTER on K4 2026-11-19): every cutoff down, 0
                                                   open (eng.filt; the player's, not the patch's: kept as patches change) */
static uint16_t lp_filt = 32768u, lp_rsend = 65535u, lp_dsend;   /* LOOPER's SEND: FILTER (none in the middle),
                                                   R-SEND (whole: as it always went into the reverb), D-SEND (none) */
static int16_t lp_pan;                          /* ... and PAN (the middle) */
static int16_t lp_speed;
static void lp_octave(uint32_t up)              /* GLO + OCT on LOOPER: SPEED to the next octave (-12 0 +12), over
                                                   GLIDE (TOOLS' K3 from 2026-11-23 till 25) */
{
    int32_t v = lp_speed;
    v = up ? (v < 0 ? 0 : 3072) : (v > 0 ? 0 : -3072);
    msg(v == lp_speed ? (v < 0 ? "SPEED -12: ITS LOWEST" : "SPEED +12: ITS HIGHEST") :
        v < 0 ? "SPEED -12: AN OCTAVE DOWN" : v > 0 ? "SPEED +12: AN OCTAVE UP" : "SPEED 0: AS RECORDED");
    lp_speed = (int16_t)v;
}
static uint16_t lp_glide;                       /* GLIDE: OFF (a new SPEED at once), else how long it takes */
static uint16_t lp_start;                       /* SLICE's START: where in its recording the loop plays, back from
                                                   where LOOP took it, 192nds of a 16th (0 .. 64 16ths); the player's */
static uint8_t lp_grid = 1;                     /* SLICE's GRID: START in whole 16ths (the default), or free */
static const char *msg_txt;                     /* a message in the hint's place, 2 s */
static uint32_t msg_at;
static uint8_t msg_long;                        /* (msg_hold: 3 s, not 1.2) */
static void msg(const char *t) { msg_txt = t; msg_at = fm1_ms ? fm1_ms : 1u; msg_long = 0; }
static void msg_hold(const char *t) { msg(t); msg_long = 1; }   /* a message that says where something went: 3 s
                                                   (KEEP's "KEPT IN SEQ A" long enough to read) */

/* ---- BLAST and NOISE, ARP's third and fourth pages: the kick on the master's grid, and its debris, linked to it or a
 * voice of its own (sd_blast.h). The pages edit the settings' bytes (set.bl; BLAST's FIRE and EDIT bl_fire, bl_on), kept
 * with the settings and the work; bl_push hands them to the engine. EDIT each on or off (kept). ALGORITHM the layer:
 * BLAST's BODY (TUNE DECAY PUNCH BOOM), TONE (SWEEP CLICK DRIVE SUB), HIT (RING SCATTER DUCK LEVEL), SEND, TRACK
 * (LENGTH DIV, as SEQ's; FIRE FOLLOW), STEP (the step SELECT picks: VEL PITCH PROB ROLL); NOISE's NOISE (DECAY COLOR
 * LEVEL FIRE), SEND, TRACK (LENGTH DIV), STEP (VEL DECAY COLOR ROLL). GLO + a white key: the page's step on or off, and picked (one step picked for both). A knob
 * turned or a step set while it is on and does not play: it sounds once (bl_hear, ns_hear); off, it is silent */
#define BL_MARK 0xB6u                           /* (set.bl_mark: SetBl's bytes) */
#define BL_MARK5 0xB5u                          /* (SetBl's, saved before TRACK's LENGTH and DIV) */
#define BL_MARK4 0xB4u                          /* (BlOld's, saved before NOISE had its own) */
#define BL_MARK3 0xB3u                          /* (saved before RING: its byte TAIL's) */
#define BL_MARK2 0xB2u                          /* (saved before FOLLOW and the steps' values) */
#define BL_MARK1 0xB1u                          /* (saved before HIT and SEND: their bytes the old drums') */
#define NS_LEVEL0 50u                           /* NOISE's first sound, a closed hat: LEVEL, COLOR, DECAY (32 ms) */
#define NS_COLOR0 90u
#define NS_LEN0 48u
static uint8_t bl_cur;                          /* the step SELECT picks (STEP's knobs: its values), BLAST's and NOISE's */
static uint8_t bl_dirty;                        /* a change to keep (the main loop saves the settings) */
static uint8_t set_dirty;                       /* a setting changed outside the main loop (SEQ's REC): kept */
static uint32_t bl_heard_at;                    /* the last audition */
static int16_t ns_old = -1;                     /* the start's: a record from before NOISE, its COLOR (ns_old_mod) */
static uint32_t bl_len(uint32_t r) { return (r ? set.bl.nln : set.bl.len) + 1u; }   /* a row's LENGTH (r 1: NOISE's) */
static uint32_t bl_at(uint32_t r) { return bl_cur < bl_len(r) ? bl_cur : bl_len(r) - 1u; }   /* the step picked in it */
static uint32_t bl_steps(void)                  /* its steps, 2 bits a step (SD_BL_STEP) */
{
    uint32_t k, st = 0;
    for (k = 0; k < SD_BL_STEPS; k++) st = SD_BL_SET(st, k, set.bl.st[k].on);
    return st;
}
static void bl_push(void)                       /* the settings' BLAST and NOISE to the engine */
{
    const SetBl *p = &set.bl;
    uint32_t k, st = 0, rl = 0;
    for (k = 0; k < 8u; k++) eng.bl.v[k] = p->v[k];
    eng.bl.level = p->level;
    eng.bl.pan = p->pan;
    for (k = 0; k < SD_BIS; k++) eng.bl.x[k] = p->x[k];
    eng.bl.duck = p->duck;
    eng.bl.fire = set.bl_fire;
    eng.bl.follow = p->follow;
    eng.bl.steps = bl_steps();
    for (k = 0; k < SD_BL_STEPS; k++) {
        eng.bl.svel[k] = p->st[k].vel;
        eng.bl.spit[k] = (int8_t)(p->st[k].pit - 12);
        eng.bl.smiss[k] = (uint8_t)(100u - p->st[k].prob);
        eng.bl.srol[k] = (uint8_t)(p->st[k].roll + 1u);
        eng.bl.nvel[k] = p->ns[k].vel;
        eng.bl.nsl[k] = (int8_t)(p->ns[k].len - 32);
        eng.bl.nsc[k] = p->ns[k].col;
        st |= (uint32_t)p->ns[k].on << k;
        rl |= (uint32_t)p->ns[k].roll << (2u * k);
    }
    eng.bl.nst = (uint16_t)st;
    eng.bl.nroll = rl;
    eng.bl.nlen = p->nlen;
    for (k = 0; k < 3u; k++) eng.bl.nsx[k] = p->nx[k];
    eng.bl.npan = p->npan;
    eng.bl.nfire = p->nfire;
    eng.bl.non = p->non;
    eng.bl.on = set.bl_on;
    eng.bl.rlen[0] = (uint8_t)bl_len(0); eng.bl.rlen[1] = (uint8_t)bl_len(1);
    eng.bl.rdiv[0] = (uint8_t)(p->div + 1u); eng.bl.rdiv[1] = (uint8_t)(p->ndiv + 1u);
    eng.bl.row[0].len = eng.bl.row[1].len = 0;  /* (a new DIV at once) */
    eng.bl.pend = eng.bl.npend = 1;             /* (their values again at the next tick) */
}
static uint32_t hear_now(uint32_t force)        /* an audition now: while nothing plays; a knob turning, not every detent */
{
    if (eng.seq_run || (!force && fm1_ms - bl_heard_at < 90u)) return 0;
    bl_heard_at = fm1_ms;
    return 1;
}
static void bl_hear(uint32_t v, int32_t pit, uint32_t force)   /* on, while it does not play: a hit now at velocity
                                                   v %, PITCH pit (off: silent, its knobs and steps too) */
{
    if (!eng.bl.on || !hear_now(force)) return;
    eng.bl.rqp = (int8_t)pit;
    eng.bl.req = (uint8_t)v;
}
static void bl_hear_step(uint32_t i, uint32_t force)   /* the step heard as it plays (on: its VEL and PITCH) */
{
    const BlStep *p = &set.bl.st[i & (SD_BL_STEPS - 1u)];
    if (p->on) bl_hear(p->vel, p->pit - 12, force);
}
static void ns_hear(uint32_t i, uint32_t force)   /* NOISE on, while nothing plays: heard now, as its step i (0xFF: as the
                                                   knobs have it); linked, with the kick */
{
    if (!set.bl.non) return;
    if (!set.bl.nfire) { bl_hear(SD_BL_VN, 0, force); return; }
    if (!hear_now(force)) return;
    eng.bl.nrqs = (uint8_t)i;
    eng.bl.nreq = (uint8_t)(i < SD_BL_STEPS ? set.bl.ns[i].vel : SD_BL_VN);
}
static void bl_track(SetBl *p) { p->len = p->nln = SD_BL_STEPS - 1u; p->div = p->ndiv = 2; }   /* TRACK's first: 16 16ths */
static void bl_first(void)                      /* none saved: their first sounds, no steps, FIRE STEPS, both off */
{
    SetBl *p = &set.bl;
    uint32_t k;
    memset(p, 0, sizeof *p);
    set.bl_fire = 0;
    set.bl_on = 0;
    for (k = 0; k < 8u; k++) p->v[k] = (int8_t)SD_BL_DEF[k];
    for (k = 0; k < SD_BIS; k++) p->x[k] = SD_BI_DEF[k];
    p->x[SD_BI_NOISE] = NS_LEVEL0;
    p->x[SD_BI_COLOR] = NS_COLOR0;
    p->level = SD_BL_LEVEL0;
    p->nfire = SD_NF_STEPS;
    p->nlen = NS_LEN0;
    bl_track(p);
    for (k = 0; k < SD_BL_STEPS; k++) {
        p->st[k].vel = p->ns[k].vel = SD_BL_VN;
        p->st[k].prob = 100;
        p->st[k].pit = 12;
        p->ns[k].len = 32;
    }
}
static void bl_link(uint32_t lv, uint32_t col)  /* NOISE as the kick's debris was before it had its page: ON, LINK */
{
    set.bl.non = 1;
    set.bl.nfire = SD_NF_LINK;
    set.bl.x[SD_BI_NOISE] = (uint8_t)lv;
    set.bl.x[SD_BI_COLOR] = (uint8_t)col;
    set.bl.nlen = (uint8_t)(SD_NL_DEF + lv / 10u);   /* (its time grew with it) */
}
static void bl_from(uint32_t m)                 /* BLAST's from the old bytes (m: BL_MARK1 .. BL_MARK4): its sound in the
                                                   first drum's values, HIT, SEND and FOLLOW in the second's, the steps in
                                                   the pattern's first row, their VEL and PITCH in dmore, PROB and ROLL in
                                                   the third's and the fourth's values */
{
    BlOld o = set.old;
    const SdDrumP *d = &o.dkit.d[0];
    const int16_t *x = o.dkit.d[1].v;
    const uint8_t *vel = (const uint8_t *)o.dmore.x, *prob = (const uint8_t *)o.dkit.d[2].v,
                  *roll = (const uint8_t *)o.dkit.d[3].v;
    const int8_t *pit = (const int8_t *)o.dmore.x + 16;
    uint32_t k, out = 0, fire = set.bl_fire, on = set.bl_on, lv = 0, col = SD_BI_DEF[SD_BI_COLOR];
    int32_t v[8];
    SetBl *p = &set.bl;
    bl_first();
    set.bl_fire = (uint8_t)fire;
    set.bl_on = (uint8_t)on;
    for (k = 0; k < 8u; k++) {                  /* (PUNCH to 48 and SWEEP to 90 before: past a kick, their top now) */
        v[k] = d->v[k];
        if (v[k] > SD_BL_MAX[k] && ((k == SD_BL_PUNCH && v[k] <= 48) || (k == SD_BL_SWEEP && v[k] <= 90))) v[k] = SD_BL_MAX[k];
        out |= v[k] < SD_BL_MIN[k] || v[k] > SD_BL_MAX[k];
    }
    if (!out) {
        for (k = 0; k < 8u; k++) p->v[k] = (int8_t)v[k];
        p->level = m == BL_MARK1 && d->level == 88u ? SD_BL_LEVEL0 : d->level;   /* (before HIT its first LEVEL was
                                                   louder: an untouched one takes today's) */
        p->pan = d->pan;
    }
    p->duck = o.dkit.duck;
    if (m > BL_MARK1) {
        for (k = SD_BI_RING; k < SD_BIS; k++)
            if ((k != SD_BI_RING || m == BL_MARK4) && x[k] >= 0 && x[k] <= 100) p->x[k] = (uint8_t)x[k];
        if (x[SD_BI_NOISE] >= 0 && x[SD_BI_NOISE] <= 100) lv = (uint32_t)x[SD_BI_NOISE];
        if (x[SD_BI_COLOR] >= 0 && x[SD_BI_COLOR] <= 100) col = (uint32_t)x[SD_BI_COLOR];
    }
    if (m > BL_MARK2 && x[SD_BIS] > 0 && x[SD_BIS] < SD_BWS) p->follow = (uint8_t)x[SD_BIS];
    for (k = 0; k < SD_BL_STEPS; k++) {
        uint32_t s = SD_DR_STEP(&o.dpat, 0, k);
        p->st[k].on = s != 0u;
        if (s == 2u) p->st[k].vel = 100;        /* (an ACCENT before the steps' values) */
        if (m <= BL_MARK2) continue;
        if (vel[k] >= 1u && vel[k] <= 100u) p->st[k].vel = vel[k];
        if (pit[k] >= -12 && pit[k] <= 12) p->st[k].pit = (uint8_t)(pit[k] + 12);
        if (prob[k] <= 100u) p->st[k].prob = prob[k];
        if (roll[k] >= 1u && roll[k] <= 4u) p->st[k].roll = (uint8_t)(roll[k] - 1u);
    }
    if (lv || p->x[SD_BI_SCATTER]) bl_link(lv, col);   /* (heard then: as it was; never used: a voice of its own, off) */
    else ns_old = (int16_t)col;
}
static void bl_fix(uint32_t m)                  /* the bytes as the start found them (m: their mark, 0 none saved), each in
                                                   its range */
{
    SetBl *p = &set.bl;
    uint32_t k;
    ns_old = -1;
    if (m >= BL_MARK1 && m <= BL_MARK4) bl_from(m);
    else if (m == BL_MARK5) bl_track(p);
    else if (m != BL_MARK) bl_first();
    set.bl_mark = BL_MARK;
    for (k = 0; k < 8u; k++) if (p->v[k] < SD_BL_MIN[k] || p->v[k] > SD_BL_MAX[k]) p->v[k] = (int8_t)SD_BL_DEF[k];
    for (k = 0; k < SD_BIS; k++) if (p->x[k] > 100u) p->x[k] = SD_BI_DEF[k];
    for (k = 0; k < 3u; k++) if (p->nx[k] > 100u) p->nx[k] = 0;
    if (p->level > 100u) p->level = SD_BL_LEVEL0;
    if (p->pan < -99 || p->pan > 99) p->pan = 0;
    if (p->npan < -99 || p->npan > 99) p->npan = 0;
    if (p->duck > 100u) p->duck = 0;
    if (p->follow >= SD_BWS) p->follow = SD_BW_OFF;
    if (p->nfire >= SD_NFS) p->nfire = SD_NF_STEPS;
    if (p->div >= SD_SDIVS) p->div = 2;
    if (p->ndiv >= SD_SDIVS) p->ndiv = 2;
    if (p->nlen < SD_NL_MIN || p->nlen > SD_NL_MAX) p->nlen = NS_LEN0;
    if (set.bl_fire >= SD_BFS) set.bl_fire = 0;
    set.bl_on = set.bl_on ? 1u : 0u;
    for (k = 0; k < SD_BL_STEPS; k++) {
        if (p->st[k].vel < 1u || p->st[k].vel > 100u) p->st[k].vel = SD_BL_VN;
        if (p->st[k].prob > 100u) p->st[k].prob = 100;
        if (p->st[k].pit > 24u) p->st[k].pit = 12;
        if (p->ns[k].vel < 1u || p->ns[k].vel > 100u) p->ns[k].vel = SD_BL_VN;
        if (!p->ns[k].len) p->ns[k].len = 32;
        if (p->ns[k].col < -100 || p->ns[k].col > 100) p->ns[k].col = 0;
    }
}
static void ns_old_mod(const SdPatch *p)        /* a record from before NOISE, its NOISE 0, and a patch that brings the
                                                   debris in through MOD (N LEVEL): linked, as it was */
{
    uint32_t k;
    for (k = 0; k < SD_MODS && ns_old >= 0; k++)
        if (p->mod[k].src && p->mod[k].dst == SD_MD_BNOISE) { bl_link(0, (uint32_t)ns_old); ns_old = -1; }
}

/* ---- the voices (rules for what can play together: never more than is possible, a short message when not). The
 * engine gives each source its quota (sd_plan: a playing track its widest chord, A first, then B, then ARP one, the
 * hand the rest) and no source takes another's voice. Here what is switched on is kept inside the voices: ARP and SEQ
 * B are refused when there is no room (a message says why), and switched off when PLAY, SEL or a new chord takes
 * their room; a chord is recorded only as wide as the room left. */
static uint32_t voices_n(void) { return set.mode == SD_MODE_POLY ? 4u : set.mode == SD_MODE_DUO ? 2u : 1u; }
static uint32_t trk_need(uint32_t k)            /* the voices track k takes when it plays */
{
    if (eng.t[k].mute || (k && set.mode == SD_MODE_MONO)) return 0;
    return eng.t[k].width;
}
static uint32_t arp_room(void)                  /* ARP fits beside the tracks playing */
{
    uint32_t n = voices_n(), a = trk_need(0), b = trk_need(1);
    if (!eng.seq_run) return 1;
    a = a < n ? a : n;
    b = b < n - a ? b : n - a;
    return a + b < n;
}
static uint32_t chords_cut_was;
static void voices_guard(void)                  /* every loop: what no longer fits goes off, and says so */
{
    uint32_t n = voices_n(), na = trk_need(0), nb = trk_need(1), a, b, cut;
    if (!eng.seq_run) { chords_cut_was = 0; return; }
    a = na < n ? na : n;
    if (nb && a >= n) { eng.t[1].mute = 1; msg("SEQ B OFF: NO VOICE LEFT"); nb = 0; }
    b = nb < n - a ? nb : n - a;
    if (eng.arp_on && a + b >= n) {
        eng.arp_on = 0;
        msg(n == 1u ? "ARP OFF: SEQ PLAYS IN MONO" : "ARP OFF: NO VOICE LEFT");
    }
    cut = na > a || nb > b;
    if (cut && !chords_cut_was) msg("CHORDS CUT: TOO FEW VOICES");
    chords_cut_was = cut;
}


static const SdPattern *key_pat(void);
static char *put_note(char *p, uint32_t n);
/* The battery (the FM-1's divider on ADC 3, read once a second, smoothed): 0..1023, 0 not known (a computer, the
 * SMK-37: not drawn). The scale is a first guess (a 1/2 divider on 3.3 V: 640 = 4.13 V; another firmware draws its 3
 * bars from 591, 3.81 V): SETUP shows the volts, so a reading off can be told */
static uint32_t batt;
static void batt_poll(void)
{
#if !defined(DINGHY_HOST) && !BOARD_SMK37
    static uint32_t batt_at;
    int32_t a;
    if (batt_at && fm1_ms - batt_at < 1000u) return;
    batt_at = fm1_ms | 1u;
    if ((a = fm1_adc_read(FM1_ADC_BATT)) > 0) batt = batt ? (batt * 3u + (uint32_t)a + 2u) / 4u : (uint32_t)a;
#elif defined(SD_BATT_TEST)                     /* (a computer: a reading to see the icon, -DSD_BATT_TEST=600) */
    batt = SD_BATT_TEST;
#endif
}
static uint32_t batt_bars(void) { return batt >= 591u ? 3u : batt >= 560u ? 2u : batt >= 530u ? 1u : 0u; }
static uint32_t batt_mv(void) { return batt * 6600u / 1024u; }
static void batt_icon(int32_t x, int32_t y)     /* a cell with its nub, three bars (none left: red) */
{
    uint32_t n = batt_bars(), k;
    uint16_t c = n ? C_ICE_D : C_RED;
    cv_frame(x, y, 15, 9, c);
    cv_rect(x + 15, y + 3, 2, 3, c);
    for (k = 0; k < n; k++) cv_rect(x + 2 + (int32_t)k * 4, y + 2, 3, 5, n == 1u ? C_RED : C_ICE);
}
/* the CPU's warning (before a freeze could lose what is being made): from 90 % the worst interrupt of the last
   second, red, in the patch's place (P03) on the top line; at 100 % and over (the sound skipping blocks) it
   blinks. 0: none */
static uint32_t cpu_warn(void)
{
#ifdef SD_CPU_FAKE
    uint32_t pm = SD_CPU_FAKE;                  /* (the host's screens for a sheet: a reading pinned) */
#else
    uint32_t pm = cpu_permille;
#endif
    return pm != 0xFFFFFFFFu && pm >= 900u && !demo_st ? pm : 0u;
}
static char *put_cpu(char *p, uint32_t pm)      /* CPU 96% */
{
    p = put(p, "CPU ");
    p = put_u(p, (pm + 5u) / 10u);
    *p++ = '%';
    return p;
}
static void draw_info(void)                     /* the patch as a red tab, the key (the master's), the mode */
{
    char s[16], *p = s;
    const SdPattern *kp = key_pat();
    const char *nm = pat_init ? "INIT" : patch_name(set.patch);
    uint32_t ed = !cmp_on && pat_edited();     /* (changed since loaded or saved: a lamp before its place) */
    int32_t w = text_w(&FONT_S, nm);
    cv_begin(240, 20, C_BG);
    cv_rect(0, 1, w + 22, 18, C_RED);
    cv_line(w + 22, 1, w + 30, 1, C_RED);       /* the tab's slanted end */
    for (int32_t k = 0; k < 18; k++) cv_line(w + 22, 1 + k, w + 30 - k * 8 / 18, 1 + k, C_RED);
    cv_text(10, 2, &FONT_S, nm, C_BG);
    p = put_note(s, sd_pat_key(kp)); while (p > s && p[-1] >= '0' && p[-1] <= '9') p--;   /* (the root's name) */
    *p++ = ' ';
    *put(p, SCALE_NAME[kp->scale % SD_SCALES]) = 0;
    {
        char r[12], *q = r;
        uint32_t pm = cpu_warn();
        int32_t xr, xk;
        if (pm) q = put_cpu(r, pm);             /* the CPU's warning in the place's stead */
        else if (cmp_on) q = put(r, "SAVED");   /* COMPARE: the saved one heard */
        else if (pat_init) q = put(r, "NEW");   /* INIT: no place of its own yet */
        else {                                  /* its place: P01.., U01.. */
            uint32_t n = set.patch >= SD_PATCHES ? set.patch - SD_PATCHES + 1u : set.patch + 1u;
            *q++ = set.patch >= SD_PATCHES ? 'U' : 'P';
            if (n < 10u) *q++ = '0';
            q = put_u(q, n);
        }
        *q = 0;
        xr = 232 - text_w(&FONT_S, r);
        xk = batt && !pm ? xr - 24 : xr;        /* (the battery before the place; not beside the warning) */
        if (ed && !pm) { xk -= 9; cv_box(xk + 1, 8, 5, 5, C_RED); }   /* (the lamp: changed) */
        if (w + 40 + text_w(&FONT_S, s) <= xk - 6) cv_text(w + 40, 2, &FONT_S, s, C_ICE_D);   /* (the key, where it fits) */
        if (!pm && cmp_on) { if ((fm1_ms / 300u) & 1u) cv_text(xr, 2, &FONT_S, r, C_RED); }
        else if (!pm) cv_text(xr, 2, &FONT_S, r, C_ICE_D);
        else if (pm < 1000u || (fm1_ms / 300u) & 1u) cv_text(xr, 2, &FONT_S, r, C_RED);   /* (100 % and over: it blinks) */
        if (batt && !pm) batt_icon(xr - 24, 6);
    }
    cv_line(0, 21, 239, 21, C_GRID);
}

/* PRESETS turned: the list over the panel, the sound as it is (browsing changes nothing until EDIT): the one picked
 * in the middle as a red tab, three either side (patches past the empty user places, as the knob steps; on SEQ and
 * ORBIT the patterns), the one playing marked NOW, the place in the whole list on the right. EDIT loads it (its light
 * blinks meanwhile), HOME or 8 s untouched: not now; another button closes it. */
#define BROWSE_MS 8000u
static uint32_t browse_at, browse_to, browse_kind;   /* when PRESETS last moved (0: not browsing); the one picked;
                                                   1 a patch, 2 a pattern, 3 a song, 4 a beat */
static char *put_pnum(char *p, uint32_t i)      /* P01..P33, U01..U32, NEW (INIT) */
{
    if (i >= NPATCHES) return put(p, "NEW");
    uint32_t n = i < SD_PATCHES ? i : i - SD_PATCHES;
    *p++ = i < SD_PATCHES ? 'P' : 'U';
    if (n < 9u) *p++ = '0';
    return put_u(p, n + 1u);
}
static char *put_place(char *p, uint32_t kind, uint32_t i)   /* U01 (a patch), P01 (a pattern), S01 (a song) */
{
    *p++ = kind == 3u ? 'S' : kind == 2u ? 'P' : 'U';
    if (i < 9u) *p++ = '0';
    return put_u(p, i + 1u);
}
static uint32_t patch_step(uint32_t n, int32_t d)
{
    do n = step_mod(n, d, NPATCHES + 1u); while (n != INIT_P && !patch_ok(n));   /* (INIT after the last place) */
    return n;
}
static uint32_t browse_step(uint32_t n, int32_t d)   /* the list's next: a patch past the empty places, a pattern */
{
    return browse_kind >= 2u ? step_mod(n, d, save_places(browse_kind)) : patch_step(n, d);
}
static void draw_browse(void)                   /* over the knobs and the picture: H_LIST rows, seven names */
{
    char s[8];
    uint32_t r, n = browse_to, total = 0, at = 0, k, pt = browse_kind >= 2u;
    uint32_t now = browse_kind == 3u ? set.song : pt ? set.pattern : pat_init ? INIT_P : set.patch;
    uint32_t used = browse_kind == 3u ? usong.used : useq.used;
    int32_t y, by;
    cv_frame(2, 0, 236, H_LIST, C_RED);         /* (the frame began the canvas, a strip of it) */
    for (k = 0; k < 3u; k++) n = browse_step(n, -1);
    for (r = 0; r < 7u; r++, n = browse_step(n, 1)) {
        const char *nm = pt ? (used >> n & 1u ? "SAVED" : "EMPTY") :
                         patch_name(n);
        y = 2 + (int32_t)r * 19;
        if (pt) *put_place(s, browse_kind, n) = 0;
        else *put_pnum(s, n) = 0;
        if (r == 3u) {
            int32_t w = 64 + text_w(&FONT_S, nm);
            for (k = 0; k < 18u; k++) cv_line(6, y + (int32_t)k, 6 + w + 8 - (int32_t)k * 8 / 18, y + (int32_t)k, C_RED);
            cv_text(14, y + 2, &FONT_S, s, C_BG);
            cv_text(60, y + 2, &FONT_S, nm, C_BG);
        } else {
            cv_text(14, y + 2, &FONT_S, s, C_ICE_D);
            cv_text(60, y + 2, &FONT_S, nm, r == 2u || r == 4u ? C_ICE : C_ICE_D);
        }
        if (n == now) cv_text(190, y + 2, &FONT_S, "NOW", r == 3u ? C_ICE : C_ICE_D);
    }
    cv_text(10, H_LIST - 20, &FONT_S, browse_kind == 3u ? "SONGS  OCT+ LOAD  OCT- NO" :
            pt ? "PATTERNS  OCT+ LOAD  OCT- NO" : "PATCHES  OCT+ LOAD  OCT- NO", C_ICE_D);
    if (pt) { total = save_places(browse_kind); at = browse_to; }
    else for (k = 0; k <= NPATCHES; k++) if (k == INIT_P || patch_ok(k)) { if (k == browse_to) at = total; total++; }
    cv_rect(228, 6, 3, H_LIST - 30, C_GRID);    /* where in the list */
    by = 6 + (int32_t)(at * (H_LIST - 42u) / (total > 1u ? total - 1u : 1u));
    cv_box(227, by, 5, 12, C_RED);
}

/* REACTOR's STAGES (GLO + B10, D#5, on its page): what each of the six stages holds, on the FM-1, and how many it
 * uses (ALGORITHM, 1..6). The white keys (or SELECT) pick one, and POS goes there so it is what sounds; K1 TYPE puts a vowel or a chord in it from a
 * list (as the plan's presets into a stage: 13 vowels, 13 chords on the stage's root), K2 PITCH moves it a semitone a
 * detent, K3 WIDTH spreads or closes it (F1 to F4, the steps in proportion), K4 LEVEL; GLO: F1..F4, each a semitone */
#define RST_CHORDS 18u
#define RST_N (SD_RVOWELS + RST_CHORDS)
#define RST_CHORD_LV 20000u                     /* (as the patches' chords: a narrow BP12 on a harmonic rings) */
static const char *const RST_CHORD_NAME[RST_CHORDS] = {"MAJ", "MIN", "SUS2", "SUS4", "MAJ7", "MIN7", "DOM7", "ADD9",
                                                       "MIN9", "FIFTHS", "FOURTHS", "DIM7", "AUG", "MAJ9", "MIN11",
                                                       "PHRYG", "CLUSTER", "SUS24"};   /* (2026-11-23: five more for
                                                   film: the dark PHRYG, a CLUSTER of seconds) */
static const uint8_t RST_CHORD[RST_CHORDS][4] = {{0, 4, 7, 12}, {0, 3, 7, 12}, {0, 2, 7, 12}, {0, 5, 7, 12},
    {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 4, 7, 10}, {0, 4, 7, 14}, {0, 3, 10, 14}, {0, 7, 12, 19}, {0, 5, 10, 15},
    {0, 3, 6, 9}, {0, 4, 8, 12}, {0, 4, 11, 14}, {0, 3, 10, 17}, {0, 1, 7, 12}, {0, 2, 3, 5}, {0, 2, 5, 7}};
static const uint16_t RST_VLV[4] = SD_RLV_VOWEL;
static uint8_t rst_cur;                         /* the stage STAGE edits (SELECT) */
#define r_stages (page == 1u && (lay_is(1u, LR_STAGE) || lay_is(1u, LR_FREQ)))   /* (a stage's layers) */
static uint16_t rpos_at(uint32_t st)            /* POS on stage st (0..) of the ones in use: POS's turn spans them */
{
    uint32_t ns = SD_R_NST(&pat);
    return (uint16_t)((st * 1536u + ns - 1u) / ns);
}
static int32_t rst_clamp(int32_t v) { return v < SD_R_LO * 256 ? SD_R_LO * 256 : v > SD_R_HI * 256 ? SD_R_HI * 256 : v; }
static int32_t rst_match(const SdReactorStage *st)   /* the list's entry the stage is (a vowel's formants, a chord's
                                                   steps on any root), or -1: its own */
{
    uint32_t i, k, ok;
    for (i = 0; i < SD_RVOWELS; i++) {
        for (k = 0, ok = 1; k < 4u; k++) ok &= st->pitch[k] == SD_RVOWEL[i][k];
        if (ok) return (int32_t)i;
    }
    if (st->pitch[0] & 255u) return -1;
    for (i = 0; i < RST_CHORDS; i++) {
        for (k = 0, ok = 1; k < 4u; k++) ok &= st->pitch[k] == st->pitch[0] + RST_CHORD[i][k] * 256u;
        if (ok) return (int32_t)(SD_RVOWELS + i);
    }
    return -1;
}
static void rst_put(SdReactorStage *st, uint32_t n)   /* entry n into the stage: a vowel as it is, a chord on the
                                                   stage's root (C3 when it has none in range) */
{
    uint32_t k, any = 0;
    for (k = 0; k < 4u; k++) any |= st->level[k];
    if (n < SD_RVOWELS) {
        for (k = 0; k < 4u; k++) { st->pitch[k] = SD_RVOWEL[n][k]; st->level[k] = RST_VLV[k]; }
    } else {
        int32_t r = ((int32_t)st->pitch[0] + 128) >> 8;
        n -= SD_RVOWELS;
        if (!any || r < SD_R_LO || r + RST_CHORD[n][3] > SD_R_HI) r = 48;
        for (k = 0; k < 4u; k++) { st->pitch[k] = (uint16_t)rst_clamp((r + RST_CHORD[n][k]) * 256); st->level[k] = RST_CHORD_LV; }
    }
}
static void rst_pitch(SdReactorStage *st, int32_t e)   /* every filter e semitones, as far as all stay in range */
{
    int32_t lo = 0x7FFF, hi = 0, k, d = e * 256;
    for (k = 0; k < 4; k++) { if (st->pitch[k] < lo) lo = st->pitch[k]; if (st->pitch[k] > hi) hi = st->pitch[k]; }
    if (lo + d < SD_R_LO * 256) d = SD_R_LO * 256 - lo;
    if (hi + d > SD_R_HI * 256) d = SD_R_HI * 256 - hi;
    for (k = 0; k < 4; k++) st->pitch[k] = (uint16_t)(st->pitch[k] + d);
}
static void rst_width(SdReactorStage *st, int32_t e)   /* F1 to F4 a semitone wider or closer, the steps in
                                                   proportion (from none: F1 F2 F3 F4 evenly) */
{
    int32_t p0 = st->pitch[0], s = (int32_t)st->pitch[3] - p0, t = s + e * 256, k;
    if (t < 0) t = 0;
    if (p0 + t > SD_R_HI * 256) t = SD_R_HI * 256 - p0;
    for (k = 1; k < 4; k++)
        st->pitch[k] = (uint16_t)rst_clamp(s > 0 ? p0 + ((int32_t)st->pitch[k] - p0) * t / s : p0 + k * t / 3);
}
static void rst_level(SdReactorStage *st, int32_t e)   /* the stage's level, its filters' balance kept */
{
    uint32_t m = 0, k;
    int32_t t;
    for (k = 0; k < 4u; k++) if (st->level[k] > m) m = st->level[k];
    t = (int32_t)m + e * 662;
    t = t < 0 ? 0 : t > 65535 ? 65535 : t;
    for (k = 0; k < 4u; k++) st->level[k] = (uint16_t)(m ? st->level[k] * (uint32_t)t / m : (uint32_t)t);
}

/* The lists a knob turns through: DEST (MOD's, RADAR's, ORBIT's lanes), MOD's SOURCE and NAV's generator (GLO +
 * K4). While it turns, over the knobs and the picture as PRESETS' list is: the one picked in the middle, three either
 * side, each where it comes from and its name, the place in the whole list on the right. It plays as it turns
 * (nothing to load); 1.5 s untouched, another knob, a button or another page: gone */
enum { DL_MOD = 1, DL_TUR, DL_ORB1, DL_ORB2, DL_SRC, DL_GEN, DL_RST, DL_ALG, DL_BAND, DL_LFO, DL_COL, DL_PERC, DL_TUR1 };   /* (DL_BAND, DL_PERC: no
                                                   longer opened, 2026-11-17: DISTROY's band moves its frame in the
                                                   picture; its place kept, the table below in step) */
/* NAV's algorithms (SD_ALGO's order): the routing, 1..4 left to right (S: into the next, P: into the nearest heard
   one to the right, C: heard); the list says how many are heard with the bank's levels (SILENT when a
   routing leaves none, sd_bank_live, 2026-11-26) */
static const char *const ALG_HEARD[5] = {"SILENT", "1 HEARD", "2 HEARD", "3 HEARD", "4 HEARD"};
static uint32_t bank_xm(uint32_t b);
static SdBankPatch rt_snap;                     /* (ROUTING's and GEN's: below) */
static uint32_t rt_snap_b;
static uint32_t rt_valid(void);
static uint32_t car_q(const SdBankPatch *bp);
static void bank_power_to(SdBankPatch *bp, uint32_t q);
static uint32_t nav_play(void);
static char *put_secs(char *p, uint32_t ms);
static const char *const ROUND_NAME[SD_ROUNDS] = {"FREE", "1/2 BAR", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS",
                                                   "32 BARS"};   /* (NAV's
                                                   ROUND: COURSE's round, its own times or bars at the tempo) */
static const char *const ALG_ROUTE[8] = {"1>2>3>4", "2>3>4 1>4", "1+2+3>4", "1>2 3>4", "1+2>3 4", "1 2>3>4", "1>2 3 4",
                                         "1 2 3 4"};
#define DLIST_MS 1500u
static uint32_t dlist_kind, dlist_pg;
static void dlist_open(uint32_t kind)
{
    static const uint8_t ENC[] = {0, ENC_KNOB2, ENC_KNOB2, ENC_KNOB1, ENC_KNOB3, ENC_KNOB1, ENC_KNOB1, ENC_KNOB1,
                                  ENC_KNOB1, ENC_ALGORITHM, ENC_KNOB3, ENC_KNOB4, ENC_KNOB4, ENC_KNOB2};   /* (each list's knob, in DL_*'s
                                                   order) */
    dlist_kind = kind; dlist_pg = page; dlist_at = fm1_ms ? fm1_ms : 1u;
    dlist_enc = kind < sizeof ENC ? ENC[kind] : 0xFFu;
}
/* the sources in the list's order: the envelopes, the LFOs and RADAR, NAV, the playing, then the engines in the
   chain's order; each where it is set or comes from, and its name there (in the enum's order) */
static const uint8_t SRC_ORDER[SD_MSRCS] = {SD_MS_OFF, SD_MS_ENV1, SD_MS_ENV2, SD_MS_ENV3, SD_MS_LFO1, SD_MS_LFO2,
    SD_MS_TUR, SD_MS_TUR1, SD_MS_NAVX, SD_MS_NAVY, SD_MS_VEL, SD_MS_KEY, SD_MS_WHEEL, SD_MS_AFTER, SD_MS_RAND,
    SD_MS_SEQA, SD_MS_STEP, SD_MS_SEG, SD_MS_SEQB, SD_MS_RSTAGE, SD_MS_DLOW, SD_MS_DTOP, SD_MS_ECHO, SD_MS_KICK,
    SD_MS_SNARE};
static const char *const SRC_GRP[SD_MSRCS] = {"", "ENV", "ENV", "LFO", "LFO", "NAV", "NAV", "PLAYING", "PLAYING",
    "PLAYING", "PLAYING", "PLAYING", "SEQ A", "SEQ A", "DISTROY", "DISTROY", "REACTOR", "TIME", "FILTER", "LFO", "BLAST",
    "BLAST", "SEQ A", "SEQ B", "LFO"};
static const char *const SRC_PARAM[SD_MSRCS] = {"OFF", "ENV 1", "ENV 2", "LFO 1", "LFO 2", "X", "Y", "VELOCITY",
    "KEY TRACK", "WHEEL", "AFTERTOUCH", "RANDOM EACH NOTE", "STEP", "SEGMENT", "LOW BAND", "TOP BAND", "STAGE",
    "ECHOES", "ENV 3", "RADAR", "HIT (AMOUNT -: A DUCK)",
    "PUMP (DUCK'S CURVE)", "NOTE", "NOTE", "RADAR 1, ON OR OFF"};
static uint32_t src_rank(uint32_t s) { uint32_t r = 0; while (r < SD_MSRCS - 1u && SRC_ORDER[r] != s) r++; return r; }
static uint32_t src_step(uint32_t s, int32_t e) { return SRC_ORDER[step_mod(src_rank(s % SD_MSRCS), e, N_SRC)]; }
static uint32_t lfo_slot(uint32_t k)            /* the MOD slot LFO k (0, 1) sends from: the first going somewhere, else
                                                   the first it is in; SD_MODS: none */
{
    uint32_t i, s = k ? SD_MS_LFO2 : SD_MS_LFO1;
    for (i = 0; i < SD_MODS; i++) if (pat.mod[i].src == s && pat.mod[i].dst) return i;
    for (i = 0; i < SD_MODS; i++) if (pat.mod[i].src == s) return i;
    return SD_MODS;
}
static uint32_t mslot(void)                     /* the slot this page edits: MOD's, an LFO's (SD_MODS: none) */
{
    return dmod < SD_MODS ? dmod : dmod < DMOD_TUR ? lfo_slot(dmod - SD_MODS) : SD_MODS;
}
static uint32_t dl_n(void) { return dlist_kind == DL_COL ? SD_ACCENTS : dlist_kind == DL_SRC ? N_SRC : dlist_kind == DL_GEN ? SD_GENS : dlist_kind == DL_RST ? RST_N : dlist_kind == DL_ALG ? SD_ALGOS : dlist_kind == DL_TUR ? N_TDST : dlist_kind == DL_TUR1 ? N_T1DST : N_DST; }
static uint32_t dl_rank(void)                   /* the one picked: its place in the list */
{
    uint32_t d;
    switch (dlist_kind) {
    case DL_SRC: return src_rank(dmod < SD_MODS ? pat.mod[dmod].src : 0u);
    case DL_GEN: return gen < SD_GENS ? gen : 0u;
    case DL_RST: { int32_t m = rst_match(&pat.stage[rst_cur % 6u]); return m < 0 ? 0u : (uint32_t)m; }
    case DL_ALG: { uint32_t a = algo_of(&pat); return a < SD_ALGOS ? a : 0u; }
    case DL_COL: return set.accent % SD_ACCENTS;
    case DL_TUR: case DL_TUR1: d = dmod < SD_MODS ? pat.mod[dmod].dst : 0u; break;   /* (a MOD slot's from RADAR or
                                                   RADAR 1: their own too) */
    case DL_ORB1: d = orbp.dst[0]; break;
    case DL_ORB2: d = orbp.dst[1]; break;
    default: d = mslot() < SD_MODS ? pat.mod[mslot()].dst : 0u;
    }
    return dlist_kind == DL_TUR ? tdst_rank(d) : dlist_kind == DL_TUR1 ? t1dst_rank(d) : dst_rank(d % SD_MDSTS);
}
static const char *dl_item(uint32_t r, char *nm)   /* the r-th in the list: where it comes from; its name into nm */
{
    char *p = nm;
    const char *g;
    if (dlist_kind == DL_COL) { p = put(p, ACC_NAME[r % SD_ACCENTS]); g = r ? "" : "DEFAULT"; }   /* (the band:
                                                   the colour itself) */
    else if (dlist_kind == DL_SRC) { p = put(p, SRC_PARAM[SRC_ORDER[r]]); g = SRC_GRP[SRC_ORDER[r]]; }
    else if (dlist_kind == DL_ALG) {            /* the routing, and what it leaves heard as ROUTING plays it (from the
                                                   bank as the list found it, its power kept, modulators opened) */
        SdBankPatch bp = rt_valid() ? rt_snap : pat.bank[ebank & 3u];
        uint8_t lv[SD_OPS];
        uint32_t k, h, n = 0, q = car_q(&bp), mx = 0;
        for (k = 0; k < SD_OPS; k++) if (bp.osc[k].level > mx) mx = bp.osc[k].level;
        if (!q) q = (mx ? mx : 45000u) >> 4;
        for (k = 0, mx = 0; k < SD_OPS; k++) {
            bp.osc[k].role = sd_role_of(SD_ALGO[r % SD_ALGOS][k]);
            if (bp.osc[k].role != SD_ROLE_C && !bp.osc[k].level) bp.osc[k].level = 19661;
            else if (bp.osc[k].role == SD_ROLE_C && bp.osc[k].level > mx) mx = bp.osc[k].level;
        }
        for (k = 0; k < SD_OPS; k++) if (bp.osc[k].role == SD_ROLE_C && !bp.osc[k].level) bp.osc[k].level = (uint16_t)(mx ? mx : 45000u);
        bank_power_to(&bp, q);
        h = sd_bank_live(&bp, 1u, lv);
        for (k = 0; k < SD_OPS; k++) n += h >> k & 1u;
        p = put(p, SD_ALGO[r % SD_ALGOS]); *p++ = ' '; p = put(p, ALG_ROUTE[r % 8u]); g = ALG_HEARD[n % 5u];
    }
    else if (dlist_kind == DL_RST) {            /* a stage's: the vowels, the chords (their steps) */
        uint32_t k;
        if (r < SD_RVOWELS) { p = put(p, SD_RVOWEL_NAME[r]); g = "VOWEL"; }
        else {
            p = put(p, RST_CHORD_NAME[r - SD_RVOWELS]);
            for (k = 0; k < 4u; k++) { *p++ = ' '; p = put_u(p, RST_CHORD[r - SD_RVOWELS][k]); }
            g = "CHORD";
        }
    }
    else if (dlist_kind == DL_GEN) {            /* the generators: the harmonics they set, where they are fixed */
        static const char *const FIRST[4] = {"ALL  1 2 3 4", "ODD  1 3 5 7", "RND  1 .. 32", "CLUST NEIGHBOURS"};
        uint32_t k;
        if (r < 4u) { p = put(p, FIRST[r]); g = r < 2u ? "SERIES" : "RANDOM"; }
        else if (r < 4u + SD_CHORDS) {
            static const char *const ON[4] = {"NONE ON", "1 OF 4 ON", "2 OF 4 ON", "3 OF 4 ON"};   /* (2026-11-26: a
                                                   chord sounds on the oscillators with a level only) */
            uint32_t on = 0;
            p = put(p, SD_CHORD_NAME[r - 4u]);
            for (k = 0; k < SD_OPS; k++) { *p++ = ' '; p = put_u(p, SD_CHORD[r - 4u][k]); on += pat.bank[ebank & 3u].osc[k].level != 0; }
            g = on < 4u ? ON[on] : "CHORD";
        } else {
            p = put(p, "CPY ");
            *p++ = (char)('A' + ebank);
            p = put(p, " TO");
            for (k = 0; k < SD_BANKS; k++) if (k != ebank) { *p++ = ' '; *p++ = (char)('A' + k); }
            g = "BANK";
        }
    } else if (dlist_kind == DL_TUR1 && r >= N_DST) { p = put(p, TG_PARAM[(r - N_DST) % SD_TGS]); g = TG_GRP[(r - N_DST) % SD_TGS]; }
    else if (r >= N_DST && tdst_of(r) == SD_TD_NOTES) { p = put(p, "NOTES"); g = DG_NAME[DG_SEQ]; }
    else { p = put(p, DST_PARAM[SD_MD_ORDER[r]]); g = DG_NAME[DST_GRP[SD_MD_ORDER[r]]]; }
    *p = 0;
    return g;
}
static void draw_dlist(void)                    /* over the knobs and the picture: H_LIST rows, seven names */
{
    char s[24], nm[24], *p;
    uint32_t r, k, n = dl_n(), at = dl_rank();
    int32_t y, by;
    cv_frame(2, 0, 236, H_LIST, C_RED);         /* (the frame began the canvas, a strip of it) */
    for (r = 0; r < 7u; r++) {
        const char *g;
        if (n < 7u && (r + (n - 1u) / 2u < 3u || r > 3u + n / 2u)) continue;   /* (a short list: each once) */
        g = dl_item((at + 3u * n + r - 3u) % n, nm);
        y = 2 + (int32_t)r * 19;
        if (r == 3u) {
            int32_t w = 86 + text_w(&FONT_S, nm);
            for (k = 0; k < 18u; k++) cv_line(6, y + (int32_t)k, 6 + w + 8 - (int32_t)k * 8 / 18, y + (int32_t)k, C_RED);
            cv_text(14, y + 2, &FONT_S, g, C_BG);
            cv_text(92, y + 2, &FONT_S, nm, C_BG);
        } else {
            cv_text(14, y + 2, &FONT_S, g, C_ICE_D);
            cv_text(92, y + 2, &FONT_S, nm, r == 2u || r == 4u ? C_ICE : C_ICE_D);
        }
    }
    if (dlist_kind == DL_MOD || dlist_kind == DL_SRC || dlist_kind == DL_TUR || dlist_kind == DL_TUR1) p = put(put_u(put(s, "MOD "), dmod + 1u), dlist_kind == DL_SRC ? " SOURCE" : " DEST");
    else if (dlist_kind == DL_LFO) p = put(put_u(put(s, "LFO "), dmod - SD_MODS + 1u), " DEST");
    else if (dlist_kind == DL_GEN) { p = put(s, "GEN ON BANK "); *p++ = (char)('A' + ebank); }
    else if (dlist_kind == DL_RST) p = put_u(put(s, "REACTOR STAGE "), rst_cur % 6u + 1u);
    else if (dlist_kind == DL_ALG) { p = put(s, "ALGORITHM, BANK "); *p++ = (char)('A' + ebank); }
    else if (dlist_kind == DL_COL) p = put(s, "THE SCREEN'S COLOUR");
    else p = put(put(s, dlist_kind == DL_ORB1 ? "ORBIT LANE 1" : "ORBIT LANE 2"), " DEST");
    *p = 0;
    cv_text(10, H_LIST - 20, &FONT_S, s, C_ICE_D);
    cv_rect(228, 6, 3, H_LIST - 30, C_GRID);    /* where in the list */
    by = 6 + (int32_t)(at * (H_LIST - 42u) / (n - 1u));
    cv_box(227, by, 5, 12, C_RED);
}






/* ---- DISTROY's page */
static uint32_t hz_of(int32_t m256)             /* MIDI x 256 -> Hz, rounded (a note's increment x fs / 2^32) */
{
    uint32_t n = (uint32_t)m256 >> 8, c = ((uint32_t)m256 & 255u) * 100u >> 8, up = n > 119u;
    uint32_t inc = (uint32_t)(((uint64_t)sd_note_inc(n - 12u * up) * SD_CENTS[99u + c]) >> 16) << up;
    return (uint32_t)(((uint64_t)inc * SD_FS + (1ull << 31)) >> 32);
}

static uint32_t lowcut_hz(uint32_t k)           /* the LOW CUTs' corner at a place 0..255: 20 Hz .. 2 kHz (as the
                                                   engine's sd_lowcut_f) */
{
    return (20u * sd_semis_mul((int32_t)(k > 255u ? 255u : k) * 80) + 32768u) >> 16;
}
static int32_t lowcut_turn(int32_t v, int32_t e, int32_t lo, int32_t hi)   /* a LOW CUT a detent: steps of 5 (52 of
                                                   them), its value kept a step's multiple (SPACE's 0, its 200 Hz, one) */
{
    v = ((v + (v < 0 ? -2 : 2)) / 5 + enc_far(e, 52u)) * 5;
    return v < lo ? lo : v > hi ? hi : v;
}
static char *put_hz(char *p, uint32_t hz)       /* 950 / 1.2k / 12k, to the nearest (2026-11-19: 11.96 kHz read 11k) */
{
    uint32_t d = (hz + 50u) / 100u;             /* tenths of a kHz */
    if (hz < 1000u) return put_u(p, hz);
    if (d < 100u) { p = put_u(p, d / 10u); *p++ = '.'; p = put_u(p, d % 10u); }
    else p = put_u(p, (hz + 500u) / 1000u);
    *p++ = 'k';
    return p;
}

static char *put_sgn(char *p, int32_t v)
{
    *p++ = v < 0 ? '-' : '+';
    return put_u(p, (uint32_t)(v < 0 ? -v : v));
}


/* ---- SPACE's page */
static char *put_time(char *p)                  /* TIME: a division, or ms */
{
    if (pat.s_mode & SD_SP_SYNC) return put(p, DIV_NAME[sd_sp_div(pat.s_time)]);
    p = put_u(p, sd_sp_ms(pat.s_time));
    return put(p, "ms");
}
static uint32_t time_fold(uint32_t d, uint32_t t, uint32_t lim, char *played, uint32_t sync)   /* a TIME (or LENGTH:
                                                   its division d, its value t; synced, or ms) longer than its line at
                                                   this tempo: the halvings the engine takes (sd_space_sync_q8), and
                                                   what it plays (into played) */
{
    uint32_t f = 0, k;
    if (sync) {
        sd_space_sync_q8(eng.tempo_q8, d, &f, lim);
        for (k = 0; k < f; k++) d = sd_sp_half(d);
        if (played) *put(played, DIV_NAME[d]) = 0;
    } else {
        uint32_t q = sd_sp_ms(t) * 11290u;
        while (q > lim) q >>= 1, f++;
        if (played) { char *p = put_u(played, q / 11290u); *put(p, "ms") = 0; }
    }
    return f;
}
static uint32_t lp_lim(void)                    /* the looper's longest, frames x 256 (as the engine's) */
{
    uint32_t n = sd_lp_total(&eng);
    return n > SD_LP_XF + 64u ? (n - SD_LP_XF - 32u) * 512u : 512u;
}
static uint32_t dl_lim(void)                    /* the delay's longest: half its line while the looper has the rest */
{
    return eng.lp_borrow && (lp_arm || lp_hold) ? SD_SP_LIM2 : SD_SP_LIM;
}
static uint32_t div_turn(uint32_t d, int32_t e, uint32_t n, uint32_t lim)   /* a synced TIME (or LENGTH: n its
                                                   divisions) turned e detents, from the division it plays now: up
                                                   the next longer, down the next shorter, never one its line has no room
                                                   for (one set before the looper armed, or at a faster tempo, plays
                                                   halved, sd_space_sync_q8: a turn starts where it plays, so it never
                                                   jumps between divisions far apart, and up stops at the longest that
                                                   fits) */
{
    uint32_t f, k;
    sd_space_sync_q8(eng.tempo_q8, d, &f, lim);
    for (k = 0; k < f; k++) d = sd_sp_half(d);  /* (where it plays: past its line, halved) */
    for (; e > 0; e--) {
        if (d + 1u >= n) break;
        sd_space_sync_q8(eng.tempo_q8, d + 1u, &f, lim);
        if (f) { msg(lim == SD_SP_LIM2 ? "THE LONGEST THAT FITS: 0.5 S" : "THE LONGEST THAT FITS HERE"); break; }
        d++;
    }
    for (; e < 0 && d; e++) d--;
    return d;
}
static uint32_t sp_fold(char *played) { return time_fold(sd_sp_div(pat.s_time), pat.s_time, dl_lim(), played, pat.s_mode & SD_SP_SYNC); }
static uint32_t lp_fold(char *played) { return time_fold(sd_lp_div(lp_len), lp_len, lp_lim(), played, 1u); }   /* (LENGTH:
                                                   always synced) */
static char *put_glide(char *p)                 /* GLIDE: OFF, a division, or ms */
{
    uint32_t d = sd_lp_glide_div(lp_glide), ms = sd_lp_glide_ms(lp_glide);
    if (pat.s_mode & SD_SP_SYNC) return put(p, d ? DIV_NAME[d - 1u] : "OFF");
    if (!ms) return put(p, "OFF");
    p = put_u(p, ms);
    return put(p, "ms");
}
static void lp_glide_turn(int32_t e)            /* the looper's GLIDE (TOOLS, K1): OFF, then a division a detent
                                                   synced, ~16 ms free */
{
    if (pat.s_mode & SD_SP_SYNC) {
        int32_t d = (int32_t)sd_lp_glide_div(lp_glide) + e;
        d = d < 0 ? 0 : d > (int32_t)SD_LP_NGLIDE - 1 ? (int32_t)SD_LP_NGLIDE - 1 : d;
        lp_glide = (uint16_t)((uint32_t)d * 65536u / SD_LP_NGLIDE + (d ? 100u : 0u));
    } else {
        int32_t t = (int32_t)lp_glide + enc_far(e, 256u) * 256;
        lp_glide = (uint16_t)(t < 0 ? 0 : t > 65535 ? 65535 : t);
    }
}
static uint32_t chop_slot(void)                 /* CHOP's MOD slot: SOURCE RADAR, DEST L-START (SD_MODS: none) */
{
    uint32_t k;
    for (k = 0; k < SD_MODS; k++) if (pat.mod[k].src == SD_MS_TUR && pat.mod[k].dst == SD_MD_LSTART) return k;
    return SD_MODS;
}
static uint32_t chop_n(void)                    /* CHOP: how far back RADAR's steps reach, 16ths (0 off) */
{
    uint32_t k = chop_slot();
    int32_t a = k < SD_MODS ? pat.mod[k].amt : 0;
    return a > 0 ? ((uint32_t)a * 64u + 16383u) / 32767u : 0u;
}
static void chop_turn(int32_t e)                /* SLICE's K3 (CHOP, on the grid): RADAR to
                                                   START in a MOD slot of its own, up only (OFFSET 100), 1 .. 16 16ths;
                                                   0 takes the slot out. Heard while RADAR is on (its own switch: CHOP
                                                   grey while it is off). The matrix's START is whole 16ths always, so
                                                   the chops land on the grid */
{
    int32_t n = (int32_t)chop_n() + e;
    uint32_t k = chop_slot();
    n = n < 0 ? 0 : n > 16 ? 16 : n;
    if (!n) {
        if (k < SD_MODS) { pat.mod[k].src = 0; pat.mod[k].dst = 0; pat.mod[k].amt = 0; pat.mod_off[k] = 0; msg("CHOP OFF"); }
        return;
    }
    if (k >= SD_MODS) {                         /* a free slot */
        for (k = 0; k < SD_MODS && (pat.mod[k].src || pat.mod[k].dst); k++) {}
        if (k >= SD_MODS) { msg("MOD FULL: FREE A SLOT"); return; }
        pat.mod[k].src = SD_MS_TUR; pat.mod[k].dst = SD_MD_LSTART;
    }
    pat.mod[k].amt = (int16_t)((uint32_t)n * 32767u / 64u);
    pat.mod_off[k] = 100;
}
static char *put_start(char *p)                 /* SLICE's START: 0, -3/16 (GRID), or -42ms (free, at the tempo) */
{
    uint32_t v = lp_start;
    if (!v) return put(p, "0");
    *p++ = '-';
    if (lp_grid) return put(put_u(p, (v + 96u) / 192u), "/16");
    return put(put_u(p, (uint32_t)(((uint64_t)v * (eng.seq_len_q8 >> 8) * 10u + 42336u) / 84672u)), "ms");   /* (a 16th
                                                   in samples, x 256; 192nds; 44.1 a ms) */
}
static char *put_len(char *p)                   /* LENGTH: a division, whatever TIME's MODE */
{
    return put(p, DIV_NAME[sd_lp_div(lp_len)]);
}








/* ---- the SEQ page (its own button): the pattern's steps on the white keys, its segments, recording */
static int32_t key_white(uint32_t k)            /* key k (0 = F3): its place among the 16 white keys, or -1 */
{
    uint32_t i, w = 0;
    if (black(KEY0 + k)) return -1;
    for (i = 0; i < k; i++) w += !black(KEY0 + i);
    return (int32_t)w;
}
static int32_t key_black(uint32_t k)            /* its place among the 11 black keys, or -1 */
{
    uint32_t i, n = 0;
    if (!black(KEY0 + k)) return -1;
    for (i = 0; i < k; i++) n += black(KEY0 + i);
    return (int32_t)n;
}
static char *put_note(char *p, uint32_t n)      /* A2, C#4 */
{
    static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    p = put(p, NN[n % 12u]);
    if (n < 12u) { *p++ = '-'; return put_u(p, 1u); }
    return put_u(p, n / 12u - 1u);
}
static void seq_push(void) { sd_engine_pattern_to(&eng, seq_trk, &seqp); }
static void root_own(SdPattern *p)              /* the key's root its own, from what it was (step 1's note): a step
                                                   written later no longer moves the key (a line in A minor begun on
                                                   C would read C MAJOR) */
{
    if (!(p->root & SD_ROOT_SET)) p->root = (uint8_t)(SD_ROOT_SET | p->step[0].note % 12u);
}
static void seq_keep_undo(void) { seq_undo = seqp; seq_undo_trk = (uint8_t)seq_trk; seq_has_undo = 1; }
static void seq_lost_keep(uint32_t k, const SdPattern *q);
static uint32_t pat_unsaved(const SdPattern *q);
static void pattern_take(uint32_t i);
static void pat_load_go(uint32_t i)             /* PRESETS' pattern i: while it plays, at the one, from step 1
                                                   (seamless) */
{
    if (eng.seq_run) { eng.t[seq_trk].pat_wait = 1; pat_waiting = i + 1u; }
    pattern_take(i);
    set_dirty = 1;                              /* (the settings: its place) */
}
static void pattern_take(uint32_t i)            /* pattern i into the track SEQ edits (an empty one: the default; on A
                                                   its ORBIT too) */
{
    if (pat_unsaved(&seqp)) seq_lost_keep(seq_trk, &seqp);   /* (yours, not saved: UNDO gives it back) */
    set.pattern = (uint8_t)i;
    if (useq.used >> i & 1u) seqp = useq.p[i];
    else if (seq_trk) sd_pattern_empty(&seqp);
    else sd_pattern_default(&seqp);
    root_own(&seqp);
    seq_cur = seq_bank = 0;
    seq_push();
}
static SdPattern seq_other;                     /* the track SEQ does not edit now: its pattern as last edited */
static const SdPattern *trk_pat(uint32_t k) { return k == seq_trk ? &seqp : &seq_other; }   /* (track k's, as edited) */
/* A pattern not saved: it plays a note, and neither the default nor a place holds it (each as a load leaves it: its
   root set). Asked before a load or the song would replace it; replaced anyway (the song, while it plays), it goes
   to UNDO, which gives it back to its track */
static uint32_t pat_plays(const SdPattern *p)
{
    uint32_t i;
    for (i = 0; i < p->len && i < SD_PSTEPS; i++) if (p->step[i].type <= SD_ST_SLIDE) return 1;
    return 0;
}
static uint32_t pat_unsaved(const SdPattern *q)
{
    SdPattern t, a = *q;                        /* (both as a load leaves them: the song's loads keep a place's root
                                                   as saved) */
    uint32_t i;
    if (!pat_plays(q)) return 0;
    root_own(&a);
    sd_pattern_default(&t);
    root_own(&t);
    if (!memcmp(&t, &a, sizeof t)) return 0;
    for (i = 0; i < UPATTERNS; i++) {
        if (!(useq.used >> i & 1u)) continue;
        t = useq.p[i];
        root_own(&t);
        if (!memcmp(&t, &a, sizeof t)) return 0;
    }
    return 1;
}
static void seq_lost_keep(uint32_t k, const SdPattern *q)   /* track k's, not saved, about to be replaced: to UNDO */
{
    seq_undo = *q;
    seq_undo_trk = (uint8_t)k;
    seq_has_undo = 1;
    msg_hold(k ? "SEQ B NOT SAVED: ON UNDO" : "SEQ A NOT SAVED: ON UNDO");
}
static int32_t pat_free_place(uint32_t skip)    /* the first empty place (and not skip's: a place - 1 just taken) */
{
    uint32_t i;
    for (i = 0; i < UPATTERNS; i++) if (!(useq.used >> i & 1u) && i + 1u != skip) return (int32_t)i;
    return -1;
}
static int32_t pat_place_keep(uint32_t k)       /* track k's pattern into the first empty place (asked): its place */
{
    int32_t i = pat_free_place(0);
    if (i < 0) return -1;
    eng.pats_seq++;                             /* (the songs' steps read these: not while one is written) */
    SD_BARRIER();
    useq.p[i] = *trk_pat(k);
    useq.used |= 1u << i;
    eng.pats_used = useq.used;
    SD_BARRIER();
    eng.pats_seq++;
    if (k == seq_trk) set.pattern = (uint8_t)i;
    save_pending |= 2u;                         /* (into the flash at once, as SAVE) */
    if (save_pending & store_off) { save_pending &= ~store_off; msg("SAFE START: NOT SAVED"); }
    return i;
}
/* The question, in the picture's place as KEEP's: a track holds a pattern not saved that a load from PRESETS (OCT+
   loads it, yours to UNDO) or ORBIT switched on (OCT+ saves it into the first empty place first; OCT- plays the song,
   yours to UNDO when it is replaced) would replace. Another button, or 10 s, and nothing happens */
static uint32_t nsv_at;                         /* asked when (0: not) */
static uint8_t nsv_trk, nsv_do, nsv_to;         /* the tracks not saved (bit k); NSV_LOAD (nsv_to: the place) or
                                                   NSV_ORB */
enum { NSV_LOAD = 1, NSV_ORB = 2 };
static void nsv_ask(uint32_t trk, uint32_t what, uint32_t to)
{
    nsv_trk = (uint8_t)trk; nsv_do = (uint8_t)what; nsv_to = (uint8_t)to;
    nsv_at = fm1_ms ? fm1_ms : 1u;
}
static uint32_t orb_unsaved(void)               /* the tracks the song would replace that hold a pattern not saved */
{
    uint32_t k, st, m = 0, n = SD_ORB_LEN(&orbp);
    for (k = 0; k < 2u; k++) {
        for (st = 0; st < n && !orbp.pat[k][st]; st++) ;
        if (st < n && pat_unsaved(trk_pat(k))) m |= 1u << k;
    }
    return m;
}
static void draw_nsv(void)
{
    char t[40], *q;
    int32_t a = pat_free_place(0), b = a >= 0 ? pat_free_place((uint32_t)a + 1u) : -1;
    cv_frame(2, 0, 236, H_PIC, C_RED);
    cv_text(10, 18, &FONT_S, nsv_trk == 3u ? "SEQ A AND B NOT SAVED" : nsv_trk & 2u ? "SEQ B NOT SAVED" : "SEQ A NOT SAVED", C_RED);
    if (nsv_do == NSV_LOAD) {
        q = put_place(put(t, "LOAD "), 2u, nsv_to);
        *put(q, " OVER IT?") = 0;
        cv_text(10, 40, &FONT_S, t, C_ICE);
        cv_text(10, 58, &FONT_S, "YOURS GOES TO UNDO", C_ICE_D);
        cv_text(10, 82, &FONT_S, "OCT+ LOADS  OCT- NO", C_ICE_D);
        return;
    }
    if (a < 0 || (nsv_trk == 3u && b < 0)) {
        cv_text(10, 40, &FONT_S, "NO EMPTY PLACE TO SAVE IT", C_ICE);
        cv_text(10, 58, &FONT_S, "REPLACED, IT GOES TO UNDO", C_ICE_D);
        cv_text(10, 82, &FONT_S, "OCT- ORBIT ON ANYWAY", C_ICE_D);
        return;
    }
    q = put_place(put(t, "SAVE TO "), 2u, (uint32_t)a);
    if (nsv_trk == 3u) q = put_place(put(q, " AND "), 2u, (uint32_t)b);
    *put(q, " FIRST?") = 0;
    cv_text(10, 40, &FONT_S, t, C_ICE);
    cv_text(10, 58, &FONT_S, "IF NOT, IT GOES TO UNDO", C_ICE_D);
    cv_text(10, 82, &FONT_S, "OCT+ SAVES  OCT- NO", C_ICE_D);
}
static void orb_switch(void);
static void pat_load_go(uint32_t i);
static void nsv_answer(uint32_t yes)            /* OCT+ (1) or OCT- (0) to the question */
{
    uint32_t k;
    nsv_at = 0;
    if (nsv_do == NSV_LOAD) { if (yes) pat_load_go(nsv_to); return; }
    if (yes && pat_free_place(0) >= 0)
        for (k = 0; k < 2u; k++)
            if (nsv_trk >> k & 1u) {
                static char said[24];           /* (msg keeps the pointer) */
                int32_t i = pat_place_keep(k);
                if (i < 0) break;
                *put_place(put(said, k ? "SEQ B SAVED: " : "SEQ A SAVED: "), 2u, (uint32_t)i) = 0;
                msg_hold(said);
            }
    orb_switch();
}
/* The key IN KEY plays in is the master's (its step 1 the root, its SCALE the scale): the other track has none of its
   own there (sd_key_pat); CHROM, the player's choice (SETUP's XPOSE), frees it */
static uint32_t key_trk(void) { return set.master & 1u; }
static const SdPattern *key_pat(void) { return key_trk() == seq_trk ? &seqp : &seq_other; }
static void work_fill(void)                     /* the work as it stands into the store's record (WorkRec) */
{
    WorkRec *w = (WorkRec *)work_buf();
    memset(w, 0, sizeof *w);
    w->ver = WORK_VER;
    memcpy(w->st, &set, sizeof set);
    w->pat = pat;
    w->a = seq_trk ? seq_other : seqp;
    w->b = seq_trk ? seqp : seq_other;
    w->orb = orbp;
    w->trk = (uint8_t)seq_trk;
    w->arp = eng.arp_on;
    w->mute[0] = eng.t[0].mute;
    w->mute[1] = eng.t[1].mute;
}
static void work_take(void)                     /* the record the start found, over what its places loaded */
{
    const WorkRec *w = (const WorkRec *)work_buf();
    pat = w->pat;                               /* (its place's saved one stays pat_ref: COMPARE's, edited said) */
    patch_fix(&pat);
    push_pat();
    seq_trk = w->trk & 1u;
    seqp = seq_trk ? w->b : w->a;
    seq_other = seq_trk ? w->a : w->b;
    root_own(&seqp);
    root_own(&seq_other);
    sd_engine_pattern_to(&eng, seq_trk, &seqp);
    sd_engine_pattern_to(&eng, 1u - seq_trk, &seq_other);
    orbp = w->orb;
    if (orb_cur >= SD_ORB_LEN(&orbp)) orb_cur = 0;
    orb_push();
    eng.arp_on = w->arp ? 1u : 0u;
    eng.t[0].mute = w->mute[0] ? 1u : 0u;
    eng.t[1].mute = w->mute[1] ? 1u : 0u;
}
static uint32_t wk_sum(const uint8_t *p, uint32_t n)   /* (FNV-1a: has it changed) */
{
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *p++) * 16777619u;
    return h;
}
#ifndef DINGHY_HOST
/* A piece of the work while it plays holds the interrupts off (the flash off) for its time: the audio interrupt due
 * meanwhile starts late, and its block must still be done before the speaker needs it (one period after it was due).
 * So a piece goes only when its time, the longest of its kind lately, fits in what is left to the next interrupt
 * plus that interrupt's own slack (the period less the worst interrupt of the last second) */
static uint16_t wk_off[2][8] = { { 400, 400, 400, 400, 400, 400, 400, 400 },   /* the last eight pieces' times with
                                                   the interrupts off, us: [0] a read back, [1] a write; until the
                                                   first of its kind is measured, more than one takes */
                                 { 3000, 3000, 3000, 3000, 3000, 3000, 3000, 3000 } };
static uint16_t wk_off_max[2];                  /* the longest seen (the status page) */
static uint8_t wk_off_i[2];
static uint32_t wk_wait_t;                      /* since when a piece waits for its room (fm1_ms | 1; 0: none) */
static uint32_t wk_try_t;                       /* the last look right after an interrupt that found too little room:
                                                   the next 20 ms later (the main loop is not held in the wait) */
static void wk_off_note(uint32_t j)             /* the piece just done: its time (fm1_flash.h's) */
{
    uint32_t v = fl_off_us > 65535u ? 65535u : fl_off_us, i;
    if (!wk_off_max[j]) for (i = 0; i < 8u; i++) wk_off[j][i] = (uint16_t)v;   /* (the first: this flash's own time) */
    wk_off[j][wk_off_i[j]++ & 7u] = (uint16_t)v;
    if (v > wk_off_max[j]) wk_off_max[j] = (uint16_t)v;
}
static uint32_t wk_slack(uint32_t per)          /* the next interrupt's slack, ticks */
{
    uint32_t r = cpu_permille == 0xFFFFFFFFu ? per : cpu_permille * per / 1000u;
    if (cpu_worst > r) r = cpu_worst;
    return r < per ? per - r : 0u;
}
static uint32_t wk_room(uint32_t per)           /* a piece's room now, ticks: to the next interrupt's due, and its slack */
{
    uint32_t el = sd_ticks() - aud_at + aud_late;
    return (el < per ? per - el : 0u) + wk_slack(per);
}
#endif
static int wk_moment(void)                      /* while it plays: now, a piece of the work between the audio's blocks:
                                                   the second core at no job, the piece's time in its room (above);
                                                   else, if it fits at this load at all, right after the next interrupt
                                                   (the most room). One that waited 5 s goes then all the same. 1: go,
                                                   the interrupts off from the last look on (an interrupt between it and
                                                   the piece would give the second core a job, which the flash's gate
                                                   then waits out with the sound held): the piece's own end, or the
                                                   caller, switches them on */
{
#ifdef DINGHY_HOST
    return 1;
#else
    uint32_t k = work_next(), per = HALF_FRAMES * (10000u * SD_TICKS_PER_US) / 441u, t0 = sd_ticks(), need, i, j, a0;
    if (!k) return 1;                           /* (no flash: a new record placed) */
    for (need = 0, j = 0; j < 8u; j++) if (wk_off[k - 1u][j] > need) need = wk_off[k - 1u][j];
    need = (need + 400u) * SD_TICKS_PER_US;     /* (400 us for the timer's interrupts and the like) */
    if (!wk_wait_t) wk_wait_t = fm1_ms | 1u;
    if (fm1_ms - wk_try_t < 20u && fm1_ms - wk_wait_t < 5000u) return 0;
    for (i = 0;; i++) {
#if FM1_CPU1
        while (fm1_cpu1_on && fm1_cpu1_mb.request != fm1_cpu1_mb.complete)
            if (sd_ticks() - t0 > 2u * per) return 0;
#endif
        fm1_irq_off();
#if FM1_CPU1
        if (!fm1_cpu1_on || fm1_cpu1_mb.request == fm1_cpu1_mb.complete)
#endif
        {
            if (wk_room(per) >= need) break;
            if (i && fm1_ms - wk_wait_t >= 5000u) break;
        }
        fm1_irq_on();
        if (i) {                                /* right after an interrupt and still too little */
            wk_try_t = fm1_ms;
            return 0;
        }
        if (need > 2u * wk_slack(per) && fm1_ms - wk_wait_t < 5000u) return 0;   /* never at this load: later */
        a0 = aud_at;
        while (aud_at == a0)
            if (sd_ticks() - t0 > 2u * per) return 0;
    }
    wk_wait_t = 0;
    return 1;
#endif
}
static uint32_t key_has(uint32_t n)             /* note n in the key (CHROM: every note) */
{
    const SdPattern *k = key_pat();
    return set.xchrom || (SD_SCALE_MASK[k->scale % SD_SCALES] >> ((n + 12u - sd_pat_key(k) % 12u) % 12u) & 1u);
}
static uint32_t key_none(void) { return set.xchrom ? 60u : 60u + sd_pat_key(key_pat()) % 12u; }   /* the key that
                                                   transposes by nothing: C4 (CHROM), the root in C4's octave (IN KEY) */
static void seq_track(uint32_t k)               /* SEQ edits track k */
{
    static SdPattern tp;
    if (k == seq_trk) return;
    tp = seqp;
    seqp = seq_other;
    seq_other = tp;
    seq_trk = k;
    seq_cur = seq_bank = 0;                     /* (UNDO kept: it gives back to its own track) */
}
static uint32_t trk_has_notes(uint32_t k)       /* a track's pattern plays a note somewhere */
{
    const SdPattern *p = &eng.t[k].pat;
    uint32_t i;
    for (i = 0; i < p->len && i < SD_PSTEPS; i++) if (p->step[i].type <= SD_ST_SLIDE) return 1;
    return 0;
}
static uint32_t seq_next_step(uint32_t k)       /* the next step in the pattern that is not SKIP */
{
    uint32_t i;
    for (i = 1; i <= seqp.len; i++) {
        uint32_t s = (k + i) % seqp.len;
        if (seqp.step[s].type != SD_ST_SKIP) return s;
    }
    return k;
}
static const SdStep *seq_heard(const SdPattern *p, uint32_t i)   /* the step whose note is heard at step i: a TIE's
                                                   note, back round the loop's end as it plays (never the TIE's own
                                                   note field: an empty pattern's default); else step i */
{
    uint32_t n = p->len < 1u ? 1u : p->len > SD_PSTEPS ? SD_PSTEPS : p->len, k;
    i %= n;
    for (k = 0; k < n && p->step[i].type == SD_ST_TIE; k++) i = (i + n - 1u) % n;
    return &p->step[i];
}
/* REC's times (so the places and the lengths are recorded as played): each
 * key's last change, stamped where the scan flips it (the timer, 10 kHz), not where a pass of the main loop gets to
 * it (4 to 32 ms later in strict with every engine on, a release 11 to 49: a key a little late went to the next step,
 * a length grew). REC places and measures by these (rec_now). 16 bits of fm1_ms each; in the pool (RAM had 36 B) */
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static volatile uint16_t key_ms[27];
static volatile uint8_t key_held[27];
#else
static volatile uint16_t key_ms[27] __attribute__((section(".pool"), aligned(4)));
static volatile uint8_t key_held[27] __attribute__((section(".pool")));   /* how long it was held, as it went up
                                                   (ms, 255 at most): a tap the main loop never saw held */
#endif
static uint32_t key_seen;                       /* the keys as the stamps last saw them */
static inline void key_stamp(void)              /* the timer's (on a computer the main loop's, a pass's start) */
{
    uint32_t n = fm1_in.notes & 0x07FFFFFFu, c = n ^ key_seen, k;
#ifndef DINGHY_HOST
    if (lr_own && last_run.at > LR_BOOT && last_run.at < LR_B_END) {   /* (a start's step: the timer's marks, LastRun's
                                                   note) */
        uint32_t stood = fm1_ms - last_run.ms;
        last_run.btn = fm1_ms;
        if (last_run.magic == LAST_RUN_MAGIC && stood >= 1000u && last_run.pc_n < 4u && stood >= 1000u + 1000u * last_run.pc_n)
            last_run.pc[last_run.pc_n++] = fm1_reti();
    }
#endif
    if (!c) return;
    key_seen = n;
    for (k = 0; c; k++, c >>= 1)
        if (c & 1u) {
            uint32_t now = fm1_ms;
            if (!(n >> k & 1u)) { uint32_t h = (uint16_t)((uint16_t)now - key_ms[k]); key_held[k] = (uint8_t)(h > 255u ? 255u : h); }
            key_ms[k] = (uint16_t)now;
        }
}
#if BOARD_SMK37 || defined(DINGHY_HOST)          /* (the SMK-37's keys, a computer's: no such debounce) */
#define REC_DEB_UP_MS 0u
#else
#define REC_DEB_UP_MS 7u                        /* a release counts ~7 ms later than a press (fm1_input.h: 8 frames open,
                                                   2 closed): a length less that */
#endif
static uint32_t rec_now, rec_last_up;           /* REC: the key's own time (fm1_ms, from its stamp; MIDI's: when it
                                                   came), and the last key up's */
static uint32_t rec_key_time(uint32_t k, uint32_t up)   /* key k's change, as fm1_ms (up 2: the press of a tap, let
                                                   go before the main loop saw it: its release less how long it was held) */
{
    uint32_t back = (uint16_t)((uint16_t)fm1_ms - key_ms[k < 27u ? k : 0u]);
    if (back > 1000u) back = 0;                 /* (a stamp from before: now) */
    if (up == 2u) back += key_held[k < 27u ? k : 0u];
    return fm1_ms - back - (up == 1u ? REC_DEB_UP_MS : 0u);
}
static uint32_t rec_at = 0xFFu, rec_n;         /* REC: the step the held keys write, its notes so far */
static uint32_t rec_tie_at = 0xFFu;             /* REC, playing: the last step a held key wrote (its NOTE or a TIE) */
#define REC_CHORD_MS 70u                        /* REC: keys within this of the chord's first are its chord, whatever
                                                   step the clock has come to (else a chord splits over two steps,
                                                   its first key before a step's middle, the rest after) */
static uint8_t rec_hr[4], rec_hn;               /* REC: the keys held, as written (a HOLD writes what is still held) */
static uint32_t rec_hr_ms[4];                   /* ... and when each went down */
#define REC_TRIM_MS 100u                        /* REC POLY: a key held from before (REC_CHORD_MS or more before the new
                                                   one) let go within this of a new key is a change, not a chord: it
                                                   leaves the new key's step (a tiny overlap trimmed) */
static uint8_t rec_trim_at = 0xFFu, rec_trim_new; /* REC: the step a key while others were held went to, that key */
static uint32_t rec_trim_ms;                    /* ... when it went down */
static uint8_t rec_pend[4], rec_pend_n, rec_pend_v, rec_pend_from, rec_pend_trk, rec_pend_hold, rec_pend_leg;   /* REC, playing: the
                                                   next step's notes, waiting for it (rec_pend_take) */
static uint32_t rec_pend_ms;                    /* (when its key went down: the trim's) */
static uint32_t seq_notes_of(const SdStep *st, uint8_t *ns);
static uint8_t rec_shrunk;                      /* REC, playing: a key of the chord let go, others held: the next step a
                                                   HOLD of what is left */
static uint32_t rec_chord_ms;                   /* REC: when the chord (or its HOLD) began */
static uint32_t rec_joins(void)                 /* a key now joins the held one's chord: stopped, or playing while
                                                   its step still plays (later it is the next note: legato) */
{
    return rec_at != 0xFFu && (!eng.seq_run || eng.t[seq_trk].seq_shown == rec_at);
}
static uint32_t midi_held[4], midi_hn;          /* MIDI in: the notes held, how many (REC: a chord, the next step) */
static void seq_chord(uint32_t note);
static void seq_write_v(uint32_t note, uint32_t type, uint32_t vel)   /* REC: a key (at its velocity), TIE or REST
                                                   into the step */
{
    uint32_t at = eng.seq_run ? eng.t[seq_trk].seq_shown : seq_cur;
    SdStep *s = &seqp.step[at < SD_PSTEPS ? at : 0u];
    if (type == SD_ST_NOTE && seq_dub && s->type != SD_ST_REST && s->type != SD_ST_SKIP) {   /* DUB (TOOLS' K4): a
                                                   step with a note keeps it, the key joins its chord (as the voices
                                                   allow, seq_chord); its GATE stays, no TIE after it; a held note's
                                                   TIE takes nothing */
        rec_at = at < SD_PSTEPS ? at : 0u;
        rec_tie_at = 0xFEu;
        if (s->type == SD_ST_TIE) { rec_n = 4u; msg("DUB: A HELD NOTE THERE"); return; }
        rec_n = 1u + (s->chord[0] != 0) + (s->chord[1] != 0) + (s->chord[2] != 0);
        if (rec_n >= 4u) msg("DUB: THE STEP HOLDS FOUR");
        else seq_chord(note);
        return;
    }
    s->prob = (uint8_t)SD_PROB(s);              /* (no HOLD: rec_hold_write writes those) */
    if (type == SD_ST_NOTE) {
        s->note = (uint8_t)note; s->vel = (uint8_t)(vel < 1u ? 1u : vel > 127u ? 127u : vel);
        s->chord[0] = s->chord[1] = s->chord[2] = 0;
        rec_at = at < SD_PSTEPS ? at : 0u;      /* keys pressed while this one is held: its chord */
        rec_tie_at = rec_at;
        rec_n = 1;
    }
    if (type != SD_ST_SLIDE && s->ratchet > SD_RATCHET_MAX) s->ratchet = 1;   /* (a SLIDE's TIME, from 17, is no
                                                   RATCHET) */
    s->type = (uint8_t)type;
    if (!eng.seq_run && type != SD_ST_NOTE) { seq_cur = seq_next_step(seq_cur); seq_bank = seq_cur / 16u; }
    seq_push();
}
static void seq_write(uint32_t note, uint32_t type) { seq_write_v(note, type, 100u); }   /* (the FM-1's keys: 100) */
static void seq_chord(uint32_t note)            /* REC: a key while another is held: a chord note on that step */
{
    SdStep *s = &seqp.step[rec_at];
    int32_t d = (int32_t)note - (int32_t)s->note;
    uint32_t n = voices_n(), other = trk_need(seq_trk ^ 1u) + (eng.arp_on ? 1u : 0u);
    if (rec_n >= 4u || !d || d < -127 || d > 127) return;
    if (!set.rec_poly && !seq_dub) { msg("REC MONO: ONE NOTE A STEP"); return; }   /* (TOOLS' K4: POLY for chords) */
    if (rec_n + 1u + other > n) {               /* wider than the voices left for it */
        msg(n == 1u ? "MONO: ONE NOTE A STEP" : "CHORD FULL: NO VOICE LEFT");
        return;
    }
    s->chord[rec_n - 1u] = (int8_t)d;
    rec_n++;
    seq_push();
}
static uint32_t rec_down_ms, rec_ties;           /* REC, playing: when the key went down; the TIEs it wrote since */
static void rec_held_add(uint32_t n)
{
    uint32_t i;
    for (i = 0; i < rec_hn; i++) if (rec_hr[i] == n) return;
    if (rec_hn < 4u) { rec_hr_ms[rec_hn] = rec_now; rec_hr[rec_hn++] = (uint8_t)n; }
}
static void rec_trim_mark(uint32_t at, uint32_t n, uint32_t ms)   /* REC POLY: key n, others held, went into step at */
{
    rec_trim_at = (uint8_t)(at < SD_PSTEPS ? at : 0xFFu); rec_trim_new = (uint8_t)n; rec_trim_ms = ms;
}
static uint32_t rec_trim_drop(uint32_t n)       /* the trim: note n out of rec_trim_at's notes (not its only one) */
{
    SdStep *s = &seqp.step[rec_trim_at];
    uint8_t ns[4], kp[4];
    uint32_t c = seq_notes_of(s, ns), i, k = 0, lo = 0;
    if (s->type != SD_ST_NOTE) return 0;
    for (i = 0; i < c; i++) if (ns[i] != n) kp[k++] = ns[i];
    if (k == c || !k) return 0;
    for (i = 1; i < k; i++) if (kp[i] < kp[lo]) lo = i;
    s->note = kp[lo];
    s->chord[0] = s->chord[1] = s->chord[2] = 0;
    for (i = 0, c = 0; i < k; i++) if (i != lo && c < 3u) s->chord[c++] = (int8_t)(kp[i] - kp[lo]);
    if (rec_at == rec_trim_at) rec_n = k;
    seq_push();
    return 1;
}
static void rec_up(uint32_t n)                  /* REC: a key up (as written) */
{
    uint32_t i, down;
    for (i = 0; i < rec_hn && rec_hr[i] != n; i++) {}
    if (i == rec_hn) {                          /* (not written yet: waiting for its step) */
        for (i = 0; i < rec_pend_n && rec_pend[i] != n; i++) {}
        if (i < rec_pend_n && rec_pend_n > 1u && set.rec_poly && rec_now - rec_pend_ms < REC_TRIM_MS) {
            for (; i + 1u < rec_pend_n; i++) rec_pend[i] = rec_pend[i + 1u];   /* (let go as the next came: not its chord) */
            rec_pend_n--;
        }
        return;
    }
    down = rec_hr_ms[i];
    rec_hn--; rec_hr[i] = rec_hr[rec_hn]; rec_hr_ms[i] = rec_hr_ms[rec_hn];
    if (set.rec_poly && !seq_dub && rec_trim_at < SD_PSTEPS && n != rec_trim_new && rec_now - rec_trim_ms < REC_TRIM_MS &&
        rec_trim_ms - down >= REC_CHORD_MS && rec_trim_drop(n)) return;   /* (the trim: a change) */
    if (rec_hn && eng.seq_run && rec_at != 0xFFu && !seq_dub) rec_shrunk = 1;   /* (others held: they hold on alone) */
}
static uint32_t rec_hold_room(void)             /* the voices a HOLD of the track may take (REC MONO: one, no HOLD) */
{
    uint32_t n = voices_n(), o = trk_need(seq_trk ^ 1u) + (eng.arp_on ? 1u : 0u);
    if (!set.rec_poly && !seq_dub) return 1u;
    return n > o ? n - o : 0u;
}
static void rec_hold_write(uint32_t vel, uint32_t tie, uint32_t newn, uint32_t ms)   /* REC, playing: the keys held as a
                                                   HOLD on the step playing
                                                   (sd_seq.h: what the step before had goes on), the lowest its note, as
                                                   many as the voices left, the newest kept first. tie: in a TIE's place
                                                   (a key let go), its length counted on from the chord's */
{
    uint32_t at = eng.t[seq_trk].seq_shown, room = rec_hold_room(), i, k, n = 0, lo = 0;
    uint8_t nn[4];
    SdStep *s;
    if (at >= SD_PSTEPS) at = 0;
    s = &seqp.step[at];
    for (i = rec_hn; i-- > 0u && n < room && n < 4u; ) nn[n++] = rec_hr[i];
    if (!n) return;
    for (k = 1; k < n; k++) if (nn[k] < nn[lo]) lo = k;
    s->note = nn[lo];
    s->vel = (uint8_t)(vel < 1u ? 1u : vel > 127u ? 127u : vel);
    s->chord[0] = s->chord[1] = s->chord[2] = 0;
    for (i = 0, k = 0; k < n; k++)
        if (k != lo && i < 3u && nn[k] != nn[lo] && nn[k] - nn[lo] <= 127) s->chord[i++] = (int8_t)(nn[k] - nn[lo]);
    s->type = SD_ST_NOTE;
    s->prob = (uint8_t)(SD_PROB(s) | SD_HOLD);
    if (s->ratchet > SD_RATCHET_MAX) s->ratchet = 1;
    rec_at = at; rec_tie_at = at;
    rec_n = 1u + (s->chord[0] != 0) + (s->chord[1] != 0) + (s->chord[2] != 0);
    rec_chord_ms = tie ? fm1_ms : ms; rec_shrunk = 0;   /* (a key's: when it went down) */
    if (tie) rec_ties++;
    else { rec_down_ms = ms; rec_ties = 0; rec_trim_mark(at, newn, ms); }   /* (newn, its key at ms: the trim) */
    seq_push();
}
static void rec_close(uint32_t legato)          /* REC, playing: the note the keys wrote, done: its last step's GATE
                                                   as long as the key was held, from its own times; held past it: 100,
                                                   on to the next note; legato (held as the next went down): 100, up
                                                   to it (never the step's old GATE) */
{
    uint32_t last, len, ms, d, done, g;
    int32_t held;
    if (!eng.seq_run || rec_at >= SD_PSTEPS || rec_tie_at == 0xFEu) return;
    last = rec_tie_at < SD_PSTEPS ? rec_tie_at : rec_at;
    len = eng.t[seq_trk].seq_step_q8 / 100u + 1u;
    held = (int32_t)(rec_last_up - rec_down_ms);   /* (the keys' own times: down, the last up) */
    ms = held > 0 ? (uint32_t)held : 1u;
    d = (ms > 60000u ? 60000u : ms) * 11290u;   /* (samples x 256 a ms: 11290) */
    done = rec_ties * len * 100u;
    g = legato ? SD_GATE_MAX : d > done ? (d - done) / len : 1u;
    seqp.step[last].gate = (uint8_t)(g < 1u ? 1u : g > SD_GATE_MAX ? SD_GATE_MAX : g);
    seq_push();
}
static void seq_keys_up(void)                   /* REC, step recording: every key up, the next step */
{
    rec_hn = 0; rec_shrunk = 0;
    if (rec_at == 0xFFu) return;
    rec_close(0);                               /* (playing: its GATE) */
    if (!eng.seq_run) { seq_cur = seq_next_step(rec_at); seq_bank = seq_cur / 16u; }
    rec_at = 0xFFu;
    rec_n = 0;
}
/* REC, playing: a key goes to the step nearest where the player heard it (rec_ahead back from the engine's place):
 * the one playing, or the next when it was past the middle (a little early for the next step lands on it, not a
 * whole step before). The next step's notes wait till it begins, then are written: it sounds now (the key), and the
 * step does not play it a second time this round */
static void rec_pend_take(void)                 /* each pass: the next step begun, its notes written */
{
    uint32_t i, n = rec_pend_n;
    if (!n) return;
    if (!seq_rec || !eng.seq_run || seq_trk != rec_pend_trk) { rec_pend_n = 0; return; }
    if (eng.t[seq_trk].seq_shown == rec_pend_from) return;
    rec_pend_n = 0;
    if (rec_pend_hold && rec_hn > n && rec_hold_room() >= 2u) rec_hold_write(rec_pend_v, 0, rec_pend[0], rec_pend_ms);   /* (keys held from
                                                   before: they go on, a HOLD) */
    else {
        if (rec_pend_leg && rec_at != 0xFFu) { rec_close(1); rec_down_ms = rec_chord_ms = rec_pend_ms; rec_ties = 0; }   /* (legato:
                                                   the note before up to this one) */
        seq_write_v(rec_pend[0], SD_ST_NOTE, rec_pend_v);
        for (i = 1; i < n; i++) seq_chord(rec_pend[i]);
    }
    if (!fm1_in.notes && !midi_hn) seq_keys_up();   /* (let go already: the next key is a note of its own) */
}
static void rec_live(uint32_t note, uint32_t vel, uint32_t others)   /* REC: a key (MIDI's too) into the steps;
                                                   others: keys held with it (a chord) */
{
    const SdSeqT *t = &eng.t[seq_trk];
    uint32_t late = fm1_ms - rec_now;           /* (since the key went down: the main loop's delay, ms) */
    late = (late > 500u ? 500u : late) * 441u / 10u;   /* (frames) */
    if (!others && rec_at != 0xFFu) seq_keys_up();   /* (the keys before, let go in the same pass: their note done
                                                   first, its GATE, or step recording's next step; 2026-11-28) */
    if (!others) { rec_down_ms = rec_chord_ms = rec_now; rec_ties = 0; rec_hn = 0; rec_shrunk = 0; }   /* (how long
                                                   it is held: its GATE) */
    rec_held_add(note);
    rec_pend_take();
    if (others && rec_at != 0xFFu && !rec_pend_n && rec_now - rec_chord_ms < REC_CHORD_MS && (set.rec_poly || seq_dub)) {   /* the chord window (POLY):
                                                   its chord, on its step */
        seq_chord(note);
        rec_trim_mark(rec_at, note, rec_now);
        return;
    }
    if (eng.seq_run && (rec_pend_n || t->seq_pos_q8 >= t->seq_step_q8 / 2u + (rec_ahead() + late) * 256u)) {
        if (rec_pend_n && others) {             /* (the next step's chord) */
            if (rec_pend_n < 4u) { rec_pend[rec_pend_n++] = (uint8_t)note; rec_pend_ms = rec_now; }
        } else {
            rec_pend[0] = (uint8_t)note; rec_pend_n = 1;
            rec_pend_v = (uint8_t)vel;
            rec_pend_from = t->seq_shown;
            rec_pend_trk = (uint8_t)seq_trk;
            rec_pend_hold = (uint8_t)(others && rec_at != 0xFFu && !seq_dub);
            rec_pend_leg = (uint8_t)(others && rec_at != 0xFFu);   /* (legato: the note before held as it came) */
            rec_pend_ms = rec_now;
        }
        return;
    }
    if (rec_joins() && others) { seq_chord(note); rec_trim_mark(rec_at, note, rec_now); }
    else if (others && eng.seq_run && rec_at != 0xFFu && !seq_dub && rec_hold_room() >= 2u) rec_hold_write(vel, 0, note, rec_now);
                                                /* (a later step, keys held: they go on, the new one with them: a
                                                   HOLD; before 2026-11-25 the next note alone, the others cut) */
    else {
        if (others && rec_at != 0xFFu) { rec_close(1); rec_down_ms = rec_chord_ms = rec_now; rec_ties = 0; }   /* (legato:
                                                   the note before up to this one; this one's length from now) */
        seq_write_v(note, SD_ST_NOTE, vel);
    }
}




/* KEEP (REC on ARP): what ARP just played, the last bars at its RATE (sd_arp_keep_len: 1/16 a bar of 16), as a SEQ
 * track's pattern at that DIV, the bar that ended if REC comes on the one. Into SEQ A if it has no notes, else SEQ B
 * if it has none; both with notes, the player picks which it replaces, as SAVE's place (arp_keep_ask, draw_keep),
 * ARP's ring held meanwhile (arp_hfrz: what REC heard is what is kept). The track on, the steps as heard
 * (sd_seq_rec_note), its gates ARP's GATE. UNDO on SEQ takes it back; SAVE there keeps it */
static uint32_t arp_keep_auto(void)             /* where REC's KEEP goes: 0 SEQ A, 1 SEQ B (the first empty), 2 asked */
{
    return !trk_has_notes(0) ? 0u : !trk_has_notes(1) ? 1u : 2u;
}
static void keep_end(void) { keep_ask_at = 0; eng.arp_hfrz = 0; }   /* the question over: ARP's ring goes on */
static void arp_keep(uint32_t t)
{
    static char m[28];
    uint8_t nt[SD_PSTEPS], vl[SD_PSTEPS];
    uint32_t d = set.adiv % SD_SDIVS, n = sd_arp_keep_len(d), i;
    char *p;
    if (!sd_arp_keep(&eng, n, nt, vl)) { msg("ARP: NOTHING TO KEEP YET"); return; }
    seq_track(t);
    seq_last = t;                               /* (SEQ shows it next) */
    seq_keep_undo();
    {
        uint8_t sc = seqp.scale, sw = seqp.swing, rt = (uint8_t)(SD_ROOT_SET | sd_pat_key(&seqp) % 12u);
        sd_pattern_default(&seqp);
        seqp.scale = sc; seqp.swing = sw; seqp.root = rt;   /* (the key as it was) */
    }
    seqp.len = (uint8_t)n; seqp.div = (uint8_t)d; seqp.seg_count = 1;
    for (i = 0; i < n; i++) {
        SdStep *s = &seqp.step[i];
        s->gate = set.agate; s->ratchet = 1; s->prob = 100;
        s->chord[0] = s->chord[1] = s->chord[2] = 0;
        if (nt[i]) { s->type = SD_ST_NOTE; s->note = (uint8_t)sd_seq_rec_note(&eng, &eng.t[t], nt[i]); s->vel = vl[i]; }
        else s->type = SD_ST_REST;
    }
    seq_cur = seq_bank = 0;
    seq_push();
    eng.t[t].mute = 0;
    p = put(m, "KEPT IN SEQ "); *p++ = (char)('A' + t); p = put(p, ": "); p = put_u(p, n); p = put(p, " STEPS"); *p = 0;
    msg_hold(m);
}

static void arp_keep_ask(void)                  /* REC on ARP: KEEP into the empty track, or both with notes the
                                                   question: ALGO or SELECT picks, OCT+ or REC yes, OCT- no (10 s) */
{
    uint8_t nt[SD_PSTEPS], vl[SD_PSTEPS];
    uint32_t t = arp_keep_auto();
    if (!sd_arp_keep(&eng, sd_arp_keep_len(set.adiv % SD_SDIVS), nt, vl)) { msg("ARP: NOTHING TO KEEP YET"); return; }
    if (t < 2u) { arp_keep(t); return; }
    keep_to = 0;
    keep_ask_at = fm1_ms ? fm1_ms : 1u;
    msg_at = 0;                                 /* (an earlier KEPT IN gone: the picture asks) */
    eng.arp_hfrz = 1;                           /* (the bar REC heard, kept as it was while asked) */
}
static void draw_keep(void)                     /* the question, in the picture's place as SAVE's */
{
    cv_frame(2, 0, 236, H_PIC, C_RED);
    cv_text(10, 22, &FONT_S, "KEEP ARP", C_RED);
    cv_text(10, 42, &FONT_S, keep_to ? "TO SEQ B  (REPLACE)" : "TO SEQ A  (REPLACE)", C_ICE);
    cv_text(10, 66, &FONT_S, "ALGO PICKS OCT+ YES OCT- NO", C_ICE_D);
}

static uint32_t seq_page(void) { return page == PAGE_SEQ; }   /* SEQ A, B */
static void seq_clear(void)                     /* CLR: every step a rest (UNDO takes it back) */
{
    uint32_t k;
    seq_keep_undo();
    for (k = 0; k < SD_PSTEPS; k++) {
        seqp.step[k].type = SD_ST_REST;
        seqp.step[k].chord[0] = seqp.step[k].chord[1] = seqp.step[k].chord[2] = 0;
    }
    seq_push();
    seq_clr_at = 0;
}

/* SEQ stopped, REC off: the step picked sounds (so a note edited is heard): a white key, SELECT or
 * ALGORITHM to a step, its NOTE turned. The note heard there (a TIE: the note it holds, sd_note_at), its chord, as the
 * track plays it (sd_seq_xn), at its velocity; while the key is held, else AUD_MS. On the keys' free voices, past
 * HOLD and the ARP (sd_engine_aud): HOLD never keeps it sounding, and a held list never takes it in */
#define AUD_MS 300u
static uint8_t aud_n[4], aud_c, aud_key = 0xFFu;   /* the notes sounding, how many, the key holding them */
static uint32_t aud_off;                        /* when they stop (0: while aud_key is held) */
static void aud_stop(void)
{
    uint32_t i;
    for (i = 0; i < aud_c; i++) sd_engine_aud(&eng, aud_n[i], 0);
    aud_c = 0;
    aud_key = 0xFFu;
    aud_off = 0;
}
static void aud_step(uint32_t s, uint32_t key)  /* key: the key that holds it, or 0xFF (AUD_MS) */
{
    int32_t s0;
    const SdStep *st;
    uint32_t i, v;
    aud_stop();
    if (eng.seq_run || seq_rec || (s0 = sd_note_at(&seqp, s)) < 0) return;
    st = &seqp.step[s0];
    v = st->vel < 1u ? 1u : st->vel > 127u ? 127u : st->vel;
    aud_n[aud_c++] = (uint8_t)sd_seq_xn(&eng, &eng.t[seq_trk], st->note);
    for (i = 0; i < 3u && aud_c < voices_n(); i++)
        if (st->chord[i]) {
            int32_t c = (int32_t)st->note + st->chord[i];
            if (c >= 0 && c <= 127) aud_n[aud_c++] = (uint8_t)sd_seq_xn(&eng, &eng.t[seq_trk], (uint32_t)c);
        }
    for (i = 0; i < aud_c; i++) sd_engine_aud(&eng, aud_n[i], v);
    aud_key = (uint8_t)key;
    aud_off = key == 0xFFu ? (fm1_ms + AUD_MS) | 1u : 0u;
}

/* SETUP's CLEAR ALL (ALGORITHM, then OCT+): a start from scratch. SEQ A and B every step a rest (each its LENGTH,
 * DIV, segments as new; the key and the scale kept), ORBIT off and empty, BLAST off and its steps empty (its sound
 * kept), the transposes back to 0 at the one; the
 * movement: the eight MOD slots empty (the LFOs'
 * routes with them), RADAR off as new, the macros at 0 (the patch as made), COURSE off; the player's tools: ARP off,
 * the looper's LOOP and REVERSE off, disarmed, its SPEED 0, FREEZE off. The sound itself (the banks, the envelopes,
 * the filter, the FX's settings) stays. Saved patterns and patches stay as saved (SAVE writes these) */
static uint32_t clr_all_at;                     /* asked: when (3 s to answer) */
static uint32_t setup_ask;                      /* what SETUP's TOOLS asks: 2 DEMO 1, 3 DEMO 2, 1 CLEAR ALL */
static uint32_t fx_on(uint32_t bit);
static void lay_to(uint32_t l)                  /* ALGORITHM: the page's layer l (a list open, a question asked: gone) */
{
    uint32_t was = pg_lay[page], st0 = r_stages;
    pg_lay[page] = (uint8_t)l;
    if (l == was) return;
    dlist_at = 0;
    lp_clr_at = 0; clr_all_at = 0;
    if (r_stages && !st0) {                     /* REACTOR, a stage's layer: the stage POS is on, the one heard (POS
                                                   itself untouched: a layer passed on ALGORITHM's way changes nothing;
                                                   SELECT then takes POS to the stage it picks) */
        uint32_t ns = SD_R_NST(&pat), at = ((uint32_t)pat.r_pos * ns / 6u + 128u) >> 8;
        rst_cur = (uint8_t)(at < ns ? at : ns - 1u);
        if (!fx_on(SD_FX_REACTOR)) msg("REACTOR OFF: EDIT TURNS IT ON");
    }
}
static void clear_all(void)
{
    uint32_t k;
    for (k = 0; k < 2u; k++) {
        SdPattern *p = k == seq_trk ? &seqp : &seq_other;
        uint8_t sc = p->scale, root = (uint8_t)(SD_ROOT_SET | sd_pat_key(p) % 12u);
        sd_pattern_empty(p);
        p->scale = sc;
        p->root = root;
        sd_engine_pattern_to(&eng, k, p);
        eng.t[k].xpose_next = 0;
    }
    { uint8_t *z = (uint8_t *)&orbp; for (k = 0; k < sizeof orbp; k++) z[k] = 0; }
    orb_cur = 0;
    orb_push();
    seq_cur = seq_bank = 0;
    seq_has_undo = 0;
    seq_layer = SL_STEP;
    seq_clr_at = 0;
    for (k = 0; k < SD_MODS; k++) { pat.mod[k].src = pat.mod[k].dst = 0; pat.mod[k].amt = 0; pat.mod_off[k] = 0; }
    pat.tur_set = 0; pat.tur_ld = 0; pat.tur_dst = 0; pat.tur_amt = 0; pat.tur_off = 0;
    for (k = 0; k < 4u; k++) pat.mac[k] = 0;
    home_filt = 0; eng.filt = 0;
    pat.course = 0;
    push_pat();
    eng.arp_on = 0;
    lp_on = 0; lp_rev = 0; lp_tape = 0; lp_arm = 0; lp_hold = 0; lp_clr_at = 0; lp_speed = 0; lp_filt = 32768u; lp_rsend = 65535u; lp_dsend = 0; lp_pan = 0;
    lp_start = 0; lp_grid = 1;
    sp_frz = 0; sp_pitch = 0;
    for (k = 0; k < SD_BL_STEPS; k++) set.bl.st[k].on = set.bl.ns[k].on = 0;   /* (BLAST, NOISE: their steps empty, off;
                                                   their sounds kept) */
    set.bl_on = 0;
    set.bl.non = 0;
    bl_push();
    bl_dirty = 1;
    clr_all_at = 0;
    msg("ALL CLEAR, THE SOUND KEPT");
}

/* SELECT: which one, where a page has them in a row (steps, segments): SEQ's step (SEGMENTS: the part), ORBIT's
 * step, REACTOR's stage in STAGES, DISTROY's band, MOD's slot, SAVE's place. Elsewhere nothing (the tempo is
 * SETUP's K1). Returns 1 when the patch changed */
static uint32_t select_turn(int32_t e)
{
    if (save_mode) {
        save_to = step_mod(save_to, e, save_places(save_mode));
        save_at = fm1_ms;
        return 0;
    }
    if (keep_ask_at) {                          /* KEEP asked: which track (as ALGO) */
        keep_to = (uint8_t)step_mod(keep_to, e, 2u);
        keep_ask_at = fm1_ms ? fm1_ms : 1u;
        return 0;
    }
    switch (page) {
    case PAGE_SEQ:
        if (shift()) {                          /* GLO + SELECT: the key's ROOT (as GLO + ALGORITHM its scale): IN KEY
                                                   the master's only, set on its page; the notes as written */
            if (!set.xchrom && key_trk() != seq_trk) { msg(key_trk() ? "THE KEY IS SEQ B'S" : "THE KEY IS SEQ A'S"); return 0; }
            seqp.root = (uint8_t)(SD_ROOT_SET | step_mod(sd_pat_key(&seqp) % 12u, e, 12u));
            seq_push();
            return 0;
        }
        if (seq_segmode) {
            uint8_t bd[SD_SEGS + 1u];
            uint32_t sc = sd_seg_bounds(&seqp, bd);
            seq_dseg = step_lim(seq_dseg < sc ? seq_dseg : sc - 1u, e, sc);
            seq_cur = bd[seq_dseg];
            seq_bank = seq_cur / 16u;
        } else {
            seq_cur = step_mod(seq_cur, e, seqp.len);
            seq_bank = seq_cur / 16u;
            aud_step(seq_cur, 0xFFu);           /* (stopped: heard) */
        }
        return 0;
    case PAGE_BLAST:                            /* BLAST: its step (STEP's knobs), heard */
        bl_cur = (uint8_t)step_mod(bl_at(0), e, bl_len(0));
        bl_hear_step(bl_cur, 1);
        return 0;
    case PAGE_NOISE:                            /* NOISE: the same */
        bl_cur = (uint8_t)step_mod(bl_at(1), e, bl_len(1));
        if (set.bl.nfire && set.bl.ns[bl_cur].on) ns_hear(bl_cur, 1);
        return 0;
    case PAGE_ORB:
        orb_cur = step_lim(orb_cur, e, SD_ORB_LEN(&orbp));
        if (!orb_setup) orb_hold_step(orb_cur);   /* (the step picked: heard) */
        return 0;
    case 1:
        if (!r_stages) return 0;
        rst_cur = (uint8_t)step_mod(rst_cur % SD_R_NST(&pat), e, SD_R_NST(&pat));   /* (the stages in use) */
        pat.r_pos = rpos_at(rst_cur);
        dlist_at = 0;
        return 1;
    case 2: dband = step_mod(dband, e, 4u); dlist_at = 0; return 0;   /* (the band's frame moves: no list) */
    case 0:                                     /* NAV: COURSE's layer its point, 1..4; the others the oscillator,
                                                   A1 .. D4, the bank with it (the bank alone till 2026-11-26) */
        if (lay() == LN_COURSE) { ecell = step_mod(ecell, e, 4u); dlist_at = 0; return 0; }
        {
            uint32_t o = step_mod(ebank * 4u + eosc, e, 16u);
            if (o >> 2 != ebank) gen = 0xFFFFFFFFu;
            ebank = o >> 2; eosc = o & 3u;
        }
        dlist_at = 0;
        return 0;
    case PAGE_SETUP:                            /* the freeze log: the newest first, back to the settings at 0 */
        if (!frz_n) { msg("NO FREEZE IN THE LOG"); return 0; }
        setup_log = step_lim(setup_log, e, frz_n + 1u);
        return 0;
    case 4: if (dmod < SD_MODS) { dmod = step_mod(dmod, e, SD_MODS); dslot = dmod; } return 0;
    default: return 0;
    }
}

static void rec_toggle(void)                    /* REC: recording into the track SEQ edits, on or off (UNDO: the pattern
                                                   before the take) */
{
    seq_rec = !seq_rec;
    rec_at = 0xFFu;
    rec_pend_n = 0;
    if (seq_rec) seq_keep_undo();
    if (seq_rec && seq_trk && set.mode == SD_MODE_MONO) msg("B RECORDS, PLAYS IN DUO/POLY");
}
static void seq_roll(void)                      /* RANDOM: a new line in the scale, now; IN KEY on the track that is not
                                                   the master in the master's key, root and scale, as it plays there
                                                   (not its own, never set) */
{
    if (!set.xchrom && key_trk() != seq_trk) {
        const SdPattern *kp = key_pat();
        seqp.root = (uint8_t)(SD_ROOT_SET | sd_pat_key(kp) % 12u);
        seqp.scale = kp->scale;
    }
    sd_pattern_randomize(&seqp, &seq_rng);
    seq_push();
}
static void seq_back(void)                      /* UNDO: the pattern before the last rewrite, or one not saved that was
                                                   replaced (and back), on its own track (SEQ goes there) */
{
    SdPattern t;
    if (seq_undo_trk != seq_trk) { seq_track(seq_undo_trk); msg(seq_trk ? "UNDO: ON SEQ B" : "UNDO: ON SEQ A"); }
    t = seqp;
    seqp = seq_undo;
    seq_undo = t;
    seq_push();
}

static void bl_keys(uint32_t down)              /* BLAST and NOISE, GLO: the white keys the page's 16 steps, each on or
                                                   off, and the one SELECT picks (its values on STEP's knobs) */
{
    uint32_t k, any = 0, ns = page == PAGE_NOISE;
    for (k = 0; k < 27u; k++) {
        int32_t w;
        if (!(down >> k & 1u)) continue;
        w = key_white(k);
        if (w < 0 || (uint32_t)w >= SD_BL_STEPS) continue;
        if ((uint32_t)w >= bl_len(ns)) { msg("PAST LENGTH: SEE TRACK"); continue; }
        any = 1;
        bl_cur = (uint8_t)w;
        if (ns) set.bl.ns[w].on ^= 1u; else set.bl.st[w].on ^= 1u;
        bl_push();
        if (!ns) bl_hear_step((uint32_t)w, 1);
        else if (set.bl.nfire && set.bl.ns[w].on) ns_hear((uint32_t)w, 1);
    }
    if (!any) return;
    bl_dirty = 1;
    if (ns ? set.bl.nfire != SD_NF_STEPS : set.bl_fire != SD_BF_STEPS) msg("STEPS REST: FIRE IS NOT STEPS");
}

static void seq_len(int32_t e)                  /* LENGTH: the segments scale with it */
{
    uint32_t old = seqp.len;
    int32_t l = (int32_t)seqp.len + e;
    seqp.len = (uint8_t)(l < 1 ? 1 : l > (int32_t)SD_PSTEPS ? (int32_t)SD_PSTEPS : l);
    sd_seg_rescale(&seqp, old);
    if (seq_cur >= seqp.len) seq_cur = seqp.len - 1u;
    if (seq_bank * 16u >= seqp.len) seq_bank = (seqp.len - 1u) / 16u;
}

/* The encoders on ORBIT, the song (K1..K4; ALGORITHM the layer, SELECT the step), on the step picked: SONG SEQ A, SEQ B
 * (the pattern there: as it plays, or a saved one), LOOPS; LANE XPOS A, XPOS B, the lanes; MACRO the macros; the song's own: SETUP LENGTH, END, DEST 1, DEST 2; GLIDE */
static uint32_t orb_pat_step(uint32_t v, int32_t e)   /* a step's pattern: 0 (as it plays), then the saved ones */
{
    for (; e > 0; e--) {
        uint32_t n = v + 1u;
        while (n <= UPATTERNS && !(useq.used >> (n - 1u) & 1u)) n++;
        if (n <= UPATTERNS) v = n;
    }
    for (; e < 0 && v; e++) {
        do v--; while (v && !(useq.used >> (v - 1u) & 1u));
    }
    return v;
}
static void orb_knobs(void)
{
    static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
    uint32_t s = orb_cur % SD_ORB_STEPS, k, changed = 0, l = pg_lay[PAGE_ORB];
    int32_t e;
    for (k = 0; k < 4u; k++) {
        if ((e = enc_take(KN[k])) == 0) continue;
        changed = 1;
        if (l == LO_SETUP) {                    /* LENGTH, END, GLIDE (the lanes that glide: JUMP, LANE 1, LANE 2,
                                                   BOTH), MACROS (theirs: a turn right GLIDE, left JUMP) */
            if (k == 0u) orbp.len = (uint8_t)(1u + step_lim(SD_ORB_LEN(&orbp) - 1u, e, SD_ORB_STEPS));
            else if (k == 1u) orbp.end = (uint8_t)step_lim(orbp.end % SD_OES, e, SD_OES);
            else if (k == 2u) orbp.glide = (uint8_t)((orbp.glide & ~3u) | step_lim(orbp.glide & 3u, e, 4u));
            else orbp.glide = (uint8_t)(e > 0 ? orbp.glide | SD_OG_MAC : orbp.glide & ~SD_OG_MAC);
            if (orb_cur >= SD_ORB_LEN(&orbp)) orb_cur = SD_ORB_LEN(&orbp) - 1u;
        } else if (l == LO_MACRO) {             /* the step's macros: -99..99 */
            int32_t v = orbp.mac[k][s] + enc_far(e, 198u);
            orb_hold_step(s);                   /* (the step edited: heard) */
            orbp.mac[k][s] = (int8_t)(v < -99 ? -99 : v > 99 ? 99 : v);
        } else if (l == LO_PITCH && k < 2u) {   /* XPOS A, B: -24..24 */
            int8_t *x = k ? &orbp.xb[s] : &orbp.xa[s];
            int32_t v = *x + e;
            orb_hold_step(s);
            *x = (int8_t)(v < -24 ? -24 : v > 24 ? 24 : v);
        } else if (l == LO_PITCH) {             /* LOOP, FREEZE: the loop's and the frozen tail's pitch, -12..12 */
            orb_hold_step(s);
            sd_orb_tail_set(&orbp, k - 2u, s, sd_orb_tail(&orbp, k - 2u, s) + e);
        } else if (l == LO_LANE && !(k & 1u)) { /* DEST 1, DEST 2: where each lane goes (its list) */
            {                                   /* (past the slots' AMOUNTs: the matrix runs before ORBIT's lanes) */
                uint32_t d = dst_step(orbp.dst[k >> 1], e, 0), n = 0;
                while (SD_MD_IS_AMT(d) && n++ < SD_MODS) d = dst_step(d, e < 0 ? -1 : 1, 0);
                orbp.dst[k >> 1] = (uint8_t)d;
            }
            dlist_open(k ? DL_ORB2 : DL_ORB1);
        } else if (l == LO_LANE) {              /* LANE 1, LANE 2: -100..100 % at the step (its DEST first) */
            if (!orbp.dst[k >> 1]) { msg(k >> 1 ? "K3 FIRST: WHERE IT GOES" : "K1 FIRST: WHERE IT GOES"); changed = 0; continue; }
            {
                int32_t v = orbp.lane[k >> 1][s] + enc_far(e, 200u);
                dlist_at = 0;
                orb_hold_step(s);
                orbp.lane[k >> 1][s] = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
            }
        } else if (k < 2u) {                    /* SEQ A, SEQ B: the pattern there (at the master's one) */
            orb_hold_step(s);
            if (!useq.used) msg("SAVE A PATTERN ON SEQ FIRST");
            orbp.pat[k][s] = (uint8_t)orb_pat_step(orbp.pat[k][s], e);
        } else if (k == 2u) {                   /* (none) */
            changed = 0;
            continue;
        } else {                                /* LOOPS: 1..8 of the master */
            orb_hold_step(s);
            orbp.loops[s] = (uint8_t)(1u + step_lim(SD_ORB_LOOPS(&orbp, s) - 1u, e, SD_ORB_LOOPS_MAX));
        }
    }
    if (changed) orb_push();
}

/* The encoders on BLAST (K1..K4; ALGORITHM the layer): BODY TUNE DECAY PUNCH BOOM, TONE SWEEP CLICK DRIVE SUB (a
 * semitone, an envelope's time, a percent a detent, each in its range: SD_BL_MIN .. SD_BL_MAX), HIT RING SCATTER DUCK
 * LEVEL and SEND DIST D-SEND R-SEND (0..100), SEND's PAN (a balance: MID a stop on the way across), TRACK its LENGTH
 * and DIV (as SEQ's), FIRE and FOLLOW, STEP the step SELECT picks. A turn while it is on and does not play: a hit heard */
static uint8_t pct_by(uint32_t v, int32_t e, int32_t lo)   /* a percent, lo..100, by e detents */
{
    int32_t a = (int32_t)v + enc_far(e, 100u);
    return (uint8_t)(a < lo ? lo : a > 100 ? 100 : a);
}
static int8_t pan_by(int32_t was, int32_t e)    /* a PAN, -99..99 */
{
    int32_t v = was + enc_far(e, 99u);
    if (was && (v < 0) != (was < 0)) v = 0;
    return (int8_t)(v < -99 ? -99 : v > 99 ? 99 : v);
}
static void track_by(uint32_t r, uint32_t k, int32_t e)   /* TRACK's LENGTH and DIV, row r's */
{
    SetBl *d = &set.bl;
    uint32_t v = k ? sdiv_step((r ? d->ndiv : d->div) % SD_SDIVS, e) : step_lim(bl_len(r) - 1u, e, SD_BL_STEPS);
    if (k) { if (r) d->ndiv = v & 15u; else d->div = v & 15u; }
    else if (r) d->nln = v & 15u; else d->len = v & 15u;
}
static void bl_knobs(void)
{
    static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
    uint32_t k, l = pg_lay[PAGE_BLAST];
    SetBl *d = &set.bl;
    int32_t e;
    for (k = 0; k < 4u; k++) {
        if ((e = enc_take(KN[k])) == 0) continue;
        if (l == LB_STEP) {                     /* the step SELECT picks: VEL 1..100 %, PITCH -12..12, PROB 0..100 %,
                                                   ROLL 1..4 */
            BlStep *p = &d->st[bl_at(0)];
            int32_t a = p->pit + e;
            switch (k) {
            case 0: p->vel = pct_by(p->vel, e, 1); break;
            case 1: p->pit = (uint8_t)(a < 0 ? 0 : a > 24 ? 24 : a); break;
            case 2: p->prob = pct_by(p->prob, e, 0); break;
            default: p->roll = (uint8_t)step_lim(p->roll, e, 4u); break;
            }
            if (k != 2u) bl_hear_step(bl_at(0), 0);
        } else if (l == LB_TRACK && k < 2u) {   /* LENGTH, DIV */
            track_by(0, k, e);
        } else if (l == LB_TRACK && k == 2u) {  /* FIRE: STEPS 1/4 1/8 RADAR SEQ A SEQ B */
            set.bl_fire = (uint8_t)step_lim(set.bl_fire % SD_BFS, e, SD_BFS);
            if (set.bl_fire == SD_BF_RADAR && !SD_TUR_ON(&pat)) msg("RADAR OFF: EDIT ON RADAR");
        } else if (l == LB_IMPACT && k == 2u) { /* DUCK: the synth under each hit, 0..100 % */
            d->duck = pct_by(d->duck, e, 0);
        } else {
            if (l == LB_TRACK) d->follow = (uint8_t)step_lim(d->follow % SD_BWS, e, SD_BWS) & 15u;   /* OFF ROOT A
                                                   ROOT B NOTE A NOTE B */
            else if (l == LB_IMPACT) {          /* RING SCATTER, LEVEL */
                if (k == 3u) d->level = pct_by(d->level, e, 0);
                else d->x[SD_BI_RING + k] = pct_by(d->x[SD_BI_RING + k], e, 0);
            } else if (l == LB_SEND && k < 3u) d->x[SD_BI_DIST + k] = pct_by(d->x[SD_BI_DIST + k], e, 0);
            else if (l == LB_SEND) d->pan = pan_by(d->pan, e);
            else {                              /* BODY, TONE: its eight */
                uint32_t i = k + (l == LB_TONE ? 4u : 0u), kind = SD_DR_KIND[SD_DR_KICK][i];
                int32_t lo = SD_BL_MIN[i], hi = SD_BL_MAX[i];
                int32_t v = d->v[i] + (kind == SD_DK_MAC || kind == SD_DK_PCT ? enc_far(e, (uint32_t)(hi - lo)) : e);
                d->v[i] = (int8_t)(v < lo ? lo : v > hi ? hi : v);
            }
            bl_push();
            bl_hear(SD_BL_VN, 0, 0);
        }
        bl_push();
        bl_dirty = 1;
    }
}
/* The encoders on NOISE: NOISE its DECAY (a time a detent), COLOR, LEVEL and FIRE, SEND its own DIST D-SEND R-SEND PAN,
 * TRACK its LENGTH and DIV, STEP the step SELECT picks: VEL, its DECAY and COLOR on the knobs', ROLL. A turn while it is on and nothing plays:
 * heard (STEP's as the step) */
static void ns_knobs(void)
{
    static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
    uint32_t k, l = pg_lay[PAGE_NOISE], i = bl_at(1);
    SetBl *d = &set.bl;
    NsStep *p = &d->ns[i];
    int32_t e, a;
    for (k = 0; k < 4u; k++) {
        if ((e = enc_take(KN[k])) == 0) continue;
        if (l == LZ_STEP) {
            switch (k) {
            case 0: p->vel = pct_by(p->vel, e, 1); break;
            case 1: a = p->len + e; p->len = (uint8_t)(a < 1 ? 1 : a > 63 ? 63 : a); break;
            case 2: a = p->col + enc_far(e, 100u); p->col = (int8_t)(a < -100 ? -100 : a > 100 ? 100 : a); break;
            default: p->roll = (uint8_t)step_lim(p->roll, e, 4u); break;
            }
        } else if (l == LZ_TRACK) {
            if (k > 1u) continue;
            track_by(1, k, e);
        } else if (l == LZ_SEND) {
            if (k < 3u) d->nx[k] = pct_by(d->nx[k], e, 0);
            else d->npan = pan_by(d->npan, e);
        } else if (k == 0u) {
            a = d->nlen + e;
            d->nlen = (uint8_t)(a < SD_NL_MIN ? SD_NL_MIN : a > SD_NL_MAX ? SD_NL_MAX : a);
        } else if (k == 3u) {                   /* FIRE: LINK STEPS 1/8 1/16 RADAR SEQ A SEQ B */
            d->nfire = (uint8_t)step_lim(d->nfire, e, SD_NFS);
            if (d->nfire == SD_NF_RADAR && !SD_TUR_ON(&pat)) msg("RADAR OFF: EDIT ON RADAR");
        } else d->x[k == 1u ? SD_BI_COLOR : SD_BI_NOISE] = pct_by(d->x[k == 1u ? SD_BI_COLOR : SD_BI_NOISE], e, 0);
        bl_push();
        if (l < LZ_TRACK) ns_hear(0xFFu, 0);
        else if (l == LZ_STEP && d->nfire && p->on) ns_hear(i, 0);
        bl_dirty = 1;
    }
}

/* The encoders on SEQ (every one but PRESETS): ALGORITHM the layer (GLO: the SCALE), the knobs the layer's (seq_layer;
 * GLO leaves them so); SELECT the step (select_turn) */
static void seq_knobs(void)
{
    int32_t e;
    SdStep *st = &seqp.step[seq_cur];
    uint32_t changed = 0;
    if (shift()) {
        if ((e = enc_take(ENC_ALGORITHM)) != 0) {   /* the scale: IN KEY the master's only, set on its page */
            if (!set.xchrom && key_trk() != seq_trk) msg(key_trk() ? "THE KEY IS SEQ B'S" : "THE KEY IS SEQ A'S");
            else seqp.scale = (uint8_t)step_mod(seqp.scale % SD_SCALES, e, SD_SCALES), changed = 1;
        }
    } else if ((e = enc_take(ENC_ALGORITHM)) != 0) {   /* the layer: what the knobs do */
        seq_layer = step_mod(seq_layer, e, SL_N);
        seq_clr_at = 0;
        if (seq_layer == SL_PARTS) seq_dseg = sd_seg_of(&seqp, seq_cur);   /* (the part of the step picked) */
    }
    if (seq_layer == SL_TRACK) {
        if ((e = enc_take(ENC_KNOB1)) != 0) seq_len(e), changed = 1;
        if ((e = enc_take(ENC_KNOB2)) != 0) { seqp.div = (uint8_t)sdiv_step(seqp.div % SD_SDIVS, e); changed = 1; }
        if ((e = enc_take(ENC_KNOB3)) != 0) {
            int32_t w = (int32_t)seqp.swing + e;
            seqp.swing = (uint8_t)(w < 50 ? 50 : w > 75 ? 75 : w);
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB4)) != 0) {   /* XPOSE: the track's transpose, taken at its next one (as GLO + a key) */
            int32_t x = eng.t[seq_trk].xpose_next + e;
            eng.t[seq_trk].xpose_next = (int8_t)(x < -24 ? -24 : x > 24 ? 24 : x);
        }
    } else if (seq_layer == SL_TOOLS) {
        if ((e = enc_take(ENC_KNOB1)) != 0) {   /* RANDOM: a new line each detent; a turn's first keeps the line before
                                                   it for UNDO */
            if (!seq_roll_at || fm1_ms - seq_roll_at > 1000u) seq_keep_undo();
            seq_roll_at = fm1_ms ? fm1_ms : 1u;
            seq_roll();
        }
        if ((e = enc_take(ENC_KNOB2)) != 0) {   /* UNDO: one a turn (its other detents within 0.6 s nothing) */
            if (!seq_has_undo) msg("NOTHING TO UNDO");
            else if (!seq_back_at || fm1_ms - seq_back_at > 600u) seq_back();
            seq_back_at = fm1_ms ? fm1_ms : 1u;
        }
        if ((e = enc_take(ENC_KNOB3)) != 0) seq_clr_at = fm1_ms ? fm1_ms : 1u;   /* CLEAR: asked, OCT+ yes */
        if ((e = enc_take(ENC_KNOB4)) != 0) {   /* REC: MONO (one note a step, legato), POLY (chords, HOLD), DUB (it
                                                   adds; DUB's on/off till 2026-11-26): MONO and POLY kept */
            uint32_t v = seq_dub ? 2u : set.rec_poly ? 1u : 0u, w = step_lim(v, e, 3u);
            if (w != v) {
                seq_dub = (uint8_t)(w == 2u);
                if (w < 2u && set.rec_poly != (w == 1u)) { set.rec_poly = (uint8_t)(w == 1u); set_dirty = 1; }
            }
        }
    } else if (seq_segmode) {
        uint8_t bd[SD_SEGS + 1u];
        uint32_t sc = sd_seg_bounds(&seqp, bd), g = seq_dseg < sc ? seq_dseg : sc - 1u;
        if ((e = enc_take(ENC_KNOB1)) != 0) {   /* PARTS: how many, even (UNDO takes it back) */
            int32_t c = (int32_t)sc + e, mx = seqp.len < SD_SEGS ? (int32_t)seqp.len : (int32_t)SD_SEGS;
            c = c < 1 ? 1 : c > mx ? mx : c;
            if ((uint32_t)c != sc) {
                seq_keep_undo();
                seqp.seg_count = (uint8_t)c;
                sd_seg_even(&seqp);
                if (seq_dseg >= (uint32_t)c) seq_dseg = (uint32_t)c - 1u;
                changed = 1;
            }
        }
        if ((e = enc_take(ENC_KNOB2)) != 0) {
            int32_t r = (int32_t)(seqp.seg_rep[g] < 1u ? 1u : seqp.seg_rep[g]) + e;
            seqp.seg_rep[g] = (uint8_t)(r < 1 ? 1 : r > 4 ? 4 : r);
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB3)) != 0) {   /* ORDER: FWD REV P-P RND, then SKIP (the part left out) */
            uint32_t o = (seqp.seg_skip >> g & 1u) ? SD_SORDERS : seqp.seg_order[g] % SD_SORDERS;
            o = step_lim(o, e, SD_SORDERS + 1u);
            if (o == SD_SORDERS) seqp.seg_skip = (uint8_t)(seqp.seg_skip | 1u << g);
            else { seqp.seg_skip = (uint8_t)(seqp.seg_skip & ~(1u << g)); seqp.seg_order[g] = (uint8_t)o; }
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB4)) != 0) {
            int32_t l = (int32_t)(bd[g + 1u] - bd[g]) + e;
            sd_seg_set_len(&seqp, g, (uint32_t)(l < 1 ? 1 : l));
            changed = 1;
        }
    } else if (seq_more) {                      /* RATCHET 1..3 (a SLIDE: its TIME, 1..SD_SLIDES), PROB in 5 % steps */
        if ((e = enc_take(ENC_KNOB1)) != 0) {
            if (st->type == SD_ST_SLIDE) {      /* (a SLIDE: its TIME, kept as SD_SLIDE_R) */
                int32_t r = (int32_t)SD_SLIDE_T(st->ratchet) + e;
                st->ratchet = (uint8_t)SD_SLIDE_R((uint32_t)(r < 1 ? 1 : r > (int32_t)SD_SLIDES ? (int32_t)SD_SLIDES : r));
            } else {
                int32_t r = (int32_t)(st->ratchet < 1u ? 1u : st->ratchet) + e;
                st->ratchet = (uint8_t)(r < 1 ? 1 : r > (int32_t)SD_RATCHET_MAX ? (int32_t)SD_RATCHET_MAX : r);
            }
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB2)) != 0) {
            int32_t q = ((int32_t)SD_PROB(st) + 2) / 5 * 5 + e * 5;
            st->prob = (uint8_t)((st->prob & SD_HOLD) | (uint32_t)(q < 0 ? 0 : q > 100 ? 100 : q));
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB3)) != 0) {   /* MOVE: the note heard at the step, a step a detent (sd_note_move) */
            int32_t s0 = sd_note_at(&seqp, seq_cur);
            if (s0 < 0) msg("NO NOTE ON THIS STEP");
            else {
                for (; e; e += e > 0 ? -1 : 1) {
                    int32_t s1 = sd_note_move(&seqp, (uint32_t)s0, e);
                    if (s1 < 0) { msg(e > 0 ? "NO ROOM LATER" : "NO ROOM EARLIER"); break; }
                    s0 = s1;
                    changed = 1;
                }
                seq_cur = (uint32_t)s0;         /* (the step picked goes with it) */
                seq_bank = seq_cur / 16u;
            }
        }
        if ((e = enc_take(ENC_KNOB4)) != 0) {   /* LENGTH: how many steps it holds (its TIEs) */
            int32_t s0 = sd_note_at(&seqp, seq_cur);
            if (s0 < 0) msg("NO NOTE ON THIS STEP");
            else
                for (; e; e += e > 0 ? -1 : 1) {
                    if (!sd_note_resize(&seqp, (uint32_t)s0, e)) {
                        if (e > 0) msg("NO ROOM: A NOTE OR THE END");
                        break;
                    }
                    changed = 1;
                }
            if (s0 >= 0 && seq_cur >= (uint32_t)s0 + sd_note_len(&seqp, (uint32_t)s0)) {
                seq_cur = (uint32_t)s0 + sd_note_len(&seqp, (uint32_t)s0) - 1u;   /* (shorter than the step picked) */
                seq_bank = seq_cur / 16u;
            }
        }
    } else {
        if ((e = enc_take(ENC_KNOB1)) != 0) {
            int32_t n = (int32_t)st->note + e;
            st->note = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
            changed = 1;
            aud_step(seq_cur, 0xFFu);           /* (stopped: the new note heard) */
        }
        if ((e = enc_take(ENC_KNOB2)) != 0) {
            int32_t v = (int32_t)st->vel + enc_far(e, 127u);
            st->vel = (uint8_t)(v < 1 ? 1 : v > 127 ? 127 : v);
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB3)) != 0) {
            int32_t g = (int32_t)st->gate + enc_far(e, 100u);
            st->gate = (uint8_t)(g < 1 ? 1 : g > (int32_t)SD_GATE_MAX ? (int32_t)SD_GATE_MAX : g);
            changed = 1;
        }
        if ((e = enc_take(ENC_KNOB4)) != 0) {
            uint32_t v = step_mod(type_shown(st), e, SD_STYPES + 1u), ty = v ? v - 1u : 0u;   /* (NOTE HOLD SLIDE
                                                   TIE REST SKIP: HOLD a NOTE with its bit) */
            st->prob = (uint8_t)(SD_PROB(st) | (v == 1u ? SD_HOLD : 0u));
            if (ty != SD_ST_SLIDE && st->ratchet > SD_RATCHET_MAX) st->ratchet = 1;   /* (RATCHET and a SLIDE's TIME
                                                   share a byte: a TIME, from 17, is no RATCHET; a RATCHET 1..3 a SLIDE
                                                   reads as its first TIME, and keeps) */
            st->type = (uint8_t)ty;
            changed = 1;
        }
    }
    if (changed) seq_push();
}

/* ---- SAVE: what the page shows to a place of your own (the patch; on SEQ the pattern, on ORBIT the song); it plays
 * on, into the flash once PLAY stops and the sound is quiet */
static void draw_save(void)                     /* in the picture's place (the frame began the canvas) */
{
    static const char *const TITLE[5] = {"", "SAVE PATCH", "SAVE PATTERN", "SAVE SONG", "SAVE BEAT"};
    char s[32], *p;
    uint32_t kind = save_mode ? save_mode : save_kind, used = kind == 3u ? usong.used :
             kind == 2u ? useq.used : upat.used;
    cv_frame(2, 0, 236, H_PIC, C_RED);
    if (!save_mode) {
        *put_place(put(s, "SAVED TO "), kind, save_to) = 0;
        cv_text(10, 44, &FONT_S, s, C_RED);
        if (save_pending) cv_text(10, 66, &FONT_S, demo_st ? "IN THE FLASH AFTER THE DEMO" : "INTO THE FLASH ...", C_ICE_D);
        return;
    }
    cv_text(10, 22, &FONT_S, TITLE[kind < 5u ? kind : 0u], C_RED);
    p = put(put_place(put(s, "TO "), kind, save_to), "  ");
    if (kind != 1u) p = put(p, used >> save_to & 1u ? "(REPLACE)" : "EMPTY");
    else p = put(p, used >> save_to & 1u ? patch_name(SD_PATCHES + save_to) : "EMPTY");
    *p = 0;
    cv_text(10, 42, &FONT_S, s, C_ICE);
    cv_text(10, 66, &FONT_S, "ALGO PICKS OCT+ YES OCT- NO", C_ICE_D);
}
static void save_begin(void)
{
    uint32_t k;
    save_mode = page == PAGE_ORB ? 3u : page == PAGE_SEQ ? 2u : 1u;
    save_at = fm1_ms;
    if (save_mode == 3u) { save_to = set.song; return; }
    if (save_mode == 2u) { save_to = set.pattern; return; }
    if (set.patch >= SD_PATCHES && !pat_init) { save_to = set.patch - SD_PATCHES; return; }   /* (INIT: an empty
                                                   place, as a factory patch) */
    for (k = 0; k < UPATCHES && (upat.used >> k & 1u); k++) {}
    save_to = k < UPATCHES ? k : 0u;            /* the first empty place */
}
static void save_commit(void)
{
    uint32_t k;
    if (save_mode == 3u) {
        usong.o[save_to] = orbp;
        usong.used |= 1u << save_to;
        set.song = (uint8_t)save_to;
    } else if (save_mode == 2u) {
        eng.pats_seq++;                         /* (the songs' steps read these: not while one is written) */
        SD_BARRIER();
        useq.p[save_to] = seqp;
        useq.used |= 1u << save_to;
        eng.pats_used = useq.used;
        SD_BARRIER();
        eng.pats_seq++;
        set.pattern = (uint8_t)save_to;
    } else {
        const char *n = pat_init ? "INIT" : patch_name(set.patch);
        upat.p[save_to] = pat;
        for (k = 0; k < 8u; k++) upat.name[save_to][k] = *n ? *n++ : 0;
        upat.used |= 1u << save_to;
        set.patch = (uint8_t)(SD_PATCHES + save_to);
        pat_init = 0;
        pat_took();                             /* (COMPARE's from now: this one) */
    }
    save_pending |= save_mode == 4u ? 8u : save_mode == 3u ? 4u : save_mode;   /* (into the flash at once, the main loop's
                                                   next pass, the settings with it: a save that waited for STOP was lost
                                                   to a restart while it played. An erase holds the sound a moment; the
                                                   sequencer plays on) */
    if (save_pending & store_off) {             /* (a safe start left those out: the flash keeps them as they are) */
        save_pending &= ~store_off;
        msg("SAFE START: NOT SAVED");
    }
    save_kind = save_mode;
    save_at = saved_at = fm1_ms ? fm1_ms : 1u;
    save_mode = 0;
}

/* nothing heard: the voices silent and every tail at rest (REACTOR, DISTROY, SPACE: its delay, plate or room and the
 * looper), so a flash erase's stall (~50 ms, the audio held) is not heard (silent voices are not enough: under the
 * tails still ringing after STOP it was a click) */
static int out_quiet(void)
{
    return SD_FAR(sd_engine_silent)(&eng) && (!eng.r.on || eng.r.rest) && (!eng.d.on || eng.d.rest) &&
           (!eng.sp.on || eng.sp.rest) && !(eng.bl.live | eng.bl.nlive);
}

/* ---- C1: the MOD page (the matrix's eight slots, the two LFOs) and HOME (the four macros) */
static char *put_rate(char *p, uint32_t k)      /* an LFO's rate: a division synced, else Hz */
{
    uint32_t hz;
    if (pat.lfo_mode[k] & SD_LM_SYNC) return put(p, LDIV_NAME[(pat.lfo_rate[k] * SD_LFO_DIVS) >> 16]);
    hz = SD_LFO_HZ100[pat.lfo_rate[k] >> 9];    /* Hz x 100 */
    p = put_u(p, hz / 100u);
    if (hz < 1000u) { *p++ = '.'; *p++ = (char)('0' + hz / 10u % 10u); if (hz < 100u) *p++ = (char)('0' + hz % 10u); }
    return put(p, "Hz");
}
static int32_t amt99(int32_t a) { return a >= 0 ? (a * 99 + 16383) / 32767 : -((-a * 99 + 16383) / 32767); }

static void draw_lfo_wave(uint32_t k, int32_t x0, int32_t y0, int32_t w, int32_t h)   /* a cycle, the dot now */
{
    int32_t x, py = 0, mid = y0 + h / 2;
    cv_line(x0, mid, x0 + w - 1, mid, C_GRID);
    for (x = 0; x < w; x++) {
        uint32_t ph = (uint32_t)x * (0xFFFFFFFFu / (uint32_t)w);
        int32_t v = pat.lfo_shape[k] == SD_LS_SH ? ((int32_t)(((ph >> 28) + 1u) * 2654435761u >> 16) - 32768)   /* steps
                                                   (16 across: stairs, 2026-11-22) */
                  : sd_lfo_wave(pat.lfo_shape[k], ph, 0);
        int32_t y = mid - v * (h / 2 - 1) / 32768;
        if (x) cv_line(x0 + x - 1, py, x0 + x, y, C_ICE_D);
        py = y;
    }
    {
        int32_t v = eng.lfo_out[k], y = mid - v * (h / 2 - 1) / 32768, xx = x0 + (int32_t)((eng.lfo_ph[k] >> 16) * (uint32_t)w >> 16);
        cv_rect(xx - 2, y - 2, 5, 5, C_RED);
    }
}









/* ---- ENV, FILTER, ARP: each on its own button */
static char *put_ms(char *p, uint32_t i)        /* an envelope time, 0..127: "12ms", "1.2s" */
{
    uint32_t ms = SD_ENV_MS[i & 127u];
    if (ms < 1000u) { p = put_u(p, ms); return put(p, "ms"); }
    p = put_u(p, ms / 1000u);
    if (ms < 10000u) { *p++ = '.'; *p++ = (char)('0' + ms / 100u % 10u); }
    return put(p, "s");
}







/* ==== The screen, the same on every page (K1-4 a row on top, as the knobs lie):
 *     0  the logo, the patch's number           22  the patch, the edited bank's roles, the mode
 *    44  the button's pages, this one a red tab; right: what EDIT switches here, ON / OFF
 *    64  K1 K2 K3 K4, left to right as the knobs: name, value, bar (the names red: GLO held, the second layer)
 *   116  the picture of what they set
 *   186  what ALGORITHM (and GLO + ALGORITHM) do here, or a message
 *   204  the steps of the track playing         222  the transport, the load
 * Each region is drawn into the canvas 25 times a second and sent only when its pixels changed. */


/* ---- what EDIT switches: the page's engine, the same everywhere (a toggle) */
static uint32_t fx_on(uint32_t bit)             /* an engine on: its switch, nothing else (sw_fix) */
{
    return !(pat.fx_off & bit);
}
static uint32_t page_fx(void)
{
    return page == 1u ? SD_FX_REACTOR : page == 2u ? SD_FX_DISTROY : page == 3u ? SD_FX_SPACE : page == PAGE_TIME ? SD_FX_TIME :
           page == PAGE_FILT ? SD_FX_FILTER : page == PAGE_SUB ? SD_FX_SUB : 0u;
}
static uint32_t dest_set(const SdPatch *p)     /* DISTROY's bands are set: the splits rising, in range */
{
    return p->d_split[0] > SD_R_LO * 256 && p->d_split[0] < p->d_split[1] && p->d_split[1] < p->d_split[2];
}
static void dest_first(void)                    /* DISTROY never set (the splits at 0): four bands
                                                   at 200 Hz, 1.2 kHz, 5 kHz, each SOFT with a little drive, 1 x */
{
    uint32_t k;
    if (dest_set(&pat)) return;
    pat.d_split[0] = SD_DHZ_200; pat.d_split[1] = SD_DHZ_1200; pat.d_split[2] = SD_DHZ_5000;
    pat.d_xover = SD_DX_LR4;
    for (k = 0; k < 4u; k++) {
        pat.d_type[k] = SD_DS_SOFT;
        pat.d_gain[k] = 9000;                   /* +5 dB */
        pat.d_alt[k] = 16000;
        pat.d_level[k] = 26000;
        pat.d_body[k] = 32768;
    }
}
static uint32_t react_set(const SdPatch *p)     /* the Reactor's stages are set: one with a level */
{
    uint32_t i, k, any = 0;
    for (i = 0; i < 6u; i++) for (k = 0; k < 4u; k++) any |= p->stage[i].level[k];
    return any != 0;
}
static void react_first(void)                   /* the Reactor never set (no stage with a level):
                                                   six vowels on POS (A E EE AW OO ER), BP12, a little resonance, slew
                                                   and drive, the filters spread, as the boot patch's, so it sounds */
{
    static const SdReactorStage V[6] = {SD_RST_VOWEL(SD_RV_A), SD_RST_VOWEL(SD_RV_E), SD_RST_VOWEL(SD_RV_EE),
                                        SD_RST_VOWEL(SD_RV_AW), SD_RST_VOWEL(SD_RV_OO), SD_RST_VOWEL(SD_RV_ER)};
    uint32_t i;
    if (react_set(&pat)) return;
    for (i = 0; i < 6u; i++) pat.stage[i] = V[i];
    pat.r_model = SD_RM_BP12;
    if (!pat.r_res) pat.r_res = 36000;
    if (!pat.r_slew) pat.r_slew = 24000;
    if (!pat.r_drive) pat.r_drive = 9000;
    if (!pat.r_pan[0] && !pat.r_pan[1] && !pat.r_pan[2] && !pat.r_pan[3]) {
        pat.r_pan[0] = -24000; pat.r_pan[1] = 24000; pat.r_pan[2] = -8000; pat.r_pan[3] = 8000;
    }
    if (!pat.r_max) pat.r_max = 5;
}
static void filt_first(void)                    /* the filter never set: open, ENV3 as ENV1, so it sounds */
{
    if (pat.f_cut || pat.f_res || pat.e3_s || pat.e3_d) return;
    pat.f_cut = 52000;
    pat.e3_a = pat.e1_a; pat.e3_d = pat.e1_d; pat.e3_s = pat.e1_s; pat.e3_r = pat.e1_r;
}
static void lfo_first(uint32_t k);
enum { SW_NONE, SW_OFF, SW_ON, SW_LOCK, SW_WAIT, SW_LOOP, SW_KEPT };   /* (WAIT: on, in at A's one; LOOP: COURSE's,
                                                   on; KEPT: the LOOPER off, its loop kept: the lamp dark) */
static uint32_t sw_of(const char **what)        /* this page's switch, and its name on the screen */
{
    uint32_t b = page_fx();
    *what = "EDIT";
    if (b) return fx_on(b) ? SW_ON : SW_OFF;
    if (page == 0u) { *what = "EDIT COURSE"; return SD_COURSE_MODE(&pat) == SD_COURSE_LOOP ? SW_LOOP : SD_COURSE_MODE(&pat) ? SW_ON : SW_OFF; }
    if (page == PAGE_ARP) return eng.arp_on ? SW_ON : SW_OFF;
    if (page == PAGE_LOOP) return lp_arm ? SW_ON : lp_hold ? SW_KEPT : SW_OFF;   /* (armed: EDIT; KEPT: EDIT plays it
                                                   again; the hint line said so till 2026-11-22) */
    if (page == PAGE_ORB) return !orbp.on ? SW_OFF : eng.seq_run && !eng.orb_live ? SW_WAIT : SW_ON;
    if (page == PAGE_BLAST) return set.bl_on ? SW_ON : SW_OFF;
    if (page == PAGE_NOISE) return set.bl.non ? SW_ON : SW_OFF;
    if (page == PAGE_SEQ)
        return seq_trk && set.mode == SD_MODE_MONO ? SW_LOCK : eng.t[seq_trk].mute ? SW_OFF :
               eng.seq_run && !eng.t[seq_trk].in ? SW_WAIT : SW_ON;
    if (page == 4u && dmod == DMOD_TUR) return SD_TUR_ON(&pat) ? SW_ON : SW_OFF;
    return SW_NONE;
}
static void orb_switch(void)                    /* ORBIT on or off */
{
    orbp.on = (uint8_t)!orbp.on;
    orb_push();
    if (orbp.on && eng.a_wait) msg(set.master ? "ORBIT IN AT B'S ONE" : "ORBIT IN AT A'S ONE");
}
static uint32_t edit_toggle(void)               /* EDIT: what this page shows, on or off; 1: the patch changed */
{
    uint32_t b = page_fx();
    if (b) {                                    /* (on as its knobs left it, at its level, 0 too: silent, on) */
        if (fx_on(b)) pat.fx_off = (uint8_t)(pat.fx_off | b);
        else { first_do(1); pat.fx_off = (uint8_t)(pat.fx_off & ~b); }
        return 1;
    }
    if (page == 0u) {                           /* COURSE: OFF, ON (from each note), LOOP (round on its own), OFF */
        uint32_t m = (SD_COURSE_MODE(&pat) + 1u) % 3u;   /* (ROUND kept) */
        if (m) first_do(1);
        pat.course = (uint8_t)((pat.course & ~3u) | m);
        msg(m == SD_COURSE_LOOP ? "COURSE: ROUND AND ROUND" : m ? "COURSE: FROM EACH NOTE" : "COURSE OFF");
        return 1;
    }
    if (page == 4u && dmod == DMOD_TUR) {       /* RADAR: on the first time, sent nowhere yet, a free MOD slot to XM,
                                                   30 %; CHANGE 25 */
        uint32_t i, to = pat.tur_dst != 0u;
        pat.tur_set ^= 0x80u;
        for (i = 0; i < SD_MODS; i++) if (pat.mod[i].src == SD_MS_TUR && pat.mod[i].dst) to = 1;
        if (SD_TUR_ON(&pat) && !to) {
            if (!(pat.tur_set & 127u)) pat.tur_set |= 25u;
            for (i = 0; i < SD_MODS && pat.mod[i].src; i++) ;
            if (i < SD_MODS) {
                static char s[32];             /* (msg keeps the pointer) */
                pat.mod[i] = (SdModSlot){SD_MS_TUR, SD_MD_XM, (int16_t)(30 * 32767 / 99)};
                pat.mod_off[i] = 0;
                *put_u(put(s, "RADAR TO XM: MOD SLOT "), i + 1u) = 0;
                if (!UI_V2) msg(s);             /* (the UI round: no text saying where RADAR goes,
                                                   the room to the radar) */
            } else msg("MOD FULL: RADAR GOES NOWHERE");
        }
        return 1;
    }
    if (page == PAGE_ARP) {
        if (!eng.arp_on && !arp_room()) msg(set.mode == SD_MODE_MONO ? "NO ARP WHILE SEQ PLAYS: MONO" : "NO VOICE LEFT FOR ARP");
        else eng.arp_on = (uint8_t)!eng.arp_on;
    }
    else if (page == PAGE_ORB) {
        uint32_t m = orbp.on ? 0u : orb_unsaved();
        if (m) nsv_ask(m, NSV_ORB, 0);          /* (a pattern not saved the song would replace: asked first) */
        else orb_switch();
    }
    else if (page == PAGE_BLAST) {              /* BLAST on or off (kept) */
        set.bl_on = (uint8_t)!set.bl_on;
        bl_push();
        bl_dirty = 1;
        if (set.bl_on && !eng.seq_run) msg("BLAST ON: PLAY FIRES IT");
    }
    else if (page == PAGE_NOISE) {              /* NOISE on or off (kept) */
        set.bl.non ^= 1u;
        bl_push();
        bl_dirty = 1;
        if (set.bl.non && !set.bl.nfire && !set.bl_on) msg("LINK: BLAST IS OFF");
        else if (set.bl.non && set.bl.nfire == SD_NF_STEPS && !eng.bl.nst) msg("GLO + KEYS SET NOISE'S STEPS");
        else if (set.bl.non && !eng.seq_run) msg("NOISE ON: PLAY FIRES IT");
    }
    else if (page == PAGE_SEQ) {
        if (seq_trk && set.mode == SD_MODE_MONO) msg("B NEEDS DUO OR POLY: SEL");
        else if (seq_trk && eng.t[1].mute && eng.t[1].width && eng.seq_run &&
                 (trk_need(0) < voices_n() ? trk_need(0) : voices_n()) >= voices_n()) msg("NO VOICE LEFT FOR SEQ B");
        else {
            eng.t[seq_trk].mute = (uint8_t)!eng.t[seq_trk].mute;
            if (seq_trk != set.master && !eng.t[seq_trk].mute && eng.a_wait)
                msg(seq_trk ? "SEQ B IN AT A'S ONE" : "SEQ A IN AT B'S ONE");
        }
    } else msg("NOTHING TO SWITCH HERE");
    return 0;
}

/* MACROS, GLO + the keys F3..F4: on and off from HOME, as EDIT on each one's page: the chain's five in its order
 * (FILTER REACTOR DISTROY TIME SPACE) on the black keys; on the white, two rows of four as the screen has them (eight
 * buttons): what plays the notes, in the panel's order (the ARP button, then SEQ's pages), ARP SEQ A SEQ B
 * ORBIT; then what plays beside them and what is done to the sound, SUB (on the voice), BLAST (the kick), LOOP (all
 * of it, recorded), RADAR (what moves it). The drums (a test build's) are not on HOME: their own page's EDIT. The
 * keys lit where it is on */
#define HOME_N 13u                              /* MACROS' switches: the chain's five on the black keys B1..B5
                                                   (F#3..D#4), the players' eight on the white keys under them (F3..F4);
                                                   the rest of the keys play (2026-11-21: the drums had come on G5, the
                                                   players on B6..B11) */
enum { HOME_ARP = 5, HOME_SQA, HOME_SQB, HOME_ORB, HOME_SUB, HOME_BLAST, HOME_LOOP, HOME_RADAR };   /* (each its page's
                                                   EDIT) */
static uint32_t chain_at(uint32_t j)            /* the chain's j-th engine (0..4) in the sound's order, as HOME draws it
                                                   and its black keys take it: DISTROY last (the patch's AFTER SPACE,
                                                   2026-11-27) after SPACE, the key under its box */
{
    static const uint8_t L[5] = {0, 1, 3, 4, 2};
    return pat.d_xover & SD_DX_LAST ? L[j % 5u] : j;
}
static int32_t home_sw(uint32_t k)              /* key k's switch (0..HOME_N - 1), or -1: a key that plays */
{
    int32_t b = key_black(k), w = key_white(k);
    return b >= 0 && b < 5 ? (int32_t)chain_at((uint32_t)b) : w >= 0 && w < (int32_t)HOME_N - 5 ? 5 + w : -1;
}
static const uint8_t HOME_PG[HOME_N] = {PAGE_FILT, 1, 2, PAGE_TIME, 3, PAGE_ARP, PAGE_SEQ, PAGE_SEQ, PAGE_ORB, PAGE_SUB,
                                        PAGE_BLAST, PAGE_LOOP, 4};
static const char *const HOME_SW[HOME_N] = {"FILTER", "REACTOR", "DISTROY", "TIME", "SPACE", "ARP", "SEQ A", "SEQ B",
                                            "ORBIT", "SUB", "BLAST", "LOOPER", "RADAR"};
static const char *const HOME_NM[HOME_N] = {"FILT", "REAC", "DIST", "TIME", "SPAC", "ARP", "SEQ A", "SEQ B", "ORBIT",
                                            "SUB", "BLAST", "LOOP", "RADAR"};   /* (the picture's) */
static uint32_t home_at(uint32_t i, uint32_t flip)   /* item i's EDIT lamp (SW_*), or (flip) EDIT there: 1 the patch
                                                   changed */
{
    uint32_t pg = page, dm = dmod, tr = seq_trk, r;
    const char *w;
    page = HOME_PG[i % HOME_N];
    if (i == HOME_SQA || i == HOME_SQB) seq_trk = i - HOME_SQA;
    if (i == HOME_RADAR) dmod = DMOD_TUR;
    if (!flip) r = sw_of(&w);
    else if (page == PAGE_LOOP) { lp_switch(); r = 0; }   /* (off: its loop kept) */
    else r = edit_toggle();
    page = pg; dmod = dm; seq_trk = tr;
    return r;
}
static uint32_t home_on(uint32_t i) { uint32_t s = home_at(i, 0); return s == SW_ON || s == SW_WAIT || s == SW_LOOP; }
static uint32_t home_toggle(uint32_t i)         /* GLO + B(i + 1) on MACROS; 1: the patch changed */
{
    static char t[24];
    uint32_t was = msg_at, r = home_at(i, 1);
    if (msg_at == was) {                        /* (its own word, a refusal or IN AT THE ONE, else ON / OFF) */
        char *p = put(t, HOME_SW[i % HOME_N]);
        *put(p, home_on(i) ? ": ON" : ": OFF") = 0;
        msg(t);
    }
    return r;
}

/* ---- the top line: the button's pages */
static const char *const NAV_HOME[2] = {"MACROS", "SETUP"}, *const NAV_FX[4] = {"REACTOR", "DISTROY", "TIME", "SPACE"},
                         *const NAV_ENV[4] = {"NAV", "FILTER", "ENV", "SUB"}, *const NAV_LFO[4] = {"LFO 1", "LFO 2", "RADAR", "MOD"},
                         *const NAV_ARP[4] = {"ARP", "LOOPER", "BLAST", "NOISE"}, *const NAV_SEQ[3] = {"SEQ A", "SEQ B", "ORBIT"};
static uint32_t nav_of(const char *const **n, uint32_t *cur)
{
    switch (page) {
    case 5: case PAGE_SETUP: *n = NAV_HOME; *cur = page == PAGE_SETUP; return 2;
    case 0: *n = NAV_ENV; *cur = 0; return 4;
    case 1: case 2: case 3: case PAGE_TIME: *n = NAV_FX; *cur = page == PAGE_TIME ? 2u : page == 3u ? 3u : page - 1u; return 4;
    case PAGE_ENV: case PAGE_FILT: case PAGE_SUB: *n = NAV_ENV; *cur = page == PAGE_SUB ? 3u : page == PAGE_ENV ? 2u : 1u; return 4;
    case 4: *n = NAV_LFO; *cur = dmod >= SD_MODS ? dmod - SD_MODS : 3u; return 4;
    case PAGE_ARP: case PAGE_LOOP: case PAGE_BLAST: case PAGE_NOISE:
        *n = NAV_ARP; *cur = page == PAGE_NOISE ? 3u : page == PAGE_BLAST ? 2u : page == PAGE_LOOP; return 4;
    default: *n = NAV_SEQ; *cur = page == PAGE_ORB ? 2u : seq_trk; return 3;
    }
}
static void draw_nav(void)
{
    const char *const *n, *what;
    uint32_t cur, cnt = nav_of(&n, &cur), k, sw = sw_of(&what);
    const char *t;
    t = sw == SW_ON || sw == SW_WAIT ? "ON" : sw == SW_LOOP ? "LOOP" : sw == SW_KEPT ? "KEPT" :
        sw == SW_OFF ? "OFF" : "MONO";
    if (UI_V2 && page == 0u) t = sw == SW_LOOP ? "LOOP" : "COURSE";   /* (the lamp says what it switches; lit: on) */
    int32_t x = 6, gap = 10, tw = 0, bw = text_w(&FONT_S, t) + 6, bx = 238 - bw,
            lx = bx - 15 - text_w(&FONT_S, what);   /* (EDIT: left of the lamp) */
    int32_t end = 238 - text_w(&FONT_S, "LOOP") - 6 - 8;   /* (where the names stop: before the lamp at its widest
                                                   word, so a button's names stay as they are whatever EDIT says) */
    char sn[5][5];                              /* (when all do not fit, FX's: the one shown whole, the others cut
                                                   to four, and no EDIT: the lamp and its word say it) */
    const char *nm[5];
    for (k = 0; k < cnt && k < 5u; k++) nm[k] = n[k];
    for (k = 0; k < cnt; k++) tw += text_w(&FONT_S, nm[k]);
    if (cnt > 1u && x + tw + 3 * (int32_t)(cnt - 1u) + 4 > end) {
        for (k = 0, tw = 0; k < cnt && k < 5u; k++) {
            if (k != cur) {
                uint32_t i;
                for (i = 0; i < 4u && n[k][i]; i++) sn[k][i] = n[k][i];
                sn[k][i] = 0; nm[k] = sn[k];
            }
            tw += text_w(&FONT_S, nm[k]);
        }
        lx = -99;
    }
    if (x + tw + gap * (int32_t)(cnt - 1u) + 14 > lx) lx = -99;   /* (EDIT only clear of the names, further off
                                                   than their gap, so it never reads as a page) */
    if (sw && cnt > 1u && x + tw + gap * (int32_t)(cnt - 1u) + 4 > bx - 8) {   /* (and closer, so the box stops
                                                   before the lamp, the picked one's red as wide) */
        gap = (bx - 8 - 4 - x - tw) / (int32_t)(cnt - 1u);
        if (gap < 3) gap = 3;
    }
    cv_begin(240, 18, C_BG);
    for (k = 0; k < cnt; k++) {
        int32_t w = text_w(&FONT_S, nm[k]);
        if (k == cur) {
            cv_box(x - 4, 0, w + 8, 16, C_RED);   /* (16 rows: the capitals 3 from either edge) */
            cv_text(x, 1, &FONT_S, nm[k], C_BG);
        } else {
            cv_text(x, 1, &FONT_S, nm[k], n == NAV_SEQ && k == 1u && set.mode == SD_MODE_MONO ? C_GRID : C_ICE_D);
        }
        if (n == NAV_SEQ && k == set.master) cv_rect(x, 14, w, 1, k == cur ? C_BG : C_RED);   /* the master */
        x += w + gap;
    }
    if (sw) {                                   /* the switch: "EDIT" (when it fits) and ON / OFF / MONO */
        uint16_t c = sw == SW_OFF ? C_ICE_D : C_RED;
        int32_t lit = sw == SW_ON || sw == SW_LOOP || (sw == SW_WAIT && (fm1_ms / 200u) & 1u);   /* (WAIT: it blinks
                                                   till A's one) */
        cv_box(bx - 6, 4, 8, 8, lit ? C_RED : C_GRID);   /* an LED, as on a panel, and its word */
        if (lit) cv_rect(bx - 4, 6, 2, 2, C_GLINT);
        cv_text(bx + 5, 1, &FONT_S, t, lit ? C_ICE : sw == SW_OFF ? C_ICE_D : c);
        if (lx >= 0) cv_text(lx, 1, &FONT_S, what, C_ICE_D);
    }
}

/* ---- the four knobs */
typedef struct { const char *nm; char v[12]; int16_t bar; uint8_t kind, hot; } Kn;
enum { KN_TXT, KN_UNI, KN_BI, KN_BTN };       /* (KN_BTN: its value a panel button, bar its state: btn()'s st) */
static Kn kn[4];
static void kt(uint32_t i, const char *nm, const char *v)   /* a name and a text (7 characters fit) */
{
    char *p = kn[i].v;
    uint32_t n = 0;
    kn[i].nm = nm; kn[i].kind = KN_TXT; kn[i].bar = 0; kn[i].hot = 0; kn_why[i] = 0;
    while (v && *v && n < 7u) { *p++ = *v++; n++; }
    *p = 0;
}
static void kx(uint32_t i, const char *nm, const char *v, uint32_t v99) { kt(i, nm, v); kn[i].kind = KN_UNI; kn[i].bar = (int16_t)(v99 > 99u ? 99u : v99); }
static void ku(uint32_t i, const char *nm, uint32_t v99) { char t[12]; *put_u(t, v99) = 0; kx(i, nm, t, v99); }
static void kb(uint32_t i, const char *nm, const char *v, int32_t b99)   /* a bar from the middle, -99..99 */
{
    kt(i, nm, v);
    kn[i].kind = KN_BI;
    kn[i].bar = (int16_t)(b99 < -99 ? -99 : b99 > 99 ? 99 : b99);
}
static void k0(uint32_t i) { kn[i].nm = 0; kn[i].v[0] = 0; kn[i].kind = KN_TXT; kn[i].hot = 0; kn_why[i] = 0; }
static void kgrey(uint32_t i, const char *why) { kn_why[i] = why; }   /* greyed: not heard now, and why */
static void k_pct(uint32_t i, const char *nm, uint32_t v)   /* a percent, its bar */
{
    char t[8], *p = put_u(t, v);
    *p++ = '%'; *p = 0;
    kx(i, nm, t, v * 99u / 100u);
}
static void k_sends(const uint8_t *x, int32_t pan)   /* BLAST's and NOISE's SEND: DIST D-SEND R-SEND PAN */
{
    static const char *const NM[3] = {"DIST", "D-SEND", "R-SEND"};
    static const uint8_t FX[3] = {SD_FX_DISTROY, SD_FX_TIME, SD_FX_SPACE};
    static const char *const OFF[3] = {"DISTROY OFF: EDIT ON DISTROY", "TIME OFF: EDIT ON TIME",
                                       "SPACE OFF: EDIT ON SPACE"};
    uint32_t k;
    char t[8], *p = t;
    for (k = 0; k < 3u; k++) {
        k_pct(k, NM[k], x[k]);
        if (!fx_on(FX[k])) kgrey(k, OFF[k]);
    }
    if (!pan) p = put(p, "MID"); else { *p++ = pan < 0 ? 'L' : 'R'; p = put_u(p, (uint32_t)(pan < 0 ? -pan : pan)); }
    *p = 0;
    kb(3, "PAN", t, pan);
}
static uint32_t src_used(uint32_t src)          /* a MOD slot sends it somewhere (its knobs heard) */
{
    uint32_t k;
    for (k = 0; k < SD_MODS; k++) if (pat.mod[k].src == src && pat.mod[k].dst && pat.mod[k].amt) return 1;
    return 0;
}
#define NOT_ROUTED "NOT ROUTED: SET IT ON MOD"      /* (2026-11-27: an LFO or RADAR no slot uses) */
static void kbt(uint32_t i, const char *nm, const char *v, uint32_t st) { kt(i, nm, v); kn[i].kind = KN_BTN; kn[i].bar = (int16_t)st; }

static const char *const ET_NAME[SD_ETS + 1u] = {"NOTE", "RADAR", "1/16", "1/8", "1/4", "BAR", "BLAST"};   /* (TRIG,
                                                   SD_ET_*; the seventh BLAST's hits, lv's SD_LV_EB bits) */
static uint32_t trig_of(uint32_t k) { return pat.lv & SD_LV_EB << k ? SD_ETS : SD_ETRIG(&pat, k); }
static void trig_knob(uint32_t i, uint32_t k)   /* knob i: envelope k's TRIG (its note, or that too); RADAR's or BLAST's
                                                   while it is off: grey, and said how */
{
    static const char *const NM[3] = {"TRIG 1", "TRIG 2", "TRIG 3"};   /* (kt keeps the name's pointer) */
    uint32_t v = trig_of(k);
    kt(i, NM[k % 3u], ET_NAME[v]);
    if (v == SD_ET_RADAR && !SD_TUR_ON(&pat)) kgrey(i, "RADAR OFF: EDIT ON RADAR");
    if (v == SD_ETS && !set.bl_on) kgrey(i, "BLAST OFF: EDIT ON BLAST");
}
static void trig_turn(uint32_t k, int32_t e)    /* envelope k's TRIG, a choice a detent, NOTE .. BLAST (no wrap) */
{
    int32_t v = (int32_t)trig_of(k) + e;
    v = v < 0 ? 0 : v > (int32_t)SD_ETS ? (int32_t)SD_ETS : v;
    pat.lv |= 4u;                               /* (the byte is TRIG's: lv's bit 2, set on every patch loaded) */
    if (v == (int32_t)SD_ETS) { pat.lv |= (uint8_t)(SD_LV_EB << k); return; }
    pat.lv &= (uint8_t)~(SD_LV_EB << k);
    pat.env_trig = sd_etrig_set(pat.env_trig, k, (uint32_t)v);
}
static void env_knobs(const uint8_t *ev)        /* an envelope: A D S R (0..127) */
{
    char t[12];
    *put_ms(t, ev[0]) = 0; kx(0, "ATTACK", t, ev[0] * 99u / 127u);
    *put_ms(t, ev[1]) = 0; kx(1, "DECAY", t, ev[1] * 99u / 127u);
    *put_u(t, ev[2] * 100u / 127u) = 0; kx(2, "SUS", t, ev[2] * 99u / 127u);
    *put_ms(t, ev[3]) = 0; kx(3, "RELEASE", t, ev[3] * 99u / 127u);
}
static char *put_xp(char *p, int32_t x)         /* a transpose: +5, and IN KEY "+5 KEY" (up a fourth in A's key; two
                                                   digits "+24KEY": a knob's column holds 6 of these characters) */
{
    p = put_sgn(p, x);
    return x && !set.xchrom ? put(p, x > 9 || x < -9 ? "KEY" : " KEY") : p;
}
static void seq_l2_knobs(void)                  /* SEQ with GLO held */
{
    char t[12], *p;
    int32_t x = eng.t[seq_trk].xpose_next;
    uint32_t sw = seqp.swing < 50u ? 50u : seqp.swing;
    *put_u(t, seqp.len) = 0; kx(0, "LENGTH", t, (seqp.len - 1u) * 99u / 63u);
    kt(1, "DIV", SDIV_NAME[seqp.div % SD_SDIVS]);
    p = put_u(t, sw); *p++ = '%'; *p = 0; kx(2, "SWING", t, (sw - 50u) * 99u / 25u);
    *put_xp(t, x) = 0; kb(3, "XPOSE", t, x * 99 / 24);
    kn[3].hot = x != eng.t[seq_trk].xpose;      /* (red: waiting for the one) */
}
static void k_track(uint32_t r)                 /* BLAST's and NOISE's TRACK: LENGTH and DIV, as SEQ's */
{
    char t[4];
    *put_u(t, bl_len(r)) = 0; kx(0, "LENGTH", t, (bl_len(r) - 1u) * 99u / 15u);
    kt(1, "DIV", SDIV_NAME[(r ? set.bl.ndiv : set.bl.div) % SD_SDIVS]);
}
static void knobs_of(void)
{
    char t[16], *p;
    uint32_t l = lay();
    switch (page) {
    case 0: {                                   /* NAV (2026-11-26): X/Y; BANK, the oscillator SELECT is on; TONE;
                                                   COURSE, its point (SELECT, K4); TOOLS. A knob not heard now grey,
                                                   its why said as it turns */
        static char why[2][32] SD_POOLED;
        uint32_t play = nav_play(), cs = SD_COURSE_MODE(&pat) != 0u, nb = 0, b, k;
        uint8_t lv[SD_OPS];
        for (b = 0; b < SD_BANKS; b++) nb += play >> b & 1u;
        if (l == LN_XY) {
            ku(0, "X", q99(pat.x)); ku(1, "Y", q99(pat.y)); ku(2, "WIDTH", q99(pat.width));
            kt(3, "ROUND", ROUND_NAME[SD_COURSE_ROUND(&pat) < SD_ROUNDS ? SD_COURSE_ROUND(&pat) : 0u]);
            if (cs) { kgrey(0, "X/Y: COURSE MOVES IT (EDIT)"); kgrey(1, "X/Y: COURSE MOVES IT (EDIT)"); }
            if (nb < 2u && eng.mode_on != SD_MODE_POLY) kgrey(2, "WIDTH: ONE BANK SOUNDS");
            if (!cs) kgrey(3, "COURSE OFF: EDIT TURNS IT ON");
        } else if (l == LN_BANK) {              /* the bank's routing; the oscillator's harmonic, level, fine tune */
            const SdOscPatch *o = &pat.bank[ebank].osc[eosc];
            uint32_t al = algo_of(&pat), xm = bank_xm(ebank);
            sd_bank_live(&pat.bank[ebank], xm, lv);
            if (al < SD_ALGOS) kt(0, "ROUTING", ALG_ROUTE[al % 8u]); else { roles_of(&pat, t); kt(0, "ROUTING", t); }
            p = put(t, "x"); *put_u(p, o->harm) = 0; kx(1, "HARM", t, (o->harm < 1u ? 0u : o->harm - 1u) * 99u / 31u);
            ku(2, "LEVEL", q99(o->level));
            p = t; if (o->fine) p = put_sgn(p, o->fine); else *p++ = '0';
            *p = 0; kb(3, "FINE", t, o->fine);
            p = why[1]; *p++ = (char)('A' + ebank); *p++ = (char)('1' + eosc);
            if (!o->level) { p = put(p, " AT 0: TURN LEVEL UP"); *p = 0; kgrey(1, why[1]); kgrey(3, why[1]); }
            else if (!lv[eosc]) {               /* a modulator heard nowhere */
                if (!xm) p = put(why[1], "XM IS 0: MODULATORS SILENT"); else p = put(p, " FEEDS NOTHING HEARD");
                *p = 0;
                kgrey(1, why[1]); kgrey(2, why[1]); kgrey(3, why[1]);
            }
            if (!(play >> ebank & 1u)) {        /* the bank not in play now: its knobs wait for X/Y */
                p = why[0]; *p++ = (char)('A' + ebank); p = put(p, " NOT IN PLAY: X/Y IS AWAY"); *p = 0;
                for (k = 1; k < 4u; k++) if (!kn_why[k]) kgrey(k, why[0]);
            }
        } else if (l == LN_TONE) {
            uint32_t mods = 0;
            ku(0, "XM", q99(pat.xm)); ku(1, "WARP", q99(pat.warp)); ku(2, "FOLD", q99(pat.fold)); ku(3, "DETUNE", q99(pat.dt));
            for (b = 0; b < SD_BANKS; b++)      /* (a modulator that would be heard with XM up, in a bank in play) */
                if (play >> b & 1u) {
                    sd_bank_live(&pat.bank[b], 1u, lv);
                    for (k = 0; k < SD_OPS; k++) mods |= lv[k] && pat.bank[b].osc[k].role != SD_ROLE_C;
                }
            if (!mods) kgrey(0, "XM: NO MODULATOR IN PLAY");
        } else if (l == LN_COURSE) {            /* the point's place, the time on to the next */
            ku(0, "X", q99(pat.cell_x[ecell])); ku(1, "Y", q99(pat.cell_y[ecell]));
            if (ecell < 3u) {                   /* (as it plays: ROUND's share when it is set) */
                uint32_t ms = sd_course_ms(&pat, eng.tempo_q8 >> 6, ecell);
                *put_secs(t, ms) = 0; kx(2, "TIME", t, ms > 8000u ? 99u : ms * 99u / 8000u);
            } else if (SD_COURSE_MODE(&pat) == SD_COURSE_LOOP) { kt(2, "TIME", "AS 1"); kgrey(2, "4 TO 1: SAME TIME AS 1 TO 2"); }
            else { kt(2, "TIME", "HOLD"); kgrey(2, "4 HOLDS TILL THE NEXT NOTE"); }
            p = t; *p++ = (char)('1' + ecell); p = put(p, " OF 4"); *p = 0; kt(3, "POINT", t);
            if (!cs) for (k = 0; k < 3u; k++) kgrey(k, "COURSE OFF: EDIT TURNS IT ON");
        } else {                                /* TOOLS: a generator rewrites the bank's harmonics, a detent */
            kt(0, "GEN", gen < SD_GENS ? sd_gen_name(gen) : "TURN"); k0(1); k0(2); k0(3);
        }
        break;
    }
    case PAGE_SETUP:                            /* the FM-1's: TEMPO XPOSE MASTER COLOUR; MORE RESYNC CORES CLICK; MIDI;
                                                   TOOLS */
        if (l == LU_TOOLS) {                    /* (the picture draws these: page_full) */
            k0(0); k0(1); k0(2); k0(3);
            break;
        }
        if (l == LU_MIDI) {                     /* CLK IN (SYNC till 2026-11-28) CLK OUT CH IN CH OUT */
            kt(0, "CLK IN", set.sync_int ? "OFF" : "AUTO");
            kt(1, "CLK OUT", set.midi_co ? "OFF" : "ON");
            kt(2, "CH IN", CH_NAME[set.midi_ci % 18u]);
            kt(3, "CH OUT", CH_NAME[set.midi_cho < 16u ? set.midi_cho + 1u : 17u]);
            break;
        }
        if (l == LU_MORE) {                     /* RESYNC CORES CLICK */
            kt(0, "RESYNC", RSY_NAME[(set.resync - 1u) % SD_RSS]);
#if FM1_CPU1
            kt(1, "CORES", set.one_core ? "1" : "2");
#else
            k0(1);
#endif
            kt(2, "CLICK", CLICK_NAME[set.click % 3u]);
            k0(3);
            break;
        }
        if (eng.clk_on) {                       /* (a MIDI clock leads: its tempo, CLK) */
            uint32_t b = eng.clk_beat;
            p = b ? put_u(t, (SD_FS * 60u + b / 2u) / b) : put(t, "---");
            *put(p, " CLK") = 0;
            kt(0, "TEMPO", t);
        } else { *put_u(t, set.bpm) = 0; kx(0, "TEMPO", t, ((uint32_t)set.bpm - 40u) * 99u / 200u); }
        kt(1, "XPOSE", set.xchrom ? "CHROM" : "IN KEY");
        kt(2, "MASTER", set.master ? "SEQ B" : "SEQ A");
        kt(3, "COLOUR", ACC_NAME[set.accent % SD_ACCENTS]);
        break;
    case 5:                                     /* MUTATE MOVE BREAK CUTOFF (the synth's); MORE: BODY AIR DROWN DARK */
        if (l == 1u) { ku(0, "BODY", q99(pat.mac[3])); ku(1, "AIR", q99(pat.mac_air * 257u)); ku(2, "DROWN", q99(pat.mac_drown * 257u));
                       ku(3, "DARK", q99(home_filt)); break; }
        ku(0, "MUTATE", q99(pat.mac[0])); ku(1, "MOVE", q99(pat.mac[1])); ku(2, "BREAK", q99(pat.mac[2]));
        *put_hz(t, hz_of(16 * 256 + (int32_t)((uint32_t)pat.f_cut * 114u >> 8))) = 0;
        kx(3, "CUTOFF", t, q99(pat.f_cut));
        break;
    case 1:
        if (r_stages) {                         /* STAGE, F1-F4: the stage SELECT picks */
            const SdReactorStage *st = &pat.stage[rst_cur % 6u];
            uint32_t k;
            if (l == LR_STAGE) {
                int32_t m = rst_match(st), w = ((int32_t)st->pitch[3] - (int32_t)st->pitch[0] + 128) >> 8;
                uint32_t lv = 0;
                for (k = 0; k < 4u; k++) if (st->level[k] > lv) lv = st->level[k];
                kt(0, "TYPE", m < 0 ? "CUSTOM" : m < (int32_t)SD_RVOWELS ? SD_RVOWEL_NAME[m] : RST_CHORD_NAME[m - (int32_t)SD_RVOWELS]);
                *put_note(t, (st->pitch[0] + 128u) >> 8) = 0; kt(1, "PITCH", t);
                *put_sgn(t, w) = 0; kt(2, "WIDTH", t);
                ku(3, "LEVEL", q99(lv));
            } else {
                static const char *const FN[4] = {"F1", "F2", "F3", "F4"};
                for (k = 0; k < 4u; k++) { *put_note(t, (st->pitch[k] + 128u) >> 8) = 0; kt(k, FN[k], t); }
            }
            break;
        }
        if (l == LR_MORE) {                     /* MORE: TRACK, LOW, how many stages */
            static const char *const TN[4] = {"OFF", "KEY", "HARM", "KEY+H"};
            kt(0, "TRACK", TN[pat.r_track & 3u]);
            if (pat.r_low) *put_u(t, 50u + ((pat.r_low * 350u) >> 16)) = 0; else *put(t, "OFF") = 0;
            kx(1, "LOW", t, q99(pat.r_low));
            *put_u(t, SD_R_NST(&pat)) = 0; kx(2, "STAGES", t, (SD_R_NST(&pat) - 1u) * 99u / 5u);
            k0(3);
        } else if (l == LR_REACT) {
            uint32_t pos = (uint32_t)pat.r_pos * SD_R_NST(&pat) / 6u;   /* (the stage it is on, of those in use) */
            p = t; *p++ = (char)('1' + pos / 256u); *p++ = '.'; p = put_u(p, (pos & 255u) * 10u / 256u); *p = 0;
            kx(0, "POS", t, pos * 99u / 1535u);
            ku(1, "RES", q99(pat.r_res)); ku(2, "SLEW", q99(pat.r_slew)); ku(3, "DRIVE", q99(pat.r_drive));
        } else {
            int32_t f = pat.r_freq / 256;
            *put_sgn(t, f) = 0; kb(0, "FREQ", t, f * 99 / 48);
            kt(1, "MODEL", MODEL_NAME[pat.r_model % SD_RMODELS]);
            if (pat.r_div) *put_u(t, pat.r_div) = 0; else *put(t, "OFF") = 0;
            kt(2, "DIV", t);
            ku(3, "MIX", q99(pat.r_mix));
        }
        break;
    case 2:
        if (l == LD_LOOP) {                     /* LOOP: FDBK TIME SPREAD TAME */
            uint32_t tm = ((44u + ((pat.d_ftime * 838u) >> 16)) * 10u + 220u) / 441u;
            ku(0, "FDBK", q99(pat.d_fb));
            p = put_u(t, tm); p = put(p, "ms"); *p = 0; kx(1, "TIME", t, q99(pat.d_ftime));
            ku(2, "SPREAD", q99(pat.d_spread));
            if (pat.d_tame) ku(3, "TAME", q99(pat.d_tame)); else kx(3, "TAME", "OFF", 0);
        } else if (l == LD_MIX) {               /* MIX: the band's upper SPLIT, the whole's XOVER, MIX and AFTER */
            *put_hz(t, hz_of(pat.d_split[dband < 3u ? dband : 2u])) = 0; kt(0, "SPLIT", t);
            kt(1, "XOVER", pat.d_xover & SD_DX_LR4 ? "LR4" : "CMP");
            ku(2, "MIX", q99(pat.d_mix));
            kt(3, "AFTER", pat.d_xover & SD_DX_LAST ? "SPACE" : "REACTOR");   /* (where it stands: 2026-11-27) */
        } else if (l == LD_BAND) {              /* a band: TYPE DRIVE, ALT by what it does, LEVEL */
            uint32_t k = dband, ty = pat.d_type[k] % SD_DSHAPES;
            kt(0, "TYPE", SHAPE_NAME[ty]);
            p = put(t, "+"); p = put_u(p, pat.d_gain[k] * 36u / 65535u); p = put(p, "dB"); *p = 0;
            kx(1, "DRIVE", t, q99(pat.d_gain[k]));
            if (ty) ku(2, ALT_NAME[ty], q99(pat.d_alt[k])); else k0(2);
            ku(3, "LEVEL", q99(pat.d_level[k]));
        } else {                                /* SHAPE: BIAS PAN DYNAMIC (PHAT .. SHARP) BODY */
            uint32_t k = dband;
            int32_t sv = pat.d_shape[k];
            *put_sgn(t, pat.d_bias[k] / 655) = 0; kb(0, "BIAS", t, pat.d_bias[k] / 331);
            *put_sgn(t, pat.d_pan[k] / 328) = 0; kb(1, "PAN", t, pat.d_pan[k] / 331);
            if (!sv) *put(t, "OFF") = 0;
            else { p = put(t, sv < 0 ? "PHAT " : "SHARP"); *put_u(p, q99((uint32_t)(sv < 0 ? -sv : sv) * 2u)) = 0; }
            kb(2, "DYNAMIC", t, sv / 331);
            p = put_sgn(t, -54 + (int32_t)(pat.d_body[k] * 48u / 65535u)); p = put(p, "dB"); *p = 0;
            kx(3, "BODY", t, q99(pat.d_body[k]));
        }
        break;
    case 3:                                     /* SPACE: the plate; FREEZE (the player's), PITCH; MORE: SHIMMER */
        if (l == 0u) {
            ku(0, "SIZE", q99(pat.s_size)); ku(1, "DECAY", q99(pat.s_decay)); ku(2, "TONE", q99(pat.s_rtone));
            ku(3, "R-LEVEL", q99(pat.s_rlevel));
            if (FRZ_SHOWN) { kgrey(1, "FROZEN: FREEZE HOLDS IT"); kgrey(2, "FROZEN: FREEZE HOLDS IT"); }   /* (the
                                                   tail held as it is: its decay and damping x 1) */
        } else if (l == 1u) {
            kbt(0, "FREEZE", FRZ_SHOWN ? "ON" : "OFF", FRZ_SHOWN ? 1u : 0u);
            if (sp_pitch) *put_sgn(t, sp_pitch) = 0; else *put(t, "0") = 0;
            kb(1, "PITCH", t, sp_pitch * 99 / 12);   /* (the frozen tail's: while FREEZE holds it) */
            if (!FRZ_SHOWN) kgrey(1, "PITCH: WHILE FROZEN");
            k0(2); k0(3);
        } else {
            uint32_t rk = (uint32_t)((int32_t)pat.s_rlow + 128);
            ku(0, "SHIMMER", SD_SP_SHIM(&pat) * 99u / 63u);
            if (FRZ_SHOWN) kgrey(0, "FROZEN: NO SHIMMER");
            *put_hz(t, pat.s_rlow ? lowcut_hz(rk) : 200u) = 0;   /* (the reverb's low cut, 200 Hz as it always was
                                                   at 0, 2026-11-26) */
            kx(1, "LO CUT", t, rk * 99u / 255u);
            k0(2); k0(3);
        }
        break;
    case PAGE_TIME:                             /* TIME: the delay; MODE: FREE or SYNC, PING-PONG */
        if (l == 1u) {
            kbt(0, "MODE", pat.s_mode & SD_SP_SYNC ? "SYNC" : "FREE", pat.s_mode & SD_SP_SYNC ? 1u : 0u);
            kbt(1, "PING", pat.s_mode & 2u ? "ON" : "OFF", pat.s_mode & 2u ? 1u : 0u);
            if (!pat.s_dlow) kx(2, "LO CUT", "OFF", 0u);   /* (the echoes' highpass, 2026-11-26) */
            else { *put_hz(t, lowcut_hz(pat.s_dlow)) = 0; kx(2, "LO CUT", t, pat.s_dlow * 99u / 255u); }
            k0(3);
            break;
        }
        *put_time(t) = 0; kt(0, "TIME", t);
        kn[0].hot = sp_fold(0) != 0u;           /* (red: longer than the line, it plays shorter: the hint says) */
        ku(1, "FDBK", q99(pat.s_fb)); ku(2, "TONE", q99(pat.s_dtone)); ku(3, "D-LEVEL", q99(pat.s_dlevel));
        break;
    case PAGE_LOOP:                             /* LOOPER: LOOP LENGTH SPEED L-LEVEL; SLICE: START GRID; SEND: FILTER
                                                   R-SEND D-SEND PAN; TOOLS: GLIDE REV CLEAR TEMPO (the octave GLO + OCT again
                                                   since 2026-11-25) */
        if (l == LL_SLICE) {                    /* (where in the sample the loop is: on the grid by
                                                   default, a little off it when wanted) */
            *put_start(t) = 0; kx(0, "START", t, (uint32_t)lp_start * 99u / (64u * 192u));
            kn[0].hot = eng.sp.pon && lp_on && lp_start > eng.lp_dmx;   /* (red: further back than its memory
                                                   holds: it plays as far as it goes) */
            kbt(1, "GRID", lp_grid ? "ON" : "OFF", lp_grid);
            {
                uint32_t n = chop_n();
                if (n) *put(put_u(t, n), "/16") = 0; else *put(t, "OFF") = 0;
                kx(2, "CHOP", t, n * 99u / 16u);   /* (RADAR's steps to START, 1 .. 16 16ths back: on MOD a slot) */
                if (!SD_TUR_ON(&pat)) kgrey(2, "RADAR OFF: EDIT ON RADAR");
            }
            k0(3);
            break;
        }
        if (l == LL_TOOLS) {
            *put_glide(t) = 0; kt(0, "GLIDE", t);
            kbt(1, "REV", lp_rev ? "ON" : "OFF", lp_rev ? 1u : 0u);
            kbt(2, "CLEAR", "CLEAR", lp_clr_at ? 1u : 0u);   /* (K3, as SEQ's TOOLS' CLEAR) */
            kbt(3, "TEMPO", lp_tape ? "TAPE" : "BEATS", lp_tape ? 1u : 0u);   /* (how a loop follows a new TEMPO) */
            break;
        }
        if (l == LL_SEND) {
            int32_t f = (int32_t)lp_filt - 32768;
            if (f > -1024 && f < 1024) kt(0, "FILTER", "OFF");
            else { p = put(t, f < 0 ? "LP " : "HP "); *put_u(p, (uint32_t)(f < 0 ? -f : f) * 99u / 32768u) = 0; kb(0, "FILTER", t, f * 99 / 32768); }
            ku(1, "R-SEND", q99(lp_rsend));
            ku(2, "D-SEND", q99(lp_dsend));
            {                                   /* PAN: MID, or L / R and how far (99 the furthest: the far side
                                                   still a quarter) */
                int32_t pn = lp_pan * 99 / 32767;
                p = t;
                if (!pn) p = put(p, "MID"); else { *p++ = pn < 0 ? 'L' : 'R'; p = put_u(p, (uint32_t)(pn < 0 ? -pn : pn)); }
                *p = 0;
                kb(3, "PAN", t, pn);
            }
            break;
        }
        {
            int32_t v = lp_speed, a = v < 0 ? -v : v;
            kbt(0, "LOOP", lp_on ? "ON" : "OFF", lp_on ? 1u : 0u);
            *put_len(t) = 0; kt(1, "LENGTH", t);
            kn[1].hot = lp_fold(0) != 0u;       /* (red: longer than its memory) */
            p = t; if (v) *p++ = v < 0 ? '-' : '+';   /* (semitones) */
            *put_u(p, ((uint32_t)a + 128u) >> 8) = 0;
            kb(2, "SPEED", t, v * 99 / 3072);
            ku(3, "L-LEVEL", q99(lp_lvl));
        }
        break;
    case PAGE_ENV:
        if (l == LE_MORE) { trig_knob(0, 0); trig_knob(1, 1); k0(2); k0(3); break; }
        env_knobs(l == LE_ENV2 ? &pat.e2_a : &pat.e1_a);
        break;
    case PAGE_SUB: {                            /* SUB: SHAPE, OCTAVE, LEVEL (what it follows: ALGORITHM) */
        int32_t o = (int32_t)pat.sub_oct - 1;   /* (-3..+3 from the note; -1 the usual) */
        p = pat.sub_shape == 0u ? put(t, "SINE") : pat.sub_shape >= 100u ? put(t, "TRI") : put(put_u(t, pat.sub_shape), "%");
        *p = 0;
        kx(0, "SHAPE", t, pat.sub_shape * 99u / 100u);
        if (o) *put_sgn(t, o) = 0; else *put(t, "0") = 0;
        kb(1, "OCTAVE", t, o * 33);
        kt(2, "FOLLOWS", SUB_NAME[pat.sub_src % SD_SUBS]);   /* (ALGORITHM's till 2026-11-22) */
        ku(3, "LEVEL", q99(pat.sub_lvl));
        if (fx_on(SD_FX_SUB) && !pat.sub_lvl) for (o = 0; o < 3; o++) kgrey((uint32_t)o, "SUB AT 0: TURN LEVEL UP");
        break;
    }
    case PAGE_FILT:
        if (l == LF_ENV) { env_knobs(&pat.e3_a); break; }
        if (l == LF_MORE) {                     /* MORE: the TYPE (LP12 LP24), VEL (how much the velocity opens it) */
            kt(0, "TYPE", pat.f_type == SD_FT_LP24 ? "LP24" : pat.f_type == SD_FT_OFF ? "OFF" : "LP12");
            p = put_u(t, pat.f_vel); *p++ = '%'; *p = 0; kx(1, "VEL", t, pat.f_vel * 99u / 100u);
            trig_knob(2, 2); k0(3);
            break;
        }
        {
            int32_t ev = amt99(pat.f_env);
            *put_hz(t, hz_of(16 * 256 + (int32_t)((uint32_t)pat.f_cut * 114u >> 8))) = 0;
            kx(0, "CUTOFF", t, q99(pat.f_cut));
            ku(1, "RES", q99(pat.f_res));
            *put_sgn(t, ev) = 0; kb(2, "ENV", t, ev);
            p = put_u(t, pat.f_key); *p++ = '%'; *p = 0; kx(3, "KEY", t, pat.f_key * 99u / 100u);
        }
        break;
    case 4:
        if (dmod == DMOD_TUR) {                 /* RADAR: SEARCH LENGTH OFFSET DIV (where it goes: MOD's, 2026-11-21) */
            uint32_t ch = SD_TUR_CHANGE(&pat), fl = SD_TUR_FLIP(&pat);
            if (!fl) *put(t, "LOCK") = 0;       /* (both ends locked: said, in red) */
            else { p = put_u(t, fl); *p++ = '%'; *p = 0; }   /* (the chance: up to 50 in the middle, down again) */
            kx(0, "SEARCH", t, ch * 99u / 100u);
            kn[0].hot = !fl;
            *put_u(t, SD_TUR_LEN(&pat)) = 0; kx(1, "LENGTH", t, (SD_TUR_LEN(&pat) - 2u) * 99u / 14u);
            p = put_sgn(t, pat.tur_off); *p++ = '%'; *p = 0; kb(2, "OFFSET", t, pat.tur_off * 99 / 100);
            kt(3, "DIV", SDIV_NAME[SD_TUR_DIV(&pat)]);   /* (its clock: ALGORITHM's before 2026-11-19, GLO + K2's
                                                   till 2026-11-21) */
            if (SD_TUR_ON(&pat) && !src_used(SD_MS_TUR) && !src_used(SD_MS_TUR1) &&
                SD_LM_TRIG(pat.lfo_mode[0]) != 3u && SD_LM_TRIG(pat.lfo_mode[1]) != 3u)
                for (ch = 0; ch < 4u; ch++) kgrey(ch, NOT_ROUTED);   /* (on, but nothing hears it) */
        } else if (dmod >= SD_MODS) {           /* an LFO: SHAPE RATE, CLOCK CYCLE (its MODE; where it goes is MOD's:
                                                   no DEST and AMOUNT of its own here) */
            uint32_t k = dmod - SD_MODS, m = lmode_of(pat.lfo_mode[k]);   /* (CLOCK: FREE or SYNC; CYCLE: when it
                                                   starts) */
            kt(0, "SHAPE", LSHAPE_NAME[pat.lfo_shape[k] % SD_LSHAPES]);
            *put_rate(t, k) = 0; kt(1, "RATE", t);
            kbt(2, "CLOCK", m & 1u || m >= 6u ? "SYNC" : "FREE", m & 1u || m >= 6u ? 1u : 0u);
            kt(3, "CYCLE", LCYC_NAME[lcyc_of(m)]);
            if (!src_used(SD_MS_LFO1 + k)) for (m = 0; m < 4u; m++) kgrey(m, NOT_ROUTED);
        } else {                                /* a slot */
            const SdModSlot *m = &pat.mod[dmod];
            int32_t a = amt99(m->amt);
            kt(0, "SOURCE", SRC_NAME[m->src % SD_MSRCS]);
            kt(1, "DEST", slot_dname(m));
            *put_sgn(t, a) = 0; kb(2, "AMOUNT", t, a);
            if (TG_IS(m->dst)) kt(3, "ON", m->amt < 0 ? "0" : "1");   /* (RADAR 1's own: on its 1s or 0s, AMOUNT's
                                                   sign) */
            else if (m->dst >= SD_MDSTS) k0(3); /* (RADAR's own three: no OFFSET, a 1 is a 1) */
            else {
                p = put_sgn(t, pat.mod_off[dmod]); *p++ = '%'; *p = 0;   /* OFFSET: + up only, - down only (2026-11-19) */
                kb(3, "OFFSET", t, pat.mod_off[dmod] * 99 / 100);
            }
            if (!m->src || !m->dst) { kgrey(2, "SLOT OFF: SOURCE AND DEST"); if (kn[3].nm) kgrey(3, "SLOT OFF: SOURCE AND DEST"); }
        }
        break;
    case PAGE_ARP:
        if (l == 1u) { kbt(0, "HOLD", set.ahold ? "ON" : "OFF", set.ahold ? 1u : 0u); k0(1); k0(2); k0(3); break; }
        kt(0, "MODE", AMODE_NAME[set.amode % SD_AMODES]);
        kt(1, "RATE", SDIV_NAME[set.adiv % SD_SDIVS]);
        *put_u(t, set.aoct) = 0; kx(2, "OCTAVES", t, (set.aoct - 1u) * 33u);
        p = put_u(t, set.agate); *p++ = '%'; *p = 0; kx(3, "GATE", t, set.agate * 99u / 100u);
        break;
    case PAGE_ORB: {
        uint32_t s = orb_cur % SD_ORB_STEPS, k;
        if (orb_setup) {                        /* SETUP: LENGTH, END, GLIDE (the lanes that glide), MACROS (theirs:
                                                   a button, lit where they glide) */
            static const char *const EN[SD_OES] = {"LOOP", "STOP"}, *const GL[4] = {"JUMP", "LANE 1", "LANE 2", "BOTH"};
            *put_u(t, SD_ORB_LEN(&orbp)) = 0; kx(0, "LENGTH", t, (SD_ORB_LEN(&orbp) - 1u) * 99u / (SD_ORB_STEPS - 1u));
            kt(1, "END", EN[orbp.end % SD_OES]);
            kt(2, "GLIDE", GL[orbp.glide & 3u]);   /* (the lanes that glide) */
            kbt(3, "MACROS", orbp.glide & SD_OG_MAC ? "GLIDE" : "JUMP", orbp.glide & SD_OG_MAC ? 1u : 0u);
        } else if (orb_more) {                  /* MACRO: the step's macros */
            static const char *const MN[4] = {"MUTATE", "MOVE", "BREAK", "CUTOFF"};
            for (k = 0; k < 4u; k++) { *put_sgn(t, orbp.mac[k][s]) = 0; kb(k, MN[k], t, orbp.mac[k][s]); }
        } else if (l == LO_PITCH) {             /* PITCH: XPOS A, XPOS B, the LOOP's, the FREEZE's (semitones) */
            *put_xp(t, orbp.xa[s]) = 0; kb(0, "XPOS A", t, orbp.xa[s] * 99 / 24);
            *put_xp(t, orbp.xb[s]) = 0; kb(1, "XPOS B", t, orbp.xb[s] * 99 / 24);
            for (k = 0; k < 2u; k++) {
                int32_t v = sd_orb_tail(&orbp, k, s);
                if (v) *put_sgn(t, v) = 0; else *put(t, "0") = 0;
                kb(2u + k, k ? "FREEZE" : "LOOP", t, v * 99 / 12);
            }
        } else if (l == LO_LANE) {              /* LANE: DEST 1, LANE 1 (its amount at the step), DEST 2, LANE 2 */
            for (k = 0; k < 2u; k++) {
                kt(2u * k, k ? "DEST 2" : "DEST 1", orbp.dst[k] ? DST_NAME[orbp.dst[k] % SD_MDSTS] : "NONE");
                p = put_sgn(t, orbp.lane[k][s]); *p++ = '%'; *p = 0;
                if (!orbp.dst[k]) kt(2u * k + 1u, k ? "LANE 2" : "LANE 1", "--");
                else kb(2u * k + 1u, k ? "LANE 2" : "LANE 1", t, orbp.lane[k][s] * 99 / 100);
            }
        } else {                                /* the step: SEQ A, SEQ B, LOOPS */
            for (k = 0; k < 2u; k++) {
                if (orbp.pat[k][s]) *put_place(t, 2u, orbp.pat[k][s] - 1u) = 0; else *put(t, "--") = 0;
                kt(k, k ? "SEQ B" : "SEQ A", t);
            }
            k0(2);
            *put_u(t, SD_ORB_LOOPS(&orbp, s)) = 0; kx(3, "LOOPS", t, (SD_ORB_LOOPS(&orbp, s) - 1u) * 99u / 7u);
        }
        break;
    }
    case PAGE_BLAST: {                          /* BODY TUNE DECAY PUNCH BOOM; TONE SWEEP CLICK DRIVE SUB; HIT
                                                   RING SCATTER DUCK LEVEL; SEND DIST D-SEND R-SEND PAN; TRACK
                                                   LENGTH DIV FIRE FOLLOW */
        static const char *const FIRE_NAME[SD_BFS] = {"STEPS", "1/4", "1/8", "RADAR", "SEQ A", "SEQ B"};
        static const char *const FOL_NAME[SD_BWS] = {"OFF", "ROOT A", "ROOT B", "NOTE A", "NOTE B"};
        const SetBl *d = &set.bl;
        uint32_t k;
        if (l == LB_STEP) {                     /* the step SELECT picks (framed in the rounds) */
            const BlStep *st = &d->st[bl_at(0)];
            int32_t pit = st->pit - 12, n = d->v[SD_BL_TUNE] + pit;
            k_pct(0, "VEL", st->vel);
            p = t;
            if (pit) { p = put_sgn(p, pit); *p++ = ' '; }
            p = put_note(p, (uint32_t)(n < 15 ? 15 : n > 69 ? 69 : n)); *p = 0;
            kb(1, "PITCH", t, pit * 99 / 12);
            k_pct(2, "PROB", st->prob);
            t[0] = 'X'; t[1] = (char)('1' + st->roll); t[2] = 0; kx(3, "ROLL", t, st->roll * 33u);
            for (k = 0; k < 4u; k++)
                if (set.bl_fire != SD_BF_STEPS) kgrey(k, "FIRE IS NOT STEPS");
                else if (!st->on) kgrey(k, "STEP OFF: GLO + ITS KEY");
            break;
        }
        if (l == LB_TRACK) {
            k_track(0);
            for (k = 0; k < 2u && set.bl_fire != SD_BF_STEPS; k++) kgrey(k, "FIRE IS NOT STEPS");
            kt(2, "FIRE", FIRE_NAME[set.bl_fire % SD_BFS]);
            if (set.bl_fire == SD_BF_RADAR && !SD_TUR_ON(&pat)) kgrey(2, "RADAR OFF: EDIT ON RADAR");
            kt(3, "FOLLOW", FOL_NAME[d->follow % SD_BWS]);
            break;
        }
        if (l == LB_IMPACT) {                   /* RING (its time to -40 dB), SCATTER, DUCK, LEVEL */
            uint32_t v = d->x[SD_BI_RING];
            if (v) p = put_ms(t, 54u + v * 28u / 100u); else p = put(t, "OFF");
            *p = 0;
            kx(0, "RING", t, v * 99u / 100u);
            k_pct(1, "SCATTER", d->x[SD_BI_SCATTER]);
            k_pct(2, "DUCK", d->duck);
            k_pct(3, "LEVEL", d->level);
            break;
        }
        if (l == LB_SEND) { k_sends(&d->x[SD_BI_DIST], d->pan); break; }
        for (k = 0; k < 4u; k++) {
            uint32_t i = k + (l == LB_TONE ? 4u : 0u);
            int32_t v = d->v[i], lo = SD_BL_MIN[i], hi = SD_BL_MAX[i];
            uint32_t bar = (uint32_t)((v - lo) * 99 / (hi - lo));
            const char *nm = SD_DR_PNAME[SD_DR_KICK][i];
            switch (SD_DR_KIND[SD_DR_KICK][i]) {
            case SD_DK_NOTE: {                  /* (Hz: "46 HZ") */
                uint32_t hz = hz_of(v * 256);
                p = put_hz(t, hz);
                *(hz < 1000u ? put(p, " HZ") : p) = 0;
                kx(k, nm, t, bar);
                break;
            }
            case SD_DK_TIME: *put_ms(t, (uint32_t)v) = 0; kx(k, nm, t, bar); break;
            case SD_DK_SEMI: p = put_u(t, (uint32_t)v); *put(p, " ST") = 0; kx(k, nm, t, bar); break;
            case SD_DK_MAC: p = put_sgn(t, v); *p++ = '%'; *p = 0; kb(k, nm, t, v * 99 / 100); break;
            default: p = put_u(t, (uint32_t)v); *p++ = '%'; *p = 0; kx(k, nm, t, bar); break;
            }
        }
        break;
    }
    case PAGE_NOISE: {                          /* NOISE its DECAY COLOR LEVEL FIRE; SEND; TRACK LENGTH DIV; STEP the
                                                   step SELECT picks */
        static const char *const FIRE_NAME[SD_NFS] = {"LINK", "STEPS", "1/8", "1/16", "RADAR", "SEQ A", "SEQ B"};
        const SetBl *d = &set.bl;
        uint32_t k;
        if (l == LZ_SEND) {                     /* (linked: the kick's sends and PAN take it) */
            k_sends(d->nx, d->npan);
            for (k = 0; k < 4u && !d->nfire; k++) kgrey(k, "LINK: SENT WITH BLAST");
            break;
        }
        if (l == LZ_TRACK) {                    /* (linked: BLAST's) */
            k_track(1);
            for (k = 0; k < 2u; k++) {
                if (!d->nfire) kgrey(k, "LINK: AS BLAST");
                else if (d->nfire != SD_NF_STEPS) kgrey(k, "FIRE IS NOT STEPS");
            }
            k0(2); k0(3);
            break;
        }
        if (l == LZ_STEP) {
            const NsStep *st = &d->ns[bl_at(1)];
            int32_t n = d->nlen + st->len - 32;
            k_pct(0, "VEL", st->vel);
            *put_ms(t, (uint32_t)(n < SD_NL_MIN ? SD_NL_MIN : n > SD_NL_MAX ? SD_NL_MAX : n)) = 0;   /* (as it plays) */
            kb(1, "DECAY", t, (st->len - 32) * 99 / 31);
            p = put_sgn(t, st->col); *p++ = '%'; *p = 0;
            kb(2, "COLOR", t, st->col * 99 / 100);
            t[0] = 'X'; t[1] = (char)('1' + st->roll); t[2] = 0; kx(3, "ROLL", t, st->roll * 33u);
            for (k = 0; k < 4u; k++)
                if (d->nfire != SD_NF_STEPS) kgrey(k, "FIRE IS NOT STEPS");
                else if (!st->on) kgrey(k, "STEP OFF: GLO + ITS KEY");
            break;
        }
        *put_ms(t, d->nlen) = 0;
        kx(0, "DECAY", t, (uint32_t)(d->nlen - SD_NL_MIN) * 99u / (SD_NL_MAX - SD_NL_MIN));
        k = d->x[SD_BI_COLOR];                  /* (a bar from WHITE: down DARK, up BRIGHT) */
        kb(1, "COLOR", k < 45u ? "DARK" : k > 55u ? "BRIGHT" : "WHITE", ((int32_t)k - 50) * 99 / 50);
        k_pct(2, "LEVEL", d->x[SD_BI_NOISE]);
        kt(3, "FIRE", FIRE_NAME[d->nfire % SD_NFS]);
        if (d->nfire == SD_NF_RADAR && !SD_TUR_ON(&pat)) kgrey(3, "RADAR OFF: EDIT ON RADAR");
        if (!d->nfire && !set.bl_on) kgrey(3, "BLAST OFF: EDIT ON BLAST");
        break;
    }
    default:                                    /* SEQ A, B: the layer's (ALGORITHM) */
        if (seq_layer == SL_TOOLS) {            /* RANDOM UNDO CLEAR REC, each a button: lit as it acts, UNDO's dim
                                                   with nothing to take back, CLEAR's while it asks, DUB's ON lit */
            kbt(0, "RANDOM", "ROLL", seq_roll_at && fm1_ms - seq_roll_at < 300u ? 1u : 0u);
            kbt(1, "UNDO", "BACK", seq_back_at && fm1_ms - seq_back_at < 300u ? 1u : seq_has_undo ? 2u : 0u);
            kbt(2, "CLEAR", "CLEAR", seq_clr_at ? 1u : 0u);
            kbt(3, "REC", seq_dub ? "DUB" : set.rec_poly ? "POLY" : "MONO", seq_dub ? 1u : 0u);
        } else if (seq_layer == SL_TRACK) {
            seq_l2_knobs();
        } else if (seq_segmode) {
            uint8_t bd[SD_SEGS + 1u];
            uint32_t sc = sd_seg_bounds(&seqp, bd), g = seq_dseg < sc ? seq_dseg : sc - 1u;
            uint32_t r = seqp.seg_rep[g] < 1u ? 1u : seqp.seg_rep[g];
            *put_u(t, sc) = 0; kt(0, "PARTS", t);
            p = put(t, "x"); *put_u(p, r) = 0; kx(1, "REPEAT", t, (r - 1u) * 33u);
            kt(2, "ORDER", (seqp.seg_skip >> g & 1u) ? "SKIP" : SORDER_NAME[seqp.seg_order[g] % SD_SORDERS]);
            *put_u(t, bd[g + 1u] - bd[g]) = 0; kt(3, "LENGTH", t);
        } else {
            const SdStep *st = &seqp.step[seq_cur];
            if (seq_more) {
                if (st->type == SD_ST_SLIDE) kt(0, "SLIDE", SLIDE_NAME[SD_SLIDE_T(st->ratchet) - 1u]);
                else { p = put(t, "x"); *put_u(p, st->ratchet < 1u ? 1u : st->ratchet) = 0; kt(0, "RATCHET", t); }
                p = put_u(t, SD_PROB(st)); *p++ = '%'; *p = 0; kx(1, "PROB", t, SD_PROB(st) * 99u / 100u);
                {                               /* the note heard here: where it starts, how many steps it holds */
                    int32_t s0 = sd_note_at(&seqp, seq_cur);
                    if (s0 < 0) { k0(2); k0(3); }
                    else {
                        uint32_t l = sd_note_len(&seqp, (uint32_t)s0);
                        *put_u(put(t, "STEP "), (uint32_t)s0 + 1u) = 0; kt(2, "MOVE", t);
                        p = put_u(t, l); *put(p, l == 1u ? " STEP" : " STEPS") = 0; kt(3, "LENGTH", t);
                    }
                }
            } else {                            /* (a TIE: the note it holds, seq_heard) */
                const SdStep *hs = st->type == SD_ST_TIE ? seq_heard(&seqp, seq_cur) : st;
                *put_note(t, hs->note) = 0; kt(0, "NOTE", t);
                *put_u(t, hs->vel) = 0; kx(1, "VEL", t, hs->vel * 99u / 127u);
                p = put_u(t, st->gate); *p++ = '%'; *p = 0; kx(2, "GATE", t, st->gate * 99u / SD_GATE_MAX);
                kt(3, "TYPE", TYPE_SHOWN[type_shown(st)]);
            }
        }
        break;
    }
}
static uint32_t page_off(void);
static uint32_t kn_hot_zone(const Kn *k)        /* a knob whose top turns the sound ugly: its scale's end red */
{
    static const char *const HOT[] = {"DRIVE", "FDBK", "RES", "GAIN"};
    uint32_t i, j;
    if (!k->nm) return 0;
    for (i = 0; i < sizeof HOT / sizeof HOT[0]; i++) {
        for (j = 0; HOT[i][j] && k->nm[j] == HOT[i][j]; j++) ;
        if (!HOT[i][j] && !k->nm[j]) return 1;
    }
    return 0;
}
static const char *off_why(void)                /* an engine off: what a turn of its knobs says (2026-11-26) */
{
    static const char *const NM[PAGES] = {"NAV", "REACTOR", "DISTROY", "SPACE", "RADAR", "MACROS", "SEQ", "ENV", "FILTER",
                                       "ARP", "ORBIT", "TIME", "LOOPER", "SETUP", "BLAST", "SUB", "NOISE"};
    static char s[32] SD_POOLED;
    char *p = put(s, NM[page]);
    p = put(p, page == PAGE_LOOP ? " OFF: EDIT ARMS IT" : " OFF: EDIT TURNS IT ON");
    *p = 0;
    return s;
}
static void draw_knobs(void)
{
    uint32_t i, off = page_off();
    uint16_t cn = off ? C_OFF : C_ICE_D, cv = off ? C_ICE_D : C_ICE, cb = off ? C_OFF : C_ICE;
    knobs_of();
    if (off) for (i = 0; i < 4u; i++) if (kn[i].nm && !kn_why[i]) kgrey(i, off_why());   /* (its knobs still set it) */
    cv_begin(240, H_KNOB, C_BG);
    for (i = 0; i < 4u; i++) {
        const Kn *k = &kn[i];
        int32_t x = (int32_t)i * 60, cx = x + 30;
        uint32_t g = off || kn_why[i];          /* (an engine off, or this knob not heard now: grey) */
        cn = g ? C_OFF : C_ICE_D; cv = g ? C_ICE_D : C_ICE; cb = g ? C_OFF : C_ICE;
        enum { VY = UI_V2 ? 15 : 17, TY = UI_V2 ? 29 : 42, LY = UI_V2 ? 32 : 45, PY = UI_V2 ? 27 : 37, PH = UI_V2 ? 6 : 9,
               BAR = UI_V2 ? 32 : 0 };      /* (UI_V2: the scale a bar, 2 rows: dark off, light on) */
        if (i) cv_line(x, UI_V2 ? 15 : 18, x, (int32_t)H_KNOB - (UI_V2 ? 2 : 4), C_GRID);   /* (under the names: seven
                                                   letters fit) */
        if (!k->nm) continue;                  /* (no knob there: nothing) */
        cv_text(cx - text_w(&FONT_S, k->nm) / 2, 0, &FONT_S, k->nm, cn);
        if (k->kind == KN_BTN) { btn(x + 4, VY, 52, k->v, (uint32_t)k->bar); continue; }   /* (TOOLS: a button) */
        cv_text(cx - text_w(&FONT_S, k->v) / 2, VY, &FONT_S, k->v, k->hot ? C_RED : cv);
        if (UI_V2 && (k->kind == KN_UNI || k->kind == KN_BI)) {   /* a bar: dark, lit to the value (from the middle:
                                                   a bipolar one); its top end red where the sound turns ugly */
            int32_t px = k->kind == KN_UNI ? cx - 22 + k->bar * 44 / 99 : cx + k->bar * 22 / 99, a = k->kind == KN_BI ? (px < cx ? px : cx) : cx - 22,
                    b = k->kind == KN_BI ? (px < cx ? cx : px) : px, hz = kn_hot_zone(k) ? cx - 22 + 35 : 999, xx;
            for (xx = cx - 22; xx <= cx + 22; xx++) {
                uint32_t lit = xx >= a && xx <= b && (k->kind != KN_BI || xx != cx || px == cx);
                uint16_t c = lit ? (xx >= hz ? C_RED : g ? C_ICE_D : C_ICE) : (xx >= hz ? C_RED_D : g ? C_GRID : C_OFF);
                cv_rect(xx, BAR, 1, 2, c);
            }
            if (k->kind == KN_BI) cv_rect(cx, BAR - 2, 1, 2, C_ICE_D);   /* (the middle) */
        } else if (k->kind == KN_UNI || k->kind == KN_BI) {   /* a printed scale (eleven ticks, the middle and the ends
                                                   long), filled to the value, its pointer there */
            int32_t t, px = k->kind == KN_UNI ? cx - 22 + k->bar * 44 / 99 : cx + k->bar * 22 / 99;
            for (t = 0; t <= 10; t++) cv_rect(cx - 22 + t * 44 / 10, TY, 1, t % 5 ? 2 : 4, UI_V2 && t >= 8 && kn_hot_zone(k) ? C_RED_D : C_ICE_D);
            cv_rect(cx - 22, LY, 45, 1, C_GRID);
            if (UI_V2 && kn_hot_zone(k)) cv_rect(cx - 22 + 35, LY, 10, 1, C_RED_D);   /* (the hot zone, printed) */
            if (k->kind == KN_BI) cv_rect(k->bar < 0 ? px : cx, LY - 1, k->bar < 0 ? cx - px : px - cx, 2, cb);
            else cv_rect(cx - 22, LY - 1, px - cx + 22, 2, cb);
            cv_box(px - 1, PY, 3, PH, g ? C_OFF : C_ICE);
        }
    }
}

/* ---- the pictures, 240 x 104 (H_PIC) */
static int32_t gx(int32_t m256, int32_t x0, int32_t w)   /* MIDI x 256 -> a graph's column, the Reactor's range */
{
    return x0 + (m256 - SD_R_LO * 256) * w / ((SD_R_HI - SD_R_LO) * 256);
}
static void adsr(const uint8_t *ev, int32_t x0, int32_t w, int32_t y0, int32_t h, uint16_t c)   /* a shape */
{
    int32_t yb = y0 + h, top = y0 + 2, sus = yb - (int32_t)(ev[2] * (uint32_t)(yb - top) / 127u), q = w / 4;
    int32_t wa = 2 + (int32_t)ev[0] * q / 127, wd = 2 + (int32_t)ev[1] * q / 127, wr = 2 + (int32_t)ev[3] * q / 127;
    int32_t xs = x0 + wa + wd, xr = x0 + w - 1 - wr;
    cv_line(x0, yb, x0 + wa, top, c);
    cv_line(x0 + wa, top, xs, sus, c);
    cv_line(xs, sus, xr, sus, c);
    cv_line(xr, sus, x0 + w - 1, yb, c);
}

static uint32_t nav_play(void)                  /* the banks in play now: MONO's mix at X / Y (a sixteenth or more);
                                                   DUO, POLY: the bank(s) the next note gets, and the voices' sounding */
{
    uint32_t b, k, m = 0, t1;
    if (eng.mode_on == SD_MODE_MONO) {
        for (b = 0; b < SD_BANKS; b++) if (eng.wn[b] > 2048) m |= 1u << b;
        return m;
    }
    t1 = sd_bank_rank(&eng, 0xFFu) & 3u;
    m = 1u << t1;
    if (eng.mode_on == SD_MODE_DUO) m |= 1u << (sd_bank_rank(&eng, t1) & 3u);
    for (k = 0; k < eng.nvoices && k < 4u; k++) {
        const SdVoice *v = &eng.voice[k];
        if (!v->gate && v->amp < 64) continue;
        if (eng.mode_on == SD_MODE_POLY) m |= 1u << (eng.bank[k].src & 3u);
        else if (k < 2u) m |= 1u << (eng.bank[2u * k].src & 3u) | 1u << (eng.bank[2u * k + 1u].src & 3u);
    }
    return m;
}
static char *put_secs(char *p, uint32_t ms)     /* "40 MS", "1.5 S" */
{
    if (ms < 1000u) return put(put_u(p, ms), " MS");
    p = put_u(p, ms / 1000u); *p++ = '.'; *p++ = (char)('0' + ms % 1000u / 100u);
    return put(p, " S");
}
/* ROUTING and GEN that always play (else NAV often goes silent, or hardly a sound: 13 of 29 patches have XM at 0
 * and 66 of 116 banks an oscillator at 0): each detent works from the bank as the list found it
 * (rt_snap: turning back gives it back, nothing drifts); the carriers keep its power (a routing that leaves one
 * carrier where there were four plays it as loud; one at 0 gets its share), a modulator at 0 opens at 30, and XM at
 * 0 comes up to 30 when there are modulators to hear; a set of harmonics (ALL .. the chords) opens the ones at 0 */
static uint32_t rt_snap_b = 99u;
static uint16_t rt_xm;                          /* XM as the snapshot found it (ROUTING may raise it: turning back gives
                                                   it back) */
static uint8_t rt_kind;                         /* the snapshot's list: DL_ALG or DL_GEN */
static uint32_t rt_sum;                         /* what the last detent left, the bank and XM */
static uint32_t rt_hash(void)
{
    const uint8_t *b = (const uint8_t *)&pat.bank[ebank & 3u];
    uint32_t h = 2166136261u ^ pat.xm, i;
    for (i = 0; i < sizeof(SdBankPatch); i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
static uint32_t rt_valid(void) { return rt_snap_b == ebank && rt_hash() == rt_sum; }
static void rt_take(uint32_t kind)              /* a detent: from the snapshot while nothing else has changed the bank
                                                   or XM since the last one, the list closed or not (so turning back
                                                   gives the sound back, XM not left at 30); else from the bank as it
                                                   is now */
{
    if (rt_kind == kind && rt_valid()) return;
    rt_snap = pat.bank[ebank & 3u]; rt_snap_b = ebank; rt_xm = pat.xm; rt_kind = (uint8_t)kind;
}
static uint32_t car_q(const SdBankPatch *bp)    /* the root of the carriers' power, the levels >> 4: carriers on the
                                                   same harmonic and fine tune add as one (in phase), the others in
                                                   power */
{
    uint32_t k, j, s = 0, done = 0;
    for (k = 0; k < SD_OPS; k++) {
        uint32_t a = 0;
        if (bp->osc[k].role != SD_ROLE_C || done >> k & 1u) continue;
        for (j = k; j < SD_OPS; j++)
            if (bp->osc[j].role == SD_ROLE_C && bp->osc[j].harm == bp->osc[k].harm && bp->osc[j].fine == bp->osc[k].fine) {
                a += bp->osc[j].level >> 4; done |= 1u << j;
            }
        s += a * a;
    }
    return SD_FAR(sd_isqrt)(s);
}
static void bank_power_to(SdBankPatch *bp, uint32_t q)   /* the carriers scaled to that power; none sounding: an equal
                                                   share each */
{
    static const uint8_t SH[5] = {0, 255, 181, 148, 128};   /* (256 / sqrt(n)) */
    uint32_t k, n = 0, c = car_q(bp);
    for (k = 0; k < SD_OPS; k++) n += bp->osc[k].role == SD_ROLE_C;
    if (!q || !n) return;
    for (k = 0; k < SD_OPS; k++)
        if (bp->osc[k].role == SD_ROLE_C) {
            uint32_t l = c ? bp->osc[k].level * q / c : q * SH[n] / 16u;
            bp->osc[k].level = (uint16_t)(l > 65535u ? 65535u : l);
        }
}
static uint32_t snap_q(void)                    /* the power to keep: the bank's carriers as found, else its loudest */
{
    uint32_t k, q = car_q(&rt_snap), mx = 0;
    if (q) return q;
    for (k = 0; k < SD_OPS; k++) if (rt_snap.osc[k].level > mx) mx = rt_snap.osc[k].level;
    return (mx ? mx : 45000u) >> 4;
}
static void routing_apply(uint32_t a)           /* routing a on the edited bank, from rt_snap */
{
    SdBankPatch *bp = &pat.bank[ebank & 3u];
    uint32_t k, mods = 0, q = snap_q(), own = 1;
    *bp = rt_snap;
    pat.xm = rt_xm;
    for (k = 0; k < SD_OPS; k++) own &= rt_snap.osc[k].role == sd_role_of(SD_ALGO[a % SD_ALGOS][k]);
    if (own) { rt_sum = rt_hash(); return; }    /* (back to where it began: the bank as it was, XM too) */
    uint32_t mx = 0;
    for (k = 0; k < SD_OPS; k++) {
        bp->osc[k].role = sd_role_of(SD_ALGO[a % SD_ALGOS][k]);
        if (bp->osc[k].role != SD_ROLE_C) { mods = 1; if (!bp->osc[k].level) bp->osc[k].level = 19661; }
        else if (bp->osc[k].level > mx) mx = bp->osc[k].level;
    }
    for (k = 0; k < SD_OPS; k++)                /* (a carrier at 0 its share: as loud as the loudest, then all to q) */
        if (bp->osc[k].role == SD_ROLE_C && !bp->osc[k].level) bp->osc[k].level = (uint16_t)(mx ? mx : 45000u);
    bank_power_to(bp, q);
    if (mods && sd_clamp16((int32_t)pat.xm + 2 * (int32_t)bp->xm) == 0) { pat.xm = 19661; msg("XM 30: MODULATORS HEARD"); }
    rt_sum = rt_hash();
}
static void gen_apply(uint32_t g)               /* generator g on the edited bank, from rt_snap */
{
    SdBankPatch *bp = &pat.bank[ebank & 3u];
    uint32_t k, mx = 0, q;
    if (g >= 4u + SD_CHORDS) { sd_gen(&pat, ebank, g, &gen_seed); rt_sum = rt_hash(); return; }   /* (CPY: the bank to
                                                   the others) */
    q = car_q(&rt_snap);
    *bp = rt_snap;
    sd_gen(&pat, ebank, g, &gen_seed);
    for (k = 0; k < SD_OPS; k++) if (bp->osc[k].level > mx) mx = bp->osc[k].level;
    for (k = 0; k < SD_OPS; k++) if (!bp->osc[k].level) bp->osc[k].level = (uint16_t)(mx ? mx : 45000u);
    if (q) bank_power_to(bp, q);
    rt_sum = rt_hash();
}
static uint32_t bank_xm(uint32_t b)             /* the bank's XM now (the matrix's too): its modulators heard */
{
    return sd_clamp16((int32_t)eng.patch.xm + 2 * (int32_t)pat.bank[b & 3u].xm) > 0;
}
static int32_t nav_px(int32_t cx, int32_t R, uint32_t x, uint32_t y)   /* (halved before R: (x + y - 65535) x R folded
                                                   to a constant in the chip ROM's range at R 51, the build's check) */
{
    return cx + ((((int32_t)x + (int32_t)y - 65535) >> 1) * R >> 15);
}
static int32_t nav_py(int32_t cy, int32_t R, uint32_t x, uint32_t y) { return cy + (((int32_t)x - (int32_t)y) * R >> 16); }
static void pic_course(int32_t lit)             /* NAV's COURSE layer: the round as a line in time, a tick a point (its
                                                   number over it, the one SELECT is on red), the legs as long as their
                                                   times; ON: held at 4; LOOP: back to 1; the red line where it is */
{
    enum { X0 = UI_V2 ? 132 : 116, X1 = 228, Y = H_PIC / 2 - 8 };
    uint32_t k, legs = SD_COURSE_MODE(&pat) == SD_COURSE_LOOP ? 4u : 3u, tot = 0, at[5], r = SD_COURSE_ROUND(&pat);
    int32_t xs[5];
    uint16_t cl = lit ? C_ICE : C_OFF, cd = lit ? C_ICE_D : C_OFF;
    char s[16], *p;
    for (k = 0, at[0] = 0; k < legs; k++) at[k + 1u] = at[k] + sd_course_ms(&pat, eng.tempo_q8 >> 6, k);   /* (as it
                                                   plays) */
    tot = at[legs];
    cv_line(X0, Y, X1, Y, cd);
    {                                           /* (each tick 12 px from the last at least, the numbers apart) */
        int32_t lim = X1;
        for (k = 0; k <= legs; k++) xs[k] = X0 + (int32_t)((uint32_t)at[k] * (X1 - X0) / (tot ? tot : 1u));
        for (k = 1; k <= legs; k++) if (xs[k] < xs[k - 1u] + 12) xs[k] = xs[k - 1u] + 12;
        for (k = legs + 1u; k-- > 0u; lim -= 12) if (xs[k] > lim) xs[k] = lim;
    }
    for (k = 0; k <= legs; k++) {
        int32_t x = xs[k];
        uint32_t pt = k < 4u ? k : 0u;          /* (LOOP's end: point 1 again) */
        uint16_t c = pt == ecell ? (lit ? C_RED : C_RED_D) : cl;
        cv_rect(x, Y - 6, 1, 13, c);
        if (pt == ecell && k < 4u) cv_box(x - 2, Y - 2, 5, 5, c);
        s[0] = (char)('1' + pt); s[1] = 0;
        cv_text(x - 3, Y - 26, &FONT_S, s, c);
    }
    if (SD_COURSE_MODE(&pat) == SD_COURSE_LOOP) {   /* back round: under the line, from the end to the start */
        cv_line(X1, Y + 8, X1, Y + 14, cd); cv_line(X1, Y + 14, X0, Y + 14, cd); cv_line(X0, Y + 14, X0, Y + 8, cd);
        cv_line(X0 - 3, Y + 11, X0, Y + 8, cd); cv_line(X0 + 3, Y + 11, X0, Y + 8, cd);
    } else cv_text(X1 - 30, Y + 10, &FONT_S, "HOLD", cd);
    if (lit && eng.course_run) {                /* where it is now */
        uint32_t sg = eng.course_seg & 3u, f = eng.course_ph >> 10;   /* (0..1023 through the leg) */
        int32_t x = sg < legs ? xs[sg] + (int32_t)((uint32_t)(xs[sg + 1u] - xs[sg]) * f >> 10) : xs[legs];
        cv_rect(x, Y - 10, 1, 21, C_RED);
    }
    p = put(s, "ROUND ");
    if (r && r < SD_ROUNDS) p = put(p, ROUND_NAME[r]); else p = put_secs(p, at[legs]);
    *p = 0;
    cv_text(X0, Y + 26, &FONT_S, s, cd);
}
static void cv_brackets(int32_t x, int32_t y, int32_t w, int32_t h, int32_t n, uint16_t c)   /* a HUD's corners */
{
    cv_line(x, y, x + n, y, c); cv_line(x, y, x, y + n, c);
    cv_line(x + w - 1 - n, y, x + w - 1, y, c); cv_line(x + w - 1, y, x + w - 1, y + n, c);
    cv_line(x, y + h - 1 - n, x, y + h - 1, c); cv_line(x, y + h - 1, x + n, y + h - 1, c);
    cv_line(x + w - 1, y + h - 1 - n, x + w - 1, y + h - 1, c); cv_line(x + w - 1 - n, y + h - 1, x + w - 1, y + h - 1, c);
}
static int32_t iabs(int32_t v) { return v < 0 ? -v : v; }
static void cv_dither(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* a light fill: every other pixel */
{
    int32_t i, j;
    for (j = 0; j < h; j++) for (i = (x + y + j) & 1; i < w; i += 2) cv_pset(x + i, y + j, c);
}
static int32_t db_h(int32_t q15, int32_t h)     /* a level (Q15) as a height on a 48 dB scale: 0 dB h, -48 dB 0 */
{
    int32_t e = 0, f;
    if (q15 <= 0) return 0;
    while (q15 < 16384 && e < 9) { q15 <<= 1; e++; }   /* (an octave of level, 6 dB, a step) */
    f = (q15 - 16384) * 8 / 16384;              /* (the step's eighths, roughly) */
    e = 56 - e * 8 + f;                         /* (full scale 63, -6 dB 56, ... -48 dB 0) */
    return e <= 0 ? 0 : h * (e > 64 ? 64 : e) / 64;
}
static void cv_dash(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* 3 on, 2 off */
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = iabs(dx) > iabs(dy) ? iabs(dx) : iabs(dy), i;
    if (!n) { cv_pset(x0, y0, c); return; }
    for (i = 0; i <= n; i++) if (i % 5 < 3) cv_pset(x0 + dx * i / n, y0 + dy * i / n, c);
}
static void cv_halo(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, uint32_t a)   /* a line's glow: the
                                                   pixels round it blended */
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = iabs(dx) > iabs(dy) ? iabs(dx) : iabs(dy), i;
    for (i = 0; i <= n; i++) {
        int32_t x = n ? x0 + dx * i / n : x0, y = n ? y0 + dy * i / n : y0;
        cv_blend(x - 1, y, c, a); cv_blend(x + 1, y, c, a); cv_blend(x, y - 1, c, a); cv_blend(x, y + 1, c, a);
    }
}
static void cv_arrow(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* a small head halfway, its way */
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = iabs(dx) > iabs(dy) ? iabs(dx) : iabs(dy);
    int32_t mx = (x0 + x1) / 2, my = (y0 + y1) / 2, bx, by, px, py;
    if (n < 6) return;
    bx = mx - dx * 4 / n; by = my - dy * 4 / n; px = -dy * 3 / n; py = dx * 3 / n;
    cv_line(mx, my, bx + px, by + py, c); cv_line(mx, my, bx - px, by - py, c);
}
static void cv_poly(const int32_t *px, const int32_t *py, uint32_t n, uint16_t c, uint32_t lit)   /* a trace through n
                                                   points; lit: a soft glow round it */
{
    uint32_t i;
    for (i = 1; i < n; i++) {
        if (lit) cv_halo(px[i - 1u], py[i - 1u], px[i], py[i], c, 1u);
        cv_line(px[i - 1u], py[i - 1u], px[i], py[i], c);
    }
}
/* NAV's picture (a starship's screen meets a synth, the field its main element). Left, the field as a scope, the
 * picture's whole height: the four banks'
 * diamond, its edges bearing scales, the half dotted, a crosshair, HUD corners, X and Y read out; the banks' mix in it
 * (POLY: the quarter of the bank the next note gets), COURSE's points and its way (arrows), X / Y a reticle with its
 * trail; A..D beacons on the corners, lit red in play, an outline if they can sound, dark if silent, the edited one
 * framed, a lamp by each a voice playing it. Right, the edited bank's four oscillators as rows, the one SELECT is on
 * framed: its role a key (a carrier heard lit), the harmonic, the level's lamps on a scale, the fine tune; on the
 * left what modulates what as circuit traces: each its own, straight with 2 px bends, out of a row's lower pad
 * into its own way in on the side of what it feeds (the shortest highest), the longer further out, none joining or
 * crossing, one feeding nothing to an open pad; the carriers into a trunk (a via each) to /// and OUT, a slanted
 * tab (lit: it sounds; dark red: not in play now; out: silent). COURSE's layer: its round in time there instead */
static void pic_nav(void)
{
    enum { FB = UI_V2 ? 120 : 104, CX = FB / 2, CY = FB / 2, R = UI_V2 ? 51 : 43, RX = UI_V2 ? 136 : 121,
           RW = 225 - RX, RH = UI_V2 ? 26 : 22, RB = RH - 2, BUS = 232, OY = H_PIC - 16,
           HX = UI_V2 ? 14 : 17, LX0 = UI_V2 ? 38 : 40, LP = UI_V2 ? 4 : 5 };   /* (the field's box; the rows: their
                                                   left, width, pitch, height, clear of B; the trunk; OUT's row; the
                                                   harmonic's, the lamps' place and pitch) */
    static const int8_t DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};   /* A up, B right, C down, D left */
    static int16_t trx[10] SD_POOLED, tr_y[10] SD_POOLED;   /* (the reticle's last places) */
    static uint32_t trn SD_POOLED;
    int32_t qx[4], qy[4], ptx, pty, cx = CX, cy = CY;
    uint32_t k, b, heard[4], used[4] = {0, 0, 0, 0}, mode = eng.mode_on, play = nav_play(), l = lay(), st, first = 99u, last = 0;
    uint8_t tg[SD_OPS] = {99, 99, 99, 99};      /* (each modulator's: the one it feeds, SD_OPS nothing; 99 a carrier) */
    uint16_t tc[SD_OPS] = {0, 0, 0, 0};
    uint8_t lv[4][SD_OPS];
    char s[12], *p;
    for (b = 0; b < 4u; b++) heard[b] = sd_bank_live(&pat.bank[b], bank_xm(b), lv[b]);
    /* the scope */
    for (k = 0; k < 4u; k++) {
        int32_t ax = cx + DX[k] * R, ay = cy + DY[k] * R, bx = cx + DX[(k + 1u) & 3u] * R, by = cy + DY[(k + 1u) & 3u] * R, t;
        cv_line(ax, ay, bx, by, C_ICE_D);
        for (t = 1; t < 8; t++) {               /* (a bearing an eighth, longer at the half) */
            int32_t x = ax + (bx - ax) * t / 8, y = ay + (by - ay) * t / 8, L = t == 4 ? 4 : 2;
            int32_t sx = cx > x ? 1 : cx < x ? -1 : 0, sy = cy > y ? 1 : cy < y ? -1 : 0;
            cv_line(x + sx, y + sy, x + sx * L, y + sy * L, t == 4 ? C_ICE_D : C_GRID);
        }
        for (t = 0; t <= R / 2; t += 2)         /* (the half, dotted) */
            cv_pset(cx + DX[k] * R / 2 + (DX[(k + 1u) & 3u] - DX[k]) * t, cy + DY[k] * R / 2 + (DY[(k + 1u) & 3u] - DY[k]) * t, C_ICE_D);
    }
    cv_dash(cx - R + 6, cy, cx + R - 6, cy, C_GRID); cv_dash(cx, cy - R + 6, cx, cy + R - 6, C_GRID);
    cv_brackets(0, 0, FB, FB, 6, C_ICE_D);
    if (mode != SD_MODE_POLY) {                 /* each bank's weight along its axis */
        int32_t wa = eng.w[0] * R >> 15, wb = eng.w[1] * R >> 15, wc = eng.w[2] * R >> 15, wd = eng.w[3] * R >> 15;
        qx[0] = cx; qy[0] = cy - wa; qx[1] = cx + wb; qy[1] = cy; qx[2] = cx; qy[2] = cy + wc; qx[3] = cx - wd; qy[3] = cy;
    } else {                                    /* POLY: a bank a note, the one X / Y is nearest: its quarter */
        uint32_t nxt = sd_bank_rank(&eng, 0xFFu) & 3u, pv = (nxt + 3u) & 3u, nx = (nxt + 1u) & 3u;
        qx[0] = cx; qy[0] = cy;
        qx[1] = cx + (DX[nxt] + DX[pv]) * R / 2; qy[1] = cy + (DY[nxt] + DY[pv]) * R / 2;
        qx[2] = cx + DX[nxt] * R; qy[2] = cy + DY[nxt] * R;
        qx[3] = cx + (DX[nxt] + DX[nx]) * R / 2; qy[3] = cy + (DY[nxt] + DY[nx]) * R / 2;
    }
    cv_quad_fill(qx, qy, C_FILL);
    for (k = 0; k < 4u; k++) cv_halo(qx[k], qy[k], qx[(k + 1u) & 3u], qy[(k + 1u) & 3u], C_RED, 2u);
    for (k = 0; k < 4u; k++) cv_line(qx[k], qy[k], qx[(k + 1u) & 3u], qy[(k + 1u) & 3u], C_RED);
    if (SD_COURSE_MODE(&pat)) {                 /* COURSE: its four points and the way between them */
        int32_t px[4], py[4];
        for (k = 0; k < 4u; k++) { px[k] = nav_px(cx, R, pat.cell_x[k], pat.cell_y[k]); py[k] = nav_py(cy, R, pat.cell_x[k], pat.cell_y[k]); }
        for (k = 0; k < 4u; k++) {
            uint32_t j = (k + 1u) & 3u;
            if (k == 3u && SD_COURSE_MODE(&pat) != SD_COURSE_LOOP) break;
            cv_dash(px[k], py[k], px[j], py[j], C_ICE_D); cv_arrow(px[k], py[k], px[j], py[j], C_ICE);
        }
        for (k = 0; k < 4u; k++)
            if (l == LN_COURSE && k == ecell) cv_box(px[k] - 2, py[k] - 2, 5, 5, C_RED);
            else { cv_pset(px[k], py[k] - 2, C_ICE); cv_pset(px[k] - 2, py[k], C_ICE); cv_pset(px[k] + 2, py[k], C_ICE); cv_pset(px[k], py[k] + 2, C_ICE); }
    }
    ptx = nav_px(cx, R, eng.nav_x, eng.nav_y); pty = nav_py(cy, R, eng.nav_x, eng.nav_y);
    {                                           /* the reticle, its trail behind it */
        uint32_t j;
        if (!trn || trx[0] != ptx || tr_y[0] != pty) {
            for (j = 9u; j > 0u; j--) { trx[j] = trx[j - 1u]; tr_y[j] = tr_y[j - 1u]; }
            trx[0] = (int16_t)ptx; tr_y[0] = (int16_t)pty; if (trn < 10u) trn++;
        }
        for (j = 1; j < trn; j++) {
            uint32_t a = j < 4u ? 4u : j < 7u ? 2u : 1u;
            cv_blend(trx[j], tr_y[j], C_ICE, a); cv_blend(trx[j] + 1, tr_y[j], C_ICE, a - 1u); cv_blend(trx[j], tr_y[j] + 1, C_ICE, a - 1u);
        }
        cv_line(ptx - 8, pty, ptx - 3, pty, C_ICE); cv_line(ptx + 3, pty, ptx + 8, pty, C_ICE);
        cv_line(ptx, pty - 8, ptx, pty - 3, C_ICE); cv_line(ptx, pty + 3, ptx, pty + 8, C_ICE);
        cv_rect(ptx - 1, pty - 1, 3, 3, C_ICE);
    }
    p = put_u(put(s, "X"), q99(eng.nav_x)); *p = 0; cv_text(4, 1, &FONT_S, s, C_ICE_D);
    p = put_u(put(s, "Y"), q99(eng.nav_y)); *p = 0; cv_text(FB - 4 - text_w(&FONT_S, s), 1, &FONT_S, s, C_ICE_D);
    if (mode != SD_MODE_MONO)                   /* the voices sounding: the banks they play */
        for (k = 0; k < eng.nvoices && k < 4u; k++) {
            const SdVoice *v = &eng.voice[k];
            if (!v->gate && v->amp < 64) continue;
            if (mode == SD_MODE_POLY) used[eng.bank[k].src & 3u]++;
            else { used[eng.bank[2u * k].src & 3u]++; used[eng.bank[2u * k + 1u].src & 3u]++; }
        }
    for (b = 0; b < 4u; b++) {                  /* the beacons, on the corners */
        int32_t bx = cx + DX[b] * R - 6, by = cy + DY[b] * R - 8, dx = b & 1u ? bx + 1 : bx + 15, dy = b & 1u ? by + 19 : by + 6;
        uint32_t inp = heard[b] && (play >> b & 1u);
        if (by < 1) by = 1;
        if (by > FB - 17) by = FB - 17;
        if (bx < 2) bx = 2;
        s[0] = (char)('A' + b); s[1] = 0;
        if (inp) { cv_box(bx, by, 13, 16, C_RED); cv_halo(bx + 1, by - 1, bx + 11, by - 1, C_RED, 2u); cv_halo(bx + 1, by + 16, bx + 11, by + 16, C_RED, 2u); }
        else { cv_box(bx, by, 13, 16, C_BG); cv_edge(bx, by, 13, 16, heard[b] ? C_ICE_D : C_GRID); }
        cv_text(bx + 3, by + 1, &FONT_S, s, inp ? C_BG : heard[b] ? C_ICE : C_OFF);
        if (b == ebank) cv_frame(bx - 2, by - 2 < 0 ? 0 : by - 2, 17, 20, C_ICE);
        for (k = 0; k < used[b] && k < 4u; k++) cv_box(dx + (int32_t)k * 4, dy, 3, 3, C_ICE);
    }
    if (l == LN_COURSE) { pic_course(SD_COURSE_MODE(&pat) != 0u); cv_brackets(FB + 4, 0, 236 - FB, H_PIC, 6, C_ICE_D); return; }
    for (k = 0; k < SD_OPS; k++) {              /* the rows */
        const SdOscPatch *o = &pat.bank[ebank].osc[k];
        int32_t y = 1 + (int32_t)k * RH, ym = y + RB / 2 - 1, yt = y + (RB - 16) / 2;
        uint32_t seg, n = (o->level * 6u + 32767u) / 65535u, on = lv[ebank][k];
        uint16_t c = !on ? C_OFF : o->role == SD_ROLE_C ? C_ICE : C_ICE_D;
        char rl = o->role == SD_ROLE_S ? 'S' : o->role == SD_ROLE_P ? 'P' : 'C';
        cv_frame(RX, y, RW, RB, k == eosc ? (l == LN_BANK ? C_RED : C_ICE) : C_GRID);
        if (rl == 'C' && on) cv_box(RX + 3, yt, 10, 16, C_ICE); else cv_edge(RX + 3, yt, 10, 16, on ? C_ICE_D : C_GRID);
        s[0] = rl; s[1] = 0;
        cv_text(RX + 5, yt + 1, &FONT_S, s, rl == 'C' && on ? C_BG : c);
        p = put(s, "x"); *put_u(p, o->harm) = 0;
        cv_text(RX + HX, yt + 1, &FONT_S, s, on ? C_ICE : C_OFF);
        for (seg = 0; seg < 6u; seg++) {        /* the level's lamps, a scale under them */
            cv_box(RX + LX0 + (int32_t)seg * LP, yt + 2, LP - 1, 9, seg >= n ? C_GRID : c);
            if (seg < n && on) cv_blend(RX + LX0 + 1 + (int32_t)seg * LP, yt + 1, c, 2u);
        }
        for (seg = 0; seg <= 6u; seg++) cv_rect(RX + LX0 + (int32_t)seg * LP - (seg == 6u ? 1 : 0), yt + 13, 1, seg % 3u ? 1 : 2, C_ICE_D);
        p = s;
        if (o->fine) p = put_sgn(p, o->fine); else *p++ = '0';
        *p = 0;
        cv_text(RX + RW - 3 - text_w(&FONT_S, s), yt + 1, &FONT_S, s, on ? C_ICE_D : C_OFF);
        if (o->role == SD_ROLE_C) {             /* right, 45 degrees down into the trunk, a via there */
            int32_t px[3], py[3];
            px[0] = RX + RW; py[0] = ym; px[1] = BUS - 2; py[1] = ym; px[2] = BUS; py[2] = ym + 2;
            cv_poly(px, py, 3u, c, 0u);
            if (first == 99u) first = (uint32_t)ym + 2u;
            else cv_box(BUS - 1, ym + 1, 3, 3, c);
            last = (uint32_t)ym;
        } else {                                /* a modulator: what it feeds (S the next, P the nearest carrier under it),
                                                   its trace drawn with the others into the same one, below */
            uint32_t t = k + 1u;
            if (o->role == SD_ROLE_P) while (t < SD_OPS && pat.bank[ebank].osc[t].role != SD_ROLE_C) t++;
            tg[k] = (uint8_t)t; tc[k] = c;
        }
    }
    for (k = 0; k < SD_OPS; k++) {              /* the traces (a circuit board: no lump, clear of B, no
                                                   crossings where they meet): each its own, never joining another:
                                                   out of its row's pad, a ring low on the left, 2 px bends,
                                                   down its lane (the longer the further out), into the row it feeds
                                                   with a head, at its own way in (the shortest highest, so a longer
                                                   one passes under where the shorter ended: none cross). One feeding
                                                   nothing: to an open pad */
        int32_t yo = 1 + (int32_t)k * RH + RB - 4, px[6], py[6];
        uint32_t t = tg[k], j, rank = 0;
        if (t == 99u) continue;
        cv_edge(RX - 6, yo - 2, 5, 5, tc[k]);
        if (t >= SD_OPS) {
            px[0] = RX - 6; py[0] = yo; px[1] = RX - 8; py[1] = yo; px[2] = RX - 10; py[2] = yo + 2;
            cv_poly(px, py, 3u, tc[k], 0u);
            cv_edge(RX - 13, yo + 2, 4, 4, tc[k]);
            continue;
        }
        for (j = k + 1u; j < t; j++) rank += tg[j] == t;   /* (shorter ones into the same row, above this one's way in) */
        {
            int32_t lx = RX - 2 - (3 * (int32_t)(t - k) + 3), ye = 1 + (int32_t)t * RH + 4 + 4 * (int32_t)rank;
            px[0] = RX - 6; py[0] = yo; px[1] = lx + 2; py[1] = yo; px[2] = lx; py[2] = yo + 2;
            px[3] = lx; py[3] = ye - 2; px[4] = lx + 2; py[4] = ye; px[5] = RX - 2; py[5] = ye;
            cv_poly(px, py, 6u, tc[k], 0u);
            cv_line(RX - 4, ye - 2, RX - 2, ye, tc[k]); cv_line(RX - 4, ye + 2, RX - 2, ye, tc[k]);
        }
    }
    st = !heard[ebank] ? 0u : play >> ebank & 1u ? 1u : 2u;   /* lit: it sounds; dark red: it would, not in play
                                                   now; out: it is silent */
    (void)last;
    {                                           /* the rail down to OUT */
        uint16_t bc = heard[ebank] ? C_ICE : C_OFF, hc = st == 1u ? C_RED : st ? C_RED_D : C_GRID;   /* (///'s) */
        int32_t r, j;
        if (first != 99u) cv_line(BUS, (int32_t)first, BUS, OY - 1, bc);
        /* OUT a tab, its left end slanted as the patch tab's (8 px over its 16 rows), /// before it at the same slant:
           lit red, it sounds; dark red, it would, not in play now; an outline and the /// dark, it is silent */
        for (j = 0; j < 3; j++) for (r = 0; r < 16; r++) cv_rect(180 + j * 6 + (15 - r) * 8 / 16, OY + r, 3, 1, hc);
        for (r = 0; r < 16; r++) {
            int32_t x0 = 198 + (15 - r) * 8 / 16;
            if (st) cv_rect(x0, OY + r, 239 - x0, 1, st == 1u ? C_RED : C_RED_D);
            else { cv_pset(x0, OY + r, C_ICE_D); if (!r || r == 15) cv_rect(x0, OY + r, 239 - x0, 1, C_ICE_D); }
        }
        if (!st) cv_rect(238, OY, 1, 16, C_ICE_D);
        if (st == 1u) for (k = 0; k < 33u; k++) cv_blend(206 + (int32_t)k, OY - 1, C_RED, 3u);
        cv_text(214, OY + 1, &FONT_S, "OUT", st ? C_BG : C_ICE_D);
    }
}

static void pic_reactor_old(void);
static void pic_dest_old(void);
#if UI_V2
/* ---- the UI round, its second pass: MACROS a circuit board, REACTOR a core, DISTROY a heat chamber */
static void cv_ring(int32_t cx, int32_t cy, int32_t r, uint16_t c, uint32_t a)   /* a circle; a: blended (0 solid) */
{
    uint32_t i, n = 8u + 7u * (uint32_t)(r < 1 ? 1 : r);   /* (a point a pixel of its rim: solid) */
    for (i = 0; i < n; i++) {
        uint32_t ph = i * (0xFFFFFFFFu / n);
        int32_t x = cx + ((r * sd_sine(ph)) >> 15), y = cy - ((r * sd_sine(ph + 0x40000000u)) >> 15);
        if (a) cv_blend(x, y, c, a); else cv_pset(x, y, c);
    }
}
static void pic_chain_v2(void)                  /* MACROS as a circuit board: the five engines as modules on one trace in
                                                   their order, lit when on; one off: the trace jumps round it (dashed:
                                                   bypassed); the trace down to /// and OUT. Under it the players as
                                                   buttons, lit on, blinking while they wait for the one */
{
    const char *const *NM = HOME_NM;
    enum { MY = 10, MH = 30, MW = 38, TY = MY + 15 };
    uint32_t k, on[5];
    int32_t mx[5];
    cv_brackets(0, 0, 240, 62, 6, C_ICE_D);
    for (k = 0; k < 5u; k++) {                  /* (k: the place; chain_at(k) the engine there) */
        uint32_t sw = home_at(chain_at(k), 0);
        on[k] = sw == SW_ON || sw == SW_LOOP || (sw == SW_WAIT && (fm1_ms / 200u) & 1u);
        mx[k] = 6 + (int32_t)k * 46;
    }
    cv_line(1, TY, mx[0] - 1, TY, C_ICE);       /* (in: the voice) */
    for (k = 0; k < 5u; k++) {                  /* the modules, the trace through the lit ones, round the dark ones */
        int32_t x = mx[k], xn = k < 4u ? mx[k + 1u] : 212;
        if (on[k]) {
            cv_frame(x, MY, MW, MH, C_ICE);
            cv_box(x + 3, MY + 3, 7, 7, C_RED);
            cv_text(x + (MW - text_w(&FONT_S, NM[chain_at(k)])) / 2, MY + 13, &FONT_S, NM[chain_at(k)], C_ICE);
            cv_line(x - 1, TY, x, TY, C_ICE);
        } else {
            cv_frame(x, MY, MW, MH, C_GRID);
            cv_edge(x + 3, MY + 3, 7, 7, C_OFF);
            cv_text(x + (MW - text_w(&FONT_S, NM[chain_at(k)])) / 2, MY + 13, &FONT_S, NM[chain_at(k)], C_OFF);
            if (!k || on[k - 1u]) {             /* (round it: the bypass, one over a run of them, dotted, the trace's
                                                   own colour, its dots meeting the legs) */
                uint32_t e = k;
                int32_t i, x1;
                while (e < 4u && !on[e + 1u]) e++;
                x1 = mx[e] + MW + 2;
                for (i = x - 4; i < x1; i += 4) cv_pset(i, MY - 4, C_ICE);
                cv_pset(x1, MY - 4, C_ICE);
                cv_line(x - 4, TY, x - 4, MY - 4, C_ICE); cv_line(x1, MY - 4, x1, TY, C_ICE);
            }
        }
        if (k < 4u && (on[k] || on[k + 1u])) cv_line(x + MW + (on[k] ? 0 : 2), TY, xn - (on[k + 1u] ? 1 : 4), TY, C_ICE);
    }
    {                                           /* the end: down into OUT, NAV's tab and ///: the
                                                   frame's corner, the trace into its top (off: the bypass's leg on
                                                   down) */
        enum { OT = 46 };
        int32_t j, r, xe = mx[4] + MW + (on[4] ? 0 : 2), rx = on[4] ? 233 : xe;
        cv_line(xe, TY, rx, TY, C_ICE); cv_line(rx, TY, rx, OT - 1, C_ICE);
        for (j = 0; j < 3; j++) for (r = 0; r < 16; r++) cv_rect(180 + j * 6 + (15 - r) * 8 / 16, OT + r, 3, 1, C_RED);
        for (r = 0; r < 16; r++) { int32_t x0 = 198 + (15 - r) * 8 / 16; cv_rect(x0, OT + r, 240 - x0, 1, C_RED); }
        cv_text(214, OT + 1, &FONT_S, "OUT", C_BG);
    }
    for (k = 5; k < HOME_N; k++) {              /* the players, four a row: what plays, what is done to the sound */
        uint32_t sw = home_at(k, 0), lit = sw == SW_ON || sw == SW_LOOP || (sw == SW_WAIT && (fm1_ms / 200u) & 1u);
        int32_t i = (int32_t)k - 5, x = 4 + (i % 4) * 59, y = 70 + (i / 4) * 22;
        btn(x, y, 54, NM[k], lit);
    }
}
static void cv_half(int32_t cx, int32_t cy, int32_t r, uint16_t c, uint32_t a)   /* the top half of a circle */
{
    uint32_t i, n = 4u + 4u * (uint32_t)(r < 1 ? 1 : r);
    for (i = 0; i <= n; i++) {
        uint32_t ph = 0xC0000000u + i * (0x80000000u / n);
        int32_t x = cx + ((r * sd_sine(ph)) >> 15), y = cy - ((r * sd_sine(ph + 0x40000000u)) >> 15);
        if (a) cv_blend(x, y, c, a); else cv_pset(x, y, c);
    }
}
static void pic_reactor_v2(void)                /* REACTOR (the UI round): top left the core as a
                                                   half dial, the four
                                                   filters as half rings out from the middle as their pitch, bright as
                                                   their level (a glow with RES), the stages along the arc, the one
                                                   playing lit, POS a needle; top right the stages as a piano roll;
                                                   under them, the width's, the filters now as
                                                   peaks on the frequency scale (100, 1K, 10K) */
{
    enum { CX = 60, CY = 58, RD = 52, EX = 6, EW = 228, EY = 70, EB = 103 };
    static const uint16_t TK[3] = {43 * 256 + 89, 83 * 256 + 54, 123 * 256 + 18};
    static const char *const TN[3] = {"100", "1K", "10K"};
    uint32_t i, k, ns = SD_R_NST(&pat) ? SD_R_NST(&pat) : 1u, pos = eng.r.shown_pos, on = fx_on(SD_FX_REACTOR), live = on && !r_stages, at, dom;
    int32_t span = (SD_R_HI - SD_R_LO) * 256, x, wpx;
    int16_t col[EW];
    if (!react_set(&pat) && !r_stages) { pic_reactor_old(); return; }
    if (!on || r_stages) pos = r_stages ? rst_cur % 6u * 256u : (uint32_t)pat.r_pos * ns / 6u;
    at = pos >> 8; dom = (pos & 255u) < 128u ? at : (at + 1u >= ns ? 0u : at + 1u);
    /* the core */
    cv_brackets(0, 0, 120, 64, 6, C_ICE_D);
    cv_dash(CX - RD, CY, CX + RD, CY, C_GRID);
    for (i = 0; i <= ns; i++) {                 /* the stages along the arc: a tick each, the playing one's arc lit */
        uint32_t ph = 0xC0000000u + i * (0x80000000u / ns), j;
        cv_line(CX + (((RD - 5) * sd_sine(ph)) >> 15), CY - (((RD - 5) * sd_sine(ph + 0x40000000u)) >> 15),
                CX + ((RD * sd_sine(ph)) >> 15), CY - ((RD * sd_sine(ph + 0x40000000u)) >> 15), C_ICE_D);
        if (i == ns) break;
        for (j = 1; j < 20u; j++) {
            uint32_t q = ph + j * (0x80000000u / ns / 20u);
            cv_pset(CX + (((RD - 2) * sd_sine(q)) >> 15), CY - (((RD - 2) * sd_sine(q + 0x40000000u)) >> 15),
                    i == dom ? (on ? C_RED : C_ICE_D) : C_GRID);
        }
    }
    for (k = 0; k < 4u; k++) {                  /* the half rings */
        int32_t p = live ? eng.r.pitch[k] >> 8 : pat.stage[dom % 6u].pitch[k];
        int32_t lv = live ? eng.r.level[k] >> 8 : (int32_t)pat.stage[dom % 6u].level[k], r = 5 + (p - SD_R_LO * 256) * 40 / span;
        uint16_t c = lv > 32768 ? C_ICE : lv > 8192 ? C_ICE_D : C_GRID;
        if (lv <= 0) continue;
        if (r < 4) r = 4;
        if (r > 46) r = 46;
        if (on && pat.r_res > 30000) { cv_half(CX, CY, r - 1, C_RED, 2u); cv_half(CX, CY, r + 1, C_RED, 2u); }
        cv_half(CX, CY, r, on ? c : C_ICE_D, 0u);
    }
    {                                           /* POS: the needle */
        uint32_t ph = 0xC0000000u + pos * (0x80000000u / (ns * 256u));
        cv_line(CX + ((6 * sd_sine(ph)) >> 15), CY - ((6 * sd_sine(ph + 0x40000000u)) >> 15),
                CX + (((RD + 3) * sd_sine(ph)) >> 15), CY - (((RD + 3) * sd_sine(ph + 0x40000000u)) >> 15), on ? C_RED : C_ICE_D);
    }
    cv_box(CX - 2, CY - 2, 5, 5, on ? C_RED : C_ICE_D);
    /* the piano roll */
    cv_brackets(124, 0, 116, 64, 6, C_ICE_D);
    for (i = 0; i < 6u; i++) {
        int32_t xx = 130 + (int32_t)i * 17;
        if (i >= ns) { cv_pset(xx + 6, 32, C_GRID); continue; }
        cv_edge(xx, 4, 14, 56, i == dom ? (on ? C_RED : C_ICE) : r_stages && i == rst_cur % 6u ? C_ICE : C_GRID);
        for (k = 0; k < 4u; k++) {
            int32_t y = 56 - (pat.stage[i].pitch[k] - SD_R_LO * 256) * 48 / span;
            if (!pat.stage[i].level[k]) continue;
            cv_rect(xx + 3, y - 1, 8, 3, i == dom ? (on ? C_RED : C_ICE) : C_ICE_D);
        }
    }
    /* the EQ line: the filters now as peaks, on the frequency scale */
    cv_brackets(0, 66, 240, H_PIC - 66, 6, C_ICE_D);
    wpx = 1 + (int32_t)((uint32_t)(SD_RK[pat.r_res >> 9] >> 8) * 36u >> 16);
    for (x = 0; x < EW; x++) col[x] = 0;
    for (k = 0; k < 4u; k++) {
        int32_t xc = gx(live ? eng.r.pitch[k] >> 8 : pat.stage[dom % 6u].pitch[k], EX, EW);
        int32_t h = (live ? eng.r.level[k] >> 8 : (int32_t)pat.stage[dom % 6u].level[k]) * (EB - EY - 2) / 65536;
        for (x = 0; x < EW; x++) {
            int32_t d = EX + x - xc, y = h * wpx * wpx / (wpx * wpx + d * d);
            if (y > col[x]) col[x] = (int16_t)y;
        }
    }
    for (k = 0; k < 3u; k++) {
        int32_t xx = gx(TK[k], EX, EW);
        if (xx < EX || xx > EX + EW) continue;
        { int32_t yy; for (yy = EY; yy < EB; yy += 3) cv_pset(xx, yy, C_GRID); }
        cv_text(xx - text_w(&FONT_S, TN[k]) / 2, EB + 1, &FONT_S, TN[k], C_ICE_D);
    }
    cv_line(EX, EB, EX + EW - 1, EB, C_GRID);
    for (x = 0; x < EW; x++)
        if (col[x]) {
            cv_dither(EX + x, EB - col[x] + 1, 1, col[x] - 1, on ? C_RED_D : C_GRID);
            if (on) cv_blend(EX + x, EB - col[x] - 1, C_RED, 2u);
            cv_pset(EX + x, EB - col[x], on ? C_RED : C_ICE_D);
        }
}
static void pic_dest_v2(void)                   /* DISTROY as a heat chamber: the four bands on the log-frequency axis,
                                                   each a column of lamps lit to its level now (dB), its DRIVE heat
                                                   from the top; where the level reaches the heat it is red (that is
                                                   where it distorts); the picked band framed red; the splits as walls,
                                                   their Hz under them */
{
    enum { X0 = 6, W = 228, Y0 = 18, ROW = 4 };
    int32_t YB = (int32_t)H_PIC - 16, nr = (YB - Y0) / ROW, xl = -100;
    uint32_t i, k = d_loop ? 4u : dband;
    char t[16];
    if (!dest_set(&pat)) { pic_dest_old(); return; }
    cv_brackets(0, 0, 240, H_PIC, 6, C_ICE_D);
    for (i = 0; i < 4u; i++) {
        int32_t x0 = i ? gx(pat.d_split[i - 1u], X0, W) + 2 : X0, x1 = i < 3u ? gx(pat.d_split[i], X0, W) - 2 : X0 + W - 1;
        int32_t lv = eng.d.on ? eng.d.ef[i] / 256 : -99, lit = lv <= -48 ? 0 : lv >= 0 ? nr : (lv + 48) * nr / 48;
        int32_t heat = (int32_t)pat.d_gain[i] * nr / 65535, r, room = x1 - x0 - 3;
        uint16_t c = i == k ? C_RED : C_ICE_D;
        if (x1 - x0 < 4) continue;
        for (r = 0; r < nr; r++) {              /* r from the bottom; heat counts from the top */
            int32_t y = YB - (r + 1) * ROW + 1, hot = nr - 1 - r < heat;
            if (r < lit) cv_rect(x0 + 1, y, x1 - x0 - 1, ROW - 1, hot ? C_RED : r == lit - 1 ? C_ICE : C_ICE_D);
            else if (hot) cv_dither(x0 + 1, y, x1 - x0 - 1, ROW - 1, nr - 1 - r < heat / 2 ? C_RED : C_RED_D);
            else cv_rect(x0 + 1, y + ROW - 2, x1 - x0 - 1, 1, C_GRID);
        }
        if (i == k) cv_frame(x0 - 1, Y0 - 3, x1 - x0 + 3, YB - Y0 + 5, C_RED);
        *put(t, BAND_NAME[i]) = 0;
        if (text_w(&FONT_S, t) > room + 2) { t[0] = (char)('1' + i); t[1] = 0; }
        if (text_w(&FONT_S, t) <= room + 2) cv_text((x0 + x1 + 1 - text_w(&FONT_S, t)) / 2, 0, &FONT_S, t, c);
    }
    for (i = 0; i < 3u; i++) {                  /* the walls */
        int32_t xs = gx(pat.d_split[i], X0, W), w;
        cv_line(xs, Y0 - 2, xs, YB, C_ICE_D);
        cv_box(xs - 1, Y0 - 3, 3, 3, C_ICE_D);
        *put_hz(t, hz_of(pat.d_split[i])) = 0;
        w = text_w(&FONT_S, t);
        if (xs - w / 2 > xl + 4 && xs + w / 2 < X0 + W) { cv_text(xs - w / 2, YB + 1, &FONT_S, t, C_ICE_D); xl = xs + w / 2; }
    }
    if (d_loop) { cv_box(X0 + W - 44, 0, 44, 16, C_RED); cv_text(X0 + W - 40, 1, &FONT_S, "LOOP", C_BG); }
}
#endif
static void pic_chain(void)                     /* MACROS (as lit panel buttons): the chain in its
                                                   order on top (the black keys
                                                   B1..B5 with GLO), a line between them; the players under it in the
                                                   knobs' columns (the white keys F3..F4); lit on, blinking in at the
                                                   one, an outline off */
{
#if UI_V2
    pic_chain_v2();
    return;
#endif
    const char *const *NM = HOME_NM;
    uint32_t k;
    for (k = 0; k < HOME_N; k++) {
        uint32_t sw = home_at(k, 0), lit = sw == SW_ON || sw == SW_LOOP || (sw == SW_WAIT && (fm1_ms / 200u) & 1u);
        if (k < 5u) {
            int32_t x = 2 + (int32_t)k * 48;
            btn(x, 8, 42, NM[k], lit);
            if (k) cv_line(x - 5, 16, x - 1, 16, C_ICE_D);
        } else btn(4 + (int32_t)((k - 5u) & 3u) * 60, 46 + (int32_t)((k - 5u) >> 2) * 26, 52, NM[k], lit);
    }
    cv_line(4, 36, 236, 36, C_GRID);
}

static void pic_reactor(void)
{
#if UI_V2
    pic_reactor_v2();
#else
    pic_reactor_old();
#endif
}
static void pic_reactor_old(void)                 /* the filters now as peaks across the width; under them the six
                                                   stages as a piano roll: a column each, its four filters notes at
                                                   their pitch, in turn, the one playing red */
{
    enum { X0 = 6, W = 228, SH = 52, SY = 104 - SH, Y0 = 0, H = 104 - SH - 8, SW = W / 6 };
    int32_t x, k, wpx;
    int16_t col[W];
    uint32_t i, ns = SD_R_NST(&pat), pos = eng.r.shown_pos, at = pos >> 8, nx = at + 1u >= ns ? 0u : at + 1u, f = pos & 255u;
    uint32_t dom = f < 128u ? at : nx, sec = f ? (f < 128u ? nx : at) : 99u;
    uint16_t on = fx_on(SD_FX_REACTOR), live = on && !r_stages;   /* (live: the engine's filters now) */
    if (!react_set(&pat) && !r_stages) {        /* never set (the Reactor off in this patch): EDIT sets it */
        cv_text(X0, 34, &FONT_S, "NO STAGES SET YET", C_ICE_D);
        cv_text(X0, 54, &FONT_S, "EDIT: ON, SIX VOWELS", C_ICE_D);
        return;
    }
    if (!on || r_stages) {                      /* (off: the patch's stage at POS, not the engine's last; STAGES: the
                                                   one edited) */
        pos = r_stages ? rst_cur % 6u * 256u : (uint32_t)pat.r_pos * ns / 6u; at = pos >> 8; nx = at + 1u >= ns ? 0u : at + 1u;
        f = pos & 255u;
        dom = f < 128u ? at : nx; sec = f ? (f < 128u ? nx : at) : 99u;
    }
    wpx = 1 + (int32_t)((uint32_t)(SD_RK[pat.r_res >> 9] >> 8) * 36u >> 16);   /* k 2 -> 37 px, k 0.01 -> 1 (on the
                                                   228 px axis: as wide in pitch as on the old 140) */
    for (x = 0; x < W; x++) col[x] = 0;
    for (k = 0; k < 4; k++) {
        int32_t xc = gx(live ? eng.r.pitch[k] >> 8 : pat.stage[dom % 6u].pitch[k], X0, W);
        int32_t h = (live ? eng.r.level[k] >> 8 : (int32_t)pat.stage[dom % 6u].level[k]) * (H - 4) / 65536;
        for (x = 0; x < W; x++) {
            int32_t d = X0 + x - xc, y = h * wpx * wpx / (wpx * wpx + d * d);
            if (y > col[x]) col[x] = (int16_t)y;
        }
    }
    cv_line(X0, Y0 + H, X0 + W - 1, Y0 + H, C_GRID);
    for (x = 0; x < W; x++)
        if (col[x]) {
            cv_rect(X0 + x, Y0 + H - col[x], 1, col[x], on ? C_FILL : C_GRID);
            cv_pset(X0 + x, Y0 + H - col[x], on ? C_RED : C_ICE_D);
        }
    for (i = 0; i < 6u; i++) {                  /* the stages: each its four filters as notes, in turn, high as
                                                   their pitch (a piano roll's rows); past the ones in use only a
                                                   dotted frame */
        int32_t sx = X0 + (int32_t)i * SW;
        uint16_t c = i == dom ? C_RED : i == sec ? C_RED_D : C_GRID;
        if (i >= ns) {
            int32_t d;
            for (d = 0; d < SW - 3; d += 4) { cv_pset(sx + d, SY, C_GRID); cv_pset(sx + d, SY + SH - 1, C_GRID); }
            for (d = 0; d < SH; d += 4) { cv_pset(sx, SY + d, C_GRID); cv_pset(sx + SW - 4, SY + d, C_GRID); }
            continue;
        }
        cv_frame(sx, SY, SW - 3, SH, c);
        for (k = 0; k < 4; k++) {
            int32_t y = SY + SH - 5 - ((int32_t)pat.stage[i].pitch[k] - SD_R_LO * 256) * (SH - 10) / ((SD_R_HI - SD_R_LO) * 256);
            cv_rect(sx + 4 + k * 7, y, 6, 2, pat.stage[i].level[k] ? (i == dom ? C_ICE : C_ICE_D) : C_GRID);
        }
    }
}

static void pic_dest(void)
{
#if UI_V2
    pic_dest_v2();
#else
    pic_dest_old();
#endif
}
static void pic_dest_old(void)                  /* the bands on a log-frequency axis, as tall as their drive: each
                                                   its name (its number where it does not fit), the one ALGORITHM picks red,
                                                   the splits in Hz under it */
{
    enum { X0 = 6, W = 228, Y0 = 18, H = 66 };
    uint32_t i, k = d_loop ? 4u : dband;        /* (LOOP: no band red) */
    int32_t xl = -100;
    char t[16];
    if (!dest_set(&pat)) {                      /* never set (DISTROY off in this patch): EDIT sets it */
        cv_text(X0, 34, &FONT_S, "NO BANDS SET YET", C_ICE_D);
        cv_text(X0, 54, &FONT_S, "EDIT: ON, FOUR BANDS", C_ICE_D);
        return;
    }
    cv_line(X0, Y0 + H, X0 + W - 1, Y0 + H, C_GRID);
    for (i = 0; i < 4u; i++) {
        int32_t x0 = i ? gx(pat.d_split[i - 1u], X0, W) + 1 : X0, x1 = i < 3u ? gx(pat.d_split[i], X0, W) - 1 : X0 + W - 1;
        int32_t h = 3 + (int32_t)pat.d_gain[i] * (H - 4) / 65535, room = x1 - x0 - 3;
        uint16_t c = i == k ? C_RED : C_ICE_D;
        if (x1 <= x0) continue;
        cv_rect(x0, Y0 + H - h, x1 - x0 + 1, h, i == k ? C_RED_D : C_FILL);
        cv_line(x0, Y0 + H - h, x1, Y0 + H - h, c);
        *put(t, BAND_NAME[i]) = 0;               /* (its type: K1 for the picked one) */
        if (text_w(&FONT_S, t) > room + 2) { t[0] = (char)('1' + i); t[1] = 0; }   /* (the number ALGORITHM says) */
        if (text_w(&FONT_S, t) <= room + 2) cv_text((x0 + x1 + 1 - text_w(&FONT_S, t)) / 2, 0, &FONT_S, t, c);   /* (in
                                                   its band's middle, as a section's legend) */
    }
    for (i = 0; i < 3u; i++) {                  /* the splits, their Hz under the axis where they do not touch */
        int32_t xs = gx(pat.d_split[i], X0, W), w;
        cv_line(xs, Y0, xs, Y0 + H, C_ICE_D);
        *put_hz(t, hz_of(pat.d_split[i])) = 0;
        w = text_w(&FONT_S, t);
        if (xs - w / 2 > xl + 4 && xs + w / 2 < X0 + W) { cv_text(xs - w / 2, Y0 + H + 2, &FONT_S, t, C_ICE_D); xl = xs + w / 2; }
    }
    if (d_loop) {                               /* LOOP's layer: its tag over the bands */
        cv_box(X0 + W - 44, 0, 44, 16, C_RED);
        cv_text(X0 + W - 40, 1, &FONT_S, "LOOP", C_BG);
    }
}

#if UI_V2
static void pic_space(void)                     /* SPACE as a bloom and its tail (2026-11-26, the UI round): left, the
                                                   plate as diamonds out to SIZE, as many as DECAY rings, fading out,
                                                   the level in it now filled (FREEZE: red, held); right, the tail
                                                   falling 60 dB along 4 s, T60 marked and read out (FREEZE: flat) */
{
    enum { CX = (int32_t)H_PIC / 2, CY = (int32_t)H_PIC / 2, X0 = (int32_t)H_PIC + 12, X1 = 232, Y0 = 18, Y1 = (int32_t)H_PIC - 14 };
    uint32_t frz = FRZ_SHOWN, n = 3u + (pat.s_decay * 6u >> 16), r, t60 = frz ? 0xFFFFFFFFu : SD_PL_T60[pat.s_decay >> 9];
    int32_t rmax = 18 + (int32_t)(pat.s_size * (uint32_t)(H_PIC / 2 - 26) >> 16), lv = eng.sp.peak > 16384 ? 16384 : eng.sp.peak, x, prev = Y0;
    char s[16], *p;
    cv_brackets(0, 0, H_PIC, H_PIC, 6, C_ICE_D);
    if (lv > 0) {                               /* the level now, inside */
        int32_t rl = rmax * lv / 16384, q[4], w[4];
        q[0] = CX; w[0] = CY - rl; q[1] = CX + rl; w[1] = CY; q[2] = CX; w[2] = CY + rl; q[3] = CX - rl; w[3] = CY;
        cv_quad_fill(q, w, C_FILL);
    }
    for (r = 1; r <= n; r++) {                  /* the rings, fading outward (FREEZE: red, all bright) */
        int32_t rr = rmax * (int32_t)r / (int32_t)n;
        uint16_t c = frz ? (r & 1u ? C_RED : C_RED_D) : r * 3u <= n ? C_ICE : r * 3u <= 2u * n ? C_ICE_D : C_GRID;
        cv_line(CX, CY - rr, CX + rr, CY, c); cv_line(CX + rr, CY, CX, CY + rr, c);
        cv_line(CX, CY + rr, CX - rr, CY, c); cv_line(CX - rr, CY, CX, CY - rr, c);
    }
    cv_rect(CX - 1, CY - 1, 3, 3, C_ICE);
    cv_brackets(H_PIC + 4, 0, 236 - H_PIC, H_PIC, 6, C_ICE_D);
    for (r = 0; r <= 4u; r++) {                 /* the time: a second a tick */
        int32_t xx = X0 + (int32_t)r * (X1 - X0) / 4;
        cv_rect(xx, Y1 + 2, 1, r == 0u || r == 4u ? 5 : 3, C_ICE_D);
    }
    cv_text(X1 - 22, Y1 + 2, &FONT_S, "4 S", C_ICE_D);
    for (x = X0; x <= X1; x++) {                /* the tail: -60 dB at T60 */
        uint32_t ms = (uint32_t)(x - X0) * 4000u / (uint32_t)(X1 - X0);
        int32_t y = frz ? Y0 : Y0 + (int32_t)((uint32_t)(Y1 - Y0) * (ms > t60 ? t60 : ms) / (t60 ? t60 : 1u));
        if (y < Y1) cv_dither(x, y, 1, Y1 - y, C_RED_D);
        if (x > X0) cv_line(x - 1, prev, x, y, frz ? C_RED : C_ICE);
        prev = y;
    }
    cv_line(X0, Y1, X1, Y1, C_GRID);
    if (frz) { cv_box(X1 - 58, 1, 60, 16, C_RED); cv_text(X1 - 54, 2, &FONT_S, "FROZEN", C_BG); }
    else {
        if (t60 < 4000u) { x = X0 + (int32_t)(t60 * (uint32_t)(X1 - X0) / 4000u); cv_line(x, Y0, x, Y1, C_RED_D); }
        p = put_secs(put(s, "T60 "), t60 > 99000u ? 99000u : t60); *p = 0; cv_text(X0, 1, &FONT_S, s, C_ICE_D);
    }
    if (eng.sp_room) { cv_box(4, 1, 44, 16, C_ICE_D); cv_text(8, 2, &FONT_S, "ROOM", C_BG); }
}
#else
static void pic_space(void)                     /* SPACE: the plate's tail (the room's, on one core) */
{
    enum { X0 = 6, W = 228, Y0 = 2, H = 98 };
    uint32_t tail;
    int32_t x, h;
    cv_line(X0, Y0 + H, X0 + W - 1, Y0 + H, C_GRID);
    tail = FRZ_SHOWN ? 0xFFFFFFFFu : SD_PL_T60[pat.s_decay >> 9];   /* T60, ms (FREEZE: for ever) */
    h = (int32_t)(pat.s_rlevel * (uint32_t)(H - 6) >> 16);
    for (x = 0; x < W; x++) {
        int32_t tt = x * 4000 / W, y = tail == 0xFFFFFFFFu ? h : h - (int32_t)((int64_t)h * tt / (int32_t)tail);
        if (y > 0) cv_rect(X0 + x, Y0 + H - y, 1, y, C_FILL);
        if (y > 0) cv_rect(X0 + x, Y0 + H - y, 1, 1, C_RED_D);
    }
    if (FRZ_SHOWN) {                            /* FREEZE: its tag over the tail */
        cv_box(X0 + W - 60, 0, 60, 16, C_RED);
        cv_text(X0 + W - 56, 1, &FONT_S, "FREEZE", C_BG);
    }
    if (eng.sp_room) {                          /* one core: the room plays in the plate's place (no FREEZE there) */
        cv_box(X0, 0, 44, 16, C_ICE_D);
        cv_text(X0 + 4, 1, &FONT_S, "ROOM", C_BG);
    }
}

#endif
#if UI_V2
static void pic_time(void)                      /* TIME as a sonar (2026-11-26, the UI round): the note's ping at the left,
                                                   its echoes along 2 s on the tempo's grid (a bar long, a beat short),
                                                   each as loud as FDBK leaves it; ping-pong: left above the line, right
                                                   under it; mono: both ways; the time read out */
{
    enum { X0 = 10, X1 = 230, AX = (int32_t)H_PIC / 2 - 2, H = (int32_t)H_PIC / 2 - 14 };
    uint32_t i, ms, beat, t, pp = (pat.s_mode & SD_SP_PP) != 0u;
    int32_t x, h, fb;
    char s[16], *p;
    if (pat.s_mode & SD_SP_SYNC)
        ms = sd_space_sync_q8(eng.tempo_q8, sd_sp_div(pat.s_time), 0, dl_lim()) / 11290u;
    else
        ms = sd_sp_ms(pat.s_time);
    fb = (int32_t)((pat.s_fb * 31130u) >> 16);
    h = (int32_t)(pat.s_dlevel >> 1);           /* (the level, Q15; drawn on a 48 dB scale) */
    cv_brackets(0, 0, 240, H_PIC, 6, C_ICE_D);
    beat = (eng.tempo_q8 >> 6) * 1000u / SD_FS;
    for (t = 0, i = 0; beat && t <= 2000u; t += beat, i++) {   /* the grid: a bar a line, a beat a tick */
        x = X0 + (int32_t)(t * (X1 - X0) / 2000u);
        if (!(i & 3u)) { int32_t yy; for (yy = 8; yy < (int32_t)H_PIC - 8; yy += 3) cv_pset(x, yy, C_GRID); cv_rect(x, (int32_t)H_PIC - 8, 1, 5, C_ICE_D); }
        else cv_rect(x, (int32_t)H_PIC - 6, 1, 3, C_GRID);
    }
    cv_dash(X0, AX, X1, AX, C_GRID);
    cv_halo(X0, AX - H, X0, AX + H, C_ICE, 2u);   /* the note */
    cv_line(X0, AX - H, X0, AX + H, C_ICE);
    for (i = 1; ms && i * ms < 2000u && h > 8; i++) {
        uint32_t right = pp && !(i & 1u);
        uint16_t c = right ? C_ICE : C_RED;
        int32_t hh = db_h(h, H);
        x = X0 + (int32_t)(i * ms * (X1 - X0) / 2000u);
        if (hh < 2) break;
        if (!pp || !right) { cv_halo(x, AX - hh, x, AX - 1, c, 2u); cv_line(x, AX - hh, x, AX - 1, c); cv_rect(x - 1, AX - hh - 1, 3, 2, c); }
        if (!pp || right) { cv_halo(x, AX + 1, x, AX + hh, c, 2u); cv_line(x, AX + 1, x, AX + hh, c); cv_rect(x - 1, AX + hh, 3, 2, c); }
        if (!pp) h = (h * fb) >> 15;
        else if (!(i & 1u)) h = (((h * fb) >> 15) * fb) >> 15;
    }
    p = put_secs(s, ms); *p = 0; cv_text(4, 1, &FONT_S, s, C_ICE_D);
    if (pp) { cv_box(196, 1, 40, 16, C_ICE_D); cv_text(200, 2, &FONT_S, "PING", C_BG); }
    if (pp) { cv_text(X1 - 6, AX - 16, &FONT_S, "L", C_RED); cv_text(X1 - 6, AX + 3, &FONT_S, "R", C_ICE); }
    if (dl_lim() == SD_SP_LIM2) cv_text(60, 1, &FONT_S, "LOOPER: 0.5 S", C_ICE_D);
}
#else
static void pic_time(void)                      /* TIME: the echoes falling by FDBK along 2 s */
{
    enum { X0 = 6, W = 228, Y0 = 2, H = 98 };
    uint32_t i, ms;
    int32_t x, h, fb;
    cv_line(X0, Y0 + H, X0 + W - 1, Y0 + H, C_GRID);
    if (pat.s_mode & SD_SP_SYNC)                /* as the engine plays it: the tempo heard, a halving when long */
        ms = sd_space_sync_q8(eng.tempo_q8, sd_sp_div(pat.s_time), 0, dl_lim()) / 11290u;   /* (samples x 256:
                                                   44.1 x 256) */
    else
        ms = sd_sp_ms(pat.s_time);
    fb = (int32_t)((pat.s_fb * 31130u) >> 16);
    h = (int32_t)(pat.s_dlevel * (uint32_t)(H - 6) >> 16);
    if (dl_lim() == SD_SP_LIM2) {               /* the looper armed: it has half the line, the delay 0.5 s at most */
        cv_text(X0 + 2, Y0, &FONT_S, "LOOPER ON: UP TO 0.5 S", C_ICE_D);
        h = (int32_t)(pat.s_dlevel * (uint32_t)(H - 20) >> 16);   /* (the echoes under it) */
    }
    for (i = 1; ms && i * ms < 2000u && h > 1; i++) {   /* (ping-pong: in pairs, left red and right ice, x FDBK^2) */
        uint32_t pp = (pat.s_mode & SD_SP_PP) != 0u;
        x = X0 + (int32_t)(i * ms * W / 2000u);
        cv_line(x, Y0 + H, x, Y0 + H - h, pp && (i & 1u) == 0u ? C_ICE : C_RED);
        if (!pp) h = (h * fb) >> 15;
        else if (!(i & 1u)) h = (((h * fb) >> 15) * fb) >> 15;
    }
}

#endif
/* LOOPER (how a loop is taken, so it shows that it locks to the grid): a tape running past its head on the right,
 * what it records drawn as it comes (each column the loudest of its samples, read from the looper's memory a
 * frame's new ones at a time), the grid it locks to over it (while the tracks play, synced: the master's bars
 * bright, the beats dim), the LENGTH LOOP takes framed with its ends on that grid (the last whole one; the one
 * coming dim). LOOP: the tape stops, the loop it holds red, its head running
 * through. Stopped: no grid, LOOP takes the last LENGTH where it is pressed, a second a mark */
#define LP_COLS 228u
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static uint8_t lp_col[LP_COLS];                 /* each column's loudest, 0..54 (the strip's half height x 2) */
#else
static uint8_t lp_col[LP_COLS] __attribute__((section(".pool")));   /* (in the pool: the RAM's .bss is full) */
#endif
static uint32_t lp_cw, lp_cspc, lp_cn;          /* where the columns reach in the memory; samples a column; the ring */
static uint32_t lp_frz_grid;                    /* LOOP: the grid's time when the tape stopped (its lines stay) */
static uint32_t lp_col_peak(const SdLpMem *L, uint32_t k, uint32_t n)   /* the loudest of n samples from k */
{
    uint32_t i, m = 0, st = n > 64u ? n / 64u : 1u;   /* (64 a column at most: a long LENGTH stays light) */
    for (i = 0; i < n; i += st) {
        int32_t v = sd_lp_get(L, (k + i) % L->n);
        uint32_t a = (uint32_t)(v < 0 ? -v : v);
        if (a > m) m = a;
    }
    m = m * 54u / 16384u;                       /* (Q14: full scale the strip's height) */
    return m > 54u ? 54u : m;
}
static uint32_t lp_near, lp_far, lp_near_est, lp_far_est;   /* the loop's picture: the nearest and farthest the
                                                   matrix has moved its START (half-rate samples back), and as the
                                                   slots say they reach */
static void lp_reach(int32_t *lo, int32_t *hi)  /* the matrix's START (L-START) at its two ends, Q15 as the engine sums
                                                   it: each slot's source over its whole range, its OFFSET on it
                                                   (CHOP's slot among them), RADAR's own DEST; RADAR off: none from it */
{
    int32_t a = 0, b = 0, x, y, o;
    uint32_t k, tur = SD_TUR_ON(&pat) != 0;
    for (k = 0; k < SD_MODS; k++) {
        const SdModSlot *m = &pat.mod[k];
        uint32_t sr = m->src;
        int32_t l, h = 32767;
        if (m->dst != SD_MD_LSTART || !sr || sr >= SD_MSRCS || !m->amt) continue;
        if (!tur && (sr == SD_MS_TUR || sr == SD_MS_TUR1)) continue;
        l = sr == SD_MS_ENV1 || sr == SD_MS_ENV2 || sr == SD_MS_ENV3 || sr == SD_MS_VEL || sr == SD_MS_WHEEL ||
            sr == SD_MS_AFTER || sr == SD_MS_DLOW || sr == SD_MS_DTOP || sr == SD_MS_ECHO || sr == SD_MS_KICK ||
            sr == SD_MS_SNARE || sr == SD_MS_TUR1 ? 0 : -32767;   /* (the sources 0 .. 1; the rest -1 .. 1) */
        o = pat.mod_off[k];
        o = o < -100 ? -100 : o > 100 ? 100 : o;
        if (o) { l = (l * 100 + o * 32767) / (100 + (o < 0 ? -o : o)); h = (h * 100 + o * 32767) / (100 + (o < 0 ? -o : o)); }
        x = (l * m->amt) >> 15; y = (h * m->amt) >> 15;
        a += x < y ? x : y; b += x < y ? y : x;
    }
    if (tur && pat.tur_dst == SD_MD_LSTART && pat.tur_amt) {
        x = (32767 * ((int32_t)pat.tur_amt * 327)) >> 15;
        x = x < 0 ? -x : x;
        a -= x; b += x;
    }
    *lo = a < -32767 ? -32767 : a > 32767 ? 32767 : a;
    *hi = b < -32767 ? -32767 : b > 32767 ? 32767 : b;
}
static uint32_t lp_back(uint32_t db, int32_t m, uint32_t q)   /* START at db (half-rate samples) with the matrix's m
                                                   on it: in whole 16ths of q samples, as sd_lp_start (none past 0) */
{
    int32_t qm = (m * (64 * 192)) >> 15, d;
    qm = qm < 0 ? -((-qm + 96) / 192) : (qm + 96) / 192;
    d = (int32_t)db + qm * (int32_t)q;
    return d > 0 ? (uint32_t)d : 0u;
}
static void pic_loop(void)
{
    enum { X0 = 6, W = 228, SY = 20, SH = UI_V2 ? 72 : 56, SM = SY + SH / 2 };
    SdLpMem L;
    char pd[16], *p;
    uint32_t n = sd_lp_total(&eng), w = eng.sp.lw, ln = (uint32_t)eng.sp.llen >> 8, span, spc, i, k, dd, db, dn, df;
    uint32_t sync = eng.seq_run && eng.seq_len_q8, looping = eng.sp.pon && lp_on;   /* (LENGTH synced always: the
                                                   grid while the tracks play) */
    uint16_t lc = lp_hold ? C_ICE_D : C_RED;    /* (the loop held, LOOPER off: dim, its head going round in time) */
    uint32_t bar = 16u * eng.seq_len_q8 / 512u, beat = 4u * eng.seq_len_q8 / 512u;   /* (half-rate samples) */
    uint32_t now = (looping ? lp_frz_grid : eng.grid_q8) / 512u;   /* the grid's time at the head, half-rate */
    L.a = eng.lpa; L.na = eng.lpa ? eng.lpa_n : 0u; L.b = eng.lpb; L.n = L.na + (eng.lpb ? eng.lpb_n : 0u);
    if (!looping) lp_frz_grid = eng.grid_q8;
    if (n < SD_LP_XF + 64u || L.n != n) {       /* no memory: what it would hold */
        cv_text(X0, SY + 12, &FONT_S, "NO LOOPER MEMORY", C_ICE_D);
        return;
    }
    if (ln < 64u) ln = 64u;
    {                                           /* START: the window that far back (as it plays; else as LOOP would
                                                   take it) */
        uint32_t q = (uint32_t)eng.seq_len_q8 / 512u;   /* (a 16th, half-rate samples) */
        dd = looping ? (uint32_t)eng.sp.pd * 2u : (uint32_t)lp_start * q / 192u;
        if (!looping && lp_grid) dd = (lp_start + 96u) / 192u * q;
        db = looping ? (uint32_t)eng.lp_dk * 2u : dd;   /* (START as its knob has it) */
        if (looping) {                          /* the matrix's START at its two ends (CHOP, RADAR or any source in
                                                   a slot): the frame, which stands while the piece a step plays
                                                   moves in it */
            int32_t lo, hi;
            lp_reach(&lo, &hi);
            dn = lp_back(db, lo, q); df = lp_back(db, hi, q);
            if (dn != lp_near_est || df != lp_far_est) {   /* (a slot, START or the tempo turned: anew) */
                lp_near = lp_near_est = dn; lp_far = lp_far_est = df;
            }
            if (dd > lp_far + 4u) lp_far = dd;  /* (ORBIT's lanes, a moved AMOUNT: as far as it went. The head's
                                                   START is rounded to 2 samples, the knob's too: within that, the
                                                   slots' own) */
            if (dd + 4u < lp_near) lp_near = dd;
            dn = lp_near; df = lp_far;
        } else dn = df = dd;
    }
    span = 2u * ln + df;                        /* the tape: two LENGTHs (and START, the matrix's reach), a bar at least
                                                   while synced; inside what it holds. (Not the head's START as it
                                                   plays: CHOP's steps rescaled it, the whole picture jumping) */
    if (sync && span < bar) span = bar;
    if (span > n - SD_LP_XF - 64u) span = n - SD_LP_XF - 64u;
    spc = span / LP_COLS ? span / LP_COLS : 1u;
    if (w >= n) w = 0;
    if (spc != lp_cspc || L.n != lp_cn || (w + n - lp_cw) % n > span) {   /* a new scale, or far behind: anew */
        lp_cspc = spc; lp_cn = L.n;
        lp_cw = (w + n - LP_COLS * spc % n) % n;
        for (i = 0; i < LP_COLS; i++) lp_col[i] = lp_arm || lp_hold ? (uint8_t)lp_col_peak(&L, (lp_cw + i * spc) % n, spc) : 0u;
        lp_cw = (lp_cw + LP_COLS * spc) % n;
    }
    for (k = 0; k < 16u && (w + n - lp_cw) % n >= spc && (w + n - lp_cw) % n < n / 2u; k++) {   /* the new ones */
        for (i = 0; i + 1u < LP_COLS; i++) lp_col[i] = lp_col[i + 1u];
        lp_col[LP_COLS - 1u] = lp_arm || lp_hold ? (uint8_t)lp_col_peak(&L, lp_cw, spc) : 0u;
        lp_cw = (lp_cw + spc) % n;
    }
    {   /* the window LOOP takes (or holds): its ends on the tape, columns back from the head */
        int32_t xe, xs, xn = -1, q, ps = 0, pe = -1;
        if (looping) {                          /* the loop it holds: ending at lbase, as long as it was taken */
            uint32_t pl = eng.sp.pln >> 8 ? eng.sp.pln >> 8 : ln, ahead = (eng.sp.lbase % n + n - lp_cw) % n;
            xe = X0 + W - 1 - (ahead < n / 2u ? 0 : (int32_t)((n - ahead) / spc));   /* (its end past the last
                                                   column: at the head. The columns lag the write head by up to one,
                                                   and LOOP taken on a line ahead ends right at it: taken as all the
                                                   tape back, the window went off the left, a 4 px sliver there) */
            pe = xe - (int32_t)(dd / spc);      /* the piece it plays now (CHOP: a step's) */
            ps = pe - (int32_t)(pl / spc);
            xs = xe - (int32_t)((df + pl) / spc);   /* the frame: from the nearest START the matrix gives it to
                                                   the farthest: it stands, the piece and the head move in it */
            xe -= (int32_t)(dn / spc);
        } else if (sync) {                      /* the last whole one on its grid (the loop's lines, a bar at most) */
            uint32_t g = ln < bar ? ln : bar, since = g ? now % g : 0u;
            xe = X0 + W - 1 - (int32_t)(since / spc);
            xn = xe;                            /* (the one coming: from there to the head) */
            xe -= (int32_t)(dd / spc);
            xs = xe - (int32_t)(ln / spc);
        } else {                                /* free: the last LENGTH, where it is pressed */
            xe = X0 + W - 1 - (int32_t)(dd / spc);
            xs = xe - (int32_t)(ln / spc);
        }
        for (i = 0; i < LP_COLS; i++) {         /* the tape: what it recorded, the window bright */
            int32_t x = X0 + (int32_t)i, a = lp_col[i] / 2;
            uint16_t c = x >= ps && x <= pe ? lc : x >= xs && x <= xe ? (looping ? C_ICE_D : lp_arm ? C_ICE : C_ICE_D) :
                         xn >= 0 && x > xn ? C_ICE_D : C_GRID;
            if (a) cv_line(x, SM - a, x, SM + a, c);
            else cv_pset(x, SM, c);
        }
        if (sync) {                             /* the grid it locks to: the bars bright, the beats dim */
            for (q = 0; q < 64; q++) {
                uint32_t t = now - now % beat - (uint32_t)q * beat;   /* (half-rate samples, back from the head) */
                int32_t x = X0 + W - 1 - (int32_t)((now - t) / spc);
                if (x < X0 || (uint32_t)q * beat > now + bar * 64u) break;
                cv_line(x, SY - 2, x, SY + 3, t % bar == 0u ? C_ICE : C_ICE_D);
                cv_line(x, SY + SH - 3, x, SY + SH + 2, t % bar == 0u ? C_ICE : C_ICE_D);
                if (t % bar == 0u) cv_line(x, SY + 4, x, SY + SH - 4, C_GRID);
            }
        }
        if (xs < X0) xs = X0;
        cv_frame(xs, SY - 1, xe - xs + 1 > 4 ? xe - xs + 1 : 4, SH + 2, looping ? lc : lp_arm ? C_ICE : C_GRID);
        if (looping) {                          /* its head, through the loop */
            int32_t xh = ps + (int32_t)((uint32_t)(pe - ps > 0 ? pe - ps : 0) * eng.lp_at / 4096u);
            xh = xh < X0 ? X0 : xh;
            cv_rect(xh, SY - 3, 2, SH + 6, lp_hold ? C_ICE : C_GLINT);
        } else if (lp_arm) {                    /* the record head, on the right */
            cv_rect(X0 + W - 2, SY - 3, 2, SH + 6, C_RED);
        }
    }
    /* under it: the scale (bars while synced, else seconds back from the head), the tags */
    cv_line(X0, SY + SH + 6, X0 + W - 1, SY + SH + 6, C_ICE_D);
    p = put(pd, sync ? "BARS" : "S");
    *p = 0;
    if (!sync) {
        uint32_t cs = span * 100u / 22050u, sec;   /* (centiseconds the tape holds) */
        for (sec = 1u; sec * 100u <= cs; sec++) {
            int32_t x = X0 + W - 1 - (int32_t)(sec * 22050u / spc);
            if (x < X0) break;
            cv_line(x, SY + SH + 3, x, SY + SH + 9, C_ICE_D);
            *put_u(pd, sec) = 0;
            cv_text(x - 4, SY + SH + 10, &FONT_S, pd, C_ICE_D);
        }
    }
    p = put_len(pd); *p = 0;
    cv_text(X0, SY + SH + 10, &FONT_S, pd, C_ICE_D);   /* (LENGTH, as its knob says it) */
    if (!lp_lvl && lp_arm) cv_text(X0 + 60, SY + SH + 10, &FONT_S, "L-LEVEL 0", C_RED);   /* (it records, silent) */
    if (lp_on) {
        cv_box(X0 + W - 44, 0, 44, 16, lp_arm ? C_RED : C_ICE_D);
        cv_text(X0 + W - 40, 1, &FONT_S, "LOOP", C_BG);
    }
    if (lp_rev) {                               /* REVERSE: its tag, left of LOOP's */
        cv_box(X0 + W - 84, 0, 36, 16, lp_on ? C_RED : C_ICE_D);
        cv_text(X0 + W - 80, 1, &FONT_S, "REV", C_BG);
    }
    if (lp_arm && !looping) { cv_box(X0, 0, 36, 16, C_RED); cv_text(X0 + 4, 1, &FONT_S, "REC", C_BG); }
    else if (lp_hold) { cv_box(X0, 0, 44, 16, C_ICE_D); cv_text(X0 + 4, 1, &FONT_S, "KEPT", C_BG); }   /* (off, its loop
                                                   kept: EDIT brings it back) */
}

#if UI_V2
static const SdVoice *env_voice(void)           /* the voice heard last: the newest held, else the loudest */
{
    const SdVoice *best = 0;
    uint32_t k;
    for (k = 0; k < eng.nvoices && k < 4u; k++) {
        const SdVoice *v = &eng.voice[k];
        if (v->gate && (!best || !best->gate || v->age > best->age)) best = v;
        else if (!v->gate && (!best || (!best->gate && v->amp > best->amp)) && v->amp > 64) best = v;
    }
    return best;
}
static uint32_t env_at(const uint8_t *ev, const SdEnv *e, int32_t x0, int32_t w, int32_t y0, int32_t h, int32_t *px, int32_t *py)
{                                               /* where an envelope is on adsr()'s shape: its stage 0..3 (4: off) */
    int32_t yb = y0 + h, top = y0 + 2, q = w / 4, sus = (int32_t)ev[2] * 1024 / 127;   /* (levels in 1/1024) */
    int32_t wa = 2 + (int32_t)ev[0] * q / 127, wd = 2 + (int32_t)ev[1] * q / 127, wr = 2 + (int32_t)ev[3] * q / 127;
    int32_t xs = x0 + wa + wd, xr = x0 + w - 1 - wr, l = (int32_t)(e->lvl >> 20);   /* (0..1024) */
    uint32_t st;
    if (e->stage == SD_ENV_OFF) return 4u;
    *py = yb - l * (yb - top) / 1024;
    if (e->stage == SD_ENV_ATTACK) { *px = x0 + wa * l / 1024; st = 0; }
    else if (e->stage == SD_ENV_DECAY && l > sus + 16) { *px = x0 + wa + wd * (1024 - l) / (1024 - sus > 0 ? 1024 - sus : 1); st = 1; }
    else if (e->stage == SD_ENV_DECAY) { *px = xs + (int32_t)((fm1_ms / 8u) % (uint32_t)(xr - xs > 1 ? xr - xs : 1)); st = 2; }
    else { *px = xr + wr * (sus > 0 ? (sus - (l < sus ? l : sus)) * 1024 / sus : 1024) / 1024; st = 3; }
    return st;
}
static void env_live(const uint8_t *ev, const SdEnv *e, int32_t x0, int32_t w, int32_t y0, int32_t h, uint16_t c, int32_t lamps)
{                                               /* the live dot on the shape; lamps: a stage's lamp in its knob's column */
    int32_t px = 0, py = 0;
    uint32_t st = e ? env_at(ev, e, x0, w, y0, h, &px, &py) : 4u, k;
    if (lamps) for (k = 0; k < 4u; k++) {
        int32_t cx = (int32_t)k * 60 + 30;
        if (k == st) { cv_box(cx - 9, 1, 19, 5, c); cv_halo(cx - 8, 0, cx + 8, 0, c, 2u); }
        else cv_edge(cx - 9, 1, 19, 5, C_GRID);
    }
    if (st < 4u) { cv_halo(px - 1, py, px + 1, py, c, 3u); cv_box(px - 2, py - 2, 5, 5, c); }
}
static void adsr_bold(const uint8_t *ev, int32_t x0, int32_t w, int32_t y0, int32_t h, uint32_t seg, uint16_t c)
{                                               /* one of adsr()'s four segments again, thick and glowing */
    int32_t yb = y0 + h, top = y0 + 2, sus = yb - (int32_t)(ev[2] * (uint32_t)(yb - top) / 127u), q = w / 4;
    int32_t wa = 2 + (int32_t)ev[0] * q / 127, wd = 2 + (int32_t)ev[1] * q / 127, wr = 2 + (int32_t)ev[3] * q / 127;
    int32_t xs = x0 + wa + wd, xr = x0 + w - 1 - wr, ax, ay, bx, by;
    if (seg > 3u) return;
    ax = seg == 0u ? x0 : seg == 1u ? x0 + wa : seg == 2u ? xs : xr;
    ay = seg == 0u ? yb : seg == 1u ? top : sus;
    bx = seg == 0u ? x0 + wa : seg == 1u ? xs : seg == 2u ? xr : x0 + w - 1;
    by = seg == 0u ? top : seg == 1u ? sus : seg == 2u ? sus : yb;
    cv_halo(ax, ay, bx, by, c, 3u); cv_line(ax, ay, bx, by, c); cv_line(ax, ay - 1, bx, by - 1, c);
}
static void pic_env(void)                       /* ENV 1 (the level) and ENV 2 (the FM's amount), its layer up front; the
                                                   2026-11-26 UI round: on the left a meter, the voice heard last's
                                                   level now; right the shapes on a time grid, the stage it is in thick
                                                   and glowing, a dot riding it, a line down from it; a lamp under each
                                                   knob (ATTACK DECAY SUS RELEASE) lit while it is in that stage */
{
    enum { MX = 4, MW = 12, PX = 24, PW = 212, PY = 26 };
    uint32_t l2 = pg_lay[PAGE_ENV] == 1u, k, st = 4u, n, lit;
    int32_t PH = (int32_t)H_PIC - 36, px = 0, py = 0;
    const SdVoice *v = env_voice();
    const SdEnv *e = v ? (l2 ? &v->env2 : &v->env1) : 0;
    const uint8_t *ev = l2 ? &pat.e2_a : &pat.e1_a;
    uint16_t c = l2 ? C_RED : C_ICE;
    cv_brackets(0, 8, 240, H_PIC - 8, 6, C_ICE_D);
    n = (uint32_t)(PH / 4);                     /* the meter: a lamp each 4 rows, lit to the level */
    lit = e && e->stage != SD_ENV_OFF ? (uint32_t)((e->lvl >> 20) * (int32_t)n / 1024) : 0u;
    for (k = 0; k < n; k++) cv_rect(MX + 2, PY + PH - 3 - (int32_t)k * 4, MW - 4, 3, k < lit ? c : C_GRID);
    cv_edge(MX, PY - 2, MW, PH + 4, C_ICE_D);
    for (k = 0; k <= 16u; k++) cv_rect(PX + (int32_t)k * (PW - 1) / 16, (int32_t)H_PIC - 6, 1, k % 4u ? 2 : 4, k % 4u ? C_GRID : C_ICE_D);
    if (l2) { adsr(&pat.e1_a, PX, PW, PY, PH, C_ICE_D); adsr(&pat.e2_a, PX, PW, PY, PH, C_RED_D); }
    else { adsr(&pat.e2_a, PX, PW, PY, PH, C_RED_D); adsr(&pat.e1_a, PX, PW, PY, PH, C_ICE_D); }
    if (e) st = env_at(ev, e, PX, PW, PY, PH, &px, &py);
    if (st < 4u) {
        int32_t yy;
        adsr_bold(ev, PX, PW, PY, PH, st, c);
        for (yy = py + 4; yy < PY + PH; yy += 3) cv_pset(px, yy, c);   /* (the now: down from the dot) */
    }
    cv_text(PX + 2, 9, &FONT_S, "ENV 1", l2 ? C_ICE_D : C_ICE);
    cv_text(232 - text_w(&FONT_S, "ENV 2 FM"), 9, &FONT_S, "ENV 2 FM", l2 ? C_RED : C_RED_D);
    env_live(ev, e, PX, PW, PY, PH, c, 1);
}

static void pic_filt(void)                      /* the response on a frequency scale (100, 1K, 10K), the cutoff marked
                                                   through it; ENV 3 on the right, the voice heard last riding it */
{
    enum { X0 = 8, W = 148, Y0 = 2, H = 98 };
    static const uint16_t TK[3] = {43 * 256 + 89, 83 * 256 + 54, 123 * 256 + 18};   /* (100 Hz, 1 kHz, 10 kHz: MIDI x 256) */
    static const char *const TN[3] = {"100", "1K", "10K"};
    int32_t c = 16 * 256 + (int32_t)((uint32_t)pat.f_cut * 114u >> 8), xc = gx(c, X0, W), peak = (int32_t)q99(pat.f_res) / 4;
    int32_t slope = pat.f_type == SD_FT_LP24 ? 24 : 12, xx, y0 = Y0 + 30, prev = y0, k;
    uint32_t on = fx_on(SD_FX_FILTER), l2 = lay_is(PAGE_FILT, LF_ENV);
    uint16_t col = on ? C_ICE : C_ICE_D;
    const SdVoice *v = env_voice();
    cv_brackets(0, 0, 162, H_PIC, 6, C_ICE_D);
    for (k = 0; k < 3; k++) {                   /* the frequency scale */
        int32_t x = gx(TK[k], X0, W);
        if (x < X0 || x > X0 + W) continue;
        { int32_t yy; for (yy = 10; yy < (int32_t)H_PIC - 18; yy += 3) cv_pset(x, yy, C_GRID); }
        cv_rect(x, (int32_t)H_PIC - 18, 1, 4, C_ICE_D);
        cv_text(x - text_w(&FONT_S, TN[k]) / 2, (int32_t)H_PIC - 15, &FONT_S, TN[k], C_ICE_D);
    }
    for (xx = X0; xx < X0 + W; xx++) {
        int32_t m = SD_R_LO * 256 + (xx - X0) * ((SD_R_HI - SD_R_LO) * 256) / W, db, d = m - c, y, dd = d < 0 ? -d : d;
        db = d <= 0 ? 0 : -(slope * d) / (12 * 256);
        if (dd < 6 * 256) db += peak * (6 * 256 - dd) / (6 * 256);
        y = y0 - db;
        y = y < Y0 + 6 ? Y0 + 6 : y > (int32_t)H_PIC - 20 ? (int32_t)H_PIC - 20 : y;
        if (y < (int32_t)H_PIC - 20) {          /* (a band under the curve; under it a sparse dot) */
            int32_t b = (int32_t)H_PIC - 21 - y < 10 ? (int32_t)H_PIC - 21 - y : 10, yy;
            cv_dither(xx, y + 1, 1, b, C_RED_D);
            if (!(xx & 3)) for (yy = y + 12 + (xx & 4); yy < (int32_t)H_PIC - 20; yy += 8) cv_pset(xx, yy, C_RED_D);
        }
        if (xx > X0) { if (on) cv_halo(xx - 1, prev, xx, y, col, 1u); cv_line(xx - 1, prev, xx, y, col); }
        prev = y;
    }
    { int32_t yy; for (yy = 6; yy < (int32_t)H_PIC - 18; yy += 4) cv_rect(xc, yy, 1, 2, on ? C_RED_D : C_ICE_D); }   /* the cutoff */
    {                                           /* (2nd pass) the cutoff now, with ENV 3: a laser; ENV 3's reach an arrow
                                                   over it; the cutoff read out; RES a glow on the peak */
        int32_t e3 = v && v->env3.stage != SD_ENV_OFF ? (int32_t)(v->env3.lvl >> 15) : 0, reach = pat.f_env * 60 * 256 / 32767;
        int32_t cn = c + (((e3 * pat.f_env) >> 15) * 60 * 256 >> 15), xn = gx(cn, X0, W), xe = gx(c + reach, X0, W);
        char t[12];
        if (xn < X0) xn = X0;
        if (xn > X0 + W - 1) xn = X0 + W - 1;
        if (on) { cv_halo(xn, 6, xn, (int32_t)H_PIC - 20, C_RED, 2u); cv_line(xn, 6, xn, (int32_t)H_PIC - 20, C_RED); }
        if (pat.f_env && on) {
            if (xe < X0) xe = X0;
            if (xe > X0 + W - 1) xe = X0 + W - 1;
            cv_line(xc, 4, xe, 4, C_RED_D);
            if (xe > xc) { cv_line(xe - 3, 1, xe, 4, C_RED_D); cv_line(xe - 3, 7, xe, 4, C_RED_D); }
            else { cv_line(xe + 3, 1, xe, 4, C_RED_D); cv_line(xe + 3, 7, xe, 4, C_RED_D); }
        }
        if (on && pat.f_res > 20000) {
            int32_t ry = y0 - peak - 1;
            cv_ring(xc, ry < 8 ? 8 : ry, 3 + (int32_t)(pat.f_res >> 13), C_RED, 3u);
        }
        *put_hz(t, hz_of(c)) = 0;
        cv_box(xc + 3 > X0 + W - 34 ? xc - 37 : xc + 3, 8, 34, 15, on ? C_RED : C_ICE_D);
        cv_text((xc + 3 > X0 + W - 34 ? xc - 37 : xc + 3) + (34 - text_w(&FONT_S, t)) / 2, 8, &FONT_S, t, C_BG);
    }
    cv_brackets(166, 0, 74, H_PIC, 6, C_ICE_D);
    cv_text(172, 1, &FONT_S, "ENV 3", l2 ? C_RED : C_ICE_D);
    adsr(&pat.e3_a, 170, 64, 20, (int32_t)H_PIC - 28, l2 ? C_RED : C_ICE_D);
    env_live(&pat.e3_a, v ? &v->env3 : 0, 170, 64, 20, (int32_t)H_PIC - 28, l2 ? C_RED : C_ICE, 0);
}
#else
static void pic_env(void)                       /* ENV 1 (the level) and ENV 2 (the FM's amount), its layer brings 2 up */
{
    uint32_t l2 = pg_lay[PAGE_ENV] == 1u;
    cv_line(6, 100, 233, 100, C_GRID);
    if (l2) { adsr(&pat.e1_a, 6, 228, 20, 80, C_ICE_D); adsr(&pat.e2_a, 6, 228, 20, 80, C_RED); }
    else { adsr(&pat.e2_a, 6, 228, 20, 80, C_RED_D); adsr(&pat.e1_a, 6, 228, 20, 80, C_ICE); }
    cv_text(6, 0, &FONT_S, "ENV 1 LEVEL", l2 ? C_ICE_D : C_ICE);
    cv_text(234 - text_w(&FONT_S, "ENV 2 FM"), 0, &FONT_S, "ENV 2 FM", l2 ? C_RED : C_RED_D);
}

static void pic_filt(void)                      /* the response; ENV 3 (its layer red) on the right */
{
    enum { X0 = 6, W = 150, Y0 = 2, H = 98 };
    int32_t c = 16 * 256 + (int32_t)((uint32_t)pat.f_cut * 114u >> 8), xc = gx(c, X0, W), peak = (int32_t)q99(pat.f_res) / 4;
    int32_t slope = pat.f_type == SD_FT_LP24 ? 24 : 12, xx, y0 = Y0 + 34, prev = y0;
    uint32_t on = fx_on(SD_FX_FILTER), l2 = lay_is(PAGE_FILT, LF_ENV);
    uint16_t col = on ? C_ICE : C_ICE_D;
    cv_line(X0, Y0 + H, X0 + W - 1, Y0 + H, C_GRID);
    for (xx = X0; xx < X0 + W; xx++) {          /* flat to the cutoff, RES's peak on it, then 12 or 24 dB an octave */
        int32_t m = SD_R_LO * 256 + (xx - X0) * ((SD_R_HI - SD_R_LO) * 256) / W, db, d = m - c, y, dd = d < 0 ? -d : d;
        db = d <= 0 ? 0 : -(slope * d) / (12 * 256);
        if (dd < 6 * 256) db += peak * (6 * 256 - dd) / (6 * 256);
        y = y0 - db;
        y = y < Y0 ? Y0 : y > Y0 + H ? Y0 + H : y;
        if (xx > X0) cv_line(xx - 1, prev, xx, y, col);
        prev = y;
    }
    cv_line(xc, Y0 + H - 4, xc, Y0 + H, on ? C_RED : C_ICE_D);
    cv_line(164, 4, 164, 98, C_GRID);
    cv_text(170, 0, &FONT_S, "ENV 3", l2 ? C_RED : C_ICE_D);
    adsr(&pat.e3_a, 170, 64, 20, 80, l2 ? C_RED : C_ICE_D);
}

#endif

/* SUB: its cycle at SHAPE (as the engine makes it: a triangle bent toward a sine), its level the wave's height; right,
 * what it follows as three lamps, and the note it plays now under the one it follows */
static void pic_sub(void)                       /* its shape in a frame, the width's; under it
                                                   FOLLOWS as buttons (ALGORITHM picks), the note it
                                                   follows, then the one it plays (its OCTAVE from it) */
{
    enum { X0 = 8, W = 224, Y0 = 4, H = 76 };
    int32_t x, py = 0, mid = Y0 + H / 2, sh = (int32_t)(pat.sub_shape > 100u ? 100u : pat.sub_shape) * 327;
    int32_t amp = 8 + (int32_t)((uint32_t)(H / 2 - 9) * q99(pat.sub_lvl) / 99u);
    uint32_t on = fx_on(SD_FX_SUB), k, src = pat.sub_src % SD_SUBS;
    char t[16], *p;
#if UI_V2
    cv_brackets(0, 0, 240, 84, 6, C_ICE_D);
    {                                           /* (the UI round: the note it follows, faint, its cycles in the SUB's:
                                                   the octave between them seen) */
        int32_t oc = 1 - (int32_t)pat.sub_oct, cyc = oc > 0 ? 1 << (oc > 3 ? 3 : oc) : 1, xx, pv = mid;
        for (xx = 0; xx < W; xx++) {
            uint32_t ph = (uint32_t)xx * (0xFFFFFFFFu / (uint32_t)W) * (uint32_t)cyc;
            int32_t yy = mid - (sd_sine(ph) * (H / 2 - 12)) / 32768;
            if (xx) cv_line(X0 + xx - 1, pv, X0 + xx, yy, C_GRID);
            pv = yy;
        }
        cv_text(10, 2, &FONT_S, "SUB", on ? C_ICE : C_ICE_D);
        cv_text(10 + text_w(&FONT_S, "SUB "), 2, &FONT_S, "NOTE", C_ICE_D);
    }
#else
    cv_frame(4, 0, 232, 84, C_ICE_D);
#endif
    cv_line(X0, mid, X0 + W - 1, mid, C_GRID);
    for (x = 0; x < W; x++) {
        int32_t u = (int32_t)((uint32_t)x * 65536u / (uint32_t)W) + 16384, tri, sn, v, y;   /* (from the middle, up) */
        u &= 65535;
        tri = u < 32768 ? u * 2 - 32768 : 98303 - u * 2;
        sn = (tri * (98304 - ((tri * tri) >> 15))) >> 16;
        v = sn + (((tri - sn) * sh) >> 15);
        y = mid - v * amp / 32768;
        if (x && UI_V2 && on) cv_halo(X0 + x - 1, py, X0 + x, y, C_ICE, 2u);
        if (x) cv_line(X0 + x - 1, py, X0 + x, y, on ? C_ICE : C_ICE_D);
        if (x && UI_V2) cv_line(X0 + x - 1, py + 1, X0 + x, y + 1, on ? C_ICE : C_ICE_D);
        py = y;
    }
    cv_text(6, 88, &FONT_S, "FOLLOWS", C_ICE_D);
    for (k = 0, x = 10 + text_w(&FONT_S, "FOLLOWS"); k < SD_SUBS; k++) {   /* (five since 2026-11-25: each as wide as
                                                   its name, after the legend) */
        uint32_t s = SUB_ORDER[k];
        int32_t w = text_w(&FONT_S, SUB_NAME[s]) + 6;
        x = btn(x, 87, w < 16 ? 16 : w, SUB_NAME[s], s == src ? (on ? 1u : 2u) : 0u) + 2;
    }
    if (on && eng.sub_note) {                   /* the note now, beside the one it follows (an arrow between): in the
                                                   frame's top right, where the wave is at its middle (the row below
                                                   holds five buttons since 2026-11-25) */
        p = put_note(t, eng.sub_from); *p = 0;
        cv_text(166, 4, &FONT_S, t, C_ICE_D);
        cv_line(193, 12, 200, 12, C_ICE_D); cv_line(197, 9, 200, 12, C_ICE_D); cv_line(197, 15, 200, 12, C_ICE_D);
        p = put_note(t, eng.sub_note); *p = 0;
        cv_text(204, 4, &FONT_S, t, C_RED);
    }
}

static void pic_lfo(uint32_t k)                 /* its cycle in a frame, the width's, the dot where
                                                   it is; under it where the matrix sends it */
{
    uint32_t i, n = 0;
    int32_t x = 30;
#if UI_V2
    {                                           /* (the UI round: a scope's grid, its corners) */
        int32_t gx0, gy0;
        cv_brackets(0, 0, 240, 84, 6, C_ICE_D);
        for (gx0 = 8; gx0 <= 232; gx0 += 28) for (gy0 = 4; gy0 <= 80; gy0 += 3) cv_pset(gx0, gy0, C_GRID);
        for (gy0 = 4; gy0 <= 80; gy0 += 19) for (gx0 = 8; gx0 <= 232; gx0 += 3) cv_pset(gx0, gy0, C_GRID);
    }
#else
    cv_frame(4, 0, 232, 84, C_ICE_D);
#endif
    draw_lfo_wave(k, 8, 4, 224, 76);
    cv_text(6, 88, &FONT_S, "TO", C_ICE_D);
    for (i = 0; i < SD_MODS; i++) {
        const SdModSlot *m = &pat.mod[i];
        const char *dn;
        if (m->src != SD_MS_LFO1 + k || !m->dst || !m->amt) continue;
        dn = DST_NAME[m->dst % SD_MDSTS];
        if (x + text_w(&FONT_S, dn) > 238) { cv_text(x, 88, &FONT_S, "..", C_ICE_D); break; }
        if (UI_V2) { cv_edge(x - 4, 86, text_w(&FONT_S, dn) + 8, 16, C_ICE_D); cv_line(x - 8, 94, x - 5, 94, C_ICE_D); }   /* (a tag) */
        x = cv_text(x, 88, &FONT_S, dn, C_ICE) + (UI_V2 ? 14 : 10);
        n++;
    }
    if (!n) cv_text(30, 88, &FONT_S, "NOTHING: MOD SENDS IT", C_ICE_D);   /* (its DEST is MOD's since 2026-11-25) */
}

/* RADAR, in two: the radar first, as big as it goes; beside it the loop's bits as a matrix, room for the longest
 * LENGTH. Left the scope (a starship's): LENGTH places round it, clockwise from the top, each step's value a blip's
 * distance from the middle (the dotted ring 0, outward up), held over its arc with a hard jump to the next (as it
 * sounds; faint), no edge ring but its bearings ticked, the sweep turning through each step with a trail fading
 * behind it, the newest blip red, the older dimmer as they age. No gauge between the two: the scope 120 across in
 * the middle of the space left of the readout, down into the hint line's rows (a message drawn over its foot while
 * it shows: draw_frame), the trail faint, the lines between the blips ICE_D while it runs.
 * Right the loop's bits, its 16 places in rows of TG_C (the 1 top left, as the scope's at 12), a small readout in
 * a starship's frame, low in contrast so the scope leads (small digits, not the focus): each place a small cell,
 * its bit a 3 x 5 digit, a 1 a dim lamp behind it, a 0 the digit alone; the place now red, its row's pointer red
 * at the left; past LENGTH a dot; a bit SEARCH flipped as it came round a dark red point till the sweep is back.
 * Where it goes is MOD's: not here */
enum { TG_C = 4, TG_X = 154, TG_Y = UI_V2 ? 42 : 34, TG_P = 15, TG_W = 11 };   /* (the matrix: 4 x 4 cells of 11, 15 apart, beside
                                                   the scope's middle) */
enum { TUR_CX = 72, TUR_CY = UI_V2 ? 70 : 61, TUR_RO = UI_V2 ? 68 : 60 }; /* (the scope: its middle and its radius in the picture of H_PIC_TUR) */
static void tur_bit(int32_t x, int32_t y, uint32_t b, uint16_t c)   /* a 3 x 5 digit, its top left x, y */
{
    if (b) { cv_line(x + 1, y, x + 1, y + 4, c); cv_pset(x, y + 1, c); cv_line(x, y + 4, x + 2, y + 4, c); }
    else { cv_line(x, y, x + 2, y, c); cv_line(x, y + 4, x + 2, y + 4, c); cv_line(x, y + 1, x, y + 3, c); cv_line(x + 2, y + 1, x + 2, y + 3, c); }
}
static void tur_at(uint32_t ph, int32_t r, int32_t *x, int32_t *y)   /* an angle (a turn over 2^32, 0 at 12,
                                                   clockwise), radius r */
{
    *x = TUR_CX + ((r * sd_sine(ph)) >> 15);
    *y = TUR_CY - ((r * sd_sine(ph + 0x40000000u)) >> 15);
}
static void tur_pt(uint32_t p, uint32_t len, int32_t r, int32_t *x, int32_t *y)   /* place p of len, radius r */
{
    tur_at(p * (0xFFFFFFFFu / len), r, x, y);
}
static void pic_tur(void)
{
    enum { CX = TUR_CX, CY = TUR_CY, RO = TUR_RO, RZ = 3 + (RO - 6) / 2, M = 8 };   /* (M: an arc's pieces) */
    static int16_t pv[16];
    static uint8_t wk[16], wf[16];              /* (each place's step, its low byte: an age up to 255 is enough; the
                                                   step its bit flipped at, +1: 0 none) */
    static uint32_t seen, have, plen, preg;
    uint32_t c = eng.tur_count, reg = eng.tur_reg, plc = eng.tur_place, i, n, len = SD_TUR_LEN(&pat), on = SD_TUR_ON(&pat),
             cur, tn, hist;
    int32_t x, y, x0, y0;
    if (eng.tur_count != c) { c = eng.tur_count; reg = eng.tur_reg; plc = eng.tur_place; }   /* (a step meanwhile: the
                                                   newer three) */
    if (plc >= len) plc = 0;                    /* (LENGTH shorter: the engine's next step puts it right) */
    if (len != plen) { have = 0; plen = len; for (i = 0; i < 16u; i++) wf[i] = 0; }   /* (another LENGTH: the places
                                                   anew) */
    n = c - seen > 8u ? 8u : c - seen;          /* (the register holds the 8 values before: older ones are gone) */
    hist = preg << n | (reg & ((1u << n) - 1u));   /* (the register as the last frame left it, then each bit since:
                                                   the bits that left are in it too) */
    for (i = n; i > 0u; i--) {                  /* the steps since the last frame, each into its place */
        uint32_t k = c - (i - 1u), at = (plc + 8u * len - (i - 1u)) % len;   /* (its place in the loop: the 1 at 12) */
        pv[at] = (int16_t)sd_tur_dac(reg >> (i - 1u));
        wk[at] = (uint8_t)k;
        wf[at] = (uint8_t)(have >> at & 1u && ((hist >> (i - 1u) ^ hist >> (i + len - 1u)) & 1u) ? (k & 255u) + 1u : 0u);
                                                /* (flipped: the bit in is not the one that left) */
        have |= 1u << at;
    }
    seen = c;
    preg = reg;
    cur = plc;
    tn = len * M;
    for (i = 1; i < 48u; i += 2u) {             /* the ring 0 (dotted) */
        int32_t xa, ya;
        tur_pt(i, 48u, RZ, &xa, &ya); cv_pset(xa, ya, C_ICE_D);
    }
    for (i = 0; i < 36u; i++) {                 /* no edge ring (more like a real radar): its
                                                   bearings, a tick each 10 degrees, longer each 30 */
        int32_t xa, ya, xb, yb;
        tur_pt(i, 36u, RO, &xa, &ya); tur_pt(i, 36u, RO - (i % 3u ? 2 : 5), &xb, &yb);
        cv_line(xa, ya, xb, yb, i % 3u ? C_GRID : on ? C_ICE_D : C_GRID);
    }
    cv_line(CX - RO + 6, CY, CX + RO - 6, CY, C_GRID);   /* the crosshair */
    cv_line(CX, CY - RO + 6, CX, CY + RO - 6, C_GRID);
    cv_rect(CX - 1, CY - 1, 3, 3, C_ICE_D);
    cv_rect(CX - 1, CY - RO, 3, 7, on ? C_ICE : C_ICE_D);   /* the loop's 1, at 12 o'clock: a mark (no
                                                   number) */
    if (on) {                                   /* the sweep turning through the step (where RADAR's clock is in it),
                                                   its trail fading behind it over 36 degrees */
        static const uint8_t TR[20] = {0, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3};   /* (fainter:
                                                   the hand red, then the dark red, the fill, the grid) */
        uint32_t d = SD_TUR_DIV(&pat), sl = eng.seq_len_q8 * SD_SDIV_NUM[d] / SD_SDIV_DEN[d], fr = 0, st = 0xFFFFFFFFu / len, ph;
        uint16_t tc[4];
        int32_t k;
        tc[0] = C_RED; tc[1] = C_RED_D; tc[2] = C_FILL; tc[3] = C_GRID;
        if (eng.seq_run && sl >> 8) fr = (eng.tur_pos_q8 >> 8) * 256u / ((sl >> 8) + 1u);
        ph = cur * st + (st >> 8) * (fr > 255u ? 255u : fr);
        for (k = 19; k >= 0; k--) {
            tur_at(ph - (uint32_t)k * 0x01555555u, RO - 2, &x, &y);   /* (1.8 degrees apart) */
            cv_line(CX, CY, x, y, tc[TR[k]]);
        }
    }
    for (i = 0; i < len; i++) {                 /* the loop: each place an arc at its radius, then the jump */
        uint32_t j = (i + 1u) % len, q, a = i * M + tn - M / 2u;
        int32_t ri, rj;
        uint16_t lc = on ? C_ICE_D : C_GRID;    /* (seen again, 2026-11-23: dim, the sweep and the blips lead) */
        if (!(have >> i & 1u)) continue;
        ri = 3 + (sd_tur_off(&pat, pv[i]) + 32767) * (RO - 6) / 65534;
        for (q = 0; q < M; q++) {
            tur_pt((a + q) % tn, tn, ri, &x0, &y0); tur_pt((a + q + 1u) % tn, tn, ri, &x, &y);
            cv_line(x0, y0, x, y, lc);
        }
        if (!(have >> j & 1u)) continue;
        rj = 3 + (sd_tur_off(&pat, pv[j]) + 32767) * (RO - 6) / 65534;
        tur_pt((a + M) % tn, tn, ri, &x0, &y0); tur_pt((a + M) % tn, tn, rj, &x, &y);
        cv_line(x0, y0, x, y, lc);
    }
    for (i = 0; i < len; i++) {                 /* the blips: the newest red, the rest as old as they are */
        uint32_t age = (uint8_t)(c - wk[i]);
        if (!(have >> i & 1u)) continue;
        tur_pt(i, len, 3 + (sd_tur_off(&pat, pv[i]) + 32767) * (RO - 6) / 65534, &x, &y);
        if (!on) { cv_rect(x - 1, y - 1, 3, 3, C_GRID); continue; }
        if (i == cur && !age) { cv_box(x - 2, y - 2, 5, 5, C_RED); cv_pset(x, y, C_GLINT); }
        else cv_rect(x - 1, y - 1, 3, 3, age < len / 2u ? C_ICE : C_ICE_D);
    }
    {                                           /* the readout's frame: four corners round it */
        const int32_t x0 = TG_X - 8, y0 = TG_Y - 8, x1 = TG_X + 3 * TG_P + TG_W + 7, y1 = TG_Y + 3 * TG_P + TG_W + 7;
        const uint16_t fc = on ? C_ICE_D : C_GRID;
        cv_line(x0, y0, x0 + 5, y0, fc); cv_line(x0, y0, x0, y0 + 5, fc);
        cv_line(x1 - 5, y0, x1, y0, fc); cv_line(x1, y0, x1, y0 + 5, fc);
        cv_line(x0, y1, x0 + 5, y1, fc); cv_line(x0, y1 - 5, x0, y1, fc);
        cv_line(x1 - 5, y1, x1, y1, fc); cv_line(x1, y1 - 5, x1, y1, fc);
    }
    if (on) {                                   /* the row playing: a pointer at its left */
        int32_t py = TG_Y + (int32_t)(cur / TG_C) * TG_P + TG_W / 2;
        cv_line(TG_X - 5, py - 2, TG_X - 3, py, C_RED); cv_line(TG_X - 5, py + 2, TG_X - 3, py, C_RED);
    }
    for (i = 0; i < 16u; i++) {                 /* the bits: a cell a place, rows of TG_C */
        int32_t bx = TG_X + (int32_t)(i % TG_C) * TG_P, by = TG_Y + (int32_t)(i / TG_C) * TG_P;
        uint32_t bit = reg >> ((cur + len - i) % len) & 1u, now = on && i == cur;
        uint32_t fl = on && wf[i] && (uint8_t)(c - (wf[i] - 1u)) < len;   /* (flipped this pass: till the sweep's back) */
        if (i >= len) { cv_pset(bx + TG_W / 2, by + TG_W / 2, C_GRID); continue; }
        if (bit && on) cv_box(bx, by, TG_W, TG_W, now ? C_FILL : C_GRID);   /* a 1: a dim lamp */
        if (now) {                              /* the place now: red corners */
            cv_line(bx - 1, by - 1, bx + 1, by - 1, C_RED); cv_line(bx - 1, by - 1, bx - 1, by + 1, C_RED);
            cv_line(bx + TG_W - 2, by - 1, bx + TG_W, by - 1, C_RED); cv_line(bx + TG_W, by - 1, bx + TG_W, by + 1, C_RED);
            cv_line(bx - 1, by + TG_W, bx + 1, by + TG_W, C_RED); cv_line(bx - 1, by + TG_W - 2, bx - 1, by + TG_W, C_RED);
            cv_line(bx + TG_W - 2, by + TG_W, bx + TG_W, by + TG_W, C_RED); cv_line(bx + TG_W, by + TG_W - 2, bx + TG_W, by + TG_W, C_RED);
        }
        tur_bit(bx + TG_W / 2 - 1, by + TG_W / 2 - 2, bit,
                !on ? C_GRID : now ? (bit ? C_GLINT : C_RED) : bit ? C_ICE : C_ICE_D);
        if (fl && !now) cv_pset(bx + TG_W - 2, by + 1, C_RED);
    }
}

/* The pages drawn over the knobs' row and the picture at once (the picture is the knobs: what a knob sets in one
 * place): MOD's slots as a patch bay, SETUP's choices as panel
 * buttons. 0 .. H_LIST from the knobs' top, in two strips as the lists (draw_frame) */
static uint32_t page_full(void) { return (page == 4u && dmod < SD_MODS) || page == PAGE_SETUP; }
#define MOD_ROWS 8u                             /* (MOD's table: the rows the screen holds) */
static void put7(char *t, const char *s) { uint32_t n = 0; while (s && *s && n < 7u) { *t++ = *s++; n++; } *t = 0; }
static void pic_mod_full(void)                  /* MOD: a row a slot, its columns the knobs' (SOURCE DEST AMOUNT OFFSET,
                                                   their names on top as the knobs'): its source, where it goes, its
                                                   amount's bar from the middle (an OFFSET: the swing), the OFFSET; the
                                                   slot picked red and framed (the knobs turn it), an empty one -- */
{
    static const char *const HD[4] = {"SOURCE", "DEST", "AMOUNT", "OFFSET"};
    static uint32_t top;                        /* (the first row shown: eight of the twelve, 2026-11-25, the list
                                                   moving as SELECT leaves it; each row its slot's number, right) */
    uint32_t k;
    char t[12], *p;
    if (dmod < SD_MODS) { if (dmod < top) top = dmod; if (dmod >= top + MOD_ROWS) top = dmod + 1u - MOD_ROWS; }
    if (top > SD_MODS - MOD_ROWS) top = SD_MODS - MOD_ROWS;
    for (k = 0; k < 4u; k++) {
        cv_text(30 + (int32_t)k * 60 - text_w(&FONT_S, HD[k]) / 2, 0, &FONT_S, HD[k], C_ICE_D);
        if (k) cv_line((int32_t)k * 60, 18, (int32_t)k * 60, 150, C_GRID);
    }
#if UI_V2
    for (k = top; k < top + MOD_ROWS; k++) {    /* (the UI round: a slot a circuit; SOURCE and DEST as chips, a trace from
                                                   one to the other, the amount a bar dark to lit from the middle) */
        const SdModSlot *m = &pat.mod[k];
        int32_t y = 20 + (int32_t)(k - top) * 16, a = amt99(m->amt), w = a * 22 / 99, xx;
        uint32_t use = m->src && m->dst && m->amt, sel = k == dmod;
        uint16_t c = sel ? C_RED : use ? C_ICE : C_ICE_D;
        if (sel) cv_frame(0, y - 1, 240, 17, C_RED);
        *put_u(t, k + 1u) = 0;
        cv_text(237 - text_w(&FONT_S, t), y, &FONT_S, t, sel ? C_RED : C_GRID);
        if (!m->src && !m->dst) { cv_dash(10, y + 8, 110, y + 8, sel ? C_RED_D : C_GRID); continue; }
        put7(t, SRC_NAME[m->src % SD_MSRCS]);
        cv_edge(1, y, 52, 16, use ? C_ICE_D : C_GRID); cv_text(27 - text_w(&FONT_S, t) / 2, y, &FONT_S, t, c);
        put7(t, slot_dname(m));
        cv_edge(62, y, 66, 16, use ? C_ICE_D : C_GRID); cv_text(95 - text_w(&FONT_S, t) / 2, y, &FONT_S, t, c);
        cv_line(53, y + 8, 61, y + 8, use ? c : C_GRID); cv_line(59, y + 6, 61, y + 8, use ? c : C_GRID); cv_line(59, y + 10, 61, y + 8, use ? c : C_GRID);
        for (xx = 134; xx <= 178; xx++) {       /* the amount: lit from the middle to it */
            uint32_t lit = w > 0 ? xx > 156 && xx <= 156 + w : w < 0 && xx < 156 && xx >= 156 + w;
            cv_rect(xx, y + 7, 1, 2, lit ? (sel ? C_RED : a < 0 ? C_ICE_D : C_ICE) : C_OFF);
        }
        cv_rect(156, y + 4, 1, 3, C_ICE_D);
        if (TG_IS(m->dst)) cv_text(208 - text_w(&FONT_S, m->amt < 0 ? "ON 0" : "ON 1") / 2, y, &FONT_S, m->amt < 0 ? "ON 0" : "ON 1", sel ? C_RED : C_ICE);
        else if (m->dst < SD_MDSTS) {
            p = put_sgn(t, pat.mod_off[k]); *p++ = '%'; *p = 0;
            cv_text(208 - text_w(&FONT_S, t) / 2, y, &FONT_S, t, sel ? C_RED : pat.mod_off[k] ? C_ICE : C_ICE_D);
        }
    }
    return;
#endif
    for (k = top; k < top + MOD_ROWS; k++) {
        const SdModSlot *m = &pat.mod[k];
        int32_t y = 20 + (int32_t)(k - top) * 16, a = amt99(m->amt), w = a * 22 / 99;
        uint32_t use = m->src && m->dst && m->amt, sel = k == dmod;
        uint16_t c = sel ? C_RED : use ? C_ICE : C_ICE_D, cb = sel ? C_RED : a < 0 ? C_ICE_D : C_ICE;
        if (sel) cv_frame(0, y - 1, 240, 17, C_RED);
        *put_u(t, k + 1u) = 0;
        cv_text(237 - text_w(&FONT_S, t), y, &FONT_S, t, sel ? C_RED : C_GRID);   /* (its number: AMT n's n) */
        if (!m->src && !m->dst) {
            cv_text(22, y, &FONT_S, "--", sel ? C_RED : C_GRID);
            cv_text(82, y, &FONT_S, "--", sel ? C_RED : C_GRID);
            continue;
        }
        put7(t, SRC_NAME[m->src % SD_MSRCS]); cv_text(30 - text_w(&FONT_S, t) / 2, y, &FONT_S, t, c);
        put7(t, slot_dname(m)); cv_text(90 - text_w(&FONT_S, t) / 2, y, &FONT_S, t, c);
        cv_line(126, y + 8, 174, y + 8, C_GRID);
        cv_line(150, y + 5, 150, y + 11, C_ICE_D);
        if (w && pat.mod_off[k] && m->dst < SD_MDSTS) {   /* (an OFFSET: the swing about the set value, as the
                                                   slot's bar had it) */
            int32_t o = pat.mod_off[k], d = 100 + (o < 0 ? -o : o), l = w * (o - 100) / d, h = w * (o + 100) / d;
            if (l > h) { int32_t t2 = l; l = h; h = t2; }
            if (h - l >= 1) cv_rect(150 + l, y + 7, h - l, 3, cb);
        } else if (w) cv_rect(w > 0 ? 151 : 150 + w, y + 7, w > 0 ? w : -w, 3, cb);
        if (TG_IS(m->dst)) cv_text(210 - text_w(&FONT_S, m->amt < 0 ? "ON 0" : "ON 1") / 2, y, &FONT_S,
                                   m->amt < 0 ? "ON 0" : "ON 1", sel ? C_RED : C_ICE);   /* (RADAR 1's own: where) */
        else if (m->dst < SD_MDSTS) {           /* (RADAR's own three: no OFFSET) */
            p = put_sgn(t, pat.mod_off[k]); *p++ = '%'; *p = 0;
            cv_text(210 - text_w(&FONT_S, t) / 2, y, &FONT_S, t, sel ? C_RED : pat.mod_off[k] ? C_ICE : C_ICE_D);
        }
    }
}
static const char *const PG_NAME[PAGES] = {"NAV", "REACTOR", "DISTROY", "SPACE", "LFO", "MACROS", "SEQ", "ENV", "FILTER",
                                        "ARP", "ORBIT", "TIME", "LOOPER", "SETUP", "BLAST", "SUB", "NOISE"};
static const char *btn_name(uint32_t b)
{
    return b == BTN_OCT_DOWN ? "OCT-" : b == BTN_OCT_UP ? "OCT+" : b == BTN_FX ? "FX" : b == BTN_SEL ? "SEL" :
           b == BTN_ENV ? "ENV" : b == BTN_LFO ? "LFO" : b == BTN_EDIT ? "EDIT" : b == BTN_GLO ? "GLO" :
           b == BTN_HOME ? "HOME" : b == BTN_SAVE ? "SAVE" : b == BTN_ARP ? "ARP" : b == BTN_SEQ ? "SEQ" :
           b == BTN_PLAY ? "PLAY" : b == BTN_REC ? "REC" : "BTN";
}
static const char *enc_name(uint32_t e)
{
    return e == ENC_SELECT ? "SEL" : e == ENC_ALGORITHM ? "ALG" : e == ENC_PRESETS ? "PRE" : e == ENC_KNOB1 ? "K1" :
           e == ENC_KNOB2 ? "K2" : e == ENC_KNOB3 ? "K3" : e == ENC_KNOB4 ? "K4" : "ENC";
}
static char *put_hex(char *p, uint32_t v)
{
    uint32_t k;
    for (k = 0; k < 8u; k++) *p++ = "0123456789ABCDEF"[v >> (28u - 4u * k) & 15u];
    return p;
}
static char *put_2(char *p, uint32_t v) { *p++ = (char)('0' + v / 10u % 10u); *p++ = (char)('0' + v % 10u); return p; }
static void pic_frz(void)                       /* SETUP, SELECT: a freeze (or a crash) from the log, whole: a photo of
                                                   it is the report. What, when, where it stood and was stuck, the
                                                   inputs before it, the newest first */
{
    FrzRec r;
    char s[48], t[12], *p;
    uint32_t i, up, y = 74, ln = 0, first = 1;
    int32_t k;
    if (frz_get(setup_log - 1u, &r)) { cv_text(6, 0, &FONT_S, "THE LOG CANNOT BE READ", C_RED); return; }
    p = put(s, r.kind == FRZ_CRASH ? "CRASH " : "FREEZE "); p = put_u(p, setup_log); p = put(p, " OF "); *put_u(p, frz_n) = 0;
    cv_text(6, 0, &FONT_S, s, C_RED);
    r.ver[15] = 0;
    cv_text(234 - text_w(&FONT_S, r.ver), 0, &FONT_S, r.ver, C_ICE_D);
    up = r.run.ms / 1000u;
    p = put_u(put(s, "AFTER "), up / 3600u); *p++ = ':'; p = put_2(p, up / 60u % 60u); *p++ = ':'; p = put_2(p, up % 60u);
    p = put(p, r.run.st & 1u ? "  PLAY" : "  STOP");
    if (r.run.st & 2u) p = put(p, " REC");
    if (r.run.st & 4u) p = put(p, " GLO");
    *p = 0;
    cv_text(6, 18, &FONT_S, s, C_ICE);
    p = put(s, PG_NAME[r.run.page < PAGES ? r.run.page : 5u]);
    if (r.run.page == PAGE_SEQ) p = put(p, r.run.st >> 6 & 1u ? " B " : " A "), p = put(p, SL_NAME[(r.run.st >> 8 & 7u) % SL_N]);
    p = put_u(put(p, "  CPU "), (r.run.cpu + 5u) / 10u); *p++ = '%';
    p = put(p, "  AT ");
    if (r.run.at == LR_INPUT) p = put(p, "INPUT");   /* (where the main loop stood, LR_*) */
    else if (r.run.at >= LR_SAVE && r.run.at < LR_SETTINGS) p = put(p, "SAVE");
    else if (r.run.at == LR_SETTINGS) p = put(p, "SETUP");
    else if (r.run.at == LR_WORK) p = put(p, "WORK");
    else if (r.run.at == LR_DRAW) p = put(p, "DRAW");
    else if (r.run.at == LR_DRAWN) p = put(p, "DRAWN");
    else if (r.run.at == LR_END) p = put(p, "END");
    else if (r.run.at > LR_BOOT && r.run.at < LR_B_END) p = put(put(p, "START "), LR_B_NAME[r.run.at - LR_BOOT - 1u]);
    else p = put_u(p, r.run.at);
    *p = 0;
    cv_text(6, 36, &FONT_S, s, C_ICE);
    if (r.kind == FRZ_CRASH) { p = put_hex(put(s, "PC "), r.crash[3]); p = put_hex(put(p, " "), r.crash[4]); }
    else if (r.run.pc_n) {                      /* where it was stuck: the first and the last PC sampled */
        p = put_hex(put(s, "STUCK "), r.run.pc[0]);
        if (r.run.pc_n > 1u && r.run.pc[r.run.pc_n - 1u] != r.run.pc[0]) p = put_hex(put(p, " "), r.run.pc[r.run.pc_n - 1u]);
    } else p = put(s, (int32_t)(r.run.isr_ms - r.run.ms) < 1500 ? "STUCK --, THE AUDIO STOOD TOO" : "STUCK --");
    *p = 0;
    cv_text(6, 54, &FONT_S, s, C_ICE);
    p = s; *p = 0;
    for (k = (int32_t)EV_N - 1; k >= 0 && ln < 4u; k--) {   /* the inputs, newest first, as words, four lines */
        const SdEv *v = &r.ev[k];
        char *q = t;
        uint32_t kind = v->kc >> 5, code = v->kc & 31u;
        if (!kind || kind == EV_KEY_UP || (kind == EV_BTN_UP && code != BTN_GLO)) continue;
        if (first) {                            /* (how long before the freeze the newest came) */
            uint32_t d = (((r.run.ms >> 3) - v->t8) & 0xFFFFu) * 8u;
            char h[32], *hp = put(h, "INPUTS BEFORE, NEWEST ");
            hp = put_u(hp, d / 1000u); *hp++ = '.'; *hp++ = (char)('0' + d / 100u % 10u); *put(hp, "S") = 0;
            cv_text(6, y, &FONT_S, h, C_ICE_D);
            y += 18u; first = 0;
        }
        if (kind == EV_BTN) q = put(q, btn_name(code));
        else if (kind == EV_BTN_UP) q = put(put(q, btn_name(code)), "^");
        else if (kind == EV_KEY) q = put_note(q, KEY0 + code);
        else { q = put(q, enc_name(code)); *q++ = v->val < 0 ? '-' : '+'; q = put_u(q, (uint32_t)(v->val < 0 ? -v->val : v->val)); }
        *q = 0;
        if ((uint32_t)(p - s) + (uint32_t)(q - t) + 1u > 29u) {   /* (the line full: the next) */
            cv_text(6, (int32_t)y, &FONT_S, s, C_ICE);
            y += 18u; ln++; p = s; *p = 0;
            if (ln >= 4u) break;
        }
        if (p != s) *p++ = ' ';
        p = put(p, t); *p = 0;
    }
    if (p != s && ln < 4u) cv_text(6, (int32_t)y, &FONT_S, s, C_ICE);
    (void)i;
}
static void pic_setup_full(void)                /* SETUP: each knob's choices as buttons under its name, the one lit
                                                   the setting (GLO: SYNC over TEMPO's, CORES over XPOSE's); TEMPO
                                                   its number and scale (a MIDI clock leading: its tempo, CLK); COLOUR
                                                   its name (not the colours: they break the design); the
                                                   CPU a strip of its own under them: the cores' lamps, the worst
                                                   interrupt of the last second as a gauge (red from half, Dinghy's
                                                   rule), the worst since the start a mark on it, MAX or the GAPs (GLO:
                                                   the battery's volts) */
{
    if (setup_log) { pic_frz(); return; }      /* (SELECT: the freeze log) */
    static const char *const NM[4] = {"TEMPO", "XPOSE", "MASTER", "COLOUR"}, *const TN[4] = {"DEMO 1", "DEMO 2", "CLEAR", "LOG"},
                      *const MN[4] = {"CLK IN", "CLK OUT", "CH IN", "CH OUT"};
    uint32_t l2 = lay_is(PAGE_SETUP, LU_MORE), tl = lay_is(PAGE_SETUP, LU_TOOLS), ml = lay_is(PAGE_SETUP, LU_MIDI), k,
             pm = cpu_permille;
#if FM1_CPU1
    const uint32_t cores = 1u;
#else
    const uint32_t cores = 0u;
#endif
    char s[16], *p;
    for (k = 0; k < 4u; k++) {
        const char *nm = tl ? TN[k] : ml ? MN[k] : !l2 ? NM[k] : k == 0u ? "RESYNC" : k == 1u ? (cores ? "CORES" : 0) :
                         k == 2u ? "CLICK" : 0;   /* (CLICK's name over its buttons, so they say what
                                                   they choose) */
        if (k) cv_line((int32_t)k * 60, 18, (int32_t)k * 60, 90, C_GRID);
        if (nm) cv_text(30 + (int32_t)k * 60 - text_w(&FONT_S, nm) / 2, 0, &FONT_S, nm, C_ICE_D);
    }
    if (tl) {                                   /* TOOLS: each a button, lit while it asks (OCT+ yes); LOG how many
                                                   (dark red: some), its knob (or SELECT) opens the newest */
        btn(4, 17, 52, "PLAY", clr_all_at && setup_ask == 2u);
        btn(64, 17, 52, "PLAY", clr_all_at && setup_ask == 3u);
        btn(124, 17, 52, "ALL", clr_all_at && setup_ask == 1u);
        if (frz_n) *put_u(s, frz_n) = 0; else *put(s, "NONE") = 0;
        btn(184, 17, 52, s, frz_n ? 2u : 0u);
    } else if (ml) {                            /* MIDI: each knob's choices, and under each a lamp
                                                   for what goes by now */
        uint32_t now = fm1_ms, beat = eng.clk_on || set.midi_co ? 0u : co_beat_at && now - co_beat_at < 80u;
        btn(4, 20, 52, "AUTO", !set.sync_int);  /* CLK IN: AUTO, a MIDI clock leads when it comes; OFF: not heard */
        btn(4, 42, 52, "OFF", set.sync_int);
        btn(64, 20, 52, "ON", !set.midi_co);    /* CLK OUT: the FM-1's tempo out over USB, START and STOP */
        btn(64, 42, 52, "OFF", set.midi_co);
        for (k = 2; k < 4u; k++) {              /* CH IN, CH OUT: the channel, a scale of 18 (ALL 1..16 OFF) */
            uint32_t v = k == 2u ? set.midi_ci % 18u : set.midi_cho < 16u ? set.midi_cho + 1u : 17u;
            int32_t x0 = (int32_t)k * 60 + 8, t, px = x0 + (int32_t)v * 44 / 17;
            const char *nm = CH_NAME[v];
            cv_text((int32_t)k * 60 + 30 - text_w(&FONT_S, nm) / 2, 17, &FONT_S, nm, v == 17u ? C_ICE_D : C_ICE);
            for (t = 0; t <= 17; t++) cv_rect(x0 + t * 44 / 17, 38, 1, t == 0 || t == 17 ? 4 : 2, C_ICE_D);
            cv_rect(x0, 41, 45, 1, C_GRID);
            cv_box(px - 1, 33, 3, 9, C_ICE);
        }
        {                                       /* the lamps: what came in, what went out (red: it is used) */
            static const char *const LN[4] = {"IN", "OUT", "IN", "OUT"};
            uint32_t lit[4], clk_seen = mi_clk_at && now - mi_clk_at < 300u, note_seen = mi_note_at && now - mi_note_at < 120u;
            lit[0] = eng.clk_on ? 1u : clk_seen ? 2u : 0u;   /* (a clock that leads; one heard, not followed: dim) */
            lit[1] = beat ? 1u : 0u;            /* (each beat sent) */
            lit[2] = note_seen ? (mi_note_took ? 1u : 2u) : 0u;   /* (a note: played, or another channel's) */
            lit[3] = mo_note_at && now - mo_note_at < 120u ? 1u : 0u;
            for (k = 0; k < 4u; k++) {
                int32_t x = (int32_t)k * 60 + 8;
                cv_box(x, 70, 7, 7, lit[k] == 1u ? C_RED : lit[k] == 2u ? C_ICE_D : C_GRID);
                cv_text(x + 11, 64, &FONT_S, LN[k], lit[k] ? C_ICE : C_ICE_D);
            }
            if (eng.clk_on) {                   /* (a clock leads: its tempo by IN) */
                uint32_t b = eng.clk_beat;
                char *q = b ? put_u(s, (SD_FS * 60u + b / 2u) / b) : put(s, "---");
                *q = 0;
                cv_text(30 - text_w(&FONT_S, s) / 2, 80, &FONT_S, s, C_RED);
            }
            if (mi_note_at) {                   /* (the channel the last note came on) */
                *put_u(put(s, "CH"), mi_note_ch) = 0;
                cv_text(150 - text_w(&FONT_S, s) / 2, 80, &FONT_S, s, C_ICE_D);
            }
        }
    } else if (l2) {                            /* MORE: RESYNC, CORES and CLICK, each its choices (the battery's
                                                   volts in the strip under them) */
        static const char *const BARS[4] = {"1", "2", "4", "8"};
        uint32_t c, r = (set.resync - 1u) % SD_RSS;
        btn(4, 20, 52, RSY_NAME[SD_RS_OFF], r == SD_RS_OFF);   /* RESYNC: OFF, MASTER, then the bars a small button
                                                   each in a row, BARS under them */
        btn(4, 42, 52, RSY_NAME[SD_RS_MASTER], r == SD_RS_MASTER);
        for (c = 0; c < 4u; c++) btn(5 + (int32_t)c * 13, 64, 11, BARS[c], r == SD_RS_BAR1 + c);
        cv_text(30 - text_w(&FONT_S, "BARS") / 2, 81, &FONT_S, "BARS", C_ICE_D);
#if FM1_CPU1
        btn(64, 20, 52, "2", !set.one_core);    /* CORES, from the next start */
        btn(64, 42, 52, "1", set.one_core);
#endif
        for (c = 0; c < 3u; c++) btn(124, 20 + (int32_t)c * 22, 52, CLICK_NAME[c], set.click == c);   /* CLICK */
    } else {                                    /* TEMPO (a MIDI clock's: its own, CLK) XPOSE MASTER COLOUR */
        if (eng.clk_on) {
            uint32_t b = eng.clk_beat;
            p = b ? put_u(s, (SD_FS * 60u + b / 2u) / b) : put(s, "---");
            *put(p, " CLK") = 0;
        } else *put_u(s, set.bpm) = 0;
        cv_text(30 - text_w(&FONT_S, s) / 2, 17, &FONT_S, s, eng.clk_on ? C_RED : C_ICE);
        if (!eng.clk_on) {                      /* (its scale, as a knob's) */
            int32_t t, px = 8 + (int32_t)((uint32_t)set.bpm - 40u) * 44 / 200;
            for (t = 0; t <= 10; t++) cv_rect(8 + t * 44 / 10, 38, 1, t % 5 ? 2 : 4, C_ICE_D);
            cv_rect(8, 41, 45, 1, C_GRID);
            cv_rect(8, 40, px - 8, 2, C_ICE);
            cv_box(px - 1, 33, 3, 9, C_ICE);
        }
        btn(64, 20, 52, "IN KEY", !set.xchrom);
        btn(64, 42, 52, "CHROM", set.xchrom);
        btn(124, 20, 52, "SEQ A", !set.master);
        btn(124, 42, 52, "SEQ B", set.master);
        cv_text(210 - text_w(&FONT_S, ACC_NAME[set.accent % SD_ACCENTS]) / 2, 17, &FONT_S, ACC_NAME[set.accent % SD_ACCENTS], C_ICE);
    }
    cv_frame(2, 100, 236, 52, C_ICE_D);         /* the CPU */
    cv_text(8, 104, &FONT_S, "CPU", C_ICE_D);
#if FM1_CPU1
    {                                           /* the cores, a lamp each (2026-11-17): the first always lit; the second
                                                   lit while it runs, red once it gave up, dark if it never started */
        uint16_t c2 = fm1_cpu1_on && !eng.sp_room ? C_ICE :
                      fm1_cpu1_gave_up && fm1_cpu1_gave_up != FM1_CPU1_OFF ? C_RED : C_GRID;
        cv_box(44, 108, 7, 7, C_ICE);
        cv_box(57, 108, 7, 7, c2);
    }
#endif
    {
        uint32_t f = pm == 0xFFFFFFFFu ? 0u : (pm > 1000u ? 1000u : pm) * 104u / 1000u;
#if UI_V2
        {                                       /* (the UI round: a gauge of 26 lamps in a frame, the half and over red) */
            uint32_t q, lit = pm == 0xFFFFFFFFu ? 0u : (pm > 1000u ? 1000u : pm) * 26u / 1000u;
            cv_brackets(72, 100, 120, 22, 4, C_ICE_D);
            for (q = 0; q < 26u; q++) cv_rect(80 + (int32_t)q * 4, 106, 3, 8, q < lit ? (q >= 13u ? C_RED : C_ICE) : (q >= 13u ? C_RED_D : C_GRID));
            f = 0;
        }
#else
        cv_rect(80, 110, 104, 4, C_GRID);
#endif
        if (f) cv_rect(80, 110, (int32_t)f, 4, pm >= 500u ? C_RED : C_ICE_D);
        cv_rect(132, 107, 1, 2, C_ICE_D);       /* (half: the rule) */
        if (cpu_max) {
            uint32_t hm = (cpu_max > 1000u ? 1000u : cpu_max) * 104u / 1000u;
            cv_rect(80 + (int32_t)hm, 106, 1, 12, cpu_max >= 1000u ? C_RED : C_ICE);
        }
        if (pm == 0xFFFFFFFFu || !pm) p = put(s, "--");
        else { p = put_u(s, (pm + 5u) / 10u); *p++ = '%'; }
        *p = 0;
        cv_text(192, 104, &FONT_S, s, pm != 0xFFFFFFFFu && pm >= 500u ? C_RED : C_ICE);
    }
    if (!l2 || !batt) {                         /* since the start: the gaps in red, else the worst */
        if (cpu_over) { p = put_u(put(s, "GAP "), cpu_over > 999u ? 999u : cpu_over); *p = 0; }
        else if (cpu_max) { p = put(put_u(put(s, "MAX "), (cpu_max + 5u) / 10u), "%"); *p = 0; }
        else *s = 0;
        if (*s) cv_text(80, 128, &FONT_S, s, cpu_over ? C_RED : C_ICE_D);
#if defined(FELUCCA_UAC) && FELUCCA_UAC && !defined(DINGHY_HOST) && !defined(DINGHY_WEB)
        if (uac.starts) {                       /* USB audio, once a computer or an iPad has recorded: the
                                                   rate it took, and the stream's gaps since the start in red (a ring
                                                   empty or full, a frame with no packet) */
            uint32_t g = uac.underruns + uac.overruns + uac.missed;
            p = put(s, uac.r48 ? "USB 48K" : "USB 44K");
            if (g) { *p++ = ' '; p = put_u(p, g > 999u ? 999u : g); }
            *p = 0;
            cv_text(140, 128, &FONT_S, s, g ? C_RED : C_ICE_D);
        }
#endif
        if (frz_n) { p = put_u(put(s, "LOG "), frz_n); *p = 0; cv_text(232 - text_w(&FONT_S, s), 128, &FONT_S, s, C_RED); }   /* (a
                                                   freeze kept: SELECT, or TOOLS' LOG, shows it) */
    } else {                                    /* GLO: the battery's volts */
        uint32_t mv = batt_mv();
        p = put_u(s, mv / 1000u); *p++ = '.'; *p++ = (char)('0' + mv / 100u % 10u); *p++ = (char)('0' + mv / 10u % 10u);
        *p++ = 'V'; *p = 0;
        cv_text(80, 128, &FONT_S, s, C_ICE_D);
    }
}

#if UI_V2
static void pic_arp_v2(void)                    /* ARP as a pulse train (the UI round, 2026-11-26): its run in the mode's
                                                   order, each step a pulse as wide as GATE at its note's height (the
                                                   held notes', else three), the octaves as lanes; the step playing lit
                                                   red, the run's place a line; how many notes read out */
{
    enum { X0 = 8, W = 224, Y0 = 18 };
    int32_t YB = (int32_t)H_PIC - 10, H = YB - Y0;
    uint32_t k, nn = eng.arp_n ? eng.arp_n : 3u, len = nn * (set.aoct ? set.aoct : 1u), n = 16u, w, lo = 127, hi = 0;
    uint32_t cyc = set.amode == SD_AM_UPDN && len > 1u ? 2u * len - 2u : len;
    uint32_t cur = eng.arp_on && eng.arp_playing ? eng.arp_i % (cyc ? cyc : 1u) : 0xFFu;
    char s[24], *p;
    w = (uint32_t)W / n;
    cv_brackets(0, Y0 - 4, 240, YB - Y0 + 10, 6, C_ICE_D);
    for (k = 0; k < (set.aoct ? set.aoct : 1u); k++) {   /* the octaves: a lane each */
        int32_t y = YB - (int32_t)(k + 1u) * H / (int32_t)(set.aoct ? set.aoct : 1u), x;
        for (x = X0; x < X0 + W; x += 3) cv_pset(x, y, C_GRID);
    }
    for (k = 0; k < nn; k++) if (eng.arp_n) { if (eng.arp_note[k] < lo) lo = eng.arp_note[k]; if (eng.arp_note[k] > hi) hi = eng.arp_note[k]; }
    for (k = 0; k < n; k++) {
        uint32_t j, oc, i, note;
        int32_t h, x = X0 + (int32_t)(k * w), pw = (int32_t)(w * set.agate / 100u);
        if (set.amode == SD_AM_RND) j = (k * 7u + 3u) % len;
        else if (set.amode == SD_AM_UPDN && len > 1u) { uint32_t c = 2u * len - 2u, q = k % c; j = q < len ? q : c - q; }
        else { j = k % len; if (set.amode == SD_AM_DOWN) j = len - 1u - j; }
        oc = j / nn; i = j % nn;
        note = eng.arp_n ? eng.arp_note[i] : 48u + i * 4u;
        if (!eng.arp_n) { lo = 48u; hi = 56u; }
        h = (int32_t)(((oc * 12u + note - lo) * (uint32_t)(H - 8)) / ((set.aoct ? set.aoct : 1u) * 12u + (hi - lo) + 1u)) + 4;
        if (pw < 2) pw = 2;
        cv_line(x + pw / 2, YB, x + pw / 2, YB - h + 3, k % (cyc ? cyc : 1u) == cur ? C_RED_D : C_GRID);   /* (its stem) */
        if (k % (cyc ? cyc : 1u) == cur) {
            cv_halo(x, YB - h, x + pw - 1, YB - h, C_RED, 3u);
            cv_box(x, YB - h - 2, pw, 5, C_RED);
            cv_line(x, YB - h + 3, x, YB, C_RED_D);
        } else cv_box(x, YB - h - 2, pw, 5, eng.arp_on ? C_ICE_D : C_OFF);
        cv_rect(x, YB + 2, 1, 3, C_ICE_D);
    }
    if (!eng.arp_on) p = s;
    else if (!eng.arp_n) p = put(s, "ON: PLAY KEYS");
    else { p = put(s, "ON: "); p = put_u(p, eng.arp_n); p = put(p, eng.arp_n == 1u ? " NOTE" : " NOTES"); }
    if (set.ahold) p = put(p, p > s ? " HOLD" : "HOLD");
    *p = 0;
    cv_text(6, 0, &FONT_S, s, eng.arp_on ? C_RED : C_ICE_D);
}
#endif
static void pic_arp(void)                       /* the run: three notes over OCT octaves in the mode's order */
{
    if (keep_ask_at) { draw_keep(); return; }   /* (KEEP asked: which track) */
#if UI_V2
    pic_arp_v2();
    return;
#endif
    enum { X0 = 6, W = 228, Y0 = 18, H = 82 };
    uint32_t k, len = 3u * set.aoct, n = len > 12u ? 12u : len, w = W / 12u;
    char s[24], *p;
    cv_line(X0, Y0 + H, X0 + W - 1, Y0 + H, C_GRID);
    for (k = 0; k < 12u; k++) {
        uint32_t j, h;
        if (set.amode == SD_AM_RND) j = (k * 7u + 3u) % len;
        else if (set.amode == SD_AM_UPDN && len > 1u) { uint32_t c = 2u * len - 2u, q = k % c; j = q < len ? q : c - q; }
        else { j = k % len; if (set.amode == SD_AM_DOWN) j = len - 1u - j; }
        h = 4u + j * (uint32_t)(H - 8) / (len > 1u ? len - 1u : 1u);
        cv_rect(X0 + (int32_t)(k * w), Y0 + H - (int32_t)h, (int32_t)(w * set.agate / 100u) + 1, (int32_t)h,
                k < n || set.amode == SD_AM_UPDN ? (eng.arp_on ? C_ICE : C_ICE_D) : C_GRID);
    }
    if (!eng.arp_on) p = s;                     /* (off: the top line's lamp says it, and the hint line what EDIT
                                                   does) */
    else if (!eng.arp_n) p = put(s, "ON: PLAY KEYS");
    else { p = put(s, "ON: "); p = put_u(p, eng.arp_n); p = put(p, eng.arp_n == 1u ? " NOTE" : " NOTES"); }
    if (set.ahold) p = put(p, p > s ? " HOLD" : "HOLD");
    *p = 0;
    cv_text(6, 0, &FONT_S, s, eng.arp_on ? C_RED : C_ICE_D);
}

static uint16_t c_dim(uint16_t c, uint32_t a)    /* c at a / 256 of its light (toward black) */
{
    uint32_t r = (c >> 11) * a >> 8, g = ((c >> 5) & 63u) * a >> 8, b = (c & 31u) * a >> 8;
    return (uint16_t)((r > 31u ? 31u : r) << 11 | (g > 63u ? 63u : g) << 5 | (b > 31u ? 31u : b));
}
static uint32_t seq_notes_of(const SdStep *st, uint8_t *ns)   /* a step's notes as written: its own, then its chord's */
{
    uint32_t n = 1, i;
    ns[0] = st->note;
    for (i = 0; i < 3u; i++)
        if (st->chord[i]) {
            int32_t c = (int32_t)st->note + st->chord[i];
            if (c >= 0 && c <= 127) ns[n++] = (uint8_t)c;
        }
    return n;
}
enum { SQ_LY = UI_V2 ? 100 : 86, SQ_PY = UI_V2 ? 80 : 68 };   /* SEQ's line under the notes, and PARTS' PLAYS:
                                                   in the middle of the rows the notes leave (86 and 68 would sit on
                                                   the notes' last line in the picture's 120 rows) */
static void pic_seq(void)                       /* SEQ, RADAR: the pattern, the bank's steps as lines, the keys */
{
    uint8_t bd[SD_SEGS + 1u];
    uint32_t sc = sd_seg_bounds(&seqp, bd), k, lo = 127, hi = 0, play = eng.seq_run ? eng.t[seq_trk].seq_shown : 0xFFu;
    uint32_t lock = seq_trk && set.mode == SD_MODE_MONO, ts;
    int32_t tb;
    char s[40], *p;
    uint16_t lc = C_ICE_D;
    for (k = 0; k < SD_PSTEPS; k++) {           /* the whole pattern: segments in turn ice and dim, the playhead red */
        uint32_t seg = sd_seg_of(&seqp, k);
        uint16_t c = k >= seqp.len ? C_GRID : (seqp.seg_skip >> seg & 1u) ? C_RED_D : seg & 1u ? C_ICE_D : C_ICE;
        if (k == play) c = C_RED;
        cv_rect(8 + (int32_t)k * 3 + (int32_t)(k / 16u) * 3, 0, 2, k < seqp.len ? 4 : 2, c);
    }
    cv_rect(8 + (int32_t)seq_bank * 51, 6, 48, 1, C_RED);   /* the bank on the keys */
    for (k = 0; k < 16u; k++) {                 /* the range: every note heard in the bank, a chord's too */
        uint32_t i = seq_bank * 16u + k, nn, j;
        uint8_t ns[4];
        if (i >= seqp.len || seqp.step[i].type >= SD_ST_REST) continue;
        nn = seq_notes_of(seq_heard(&seqp, i), ns);   /* (a TIE: the notes it holds) */
        for (j = 0; j < nn; j++) { if (ns[j] < lo) lo = ns[j]; if (ns[j] > hi) hi = ns[j]; }
    }
    if (hi < lo) lo = hi = 45;
    lo = lo > 0u ? lo - 1u : 0u; hi = hi < 125u ? hi + 2u : 127u;
    if (hi - lo < 12u) { uint32_t m = (lo + hi) / 2u; lo = m > 6u ? m - 6u : 0u; hi = lo + 12u; }
    {                                           /* (the line under only when it
                                                   says something, REC, GLO, TOOLS, a lock, CLR; else the notes take
                                                   its room) */
        uint32_t line = seq_rec || shift() || lock || seq_clr_at;
        tb = seq_segmode ? 60 : line ? 78 : 96;
        ts = seq_segmode ? 24u : line ? 40u : 56u;
        if (UI_V2) { tb += 16; ts += 16u; }     /* (the UI round: the picture's 16 more rows to the notes) */
    }
    {   /* The notes as lines (no keyboard: it spans octaves):
         * each note a line at its pitch, as long as it sounds (its GATE, or on into a TIE or a HOLD that keeps it), lit
         * where it starts, fading as it is held; the step's note ice, a chord's red, a soft step dimmer. Behind them the
         * key's notes as faint lanes, its root's brighter. Playing: the step that plays lit, the rest dimmer, a red line
         * going through it. TIE: the notes go on; SLIDE a ramp in; REST a dot; SKIP a cross; PROB a red dot over */
        int32_t top = tb - (int32_t)ts - 10, bot = tb - 1, span = bot - 3 - top, n, x;
        uint32_t kr = sd_pat_key(set.xchrom ? &seqp : key_pat()) % 12u, run = play < SD_PSTEPS, lp, j;
        uint8_t rn[8], rx[8], nr = 0;           /* the lines going on: their notes, where they began */
#define SQ_Y(nt) (bot - 3 - (int32_t)(((int32_t)(nt) - (int32_t)lo) * span / (int32_t)(hi - lo)))
        for (n = (int32_t)lo; n <= (int32_t)hi; n++) {   /* the key's lanes (CHROM: its root's only) */
            uint32_t root = (uint32_t)n % 12u == kr;
            if (!root && (set.xchrom || !key_has((uint32_t)n) || span < 3 * (int32_t)(hi - lo))) continue;
            for (x = 7; x < 233; x += root ? 1 : 3) cv_pset(x, SQ_Y(n) + 1, root ? c_dim(C_ICE_D, 96u) : C_GRID);
        }
        for (k = 0; k < 16u; k++) {
            uint32_t i = seq_bank * 16u + k, seg = sd_seg_of(&seqp, i), nn, pn = 0, xn = 0, hold;
            const SdStep *st = &seqp.step[i], *hs;
            uint8_t ns[4], pv[4], nx[4];
            uint32_t dim = seq_segmode && seg != (seq_dseg < sc ? seq_dseg : sc - 1u);   /* (PARTS: not the part
                                                   picked) */
            uint32_t lit = !run || i == play;
            x = 9 + (int32_t)k * 14;
            if (i >= seqp.len) { cv_rect(x + 4, bot - 1, 4, 1, C_GRID); continue; }
            if (i == bd[seg] && sc > 1u) {      /* a segment starts here: its letter and order */
                p = s;
                *p++ = (char)('A' + seg);
                p = put(p, SORDER_GLYPH[seqp.seg_order[seg] % SD_SORDERS]);
                *p = 0;
                cv_line(x - 2, 10, x - 2, bot, seq_segmode ? C_ICE : C_GRID);
                cv_text(x, 8, &FONT_S, s, seq_segmode && seg == seq_dseg ? C_RED : C_ICE_D);
            }
            if (st->type == SD_ST_REST) { cv_rect(x + 5, bot - 2, 2, 2, C_ICE_D); nr = 0; continue; }
            if (st->type == SD_ST_SKIP) {
                cv_line(x + 2, bot - 6, x + 9, bot - 1, C_RED_D); cv_line(x + 9, bot - 6, x + 2, bot - 1, C_RED_D);
                continue;
            }
            hs = seq_heard(&seqp, i);
            nn = seq_notes_of(hs, ns);
            hold = st->type == SD_ST_TIE || SD_IS_HOLD(st);
            if (hold && i > 0u && seqp.step[i - 1u].type < SD_ST_REST) pn = seq_notes_of(seq_heard(&seqp, i - 1u), pv);
            if (i + 1u < seqp.len) {            /* what the next step keeps of these */
                const SdStep *nx_st = &seqp.step[i + 1u];
                if (nx_st->type == SD_ST_TIE) { for (j = 0; j < nn; j++) nx[j] = ns[j]; xn = nn; }
                else if (SD_IS_HOLD(nx_st)) xn = seq_notes_of(nx_st, nx);
            }
            {                                   /* the lines going on that this step does not keep: ended */
                uint32_t a, b, m = 0;
                for (a = 0; a < nr; a++) {
                    for (b = 0; b < nn && !(hold && ns[b] == rn[a]); b++) {}
                    if (b < nn) { rn[m] = rn[a]; rx[m] = rx[a]; m++; }
                }
                nr = (uint8_t)m;
            }
            for (j = 0; j < nn; j++) {
                uint32_t g = st->gate < 1u ? 1u : st->gate > SD_GATE_MAX ? SD_GATE_MAX : st->gate, a, cont = 0, on = 0;
                int32_t y = SQ_Y(ns[j]), xs, xe, xx, r0 = x + 1;
                uint16_t col = j ? C_RED : C_ICE, hi_c = j ? C_GLINT : C_WHITE;
                for (a = 0; a < pn; a++) if (pv[a] == ns[j]) cont = 1;
                if (st->type == SD_ST_TIE && i > 0u && seqp.step[i - 1u].type < SD_ST_REST) cont = 1;
                for (a = 0; a < xn; a++) if (nx[a] == ns[j]) on = 1;
                for (a = 0; a < nr && rn[a] != ns[j]; a++) {}
                if (cont && a < nr) r0 = rx[a];
                else if (cont) r0 = x - 20;     /* (begun before this bank) */
                if (a == nr && nr < 8u) { rn[nr] = ns[j]; rx[nr] = (uint8_t)(r0 < 0 ? 0 : r0); nr++; }
                else if (a < nr && !cont) rx[a] = (uint8_t)r0;
                xs = cont ? x - 2 : x + 1;
                xe = on ? x + 11 : x + 2 + (int32_t)(g * 9u / 100u);
                for (xx = xs; xx <= xe; xx++) {   /* its line: a glow over and under, a lit edge, fading as it is held */
                    int32_t d = (xx - r0) * 86 / 100;
                    uint32_t f = 256u - (uint32_t)(d < 0 ? 0 : d > 86 ? 86 : d);
                    if (hs->vel < 110u) f = f * 225u >> 8;
                    if (!lit) f = f * 200u >> 8;
                    if (dim) { cv_rect(xx, y, 1, 4, C_GRID); continue; }
                    cv_pset(xx, y - 1, c_dim(col, f * 90u >> 8));
                    cv_pset(xx, y, run && lit ? c_dim(hi_c, f) : c_dim(col, f + 40u > 256u ? 256u : f + 40u));
                    cv_pset(xx, y + 1, c_dim(col, f));
                    cv_pset(xx, y + 2, c_dim(col, f));
                    cv_pset(xx, y + 3, c_dim(col, f * 150u >> 8));
                    cv_pset(xx, y + 4, c_dim(col, f * 50u >> 8));
                }
                if (!cont && !dim) {            /* where it starts: a lamp */
                    cv_rect(x + 1, y - 1, 3, 6, lit ? col : c_dim(col, 200u)); cv_rect(x + 2, y, 1, 4, lit ? hi_c : col);
                    if (st->type == SD_ST_SLIDE && i > 0u && seqp.step[i - 1u].type < SD_ST_REST)
                        cv_line(x - 3, SQ_Y(seq_heard(&seqp, i - 1u)->note) + 1, x + 1, y + 1, C_RED);   /* (the ramp
                                                   in) */
                }
                if (!on && !dim) cv_rect(xe + 1, y, 1, 4, c_dim(col, 90u));
                if (!j && st->type == SD_ST_NOTE && st->ratchet > 1u && !SD_IS_HOLD(st)) {   /* RATCHET: cut in its
                                                   hits */
                    uint32_t r, rr = st->ratchet > SD_RATCHET_MAX ? SD_RATCHET_MAX : st->ratchet, b2;
                    for (r = 1; r < rr; r++)
                        for (b2 = 0; b2 < nn; b2++) cv_rect(x + 1 + 11 * (int32_t)r / (int32_t)rr, SQ_Y(ns[b2]) - 1, 1, 6, C_BG);
                }
            }
            if (SD_PROB(st) < 100u && st->type <= SD_ST_SLIDE) {   /* PROB: a red dot over its top note */
                int32_t yt = bot;
                for (j = 0; j < nn; j++) if (SQ_Y(ns[j]) < yt) yt = SQ_Y(ns[j]);
                cv_rect(x + 5, yt - 5, 2, 2, C_RED);
            }
            if (i == seq_cur && !seq_segmode) cv_frame(x - 2, top - 5, 15, bot - top + 7, C_RED);
        }
        if (run && !seq_segmode && play / 16u == seq_bank) {   /* playing: the red line through its step */
            const SdSeqT *tt = &eng.t[seq_trk];
            lp = (tt->seq_step_q8 >> 8) ? (tt->seq_pos_q8 >> 8) * 12u / (tt->seq_step_q8 >> 8) : 0u;
            x = 9 + (int32_t)(play % 16u) * 14 + (int32_t)(lp > 12u ? 12u : lp);
            cv_rect(x - 1, top - 3, 3, bot - top + 4, c_dim(C_RED, 80u));
            cv_rect(x, top - 3, 1, bot - top + 4, C_RED);
        }
#undef SQ_Y
    }
    if (seq_segmode) {                          /* the part picked framed (as far as this bank shows it); then how
                                                   the parts play, in turn: each its letter, its order, its repeats
                                                   (a skipped one left out); then what the keys do */
        uint32_t g = seq_dseg < sc ? seq_dseg : sc - 1u, f = bd[g], l = bd[g + 1u] - 1u, b0 = seq_bank * 16u;
        if (l >= b0 && f < b0 + 16u) {
            int32_t x0 = 9 + (int32_t)((f > b0 ? f : b0) - b0) * 14 - 1, x1 = 9 + (int32_t)((l < b0 + 15u ? l : b0 + 15u) - b0) * 14 + 13;
            cv_frame(x0, 22, x1 - x0, 42, C_RED);
        }
        p = put(s, "PLAYS");
        for (k = 0; k < sc && p < s + 33; k++) {   /* (six at most a part: 39 and its end fit) */
            uint32_t r = seqp.seg_rep[k] < 1u ? 1u : seqp.seg_rep[k];
            if (seqp.seg_skip >> k & 1u) continue;
            *p++ = ' '; *p++ = (char)('A' + k);
            p = put(p, SORDER_GLYPH[seqp.seg_order[k] % SD_SORDERS]);
            if (r > 1u) { *p++ = 'x'; *p++ = (char)('0' + r); }
        }
        *p = 0;
        cv_text(6, SQ_PY, &FONT_S, s, C_ICE);
        if (!seq_rec && !shift() && !seq_clr_at) { cv_text(6, SQ_LY, &FONT_S, "SELECT PICKS THE PART", C_ICE_D); return; }
    }
    /* the line under: what the keys do now */
    if (seq_clr_at) {                           /* CLEAR asked (TOOLS' K3) */
        cv_text(6, SQ_LY, &FONT_S, seq_trk ? "CLEAR SEQ B? OCT+ YES" : "CLEAR SEQ A? OCT+ YES", C_RED);
        return;
    }
    if (seq_rec) {                              /* REC (or DUB) STEP or LIVE, the two buttons a TIE and a REST */
        int32_t x = cv_text(6, SQ_LY, &FONT_S, seq_dub ? "DUB" : "REC", C_RED);
        if (!seq_dub) x = cv_text(x + 8, SQ_LY, &FONT_S, set.rec_poly ? "POLY" : "MONO", C_RED);   /* (TOOLS' K4) */
        x = cv_text(x + 8, SQ_LY, &FONT_S, eng.seq_run ? "LIVE" : "STEP", C_ICE);
        if (x + 12 + text_w(&FONT_S, "ENV TIE LFO REST") <= 234) cv_text(x + 12, SQ_LY, &FONT_S, "ENV TIE LFO REST", C_ICE_D);
        return;
    }
    if (shift()) { p = put(s, "KEYS TRANSPOSE"); lc = C_RED; }   /* GLO: every key transposes (their lights) */
    else if (lock) { p = put(s, "B NEEDS DUO OR POLY: SEL"); lc = C_RED; }
    else return;                                /* (the keys play: no line; GLO says what they do then) */
    *p = 0;
    cv_text(6, SQ_LY, &FONT_S, s, lc);
}

/* ORBIT, the song, as its knobs are. Its layers as every page's (no row of tabs over the song): GLO's red on the
 * knobs (LANES), and with GLO (or a layer open) a line at the bottom, as SEQ's, with the black keys' jobs, MACRO (B4)
 * and SETUP (B10), lit where one is open. The picture a timeline: the song left to right, each step a block as
 * wide as its LOOPS (how long it lasts), a row each for SEQ A's pattern, SEQ B's ("--": as it plays, a line) and the
 * drums' beat (a crossed box: off there), the pattern's number in the block where it fits; the steps' ticks and
 * numbers under them; under those the changes as curves over the whole song (a step's value held, or with GLIDE a
 * slope to the next step's); the step picked red, a red line where the song plays now. SONG: the blocks full, the
 * first two curves that move dim; LANES (GLO) and MACRO (B4): the blocks a thin strip, their four curves (XPOS A,
 * XPOS B, the two lanes; the four macros) bright, the picked step's piece red */
enum { OT_X0 = 22, OT_W = 214 };              /* the timeline's left (a curve's name before it), its width */
static int32_t orb_vat(uint32_t row, uint32_t st)   /* a curve's value at step st: XPOS A, XPOS B, lane 1, lane 2,
                                                   the four macros, then LOOP's and FREEZE's pitch */
{
    st %= SD_ORB_STEPS;
    return row == 0u ? orbp.xa[st] : row == 1u ? orbp.xb[st] : row < 4u ? orbp.lane[row - 2u][st] :
           row < 8u ? orbp.mac[row - 4u][st] : sd_orb_tail(&orbp, row - 8u, st);
}
static void orb_curve(uint32_t row, int32_t ym, int32_t half, const uint32_t *cum, uint32_t total, uint32_t len,
                      int32_t pick, uint16_t c)   /* a curve over the song, ym its 0, half its reach (pick: its red
                                                   piece, -1 none) */
{
    static const char *const NM[10] = {"XA", "XB", "L1", "L2", "MU", "MV", "BR", "M4", "LP", "FZ"};
    uint32_t i, gl = row == 2u ? (orbp.glide & SD_OG_L1) : row == 3u ? (orbp.glide & SD_OG_L2) : row >= 4u && row < 8u ? (orbp.glide & SD_OG_MAC) : 0u;
    int32_t rng = row < 2u ? 24 : row >= 8u ? 12 : 100, py = ym;
    cv_text(2, ym - 8, &FONT_S, NM[row % 10u], gl ? C_RED : c == C_ICE ? C_ICE_D : C_GRID);
    for (i = 0; i < len; i++) {
        int32_t x0 = OT_X0 + (int32_t)(cum[i] * OT_W / total), x1 = OT_X0 + (int32_t)(cum[i + 1u] * OT_W / total) - 1;
        int32_t v = orb_vat(row, i), y = ym - v * half / rng;
        uint16_t cc = (int32_t)i == pick ? C_RED : c;
        if (i) cv_line(x0, py, x0, y, c);
        if (gl) {                               /* GLIDE: through the step to the next one's value (the end: back to
                                                   the first, or held) */
            int32_t vn = i + 1u < len ? orb_vat(row, i + 1u) : orbp.end == SD_OE_STOP ? v : orb_vat(row, 0);
            int32_t yn = ym - vn * half / rng;
            cv_line(x0, y, x1, yn, cc);
            py = yn;
        } else { cv_line(x0, y, x1, y, cc); py = y; }
    }
}
static void pic_orbit(void)
{
    uint32_t len = SD_ORB_LEN(&orbp), pick = orb_cur % SD_ORB_STEPS, layer = pg_lay[PAGE_ORB];
    uint32_t curves = layer == LO_PITCH || layer == LO_LANE || layer == LO_MACRO;
    uint32_t cum[SD_ORB_STEPS + 1u], total, i, r;
    int32_t rh = curves ? 5 : 12, rs = curves ? 7 : 16, ry = curves ? 22 : 49, bottom = UI_V2 ? (int32_t)H_PIC - 2 : 100;
    if (len > SD_ORB_STEPS) len = SD_ORB_STEPS;
    cum[0] = 0;
    for (i = 0; i < len; i++) cum[i + 1u] = cum[i] + SD_ORB_LOOPS(&orbp, i);
    total = cum[len] ? cum[len] : 1u;
    for (r = 0; r < 2u; r++) {                  /* the blocks: SEQ A, SEQ B */
        int32_t y = 1 + (int32_t)r * rs;
        if (!curves) cv_text(4, y - 2, &FONT_S, r == 0u ? "A" : "B", C_ICE_D);
        for (i = 0; i < len; i++) {
            uint32_t v = orbp.pat[r][i], sel = i == pick;
            int32_t x0 = OT_X0 + (int32_t)(cum[i] * OT_W / total), x1 = OT_X0 + (int32_t)(cum[i + 1u] * OT_W / total) - 2;
            int32_t w = x1 - x0 + 1;
            uint16_t c = sel ? C_RED : curves ? C_OFF : orbp.on ? C_ICE_D : C_OFF;
            if (w < 1) w = 1;
            if (!v) {                           /* (as it plays: a line; picked, a dark red box round it) */
                if (sel) cv_edge(x0, y, w, rh, C_RED_D);
                cv_rect(x0, y + rh / 2, w, 1, sel ? C_RED : C_GRID);
                continue;
            }
            if (sel) cv_box(x0, y, w, rh, C_RED); else cv_edge(x0, y, w, rh, c);   /* (the same shape picked or not) */
            if (!curves && w >= 20) {
                char t[3] = {(char)('0' + v / 10u), (char)('0' + v % 10u), 0};
                cv_text(x0 + 3, y - 1, &FONT_S, t, sel ? C_BG : orbp.on ? C_ICE : C_ICE_D);
            }
        }
    }
    for (i = 0; i <= len; i++) {                /* the steps: a tick where each starts, its number where it fits (the
                                                   picked one's always, red, a red bar under it) */
        int32_t x0 = OT_X0 + (int32_t)(cum[i] * OT_W / total), x1 = i < len ? OT_X0 + (int32_t)(cum[i + 1u] * OT_W / total) : x0;
        if (UI_V2) { cv_pset(x0, ry, C_ICE_D); cv_rect(x0 - 1, ry + 1, 3, 1, C_ICE_D); cv_pset(x0, ry + 2, C_ICE_D); }   /* (a waypoint) */
        else cv_rect(x0, ry, 1, 4, C_ICE_D);
        if (i == pick) cv_rect(x0, ry + 5, x1 - x0 > 1 ? x1 - x0 - 1 : 1, 2, C_RED);
        if (i < len && (i == pick || x1 - x0 >= (i >= 9u ? 24 : 15))) {
            char t[4];
            *put_u(t, i + 1u) = 0;
            cv_text(x0 + 3, ry - 3, &FONT_S, t, i == pick ? C_RED : C_ICE_D);
        }
        if (i == len && orbp.end == SD_OE_STOP) cv_box(x0 - 2, ry - 1, 4, 6, C_RED);   /* (END STOP: it ends here) */
    }
    if (curves) {                               /* PITCH, LANE, MACRO: their curves, bright (PITCH: XPOS A, XPOS B,
                                                   LOOP, FREEZE; LANE: the two lanes; MACRO: the four) */
        static const uint8_t ROWS[3][4] = {{0, 1, 8, 9}, {2, 3, 0xFF, 0xFF}, {4, 5, 6, 7}};
        const uint8_t *rw = ROWS[layer == LO_PITCH ? 0 : layer == LO_LANE ? 1 : 2];
        for (r = 0; r < 4u; r++)
            if (rw[r] != 0xFFu) orb_curve(rw[r], 40 + (int32_t)r * 13, 5, cum, total, len, (int32_t)pick, C_ICE);
    } else {                                    /* SONG, SETUP: the first two that move, dim */
        static const uint8_t ROWS[6] = {0, 1, 8, 9, 2, 3};
        uint32_t n = 0;
        for (r = 0; r < 6u && n < 2u; r++) {
            uint32_t moves = 0;
            for (i = 0; i < len; i++) moves |= orb_vat(ROWS[r], i) != 0;
            if (!moves) continue;
            orb_curve(ROWS[r], 72 + (int32_t)n * 19, 7, cum, total, len, -1, C_ICE_D);
            n++;
        }
    }
    if (orbp.on && eng.seq_run && eng.orb_shown < len) {   /* where it plays now: its step, the loops done there, the
                                                   way through this loop (the master's, measured) */
        uint32_t st = eng.orb_shown, ld = st == eng.orb_step ? eng.orb_loops : 0u, sb = eng.orb_loop_sb, t = eng.orb_loop_t;
        uint32_t f = sb ? (t >= sb ? 255u : t * 256u / sb) : 0u, pos = (cum[st] + ld) * 256u + f;
        int32_t x = OT_X0 + (int32_t)(pos * OT_W / (total * 256u));
        if (UI_V2) { cv_halo(x, 0, x, bottom - 1, C_RED, 2u); cv_line(x - 3, bottom - 4, x, bottom - 1, C_RED); cv_line(x + 3, bottom - 4, x, bottom - 1, C_RED); }
        cv_rect(x, 0, 1, bottom, C_RED);
    }
}

/* BLAST and NOISE, one picture: the shield head on, a grid of cells, and what strikes it (the ship itself out of sight).
 * A column of cells stands over each step of the rows below, so a hit lands straight over its own step. At rest it is a
 * map of the two patterns: BLAST's steps cells filled red, their height the step's PITCH (the middle: TUNE), NOISE's
 * cells outlined, their height its COLOR (dark low, bright high), a long one's tinted. A hit lights them. BLAST's: the
 * shot from the one gun at the top, the cell white, then ring on ring of cells round it (VEL and DECAY how many and how
 * long), RING its rim lit as long as it rings; SCATTER, FOLLOW and B TUNE put it on another cell than the map's. NOISE's:
 * the cell's outline and, the longer it is, more of the cells round it, going out one by one. Under it the two rows, the
 * page's own red: a bar its step's VEL, cut in as many as its ROLL; an outlined box one that chance (PROB under 100 %) or
 * something else than steps (RADAR, a track) strikes; past LENGTH a line; under each the step it plays, the one SELECT
 * picks framed */
enum { HX_COLS = 16, HX_LOG = 8 };              /* a cell: its column q (a step's; -1 and 16 the frame's halves) and its
                                                   height in half cells, v (even in the odd columns, odd in the even) */
typedef struct { uint32_t at; int8_t q; uint8_t v, vel, len; } HxHit;   /* a hit: when, the cell; NOISE's DECAY (a place) */
static HxHit hx_k[HX_LOG], hx_n[HX_LOG];        /* the last ones, BLAST's and NOISE's */
static uint32_t hx_drawn;                       /* the picture last drawn (after a pause: hits since are not new) */
static uint16_t hx_kc, hx_nc, hx_kr, hx_nr;     /* the hits counted so far; the steps struck in the last round */
static uint8_t hx_ki, hx_ni, hx_st, hx_ns;      /* the logs' next places; the rows' steps last drawn */
static const int8_t HX_W[9] = {9, 9, 8, 8, 7, 6, 6, 5, 5};   /* a cell's half width, 0 .. 8 rows from its middle (the
                                                   sides of two neighbours the same pixels) */
static int32_t st_x(uint32_t i) { return 13 + (int32_t)i * 14; }   /* a step's box, 12 wide */
static int32_t hx_x(int32_t q) { return 19 + q * 14; }   /* a cell's middle */
static int32_t hx_y(int32_t v) { return 4 + v * 8; }
static uint32_t hx_v(int32_t q, int32_t y)      /* the whole cell of column q nearest to y */
{
    int32_t r = q & 1 ? (y - 4 + 7) >> 4 : (y - 12 + 7) >> 4;
    return (uint32_t)(q & 1 ? 2 * (r < 1 ? 1 : r > 4 ? 4 : r) : 2 * (r < 0 ? 0 : r > 4 ? 4 : r) + 1);
}
static uint32_t hx_far(int32_t q, int32_t v, const HxHit *h)   /* how many cells away */
{
    int32_t a = q - h->q, b = v - h->v;
    a = a < 0 ? -a : a; b = b < 0 ? -b : b;
    return (uint32_t)(b > a ? (a + b) / 2 : a);
}
static void hx_px(int32_t x, int32_t y, uint16_t c, uint32_t a)   /* a pixel on the shield, c at a / 7 */
{
    if (y < 2 || y > 85 || x < 2 || x > 237) return;
    if (a >= 7u) cv_pset(x, y, c); else cv_blend(x, y, c, a);
}
static void hx_rim(int32_t q, int32_t v, uint32_t left, uint16_t c, uint32_t a)   /* its outline (left 0: its top and its
                                                   right sides, the grid's: the others are its neighbours') */
{
    int32_t x = hx_x(q), y = hx_y(v), i;
    for (i = -4; i <= 4; i++) { hx_px(x + i, y - 8, c, a); if (left) hx_px(x + i, y + 8, c, a); }
    for (i = -8; i <= 8; i++) {
        int32_t w = HX_W[i < 0 ? -i : i];
        hx_px(x + w, y + i, c, a);
        if (left) hx_px(x - w, y + i, c, a);
    }
}
static void hx_fill(int32_t q, int32_t v, uint16_t c, uint32_t a)   /* its inside, a pixel off the outline */
{
    int32_t i, j;
    if (!a) return;
    for (j = -6; j <= 6; j++) {
        int32_t w = HX_W[j < 0 ? -j : j] - 2;
        for (i = -w; i <= w; i++) hx_px(hx_x(q) + i, hx_y(v) + j, c, a);
    }
}
static uint32_t hx_rnd(uint32_t s) { s *= 2654435761u; s ^= s >> 15; s *= 2246822519u; return s ^ s >> 13; }
static int32_t hx_col(uint32_t col) { return 76 - (int32_t)(col > 100u ? 100u : col) * 64 / 100; }   /* COLOR's height */
static uint32_t hx_wide(uint32_t len)           /* how many cells round it a NOISE that long takes, 0 .. 3 */
{
    int32_t l = ((int32_t)len - SD_NL_MIN) * 3 / (SD_NL_MAX - SD_NL_MIN);
    return (uint32_t)(l < 0 ? 0 : l > 3 ? 3 : l);
}
static void hx_log(HxHit *h, int32_t q, int32_t y, uint32_t vel, uint32_t len)
{
    q = q < 0 ? 0 : q > HX_COLS - 1 ? HX_COLS - 1 : q;
    h->at = fm1_ms ? fm1_ms : 1u;
    h->q = (int8_t)q; h->v = (uint8_t)hx_v(q, y);
    h->vel = (uint8_t)vel; h->len = (uint8_t)len;
}
static void hx_watch(void)                      /* the hits since the last picture */
{
    const SdBlast *b = &eng.bl;
    uint32_t st = b->step, ns = b->nstep, cur = bl_at(page == PAGE_NOISE), late = fm1_ms - hx_drawn > 400u;
    uint32_t link = set.bl.non && !set.bl.nfire && set.bl.x[SD_BI_NOISE];
    if (st != hx_st && st < SD_BL_STEPS) hx_kr &= (uint16_t)~(1u << st);   /* (its box empty again as the step comes
                                                   round) */
    if (ns != hx_ns && ns < SD_BL_STEPS) hx_nr &= (uint16_t)~(1u << ns);
    hx_st = (uint8_t)st; hx_ns = (uint8_t)ns;
    if (b->cnt != hx_kc) {
        uint32_t i = b->hst < SD_BL_STEPS ? b->hst : cur;
        int32_t up = (b->bc - set.bl.v[SD_BL_TUNE] * 100) * 8 / 300;   /* (a cell each 6 semitones) */
        hx_kc = b->cnt;
        if (!late) {
            hx_log(&hx_k[hx_ki++ % HX_LOG], (int32_t)i + (b->sp > 33 ? 1 : b->sp < -33 ? -1 : 0), 44 - up + b->sa * 20 / 100,
                   set.bl_fire == SD_BF_STEPS ? set.bl.st[i].vel : b->acc ? 100u : SD_BL_VN, 0);
            hx_kr |= (uint16_t)(1u << i);
            if (link) hx_log(&hx_n[hx_ni++ % HX_LOG], (int32_t)i, hx_col(set.bl.x[SD_BI_COLOR]), set.bl.x[SD_BI_NOISE], b->nix);
        }
    }
    if (b->ncnt != hx_nc) {
        uint32_t i = b->ni < SD_BL_STEPS ? b->ni : ns < SD_BL_STEPS ? ns : cur;
        hx_nc = b->ncnt;
        if (!late) {
            hx_log(&hx_n[hx_ni++ % HX_LOG], (int32_t)i, hx_col(b->ncl), b->ni < SD_BL_STEPS ? set.bl.ns[i].vel : SD_BL_VN, b->nix);
            hx_nr |= (uint16_t)(1u << i);
        }
    }
    hx_drawn = fm1_ms;
}
static void hx_kick(const HxHit *h)             /* one of BLAST's, t ms ago: the cell, and a wave out from it, a ring of
                                                   cells each 40 ms */
{
    int32_t t = (int32_t)(fm1_ms - h->at), dec = (set.bl.v[SD_BL_DECAY] - 50) * 99 / 65, q, v;
    uint32_t n = 1u + (h->vel >= 60u) + (uint32_t)(dec + 25) / 50u;
    if (!h->at || t < 0 || t >= 1000) return;
    for (q = -1; q <= HX_COLS; q++)
        for (v = q & 1 ? 0 : 1; v <= 10; v += 2) {
            uint32_t d = hx_far(q, v, h);
            int32_t s = t - (int32_t)d * 40, D = d ? 80 + dec / 2 : 170 + dec * 3;   /* (the wave gone behind its front) */
            if (d > n || s < 0 || s >= D) continue;
            if (!d && t < 70) hx_fill(q, v, C_ICE, 7);
            else hx_fill(q, v, C_RED, (uint32_t)((int32_t)(7u - d) * (D - s) + D / 2) / (uint32_t)D);
        }
    if (set.bl.x[SD_BI_RING]) {                 /* RING: its rim, as long as it rings */
        int32_t tm = (int32_t)SD_ENV_MS[54u + set.bl.x[SD_BI_RING] * 28u / 100u];
        if (t < tm) hx_rim(h->q, h->v, 1, C_ICE, (uint32_t)(1 + 6 * (tm - t) / tm));
    }
    if (t < 80) cv_line(120, 6, hx_x(h->q), hx_y(h->v), t < 40 ? C_GLINT : C_RED);   /* the shot */
}
static void hx_noise(const HxHit *h)            /* one of NOISE's: its cell's outline, and of those round it, going out */
{
    int32_t t = (int32_t)(fm1_ms - h->at), D, q, v;
    uint32_t n = hx_wide(h->len);
    if (!h->at || t < 0 || t >= 1000) return;
    D = 100 + (int32_t)n * 110;
    for (q = -1; q <= HX_COLS; q++)
        for (v = q & 1 ? 0 : 1; v <= 10; v += 2) {
            uint32_t d = hx_far(q, v, h), s = hx_rnd(h->at * 256u + (uint32_t)((q + 1) * 12 + v));
            int32_t e = d ? D * (int32_t)(80u + (s >> 8 & 127u)) / 256 : D;   /* (each its own time) */
            if (d > n || (d && (s & 3u) == 0u) || t >= e) continue;
            hx_rim(q, v, 1, t * 2 < e ? C_ICE : C_ICE_D, 7);
        }
    if (t < 45) hx_fill(h->q, h->v, C_ICE, 3u + h->vel / 25u);
}
/* what strikes a row's step (r 0 BLAST, 1 NOISE): its own steps, a grid (1/4, 1/8, 1/16), or else (0 / 0: RADAR, a track;
 * LINK: as BLAST); on: it can sound */
typedef struct { uint8_t on, link, own, len; uint16_t hit; } HxRow;
static HxRow hx_row(uint32_t r)
{
    uint32_t link = r && !set.bl.nfire, fire = r && !link ? set.bl.nfire : set.bl_fire, i, g;
    HxRow w = {0};
    w.on = r ? set.bl.non && (!link || (set.bl_on && set.bl.x[SD_BI_NOISE])) : set.bl_on;
    w.link = (uint8_t)link;
    if (r && !link) { w.own = fire == SD_NF_STEPS; g = fire == SD_NF_8 ? 0x5555u : fire == SD_NF_16 ? 0xFFFFu : 0; }
    else { w.own = fire == SD_BF_STEPS; g = fire == SD_BF_4 ? 0x1111u : fire == SD_BF_8 ? 0x5555u : 0; }
    if (w.own) for (i = 0; i < SD_BL_STEPS; i++) w.hit |= (uint16_t)((r && !link ? set.bl.ns[i].on : set.bl.st[i].on) ? 1u << i : 0u);
    else w.hit = (uint16_t)g;
    if (w.own || g) w.own |= 2u;                /* (bit 1: known ahead) */
    else w.hit = r && !link ? hx_nr : hx_kr;
    w.len = (uint8_t)(w.own == 3u ? bl_len(r && !link) : SD_BL_STEPS);
    return w;
}
static void hx_map(uint32_t r)                  /* the pattern on the shield, at rest */
{
    HxRow w = hx_row(r);
    uint32_t i;
    if (!w.on) return;
    for (i = 0; i < w.len; i++) {
        int32_t y = 44, q = (int32_t)i;
        uint32_t steps = w.own == 3u && !(r && w.link);
        if (!(w.hit >> i & 1u)) continue;
        if (r) {
            int32_t c = set.bl.x[SD_BI_COLOR] + (steps ? set.bl.ns[i].col : 0);
            y = hx_col((uint32_t)(c < 0 ? 0 : c));
            if (hx_wide((uint32_t)(set.bl.nlen + (steps ? set.bl.ns[i].len - 32 : 0)))) hx_fill(q, (int32_t)hx_v(q, y), C_ICE_D, 3);
            hx_rim(q, (int32_t)hx_v(q, y), 1, C_ICE_D, 7);
        } else {
            if (steps) y -= ((int32_t)set.bl.st[i].pit - 12) * 8 / 3;
            hx_fill(q, (int32_t)hx_v(q, y), C_RED_D, 5);
        }
    }
}
static void hx_rows(void)                       /* the two rows of steps */
{
    uint32_t r, i, k;
    for (r = 0; r < 2u; r++) {
        HxRow w = hx_row(r);
        uint32_t mine = (page == PAGE_NOISE) == r, steps = w.own == 3u;
        uint32_t play = !eng.seq_run || !w.on ? 0xFFu : r && !w.link ? eng.bl.nstep : eng.bl.step;
        int32_t y = 90 + (int32_t)r * 14;
        uint16_t bar = !w.on ? C_OFF : mine && !w.link ? C_RED : C_RED_D;
        cv_text(2, y - 3, &FONT_S, r ? "N" : "B", mine ? C_RED : C_OFF);
        for (i = 0; i < SD_BL_STEPS; i++) {
            const BlStep *b = &set.bl.st[i];
            const NsStep *n = &set.bl.ns[i];
            int32_t x = st_x(i);
            if (i >= w.len) { cv_rect(x + 3, y + 5, 6, 1, C_GRID); continue; }
            uint32_t own = steps && !(r && !w.link), hit = w.hit >> i & 1u;   /* (BLAST's step's values) */
            uint32_t v = !steps ? i & 3u ? SD_BL_VN : 100u : own ? b->vel : n->vel;
            uint32_t roll = !steps || w.link ? 1u : (own ? b->roll : n->roll) + 1u, h = 2u + v * 6u / 100u, bw = roll == 1u ? 8u : roll == 2u ? 3u : roll == 3u ? 2u : 1u;
            if (!(w.own & 2u) || (hit && own && b->prob < 100u)) cv_edge(x, y, 12, 10, i & 3u ? C_GRID : C_OFF);
            else cv_box(x, y, 12, 10, i & 3u ? C_GRID : HX_BEAT);
            if (hit) for (k = 0; k < roll; k++) cv_rect(x + 2 + (int32_t)(k * (roll == 2u ? 5u : bw + 1u)), y + 9 - (int32_t)h, (int32_t)bw, (int32_t)h, bar);
            if (mine && steps && !w.link && i == bl_at(r)) cv_edge(x - 1, y - 1, 14, 12, C_ICE);
            if (i == play) cv_rect(x, y + 11, 12, 2, mine ? C_RED : C_RED_D);
        }
    }
}
static void pic_blast(void)
{
    int32_t q, v;
    uint32_t k;
    char t[8];
    hx_watch();
    for (q = -1; q <= HX_COLS; q++)
        for (v = q & 1 ? 0 : 1; v <= 11; v += 2) hx_rim(q, v, 0, C_GRID, 7);
    hx_map(page == PAGE_BLAST);                 /* (the page's own over the other's) */
    hx_map(page != PAGE_BLAST);
    for (k = 0; k < HX_LOG; k++) hx_kick(&hx_k[(hx_ki + k) % HX_LOG]);
    for (k = 0; k < HX_LOG; k++) hx_noise(&hx_n[(hx_ni + k) % HX_LOG]);
    if (page == PAGE_BLAST && set.bl.follow && eng.bl.cnt) {   /* FOLLOW: the note it played last (TUNE's on its knob) */
        *put_note(t, (uint32_t)(eng.bl.bc + 50) / 100u) = 0;
        k = (uint32_t)text_w(&FONT_S, t);
        cv_rect(234 - (int32_t)k, 2, (int32_t)k + 4, 15, C_BG);
        cv_text(236 - (int32_t)k, 1, &FONT_S, t, C_ICE_D);
    }
    cv_brackets(0, 0, 240, 88, 6, C_ICE_D);
    cv_rect(113, 0, 14, 2, C_ICE_D);            /* the gun */
    cv_rect(117, 2, 6, 3, C_ICE_D);
    hx_rows();
}

/* the overload's picture: CORE OVERLOAD, the load as the last second read it (a bar to 150 %, 100 marked; 100+ while
   that reading is under it), a word to
   calm down (each time the next), and the change that eases it most here: CORES 2 when SETUP chose one, DUO for POLY,
   then the engines that are on, the heaviest first */
static const char *ovl_fix(void)
{
#if FM1_CPU1
    if (fm1_cpu1_gave_up == FM1_CPU1_OFF) return "CORES 2 (SETUP), RESTART";
#endif
    if (eng.mode_on == SD_MODE_POLY) return "SEL: DUO OR MONO COOLS IT";
    if (fx_on(SD_FX_SPACE)) return "COOL IT: SPACE OFF (EDIT)";
    if (fx_on(SD_FX_REACTOR)) return "COOL IT: REACTOR OFF (EDIT)";
    if (fx_on(SD_FX_DISTROY)) return "COOL IT: DISTROY OFF (EDIT)";
    if (fx_on(SD_FX_TIME)) return "COOL IT: TIME OFF (EDIT)";
    if (set.bl_on) return "COOL IT: BLAST OFF (EDIT)";
    if (set.bl.non && set.bl.nfire) return "COOL IT: NOISE OFF (EDIT)";
    return "COOL IT: FEWER NOTES AT ONCE";
}
static void draw_overload(void)
{
    static const char *const CALM[4] = {"EASE THE THROTTLE, PILOT", "DEEP BREATH. THE CORE RUNS HOT", "TOO MUCH THRUST AT ONCE",
                                        "COOLANT LOW: SHED SOME LOAD"};
    uint32_t h = fm1_ms - ovl_at, ld = cpu_permille == 0xFFFFFFFFu || cpu_permille < 1000u ? 1000u : cpu_permille, f;
    int32_t w;
    char t[12], *p;
    const char *c = CALM[(ovl_n - 1u) & 3u], *fx = ovl_fix();
    cv_brackets(0, 0, 240, H_PIC, 6, C_RED);
    w = text_w(&FONT_S, "///  CORE  ///");
    cv_text((240 - w) / 2, 0, &FONT_S, "///  CORE  ///", C_RED_D);
    w = text_w(&FONT_L, "OVERLOAD");
    cv_text((240 - w) / 2, 14, &FONT_L, "OVERLOAD", h < 1000u && (h / 125u & 1u) ? C_RED_D : C_RED);
    f = (ld > 1500u ? 1500u : ld) * 140u / 1500u;   /* the load: 0 .. 150 % over 140 px, 100 % at 93 */
    cv_rect(24, 52, 140, 5, C_GRID);
    cv_rect(24, 52, (int32_t)(f < 93u ? f : 93u), 5, C_ICE_D);
    if (f > 93u) cv_rect(117, 52, (int32_t)f - 93, 5, C_RED);
    cv_rect(117, 49, 1, 11, C_ICE);
    p = put_u(t, ld / 10u); p = put(p, ld == 1000u ? "+ %" : " %"); *p = 0;   /* (the second's reading not
                                                   up yet: past 100, as the brake knows) */
    cv_text(172, 46, &FONT_S, t, C_RED);
    cv_text((240 - text_w(&FONT_S, c)) / 2, 64, &FONT_S, c, C_ICE_D);
    cv_text((240 - text_w(&FONT_S, fx)) / 2, 84, &FONT_S, fx, C_ICE);
}
static void pic(void)
{
    if (nsv_at) { draw_nsv(); return; }         /* (a pattern not saved: asked first) */
    if (ovl_on()) { draw_overload(); return; }  /* (the CPU past 100 %: a block held back) */
    switch (page) {
    case 0: pic_nav(); break;
    case 5: pic_chain(); break;
    case PAGE_SETUP: break;                     /* (SETUP, MOD: page_full's) */
    case 1: pic_reactor(); break;
    case 2: pic_dest(); break;
    case 3: pic_space(); break;
    case PAGE_TIME: pic_time(); break;
    case PAGE_LOOP: pic_loop(); break;
    case PAGE_ENV: pic_env(); break;
    case PAGE_FILT: pic_filt(); break;
    case PAGE_SUB: pic_sub(); break;
    case 4: if (dmod == DMOD_TUR) pic_tur(); else if (dmod >= SD_MODS) pic_lfo(dmod - SD_MODS); break;
    case PAGE_ARP: pic_arp(); break;
    case PAGE_ORB: pic_orbit(); break;
    case PAGE_BLAST: case PAGE_NOISE: pic_blast(); break;
    default: pic_seq(); break;
    }
}

/* ---- the hint: two fixed places, as the legends under a panel's controls (labels dim, values ice): on the left
   ALGORITHM's job (where it has none, the page's other word), from the middle the second control's (GLO, a black
   key, REC, OCT). GLO held: ALGORITHM's second job on the left, its name red as the knobs'. A toggle has a lamp, as
   the top line's. A message, OFF: EDIT TURNS IT ON, a length the line cannot hold: the whole line */
#define HINT_R 126                              /* (the right place: the longest left, 2>3>4 1>4, ends at 118) */
/* each page's line the first time it opens since power-on (what a page is, 2.5 s in the hint's place); MOD and
   RADAR apart from the LFOs on their page (help_id) */
static const char *const HELP[19] = {"NAV: THE VOICE ON X/Y", "REACTOR: A RINGING BODY", "DISTROY: BANDS DESTROYED",
    "SPACE: PLATE AND FREEZE", "LFO: A WAVE FOR MOD", "MACROS: FOUR BIG KNOBS", "SEQ: STEPS CHORDS PARTS",
    "ENV: THE SHAPE OF A NOTE", "FILTER: CUTOFF RES ENV 3", "ARP: HELD NOTES IN TURN", "ORBIT: THE SONG IN STEPS",
    "TIME: THE DELAY", "LOOPER: A TAPE ON LOOP", "SETUP: TEMPO MIDI CORES", "BLAST: A KICK THAT HITS", "SUB: AN OCTAVE UNDER",
    "MOD: WHAT MOVES WHAT", "RADAR: A LOOP OF BITS", "NOISE: HATS, SNARES, DEBRIS"};
#ifndef SD_HELP_MS
#define SD_HELP_MS 2500u                        /* (0: none; the README's screens are made so: their hints) */
#endif
static uint32_t help_id(void) { return page == 4u ? (dmod == DMOD_TUR ? 17u : dmod < SD_MODS ? 16u : 4u) : page == PAGE_NOISE ? 18u : page; }
static int32_t hint_x;
static void hint_c(const char *l, const char *v, uint16_t lc)
{
    if (!l) return;
    cv_text(hint_x, 0, &FONT_S, l, lc);
    hint_x += text_w(&FONT_S, l) + 8;
    if (v) { cv_text(hint_x, 0, &FONT_S, v, C_ICE); hint_x += text_w(&FONT_S, v) + 16; }
}
static void hint(const char *l, const char *v) { hint_c(l, v, C_ICE_D); }
static void hint_algo(const char *v, uint32_t glo) { hint_x = 6; hint_c("ALGO", v, glo ? C_RED : C_ICE_D); }
static void hint_two(const char *l, const char *v) { hint_x = HINT_R; hint(l, v); }   /* the right place */
static uint32_t page_off(void)                  /* an engine off, ARP, RADAR, the LOOPER disarmed: its knobs set it,
                                                   silent (not SEQ's pages: a part is written while it is off) */
{
    return (page_fx() && !fx_on(page_fx())) || (page == PAGE_LOOP && !lp_arm) || (page == PAGE_ARP && !eng.arp_on) ||
           (page == 4u && dmod == DMOD_TUR && !SD_TUR_ON(&pat));
}
static int32_t draw_layers(const char *const *ln, uint32_t n, uint32_t cur)   /* ALGORITHM's row: a button a layer,
                                                   the one the knobs do lit; the x after it */
{
    uint32_t k;
    int32_t x = 2, tw = 0, pad = 10, gap = 3;   /* (pad: the frame's two and 4 either side of the ink) */
    for (k = 0; k < n; k++) tw += ink_col(ln[k], 1) - ink_col(ln[k], 0) + 1;
    if (tw + (int32_t)n * pad + ((int32_t)n - 1) * gap > 236) gap = 2;   /* (five: closer) */
    if (tw + (int32_t)n * pad + ((int32_t)n - 1) * gap > 236) pad = 8;   /* (six: 3 either side) */
    if (tw + (int32_t)n * pad + ((int32_t)n - 1) * gap > 236) gap = 1;   /* (six long ones: a pixel between) */
    for (k = 0; k < n; k++) {
        int32_t w = ink_col(ln[k], 1) - ink_col(ln[k], 0) + 1 + pad;
        if (k == cur) cv_box(x, 0, w, 16, C_RED);
        else cv_edge(x, 0, w, 16, C_ICE_D);
        btn_text(x, 0, w, ln[k], k == cur ? C_BG : C_ICE_D);
        x += w + gap;
    }
    return x;
}
static void hint_body(void)                     /* the hint into the canvas, its row at y 0 (cv_oy) */
{
    char a[16], b[16], *p;
    hint_x = 6;
    if (msg_txt == kn_said) {                   /* a greyed knob's why, no longer so (its engine on now): gone */
        const char *w = kn_why[kn_said_k & 3u];
        uint32_t i = 0;
        if (w) while (w[i] && w[i] == kn_said[i]) i++;
        if (!w || w[i] != kn_said[i]) msg_txt = 0;
    }
    if (msg_txt && fm1_ms - msg_at < (msg_long ? 3000u : 1200u)) { cv_text(6, 0, &FONT_S, msg_txt, C_RED); return; }   /* (then the hint
                                                   again) */
    msg_txt = 0;
    if (pat_waiting && eng.seq_run && (eng.t[0].pat_wait || eng.t[1].pat_wait || eng.orb_wait)) {   /* a
                                                   pattern (a song) loaded while it plays: blinking till the
                                                   one takes it */
        char w[24];
        p = put(put_place(w, pat_waiting >> 9 ? 4u : pat_waiting >> 8 ? 3u : 2u, (pat_waiting & 0xFFu) - 1u), ": AT THE ONE"); *p = 0;
        if ((fm1_ms / 250u) & 1u) cv_text(6, 0, &FONT_S, w, C_RED);
        return;
    }
    pat_waiting = 0;
    if (page == PAGE_LOOP && lp_clr_at) { cv_text(6, 0, &FONT_S, "CLEAR THE LOOP? OCT+ YES", C_RED); return; }
    if (page == PAGE_ARP && keep_ask_at) {      /* (the picture asks: draw_keep) */
        return;
    }
    if (page == PAGE_SETUP && clr_all_at) {     /* (the whole line: the question TOOLS asks) */
        if (setup_ask >= 2u) {                  /* DEMO 1 SINGULARITY? OCT+ YES (29 characters at most: the line) */
            char d[40];
            p = put(d, "DEMO "); *p++ = (char)('1' + (setup_ask - 2u)); *p++ = ' ';
            p = put(p, DEMOS[(setup_ask - 2u) & 1u].name); p = put(p, "? OCT+ YES"); *p = 0;
            cv_text(6, 0, &FONT_S, d, C_RED);
        } else cv_text(6, 0, &FONT_S, "CLEAR ALL? OCT+ YES, OCT- NO", C_RED);
        return;
    }
    if (page == PAGE_SETUP && setup_log) { hint("SELECT", "OLDER, LEFT: BACK"); return; }   /* (the log) */
    {                                           /* a page new since power-on: its line, 2.5 s (not while GLO is held) */
        static struct { uint32_t seen, at; uint8_t id; } hl SD_POOLED;
        uint32_t id = help_id();
        if (id + 1u != hl.id) {
            hl.id = (uint8_t)(id + 1u);
            hl.at = hl.seen >> id & 1u ? 0u : fm1_ms ? fm1_ms : 1u;
            hl.seen |= 1u << id;
        }
        if (SD_HELP_MS && hl.at && fm1_ms - hl.at < SD_HELP_MS && !shift()) { cv_text(6, 0, &FONT_S, HELP[id], C_ICE_D); return; }
    }
    if (shift() && seq_page()) {                /* GLO held on SEQ: ALGORITHM the scale; IN KEY the key (the master's:
                                                   on the other track's page, KEY) */
        const SdPattern *kp = set.xchrom ? &seqp : key_pat();
        p = put_note(a, sd_pat_key(kp)); while (p > a && p[-1] >= '0' && p[-1] <= '9') p--;   /* (the root's name) */
        *p++ = ' '; *put(p, SCALE_NAME[kp->scale % SD_SCALES]) = 0;
        if (!set.xchrom && key_trk() != seq_trk) hint("KEY", a);
        else { hint_algo(a, 1); hint_x = HINT_R; hint_c("SELECT", "ROOT", C_RED); }   /* (GLO + SELECT) */
        return;
    }
    if (shift() && page == PAGE_LOOP) {         /* GLO held on LOOPER: OCT the loop's octave (2026-11-25) */
        hint_c("OCT", "OCTAVE", C_RED);
        return;
    }
    if (shift() && (page == PAGE_ORB || page == PAGE_BLAST || page == PAGE_NOISE)) {   /* GLO held: the white keys the steps */
        hint_c("KEYS", "STEPS", C_RED);
        return;
    }
    {                                           /* ALGORITHM's row: the layers; on the right, where it is short, the
                                                   page's other word */
        const char *const *ln;
        uint32_t n = lay_names(&ln), off = page_off();
        if (n > 1u) {
            if (draw_layers(ln, n, lay()) > HINT_R - 4) return;
            switch (page) {
            case 3:                             /* SPACE: FREEZE's lamp (its layer's K1, there its button) */
                if (off) { hint_two("OFF:", "EDIT ON"); break; }
                if (lay()) break;
                cv_box(HINT_R, 3, 8, 8, FRZ_SHOWN ? C_RED : C_GRID);
                if (FRZ_SHOWN) cv_rect(HINT_R + 2, 5, 2, 2, C_GLINT);
                cv_text(HINT_R + 11, 0, &FONT_S, "FREEZE", FRZ_SHOWN ? C_ICE : C_ICE_D);
                break;
            case PAGE_TIME: {                   /* TIME: past its line, what it plays (TIME red) */
                char pd[12];
                if (sp_fold(pd)) hint_two("PLAYS", pd);
                else if (off) hint_two("OFF:", "EDIT ON");
                break;
            }
            case PAGE_ARP:                      /* REC: KEEP, and where it goes */
                if (off) hint_two("OFF:", "EDIT ON");
                else { uint32_t t = arp_keep_auto(); hint_two("REC", t > 1u ? "KEEP A/B?" : t ? "KEEP IN B" : "KEEP IN A"); }
                break;
            case 5:                             /* MACROS: the switches on the keys, with GLO (the picture draws them) */
                if (shift()) { hint_x = HINT_R; hint_c("KEYS", "ON/OFF", C_RED); }
                else hint_two("GLO+KEY", "ON/OFF");
                break;
            default: if (off) hint_two("OFF:", "EDIT ON"); break;
            }
            return;
        }
        if (off) { hint("OFF:", "EDIT TURNS IT ON"); return; }
        if (page == 4u && dmod >= SD_MODS && dmod != DMOD_TUR) {   /* an LFO: what CLOCK and CYCLE make it, in words
                                                   (its MODE layer's picture said it till 2026-11-25) */
            cv_text(6, 0, &FONT_S, LMODE_SAY[lmode_of(pat.lfo_mode[dmod - SD_MODS]) % LMODES], C_ICE);
        }
        if (page == 4u && dmod < SD_MODS) {     /* MOD: the slot SELECT picks, its amount (the table has its bar) */
            p = put(a, "SLOT "); *put_u(p, dmod + 1u) = 0;
            hint("SELECT", a);
            *put_sgn(b, amt99(pat.mod[dmod].amt)) = 0;
            hint_two("AMOUNT", b);
        }
    }
}

static void draw_hint(void) { cv_begin(240, 16, C_BG); hint_body(); }

static void draw_status(void)
{
    char s[40], *p = s;
    int32_t oct = (int8_t)set.oct;
    uint32_t run = eng.seq_run;
    cv_begin(240, 18, C_BG);
    if (eng.clk_on) {                           /* a MIDI clock leads: its tempo (--- until a beat is measured), CLK */
        uint32_t b = eng.clk_beat;
        p = b ? put_u(p, (SD_FS * 60u + b / 2u) / b) : put(p, "---");
        p = put(p, " CLK OCT");
    } else {
        p = put_u(p, demo_st ? eng.bpm : set.bpm);   /* (the demo: its own) */
        p = put(p, " BPM OCT");
    }
    *p++ = oct < 0 ? '-' : '+';
    *p++ = (char)('0' + (oct < 0 ? -oct : oct));
    *p = 0;
    cv_box(8, 4, 8, 10, run ? C_RED : C_ICE_D);   /* play: a square, red; stopped: dim */
    cv_text(22, 1, &FONT_S, s, run ? C_ICE : C_ICE_D);
    int32_t hold_end = 22 + text_w(&FONT_S, s) + 6;
    if (set.ahold) { cv_text(hold_end, 1, &FONT_S, "HOLD", C_RED); hold_end += text_w(&FONT_S, "HOLD") + 6; }   /* HOLD
                                                   on (GLO + SEL) */
    {                                           /* the mode (the CPU is SETUP's), then the voices, a box each
                                                   (how many are used, how many left): lit with who holds it, A B the
                                                   tracks, R ARP; an empty frame the keys' (free). The mode gives way
                                                   to HOLD where both cannot fit (POLY's four boxes: the two words
                                                   would run together) */
        uint32_t k, i, n = 0, x;
        static const char L[4] = {'-', 'A', 'B', 'R'};
        static const uint8_t ORD[4] = {SD_SRC_A, SD_SRC_B, SD_SRC_ARP, SD_SRC_HAND};
        for (k = 0; k < 4u; k++) n += eng.quota[ORD[k]];
        const char *mn = MODE_NAME[eng.mode_on < SD_MODES ? eng.mode_on : 0];
        x = 236u - 12u * (n > 4u ? 4u : n);
        int32_t mx = (int32_t)x - 6 - text_w(&FONT_S, mn);
        if (!set.ahold || mx >= hold_end) cv_text(mx, 1, &FONT_S, mn, C_ICE);   /* (the mode: how many voices) */
        for (k = 0; k < 4u; k++)
            for (i = 0; i < eng.quota[ORD[k]] && x < 236u; i++, x += 12u) {
                char c[2] = {L[ORD[k]], 0};
                int32_t bx = (int32_t)x;
                if (ORD[k] == SD_SRC_HAND) {    /* (free: the box's outline, its corners a pixel off as the lit one's) */
                    cv_rect(bx + 1, 2, 8, 1, C_ICE_D); cv_rect(bx + 1, 13, 8, 1, C_ICE_D);
                    cv_rect(bx, 3, 1, 10, C_ICE_D); cv_rect(bx + 9, 3, 1, 10, C_ICE_D);
                } else { cv_box(bx, 2, 10, 12, C_ICE); cv_text(bx + 1, 1, &FONT_S, c, C_BG); }
            }
    }
}

/* ---- a frame: every region drawn, each sent only when its pixels changed */
static uint32_t cv_hash(void)
{
    uint32_t h = 2166136261u, i, n = cv_w * cv_h;
    for (i = 0; i < n; i++) h = (h ^ cv_px[i]) * 16777619u;
    return h;
}
static uint32_t shown[8] = {~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u};
static uint8_t scr_anew;                        /* 1: the next frame clears the panel and draws every part (the demo's
                                                   screen in or out: its parts lie where the page's do not, and a part
                                                   the page draws as it was before would stay under the demo's) */
static void cv_glitch(void)                     /* rows torn sideways, red static: as it hits, then 90 ms each 0.9 s */
{
    uint32_t h = fm1_ms - ovl_at, s, y;
    if (!ovl_on() || (h > 500u && h % 900u > 90u)) return;
    s = (fm1_ms / 33u + cv_h) * 2654435761u;    /* (a new tear each 33 ms, each strip its own) */
    for (y = 0; y < cv_h; y++) {
        uint16_t *r = cv_px + y * cv_w;
        int32_t x;
        s = s * 1664525u + 1013904223u;
        if (s >> 28 < 3u) {                     /* (torn: shifted up to 8 either way) */
            int32_t k = (int32_t)(s >> 20 & 15u) - 8;
            if (k > 0) for (x = (int32_t)cv_w - 1; x >= k; x--) r[x] = r[x - k];
            if (k < 0) for (x = 0; x < (int32_t)cv_w + k; x++) r[x] = r[x - k];
        }
        if ((s >> 22 & 31u) == 0u) {            /* (a red streak) */
            uint32_t x0 = (s >> 6) % cv_w, n = 8u + (s >> 12 & 31u);
            for (x = (int32_t)x0; x < (int32_t)cv_w && x < (int32_t)(x0 + n); x++) r[x] = swap16(C_RED_D);
        }
    }
}
static void cv_show(uint32_t y, uint32_t r)
{
    uint32_t h;
    cv_glitch();
    h = cv_hash();
    if (h != shown[r]) { shown[r] = h; cv_blit(0, y); }
}
/* the demo's screen: its name on the tab, where it is (the time, the bar, a bar of the whole), what the player does
 * now and just before (as the performance says it), the way out */
static char demo_said[3][32];                   /* the newest first */
static uint32_t demo_says_seen;
static void demo_take_said(void)
{
    uint32_t k, j = 0;
    if (demo.says == demo_says_seen) return;
    demo_says_seen = demo.says;
    if (demo.say_len && demo.s[demo.say_off] == '(') return;   /* (the player's notes, not a move) */
    for (k = 2; k > 0u; k--) for (j = 0; j < 32u; j++) demo_said[k][j] = demo_said[k - 1u][j];
    for (k = 0, j = 0; k < demo.say_len && j < 29u && demo.say_off + k < demo.n; k++) {
        char c = (char)demo.s[demo.say_off + k];
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (c >= 32 && c <= 126) demo_said[0][j++] = c;
    }
    demo_said[0][j] = 0;
}
static void draw_demo(void)
{
    char s[32], *p;
    const DemoSong *d = &DEMOS[demo_k & 1u];
    uint32_t r = demo_r, k, played = r > d->settle ? r - d->settle : 0u, all = d->renders - d->settle;
    uint32_t at = played < all ? played : (all ? all - 1u : 0u);   /* (the last notes ringing out: the clock and the bar
                                                   stand at the end) */
    uint32_t sec = (played < all ? played : all) * 256u / SD_FS, tot = all * 256u / SD_FS;
    uint32_t bar = at * 256u / 60u * d->bpm / SD_FS * 4u / 16u + 1u;   /* (sixteenths: frames x BPM x 4 / 60) */
    int32_t w;
    demo_take_said();
    cv_begin(240, 20, C_BG);
    w = text_w(&FONT_S, "DEMO");
    cv_rect(0, 1, w + 22, 18, C_RED);
    for (k = 0; k < 18u; k++) cv_line(w + 22, 1 + (int32_t)k, w + 30 - (int32_t)k * 8 / 18, 1 + (int32_t)k, C_RED);
    cv_text(10, 2, &FONT_S, "DEMO", C_BG);
    cv_text(w + 40, 2, &FONT_S, d->name, C_ICE);
    cv_show(0, 1);
    cv_begin(240, 20, C_BG);
    p = put_u(s, sec / 60u); *p++ = ':'; *p++ = (char)('0' + sec % 60u / 10u); *p++ = (char)('0' + sec % 10u);
    p = put(p, " / "); p = put_u(p, tot / 60u); *p++ = ':'; *p++ = (char)('0' + tot % 60u / 10u);
    *p++ = (char)('0' + tot % 10u); *p = 0;
    cv_text(6, 1, &FONT_S, s, C_ICE);
    p = put_u(put(s, "BAR "), bar); *p = 0;
    cv_text(234 - text_w(&FONT_S, s), 1, &FONT_S, s, C_ICE_D);
    cv_show(Y_NAV, 2);
    cv_begin(240, H_KNOB, C_BG);                /* the whole of it, and where it is */
    cv_frame(6, 16, 228, 14, C_ICE_D);
    w = (int32_t)(played < all ? played * 224u / all : 224u);
    if (w > 0) cv_box(8, 18, w, 10, demo_st == DEMO_PLAY ? C_RED : C_ICE_D);
    for (k = 1; k < 4u; k++) cv_line(6 + (int32_t)k * 57, 32, 6 + (int32_t)k * 57, 35, C_GRID);
    cv_show(Y_KNOB, 3);
    cv_begin(240, H_PIC, C_BG);                 /* what the player does */
    cv_text(6, 6, &FONT_S, demo_st == DEMO_START ? "STARTING ..." : demo_st >= DEMO_FADE ? "ENDING ..." :
                           demo_st == DEMO_TAIL ? "THE LAST NOTES RING OUT" : "THE PLAYER:", C_ICE_D);
    for (k = 0; k < 3u; k++) cv_text(6, 34 + (int32_t)k * 22, &FONT_S, demo_said[k], k ? C_ICE_D : C_ICE);
    cv_show(Y_PIC, 4);
    cv_begin(240, 16, C_BG);
    cv_text(6, 0, &FONT_S, "ANY KEY OR KNOB STOPS IT", C_ICE_D);
    cv_show(Y_HINT, 5);
    draw_status(); cv_show(Y_STAT, 7);
}
static void demo_go(uint32_t k)                 /* SETUP's DEMO k + 1, OCT+: what the player has in the engine kept,
                                                   then it starts (the audio's next interrupt) */
{
    uint32_t i;
    demo_k = (uint8_t)(k & 1u);
    if (aud_c) aud_stop();
    if (seq_rec) rec_toggle();
    for (i = 0; i < SD_DEMO_NF; i++) demo_keep[i] = sd_demo_get(&eng, i);
    for (i = 0; i < 3u; i++) demo_said[i][0] = 0;
    demo_says_seen = 0;
    demo_st = DEMO_START;
    scr_anew = 1;
}
static void demo_restore(void)                  /* after it: the engine fresh, all the player had there handed back */
{
    uint32_t i;
    for (i = 0; i < SD_DEMO_NF; i++) sd_demo_put(&eng, i, demo_keep[i]);
    eng.seq_run = 0;
    push_pat();
    sd_engine_pattern_to(&eng, seq_trk, &seqp);
    sd_engine_pattern_to(&eng, seq_trk ^ 1u, &seq_other);
    orb_push();
    eng.pats = useq.p;
    eng.pats_used = useq.used;
    bl_push();                                  /* (BLAST: off in it, as the performance had it) */
    eng.filt = home_filt;
    demo_st = DEMO_OFF;
    scr_anew = 1;
    msg("DEMO OVER: YOUR SOUND BACK");
}
static void draw_frame(void)
{
    static struct { uint32_t blank; uint8_t over, was_tall, ok; } hb SD_POOLED;   /* an empty hint row's hash; RADAR:
                                                   the hint drawn over its picture's foot; RADAR the last frame */
    uint32_t tall = page == 4u && dmod == DMOD_TUR && !save_mode && !saved_at && !browse_at && !dlist_at, hint_on = 0;
    if (!hb.ok) { cv_begin(240, 16, C_BG); hb.blank = cv_hash(); hb.ok = 1; }
    if (scr_anew) {
        uint32_t i;
        lcd_fill(0, 0, 240, 240, C_BG);
        for (i = 0; i < 8u; i++) shown[i] = ~0u;
        scr_anew = 0;
    }
    if (demo_st) { draw_demo(); return; }
    draw_info(); cv_show(0, 1);
    draw_nav(); cv_show(Y_NAV, 2);
    static uint32_t listed;                     /* the list was up: the two rows between the knobs and the picture
                                                   (neither draws them) cleared when it closes */
    if (browse_at || dlist_at) {                /* PRESETS or a DEST turning: the list over the knobs and the picture,
                                                   in two strips (the canvas holds 124 rows): its first 120, the rest */
        uint32_t y;
        for (y = 0; y < H_LIST; y += 120u) {
            cv_begin(240, H_LIST - y > 120u ? 120u : H_LIST - y, C_BG);
            cv_oy = -(int32_t)y;
            if (browse_at) draw_browse(); else draw_dlist();
            cv_oy = 0;
            cv_show(Y_KNOB + y, y ? 6u : 3u);
        }
        shown[4] = ~0u;
        listed = 1;
    } else if (page_full() && !save_mode && !saved_at) {   /* MOD, SETUP: over the knobs' row and the picture
                                                   at once, as the lists */
        uint32_t y;
        for (y = 0; y < H_LIST; y += 120u) {
            cv_begin(240, H_LIST - y > 120u ? 120u : H_LIST - y, C_BG);
            cv_oy = -(int32_t)y;
            if (page == PAGE_SETUP) pic_setup_full(); else pic_mod_full();
            cv_oy = 0;
            cv_show(Y_KNOB + y, y ? 6u : 3u);
        }
        shown[4] = ~0u;
        listed = 1;
    } else {
        SdPatch as_is;                          /* (a part never set: its knobs and picture as it starts, first_do; the
                                                   patch itself as it was after) */
        uint32_t fv = (page_fx() && !fx_on(page_fx())) || (page == 0u && !SD_COURSE_MODE(&pat) && lay() == LN_COURSE) ||
                      (page == 4u && dmod >= SD_MODS && dmod < DMOD_TUR);
        if (fv) { as_is = pat; first_do(0); fv = memcmp(&as_is, &pat, sizeof pat) != 0; }
        if (listed) { lcd_fill(0, Y_KNOB + H_KNOB, 240, Y_PIC - Y_KNOB - H_KNOB, C_BG); listed = 0; shown[6] = ~0u; }
        draw_knobs(); cv_show(Y_KNOB, 3);
        if (tall) {                             /* RADAR's tall picture: is there a hint to draw over its foot? */
            draw_hint();
            hint_on = cv_hash() != hb.blank;
            if (hint_on != hb.over) shown[4] = ~0u;   /* (the picture back where the hint was, or the hint new) */
        }
        cv_begin(240, tall ? H_PIC_TUR : H_PIC, C_BG);
        if (save_mode || saved_at) draw_save(); else pic();
        {
            uint32_t was = shown[4];
            cv_show(Y_PIC, 4);
            if (tall && shown[4] != was) shown[5] = ~0u;   /* (the picture blitted over the hint's row: again) */
        }
        if (TUR_FOOT && tall) {   /* (the UI round: RADAR down to the status; the canvas
                                                   holds 120 rows, its foot a second strip, the hint over it when it
                                                   has something to say) */
            cv_begin(240, H_PIC_TUR - CV_MAX / 240u, C_BG);
            cv_oy = -(int32_t)(CV_MAX / 240u);
            if (save_mode || saved_at) draw_save(); else pic();
            if (hint_on) {                      /* the hint in the foot's canvas, sent once with it (the
                                                   foot and then the hint sent each frame, the row would flicker
                                                   between the two) */
                cv_oy = (int32_t)(Y_HINT - Y_PIC - CV_MAX / 240u);
                cv_rect(0, 0, 240, 16, C_BG);
                hint_body();
            }
            cv_oy = 0;
            cv_show(Y_PIC + CV_MAX / 240u, 5);  /* (the hint's place, 5: on RADAR the foot holds the hint's row) */
        }
        if (fv) pat = as_is;
    }
    if (hb.was_tall && !tall) {                 /* left RADAR: its picture lies in the hint's row, and in the two
                                                   between it and the picture's (no page draws them) */
        shown[5] = ~0u;
        lcd_fill(0, Y_PIC + H_PIC, 240, Y_HINT - Y_PIC - H_PIC, C_BG);
    }
    hb.was_tall = (uint8_t)tall;
    hb.over = (uint8_t)(tall && hint_on);
    if (!tall || (hint_on && !TUR_FOOT)) { draw_hint(); cv_show(Y_HINT, 5); }   /* (RADAR's foot drew it) */
    draw_status(); cv_show(Y_STAT, 7);
}

/* ---- the key LEDs show what the keys do on this page, as the screen does:
 * playing, the notes on (full) and ringing out (a glow); ARP, its notes glow. SEQ and RADAR: the bank's steps on the
 * white keys (a note full, a rest a glow, past the length dark; the playhead flips its key), the black keys' actions
 * a glow (SEG full while on); GLO held there: the notes a key may transpose the track to a glow (IN KEY the key's),
 * the track's place full, the next blinking until the one takes it. */
static void leds_set(uint32_t full, uint32_t glow)
{
    static uint32_t full_was = ~0u, glow_was = ~0u;
    uint32_t k;
    glow &= ~full;
    if (full == full_was && glow == glow_was) return;
    full_was = full;
    glow_was = glow;
#ifdef SD_LED_TRACE
    printf("%6u ms  keys full %07x glow %07x\n", fm1_ms, full, glow);
#endif
    for (k = 0; k < 27u; k++) {
        fm1_led_key(KEY_LED(k), full >> k & 1u);
        fm1_led_key_glow(KEY_LED(k), glow >> k & 1u);
    }
}
static void keys_lit(uint32_t held, uint32_t base)
{
    uint32_t full = 0, glow = 0, k, i;
    for (k = 0; k < 11u; k++) bk_led[k] = 0;
    if (page == PAGE_ORB && !seq_rec && shift()) {   /* ORBIT, GLO: its steps on the first white keys (picked full,
                                                   the one playing flips); else as played */
        uint32_t len = SD_ORB_LEN(&orbp), play = eng.seq_run && orbp.on ? eng.orb_shown : 0xFFu;
        for (k = 0; k < 27u; k++) {
            int32_t w = key_white(k);
            uint32_t on;
            if (w < 0 || (uint32_t)w >= len) continue;
            on = (uint32_t)w == orb_cur;
            if ((uint32_t)w == play) on = !on;
            if (on) full |= 1u << k; else glow |= 1u << k;
        }
    } else if ((page == PAGE_BLAST || page == PAGE_NOISE) && shift()) {   /* BLAST, NOISE, GLO: the page's steps on the
                                                   white keys (ON a glow; the one playing flips) */
        uint32_t play = page == PAGE_NOISE && set.bl.nfire ? eng.bl.nstep : eng.bl.step;
        for (k = 0; k < 27u; k++) {
            int32_t w = key_white(k);
            uint32_t tl = 0;
            if (w >= 0 && (uint32_t)w < SD_BL_STEPS) {
                tl = page == PAGE_NOISE ? set.bl.ns[w].on : set.bl.st[w].on;
                if ((uint32_t)w >= bl_len(page == PAGE_NOISE)) tl = 0;
                if ((uint32_t)w == play) tl = tl ? 0u : 2u;
            }
            if (tl == 2u) full |= 1u << k; else if (tl) glow |= 1u << k;
        }
    } else if (page == 5u && shift()) {         /* MACROS, GLO: F3..F4 switch (home_toggle): full where on, a glow
                                                   where off; the other keys as played */
        full = held & ~0u;
        for (k = 0; k < 27u; k++) {
            int32_t i = home_sw(k), bk = key_black(k);
            if (i < 0) continue;
            full &= ~(1u << k);
            if (home_on((uint32_t)i)) full |= 1u << k; else glow |= 1u << k;
            if (bk >= 0) bk_led[bk] = (uint8_t)(full >> k & 1u ? 2u : 1u);
        }
    } else if (seq_page() && !seq_rec && shift()) {   /* GLO: on every key the notes a key may take the track to (IN
                                                   KEY the key's), as printed: OCT's octave left out (it is the
                                                   playing's); where it is lit, where it goes blinking */
        int32_t xn = eng.t[seq_trk].xpose_next, xc = eng.t[seq_trk].xpose, z = (int32_t)key_none() - (int32_t)KEY0;
        for (k = 0; k < 27u; k++) if (key_has(KEY0 + k)) glow |= 1u << k;
        if (z + xc >= 0 && z + xc < 27) full |= 1u << (z + xc);
        if (z + xn >= 0 && z + xn < 27 && (xn == xc || (fm1_ms / 200u) & 1u)) full |= 1u << (z + xn);
    } else {
        full = held;
        for (i = 0; i < SD_VOICES; i++) {
            const SdVoice *v = &eng.voice[i];
            uint32_t n = v->note;
            if (n < base || n >= base + 27u || v->env1.stage == SD_ENV_OFF) continue;
            if (v->gate) full |= 1u << (n - base);
            else glow |= 1u << (n - base);
        }
        if (eng.arp_on)                         /* the arpeggio's notes */
            for (i = 0; i < eng.arp_n && i < 8u; i++) {
                uint32_t n = eng.arp_note[i];
                if (n >= base && n < base + 27u) glow |= 1u << (n - base);
            }
    }
    leds_set(full, glow);
}

/* MIDI clock and transport (SETUP's MIDI CLK IN: AUTO; OFF, not heard): the pulses to the engine (sd_clk_tick), START
 * and CONTINUE from step 1 at the next pulse (the downbeat; with none in 250 ms, at once), STOP. CONTINUE starts
 * from the top too: the song position is not passed on. Two clocks (USB and the jack; in the browser, two of its
 * MIDI inputs): the first, until it has been quiet for 500 ms (the same clock on both leads once: counted twice it
 * was twice the tempo) */
static uint8_t clk_cue, clk_src;
static uint32_t clk_cue_t, clk_src_t;
static void clk_rt(uint32_t st, int src)
{
    if (set.sync_int || (clk_src && src != clk_src && fm1_ms - clk_src_t < 500u)) return;
    clk_src = (uint8_t)src;
    clk_src_t = fm1_ms;
    if (st == 0xF8u) {
        eng.clk_in++;
        if (clk_cue) { clk_cue = 0; eng.seq_run = 1; eng.clk_start++; }
    } else if (st == 0xFAu || st == 0xFBu) {
        clk_cue = 1;
        clk_cue_t = fm1_ms;
    } else if (st == 0xFCu) {
        clk_cue = 0;
        eng.seq_run = 0;
    }
}
/* A note from MIDI (a keyboard on USB or the TRS jack): played as the keys' play, on every page (ARP takes it while
 * on, the voices' rules as theirs), and in REC written as theirs, at its velocity: stopped, step by step (held
 * together, a chord; all up, the next step), playing, into the step nearest where it was heard (rec_live); what is
 * heard (sd_seq_rec_note). The
 * keys' and MIDI's held notes count together */
static void midi_note(uint32_t n, uint32_t v)
{
    uint32_t bit = 1u << (n & 31u), *w = &midi_held[n >> 5 & 3u];
    rec_now = fm1_ms;                           /* (REC: MIDI's time, as it comes) */
    if (!v) rec_last_up = fm1_ms;
    if (v) {
        uint32_t others = midi_hn || fm1_in.notes;
        sd_engine_note(&eng, n, v);
        if (!(*w & bit)) { *w |= bit; midi_hn++; }
        if (seq_rec) rec_live(sd_seq_rec_note(&eng, &eng.t[seq_trk], n), v, others);
        else if (!eng.arp_on && eng.seq_run && !eng.quota[SD_SRC_HAND]) {
            msg(set.mode == SD_MODE_MONO ? "MONO: THE SEQ HAS THE VOICE" : "NO FREE VOICE: SEQ PLAYS");
        }
    } else {
        sd_engine_note(&eng, n, 0);
        if (seq_rec && (*w & bit)) rec_up(sd_seq_rec_note(&eng, &eng.t[seq_trk], n));
        if (*w & bit) { *w &= ~bit; midi_hn--; }
        if (seq_rec && !midi_hn && !fm1_in.notes) seq_keys_up();   /* every key up: the next step */
    }
}
static void midi_in(void)
{
    uint8_t st, d1, d2;
    int src;
    while ((src = midi_get(&st, &d1, &d2)) != 0) {
        uint32_t ty = st & 0xF0u;
        if (demo_st) continue;                  /* (the demo plays: MIDI in, its clock too, not heard) */
        if (st == 0xF8u) mi_clk_at = fm1_ms ? fm1_ms : 1u;   /* (SETUP's MIDI: a clock heard, followed or not) */
        if (st >= 0xF8u) clk_rt(st, src);
        else if (ty >= 0x80u && ty <= 0xE0u) {  /* a channel's: SETUP's MIDI CH IN, ALL, one channel, or OFF; a note
                                                   held lets go whatever the channel now (none stuck by a change) */
            uint32_t ch = (st & 15u) + 1u, off = ty == 0x80u || (ty == 0x90u && !d2);
            uint32_t ok = set.midi_ci == 0u || set.midi_ci == ch;
            if (ty == 0x90u || ty == 0x80u) {
                if (off && (midi_held[d1 >> 5 & 3u] >> (d1 & 31u) & 1u)) ok = 1;
                if (!off) { mi_note_at = fm1_ms ? fm1_ms : 1u; mi_note_ch = (uint8_t)ch; mi_note_took = (uint8_t)ok; }
                if (ok) midi_note(d1 & 127u, ty == 0x90u ? d2 : 0u);
            }
            else if (ok && ty == 0xB0u && d1 == 1u) eng.wheel = d2;   /* C1: the matrix's WHEEL */
            else if (ok && ty == 0xD0u) eng.after = d1;   /* and AFTER (channel pressure) */
        }
    }
    if (clk_cue && fm1_ms - clk_cue_t > 250u) { clk_cue = 0; eng.seq_run = 1; eng.clk_start++; }   /* (no pulse) */
}
#include "sd_console.h"                         /* the site's CONSOLE (W1): the state a frame at a time */
#if !defined(DINGHY_HOST)
/* ---- the diagnosis over USB: what happens in the FM-1 while it is connected.
 * F0 7D 53 44 01 F7 ("SD", 7D the non-commercial ID: never the installer's 00 59) asks; the reply is
 * F0 7D 53 44 02 <n> <n words, 8 nibbles each, high first> F7. It only reads: nothing written, no flash. The words
 * (tools/fm1_diag.c names them): its version 1; the build; uptime ms; the CPU (0.1 %); mode | PLAY << 8 | page << 16;
 * core 2: on | gave_up << 8 | cut at the flash gate << 16; its bar (magic, barred); the mailbox (request, complete,
 * rejected, misread, jobs); its fault (count, DBG, EMU, PC, RETS); its stack used; its jobs' load (longest, all,
 * how many: ticks); the zero word's misreads (count, last value); the P33 timeouts; the battery; the last crash
 * (fm1_crash, 16 words: kept through the restart); core 2's record at it (fm1_c1_last, 11 words); the RAM code
 * against its copy in the flash (_rt_start.._rt_end vs _rt_load: the words that differ, the first and last such
 * address, which 2 KB has one: does something write over it?); the supplies at the boot and as set; the clock at
 * the boot (measured, MHz x 10; SYS_DIV, CLK_CON0, CLK_CON2, PLL_CON0/1, PLL2_CON0/1); ...; the main stack's
 * deepest use since the start (stk_used).
 * F0 7D 53 44 03 F7 asks for the second page (two cores only: F0 7D 53 44 04 <n> ... F7): 2; the watch as it stands
 * (fm1_cpu1.h's fm1_cpu1_watch_state, 6 words); each core's record at its last fault (fm1_dump[0], [1]: 57 words
 * each). 2026-11-18, who writes where it must not */
#if FM1_CPU1
#ifndef SD_FLASH_STRESS
#define SD_FLASH_STRESS 0                       /* 1: the stress test's build (a flash read every 2 ms while it plays,
                                                   counted on the status page), to find a rare hang in the flash's
                                                   transactions in minutes; 2: the work's records written twice a
                                                   second while it plays instead (their count | no room << 20) */
#endif
#if SD_FLASH_STRESS
static uint32_t fs_t, fs_n, fs_full;
static uint8_t fs_w;
#endif
#define SD_DIAG_MAXW 121u
_Static_assert(1u + 6u + 2u * (sizeof(fm1_dump_t) / 4u) <= SD_DIAG_MAXW, "the second page holds both records");
#else
#define SD_DIAG_MAXW 100u                      /* (the status page is 100 words: a page longer than this overruns
                                                   v and out on the one-core builds, the SMK-37's too) */
#endif
#define SD_STK_MARK 0x5DA75DA7u
extern char _ustack_top[];                      /* (_ustack_lo: fm1_guard.h) */
static void stk_mark(void)                      /* the main stack below this frame marked, at the start: stk_used
                                                   finds how deep it has gone since (8.75 KB, app.ld) */
{
    uint32_t here = 0, *w = (uint32_t *)(void *)_ustack_lo;
    uintptr_t end = (uintptr_t)&here - 256u;
    while ((uintptr_t)w < end) *w++ = SD_STK_MARK;
}
static uint32_t stk_used(void)                  /* bytes from the stack's top down to the deepest word written */
{
    const uint32_t *w = (const uint32_t *)(const void *)_ustack_lo;
    while ((uintptr_t)w < (uintptr_t)_ustack_top && *w == SD_STK_MARK) w++;
    return (uint32_t)((uintptr_t)_ustack_top - (uintptr_t)w);
}
static void sd_diag_send(uint32_t kind, const uint32_t *v, uint32_t k)
{
    uint8_t out[7u + SD_DIAG_MAXW * 8u];        /* (on the stack: the SMK-37 has no RAM to spare; sent before
                                                   it returns) */
    uint32_t i, j;
    out[0] = 0xF0u; out[1] = 0x7Du; out[2] = 0x53u; out[3] = 0x44u; out[4] = (uint8_t)kind; out[5] = (uint8_t)k;
    for (i = 0; i < k; i++)
        for (j = 0; j < 8u; j++) out[6u + 8u * i + j] = (uint8_t)(v[i] >> (28u - 4u * j) & 15u);
    out[6u + 8u * k] = 0xF7u;
    (void)ota_wire_send(out, 7u + 8u * k);
}
static __attribute__((noinline)) void sd_store_send(uint32_t at)   /* 256 bytes of the saves (its buffers on the stack
                                                   only while it sends) */
{
    uint8_t b[256], out[9u + 512u];
    uint32_t i, k = 0;
    out[0] = 0xF0u; out[1] = 0x7Du; out[2] = 0x53u; out[3] = 0x44u; out[4] = 0x0Eu;
    out[5] = (uint8_t)(at >> 14 & 127u); out[6] = (uint8_t)(at >> 7 & 127u); out[7] = (uint8_t)(at & 127u);
    if (!(at & 255u) && FL_STORE_OK(at, 256u) && !st_read(at, b, 256u))
        for (i = 0; i < 256u; i++) { out[8u + k++] = b[i] & 15u; out[8u + k++] = b[i] >> 4; }
    out[8u + k] = 0xF7u;
    (void)ota_wire_send(out, 9u + k);
}
static void con_tick(void)                      /* the console's frames: 25 a second while asked, each only when
                                                   the last has left (a host not reading: none, never a wait) */
{
    static uint32_t last;
    uint8_t f[6u + SD_CON_MAX];
    uint32_t n;
    if (!con_until) return;
    if ((int32_t)(fm1_ms - con_until) >= 0 || !usb.config) { con_until = 0; return; }
    if (fm1_ms - last < 40u || so_w != so_r) return;
    last = fm1_ms;
    f[0] = 0xF0u; f[1] = 0x7Du; f[2] = 0x53u; f[3] = 0x44u; f[4] = 0x08u;
    n = sd_con_frame(f + 5);
    f[5u + n] = 0xF7u;
    (void)ota_wire_send(f, 6u + n);
}
static void sd_diag_service(void)
{
    const uint8_t *p;
    uint32_t n, v[SD_DIAG_MAXW], k = 0, i, h = 2166136261u;
    const char *nm = APP_NAME " " APP_VER;
    con_tick();                                 /* (the console's frames, while asked) */
    if (!ota_frame_get(&p, &n)) return;
    if (n == 5u && p[0] == 0x7Du && p[1] == 0x53u && p[2] == 0x44u && p[3] == 0x07u) {   /* the console: F0 7D 53 44
                                                   07 01 F7 frames for 3 s more, 07 00 F7 none (sd_console.h) */
        con_until = p[4] ? (fm1_ms + 3000u) | 1u : 0u;
        ota_frame_done();
        return;
    }
    if (n >= 7u && p[0] == 0x7Du && p[1] == 0x53u && p[2] == 0x44u && p[3] == 0x09u) {   /* the console's EDIT: F0 7D 53
                                                   44 09 <offset, 14 bits> <n> <n bytes, each as two nibbles, low
                                                   first> F7, into the patch as the knobs leave it, then to the engine
                                                   as a knob does (nothing in the flash: SAVE keeps it) */
        uint32_t off = (uint32_t)p[4] << 7 | p[5], c = p[6];
        if (n == 7u + 2u * c && off + c <= sizeof pat) {
            for (i = 0; i < c; i++) ((uint8_t *)&pat)[off + i] = (uint8_t)((p[7u + 2u * i] & 15u) | (p[8u + 2u * i] & 15u) << 4);
            gen = 0xFFFFFFFFu;
            push_pat();       /* (the screen draws from it: its knobs show it) */
        }
        ota_frame_done();
        return;
    }
    if (n == 4u && p[0] == 0x7Du && p[1] == 0x53u && p[2] == 0x44u && p[3] == 0x0Bu) {   /* the patch asked for: F0 7D 53
                                                   44 0C <its size, 14 bits> <its bytes as nibbles> F7 (a file of it
                                                   on the console; the size says the layout matches) */
        uint8_t out[8u + 2u * sizeof pat];      /* (on the stack: no RAM to spare; sent before it returns) */
        const uint8_t *b = (const uint8_t *)&pat;
        ota_frame_done();
        out[0] = 0xF0u; out[1] = 0x7Du; out[2] = 0x53u; out[3] = 0x44u; out[4] = 0x0Cu;
        out[5] = (uint8_t)(sizeof pat >> 7 & 127u); out[6] = (uint8_t)(sizeof pat & 127u);
        for (i = 0; i < sizeof pat; i++) { out[7u + 2u * i] = b[i] & 15u; out[8u + 2u * i] = b[i] >> 4; }
        out[7u + 2u * sizeof pat] = 0xF7u;
        (void)ota_wire_send(out, 8u + 2u * sizeof pat);
        return;
    }
    if (n == 7u && p[0] == 0x7Du && p[1] == 0x53u && p[2] == 0x44u && p[3] == 0x0Du) {   /* the saves, read: F0 7D 53 44
                                                   0D <the address, three 7-bit bytes, high first> F7, answered F0 7D 53
                                                   44 0E <the same three> <256 bytes, each as two nibbles, low first> F7,
                                                   no bytes outside the store (FL_STORE_OK); never a write (tools/fm1_diag
                                                   -d: a copy of them, to play them on a computer) */
        uint32_t at = (uint32_t)p[4] << 14 | (uint32_t)p[5] << 7 | p[6];
        ota_frame_done();
        sd_store_send(at);
        return;
    }
    if (n == 5u && p[0] == 0x7Du && p[1] == 0x53u && p[2] == 0x44u && p[3] == 0x05u) {   /* the freeze log: F0 7D 53
                                                   44 05 <i> F7, record i / 2 (0 the newest), its half i & 1, answered
                                                   F0 7D 53 44 06 <n> <i, the record's words> F7 (tools/fm1_diag -l) */
        FrzRec r;
        uint32_t ix = p[4], hw = (sizeof r / 4u + 1u) / 2u;
        ota_frame_done();
        v[k++] = ix;
        if (!frz_get(ix >> 1, &r))
            for (i = (ix & 1u) * hw; i < (ix & 1u) * hw + hw && i < sizeof r / 4u; i++) v[k++] = ((const uint32_t *)(const void *)&r)[i];
        sd_diag_send(0x06u, v, k);
        return;
    }
    if (n != 4u || p[0] != 0x7Du || p[1] != 0x53u || p[2] != 0x44u || (p[3] != 0x01u && p[3] != 0x03u))
        return;                                 /* (not ours: on) */
    ota_frame_done();
    if (p[3] == 0x03u) {                        /* the second page */
#if FM1_CPU1
        v[k++] = 2u;
        fm1_cpu1_watch_state(&v[k]);
        k += 6u;
        for (i = 0; i < 2u * (sizeof fm1_dump[0] / 4u); i++) v[k++] = ((const uint32_t *)(const void *)fm1_dump)[i];
        sd_diag_send(0x04u, v, k);
#endif
        return;
    }
    while (*nm) h = (h ^ (uint8_t)*nm++) * 16777619u;
    v[k++] = 1u;
    v[k++] = h;
    v[k++] = fm1_ms;
    v[k++] = cpu_permille;
    v[k++] = eng.mode_on | (uint32_t)eng.seq_run << 8 | page << 16;
#if FM1_CPU1
    v[k++] = fm1_cpu1_on | (uint32_t)fm1_cpu1_gave_up << 8 | (uint32_t)fm1_flash_cpu1_cut << 16 |
             (uint32_t)fm1_flash_cpu1_waits << 24;   /* (waits: the flash gates that waited for its park) */
    v[k++] = fm1_cpu1_bar.magic;
    v[k++] = fm1_cpu1_bar.barred;
    v[k++] = fm1_cpu1_mb.request;
    v[k++] = fm1_cpu1_mb.complete;
    v[k++] = fm1_cpu1_mb.rejected;
    v[k++] = fm1_cpu1_mb.misread;
    v[k++] = fm1_cpu1_mb.jobs;
    v[k++] = fm1_cpu1_fault.count;
    v[k++] = fm1_cpu1_fault.dbg;
    v[k++] = fm1_cpu1_fault.emu;
    v[k++] = fm1_cpu1_fault.pc;
    v[k++] = fm1_cpu1_fault.rets;
    v[k++] = fm1_cpu1_stack_used();
    v[k++] = sd_c1_load[0];
    v[k++] = sd_c1_load[1];
    v[k++] = sd_c1_load[2];
    v[k++] = fm1_cpu1_probe.bad;
    v[k++] = fm1_cpu1_probe.last;
#else
    for (i = 0; i < 19u; i++) v[k++] = 0;       /* (one core: none of the second's) */
#endif
    v[k++] = fm1_p33_timeouts;
    v[k++] = batt;
    for (i = 0; i < 16u; i++) v[k++] = ((const uint32_t *)(const void *)&fm1_crash)[i];
#if FM1_CPU1
    for (i = 0; i < 11u; i++) v[k++] = ((const uint32_t *)(const void *)&fm1_c1_last)[i];
#else
    for (i = 0; i < 11u; i++) v[k++] = 0;
#endif
    {                                           /* the RAM code as loaded (it is never written after the boot) */
        extern uint32_t _rt_start[], _rt_end[], _rt_load[];
        const volatile uint32_t *r = _rt_start, *f = _rt_load;
        uint32_t nw = (uint32_t)(_rt_end - _rt_start), bad = 0, first = 0, last = 0, kb = 0, a;
        for (i = 0; i < nw; i++)
            if (r[i] != f[i]) {
                a = (uint32_t)(uintptr_t)&r[i];
                if (!bad) first = a;
                last = a;
                bad++;
                kb |= 1u << ((a - 0x01C00000u) >> 11 & 31u);
            }
        v[k++] = bad;
        v[k++] = first;
        v[k++] = last;
        v[k++] = kb;
    }
#if FM1_CPU1
    v[k++] = fm1_supply_was;                    /* the supplies (P3_ANA_CON6 | CON9 << 8): as the boot found them, */
    v[k++] = fm1_supply_now;                    /* as it left them */
#else
    v[k++] = 0; v[k++] = 0;
#endif
    for (i = 0; i < 8u; i++) v[k++] = fm1_clk[i];   /* the clock at the boot: MHz x 10 measured, its registers */
    v[k++] = cpu_max;                           /* (2026-11-21) the worst since the start, the gaps, the waiting for */
    v[k++] = cpu_over;                          /* the second core: the last second's worst and since the start */
    v[k++] = wait_permille;
    v[k++] = wait_max;
    v[k++] = boot_wd;                           /* (2026-11-22) the last run, as this start found it: the watchdog's? */
    v[k++] = boot_run.at;                       /* where its main loop stood (LR_*) */
    v[k++] = boot_run.ms;                       /* its main loop's last pass, ms */
    v[k++] = boot_run.isr_ms;                   /* the audio's last second's end, ms */
    v[k++] = boot_run.page;
    v[k++] = boot_run.btn;
    v[k++] = boot_run.cpu;
    v[k++] = boot_run.held;
    v[k++] = boot_run.c1;
    v[k++] = boot_run.stop_ms;                  /* its last STOP, ms, */
    v[k++] = boot_run.play_ms;                  /* after how long a PLAY */
    for (i = 0; i < 8u; i++) v[k++] = recovery_seen[i];   /* the two looks for OCT- at the start */
    v[k++] = stk_used();
    v[k++] = boot_safe;                         /* a safe start: the step the last start stood in (LR_B_*; 0 none) */
    v[k++] = boot_run.pc_n;                     /* the PCs where it stood (LastRun's) */
    for (i = 0; i < 4u; i++) v[k++] = boot_run.pc[i];
    v[k++] = work_info(0);                      /* the work: records written | sectors ahead erased << 16 | ... */
    v[k++] = work_info(1);                      /* its slowest piece, us */
    v[k++] = fl_gaveup;                         /* the flash's waits given up (fm1_flash.h) */
    v[k++] = wk_off_max[1] | (uint32_t)wk_off_max[0] << 16;   /* the work's pieces while it plays, the interrupts off:
                                                   the longest write | read back << 16, us */
    v[k++] = (aud_late_max > 65535u ? 65535u : aud_late_max) | (aud_late_n > 65535u ? 65535u : aud_late_n) << 16;
                                                /* while it plays: the audio's latest start, us | the blocks done late
                                                   << 16 */
#if SD_FLASH_STRESS
    v[k++] = fs_n | fs_full << 20;              /* the stress test's reads done, or records written | no room << 20 */
#endif
    sd_diag_send(0x02u, v, k);
}
#endif
/* MIDI out over USB: the keys' notes and the clock (the engine's clko_*: 24 a quarter while the FM-1 keeps the
 * tempo): a START before the pulse it came with, the pulses (after a stall at most 4), a STOP as PLAY stops
 * (so a computer follows). Sent from the timer's USB poll (platform.c's APP_USB_TICK: from the main loop the pulses
 * came 0 to 76 ms apart on an FM-1 at 120 BPM, 21 due, too ragged for a drum machine to follow; counted by the
 * render, on the blocks' 5.8 ms, a computer took play and stop but not the tempo). Now each when the speaker
 * plays its frame (co_due),
 * the poll nested in a render too: 0.5 ms steps. The main loop's notes go through mo_app to it, so one producer fills USB's ring. On the host and
 * in the browser (no timer) the main loop calls it. SETUP's MIDI CLK OUT OFF: none, a STOP if it was playing */
#define MO_APP 16u                              /* (the notes a pass sends: plenty; the pool is full) */
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static volatile uint32_t mo_app[MO_APP];
#else
static volatile uint32_t mo_app[MO_APP] __attribute__((section(".pool"), aligned(4)));   /* the main loop's notes out:
                                                   st | d1 << 8 | d2 << 16 (volatile, as its indices: the slot before
                                                   the index; in the pool: RAM had 68 B left) */
#endif
static volatile uint32_t ma_w, ma_r;
static uint32_t co_n, co_st;
static uint8_t co_run;
static void midi_out(uint32_t st, uint32_t d1, uint32_t d2)   /* main loop: a note out (dropped when full) */
{
    if (ma_w - ma_r >= MO_APP) return;
    mo_app[ma_w % MO_APP] = st | d1 << 8 | d2 << 16;
    ma_w++;
}
static inline int midi_tick_due(void)
{
    return ma_r != ma_w || eng.clko_n != co_n || eng.clko_starts != co_st || eng.seq_run != co_run;
}
/* Pulse k's time: when the speaker plays its sub-block's first frame (the engine's clko_at), ticks. The interrupt
 * renders the half after the one playing, so at its start (aud_at) the speaker stands a half behind the render's
 * first frame (as rec_ahead); 0.25 ms early, half the poll's step, so its error falls either side. Due: that time
 * reached (on the host and in the browser: at once). The next pulse's time is kept (co_next), so the poll nested in a
 * render looks only at the clock and runs midi_tick once a pulse (it ran it every poll at first: the flash cache's
 * misses cost the render 4 points) */
#if defined(DINGHY_HOST) && (defined(__APPLE__) || defined(DINGHY_WEB))
static volatile uint32_t co_next;
#else
static volatile uint32_t co_next __attribute__((section(".pool"), aligned(4)));   /* (in the pool: RAM full) */
#endif
static uint32_t co_tick(uint32_t k)
{
    int32_t d = (int8_t)(uint8_t)(eng.clko_at[k & 3u] - (aud_f0 - HALF_FRAMES) / SD_SUB);   /* (sub-blocks after the
                                                   speaker's at aud_at) */
    return aud_at + (uint32_t)((d * (int32_t)SD_SUB - 11) * (int32_t)(SD_TICKS_PER_US * 10000u) / 441);
}
static inline int co_due(uint32_t k)
{
#if defined(DINGHY_HOST)
    (void)k;
    return 1;
#else
    return (int32_t)(sd_ticks() - co_tick(k)) >= 0;
#endif
}
static inline int midi_tick_now(void)
{
    return (eng.clko_n != co_n || eng.clko_starts != co_st) && (int32_t)(sd_ticks() - co_next) >= 0;
}
static void midi_tick(void)
{
    uint32_t n, st, n0;
    while (ma_r != ma_w) {                      /* the notes first */
        uint32_t m = mo_app[ma_r % MO_APP];
        ma_r++;
        midi_send(m & 0xFFu, m >> 8 & 0xFFu, m >> 16 & 0xFFu);
    }
    n = eng.clko_n; st = eng.clko_starts; n0 = eng.clko_n0;   /* (in this order: a START between them, its pulse next
                                                   time, never before the START) */
    if (set.midi_co) {                          /* OFF: kept in step, nothing sent */
        if (co_run) midi_send(0xFCu, 0, 0);
        co_n = n; co_st = st; co_run = eng.seq_run;
        return;
    }
    if (st != co_st) {                          /* the pulses before it, START, then the one's pulse: each when the
                                                   speaker plays it */
        if ((int32_t)(n0 - co_n) > 4) co_n = n0 - 4u;   /* (clko_at holds 4) */
        while ((int32_t)(n0 - co_n) > 0 && co_due(co_n)) {
            midi_send(0xF8u, 0, 0);
            co_n++;
        }
        if ((int32_t)(n0 - co_n) <= 0 && co_due(n0)) {
            co_st = st;
            midi_send(0xFAu, 0, 0);
            co_beat_at = fm1_ms ? fm1_ms : 1u;  /* (the one: SETUP's MIDI lamp) */
        }
    }
    if (st == co_st) {                          /* (the pulses after the START wait for it) */
        if ((int32_t)(n - co_n) > 4) co_n = n - 4u;
        while ((int32_t)(n - co_n) > 0 && co_due(co_n)) {
            midi_send(0xF8u, 0, 0);
            co_n++;
            if (co_n % 24u == 0u) co_beat_at = fm1_ms ? fm1_ms : 1u;
        }
    }
    if (co_run && !eng.seq_run && !eng.clk_on) midi_send(0xFCu, 0, 0);
    co_run = eng.seq_run;
    co_next = co_tick(co_n);                    /* (the next pulse's time, a START's too: it waits on its pulse;
                                                   not counted yet, a stale time: the nested poll comes as it is) */
}
static void app_idle(void)
{
    if (idle_ok) midi_in();
}

#ifdef DINGHY_WEB
#define APP_STATE static                        /* in a browser (web/app/): a pass a call, its state kept between */
#else
#define APP_STATE
#endif
static void app_main(void)
{
    APP_STATE uint32_t prev = 0, k, t_change = 0, dirty = 0, frame_at = 0;
    APP_STATE uint8_t held[27] = {0};
    APP_STATE uint8_t held_ch[27] = {0};        /* the channel each key's note went out on (16: none) */
#ifdef DINGHY_WEB
    static uint32_t started, splash_t0, splash_last = ~0u;
    if (!started) {
        started = 1;
#endif

#if !defined(DINGHY_HOST)
    stk_mark();
    boot_run = last_run;                        /* (the last run's marks, before this start's own) */
    boot_wd = boot_run.magic == LAST_RUN_MAGIC && (fm1_boot.p3_rst & 4u);
    boot_safe = boot_wd && boot_run.at > LR_BOOT && boot_run.at < LR_B_END ? boot_run.at : 0u;
    store_off = 0;
    last_run.magic = LAST_RUN_MAGIC;
    BOOT_AT(LR_BOOT);
    lr_own = 1;
#endif
    sd_engine_init(&eng);
    eng_setup();                                /* (the pool is not cleared at boot: SPACE's lines start silent) */
#if !defined(DINGHY_HOST) && defined(SD_RAM2) && SD_RAM2
    {                                           /* a second RAM bank, if one answers: the looper's (cleared) */
        uint32_t k;
        ram2_size = fm1_ram2_probe();
        for (k = 4; k > 0u && RAM2_BYTES(k) > ram2_size; k--) {}
        if (k) {
            fm1_ram2_clear(RAM2_BYTES(k));
            sd_engine_looper(&eng, RAM2_A, k == 4u ? RAM2_BYTES(k) - SD_LP_INTB : RAM2_BYTES(k), lp_mem, SD_LP_INTB);
            ram2_kind = (uint8_t)k;
        }
    }
#endif
    BOOT_AT(LR_B_WORK);                         /* the work as it was left (one the start could not get past, or whose
                                                   sound it stood at: not taken; its flash left alone, the first) */
    wk.ok = 0;
    wk.want = 0;
    if (boot_safe == LR_B_WORK) store_off |= 32u;
    else wk.ok = !work_load(sizeof(WorkRec)) && ((const WorkRec *)work_buf())->ver == WORK_VER &&
                 boot_safe != LR_B_SOUND && boot_safe != LR_B_SPLASH;
    wk.chk = 0;
    BOOT_AT(LR_B_SET);
    if (boot_safe == LR_B_SET) store_off |= 16u;
    k = !set_load(&set, sizeof set);       /* (the drums' kit and beat in it) */
    if (!k && !set_load(&set, (uint32_t)((uint8_t *)&set.midi_co - (uint8_t *)&set))) {   /* (as saved before
                                                   SETUP's MIDI, 2026-11-28: as before, ALL, channel 1) */
        set.midi_co = 0; set.midi_ci = 0; set.midi_cho = 0;
        k = 1;
    }
    if (!k && !set_load(&set, (uint32_t)((uint8_t *)&set.nfac - (uint8_t *)&set))) {   /* (as saved before nfac,
                                                   2026-11-27: 29 factory patches) */
        set.nfac = 0;
        k = 1;
    }
    if (!k && !set_load(&set, (uint32_t)((uint8_t *)&set.rec_poly - (uint8_t *)&set))) {   /* (as saved before
                                                   SEQ's REC MONO / POLY, 2026-11-26: MONO) */
        set.rec_poly = 0;
        k = 1;
    }
    if (!k && !set_load(&set, (uint32_t)((uint8_t *)&set.old.dmore - (uint8_t *)&set))) {   /* (as saved before the
                                                   steps' ROLL and PROB and the fourth's ENGINE, 2026-11-20) */
        uint8_t *z = (uint8_t *)&set.old.dmore;
        for (k = 0; k < sizeof set.old.dmore; k++) z[k] = 0;
        set.bl_mark = 0;
        k = 1;
    }
    if ((!k && set_load(&set, (uint32_t)(&set.bl_fire - &set.oct)) && set_load(&set, (uint32_t)(&set.song - &set.oct)) &&
         set_load(&set, (uint32_t)(&set.one_core - &set.oct)) &&
         set_load(&set, (uint32_t)(&set.accent - &set.oct)))   /* (or as they were saved before the drums and
                                                   the songs, 2026-11-19, before CORES, 2026-11-18, before COLOUR,
                                                   2026-11-16) */
        || (int8_t)set.oct < -OCT_MAX || (int8_t)set.oct > OCT_MAX || set.bpm < 40u ||
        set.bpm > 240u || set.patch >= NPATCHES || set.mode >= SD_MODES || set.pattern >= UPATTERNS)
        set.oct = 0, set.bpm = 120, set.patch = SD_PATCH_WORST, set.mode = SD_MODE_MONO, set.pattern = 0;
    {                                           /* a place of the player's saved with fewer factory patches before it:
                                                   the same place now (2026-11-27, SKURK; 0 or anything odd: 29) */
        uint32_t was = set.nfac >= 29u && set.nfac <= SD_PATCHES ? set.nfac : 29u;
        if (set.patch >= was && set.patch + SD_PATCHES - was < NPATCHES) set.patch = (uint8_t)(set.patch + SD_PATCHES - was);
        set.nfac = SD_PATCHES;
    }
    if (set.amode >= SD_AMODES || set.adiv >= SD_SDIVS || set.aoct < 1u || set.aoct > 4u || set.agate < 1u ||
        set.agate > 100u || set.ahold > 1u)
        set.amode = SD_AM_UP, set.adiv = 2, set.aoct = 1, set.agate = 50, set.ahold = 0;
    if (set.xchrom > 1u) set.xchrom = 0;
    if (set.sync_int > 1u) set.sync_int = 0;
    if (set.midi_co > 1u) set.midi_co = 0;
    if (set.midi_ci > 17u) set.midi_ci = 0;
    if (set.midi_cho > 16u) set.midi_cho = 0;
    if (set.master > 1u) set.master = 0;
    if (set.accent >= SD_ACCENTS) set.accent = 0;
    if (set.one_core > 1u) set.one_core = 0;
    if (set.click > 2u) set.click = 0;
    if (set.resync < 1u || set.resync > SD_RSS) set.resync = 1u + SD_RS_MASTER;   /* (RESYNC: none saved, or a record
                                                   from before it, its pad byte 0: the default) */
    if (set.rec_poly > 1u) set.rec_poly = 0;
    if (set.song >= USONGS) set.song = 0;
    bl_fix(k ? set.bl_mark : 0u);               /* BLAST's and NOISE's (none saved, or saved before them: their first) */
    accent_set(set.accent);
    BOOT_AT(LR_B_PATS);
    if (sl_load(0, &upat, sizeof upat)) {    /* (or as saved before the LOW CUTs, 2026-11-26: each patch that less
                                                   its last two bytes, 0; or with eight MOD slots, before 2026-11-25;
                                                   before HOME's MORE, 2026-11-23, before SUB, 2026-11-21, before TRIM
                                                   and the make-ups' mark, before RADAR's OFFSET, 2026-11-21, or before
                                                   MOD's OFFSETs, 2026-11-19: each patch that less the fields at its
                                                   end, those 0; then its bytes moved to their places, slots 9..12 and
                                                   their OFFSETs between, 0) */
        const uint32_t po = (uint32_t)__builtin_offsetof(UserPatches, p), sz = (uint32_t)sizeof(SdPatch);
        const uint32_t s12 = (uint32_t)__builtin_offsetof(SdPatch, s_dlow);   /* (the twelve's, before the LOW CUTs) */
        const uint32_t ns = (SD_MODS - 8u) * (uint32_t)sizeof(SdModSlot), s8 = s12 - ns - (SD_MODS - 8u);
        const uint32_t OLD[7] = {s12, s8, s8 - 2u, s8 - 6u, s8 - 8u, s8 - 10u, s8 - 18u};
        const uint32_t a = (uint32_t)__builtin_offsetof(SdPatch, mod) + 8u * (uint32_t)sizeof(SdModSlot);
        const uint32_t b = (uint32_t)__builtin_offsetof(SdPatch, mod_off) - ns + 8u;   /* (in the eight's layout) */
        uint8_t *z = (uint8_t *)&upat;
        uint32_t v;
        for (v = 0; v < 7u && sl_load(0, &upat, po + UPATCHES * OLD[v]); v++) ;
        if (v < 7u) {
            for (k = UPATCHES; k-- > 0u;) {     /* (the last first, back to front: the new place lies above) */
                uint8_t q[sizeof(SdPatch)], *d = z + po + k * sz;
                const uint8_t *s = z + po + k * OLD[v];
                uint32_t i;
                for (i = 0; i < sz; i++) q[i] = 0;
                for (i = 0; i < OLD[v]; i++) q[!v || i < a ? i : i < b ? i + ns : i + ns + (SD_MODS - 8u)] = s[i];
                for (i = 0; i < sz; i++) d[i] = q[i];
            }
        } else {
            for (k = 0; k < sizeof upat; k++) z[k] = 0;
        }
    }
    BOOT_AT(LR_B_SEQS);
    if (sl_load(1, &useq, USEQ_HALF) || sl_load(2, (uint8_t *)&useq + USEQ_HALF, sizeof useq - USEQ_HALF)) {
        uint8_t *z = (uint8_t *)&useq;
        for (k = 0; k < sizeof useq; k++) z[k] = 0;
    }
    BOOT_AT(LR_B_SONGS);
    if (sl_load(3, &usong, sizeof usong)) {  /* (or as saved before LOOP's and FREEZE's pitch, 2026-11-22, or
                                                   before their drums, 2026-11-19: each song that less its end, moved
                                                   to its place, the rest 0 (as they play, no pitch); or the ORBITs
                                                   saved with the patterns; or nothing) */
        static const uint8_t LESS[2] = {SD_ORB_TAIL_B, SD_ORB_TAIL_B + SD_ORB_STEPS};
        uint8_t *z = (uint8_t *)&usong;
        uint32_t v, done = 0;
        for (v = 0; v < 2u && !done; v++) {
            const uint32_t old = (uint32_t)sizeof(SdOrbit) - LESS[v];
            if (sl_load(3, &usong, 4u + USONGS * old)) continue;
            done = 1;
            for (k = USONGS; k-- > 0u;) {       /* (the last first, back to front: the new place lies above) */
                uint8_t *d = z + 4u + k * sizeof(SdOrbit);
                const uint8_t *sp = z + 4u + k * old;
                uint32_t i;
                for (i = old; i-- > 0u;) d[i] = sp[i];
                for (i = old; i < sizeof(SdOrbit); i++) d[i] = 0;
            }
        }
        if (!done) song_migrate();
    }
    ns_old_mod(&pat);
    for (k = 0; k < UPATCHES; k++) if (upat.used >> k & 1u) ns_old_mod(&upat.p[k]);
    bl_push();                                  /* (BLAST and NOISE as kept: their sounds, FIRE, steps, EDIT) */
#ifndef DINGHY_HOST
    {                                           /* the freeze log: what the last run left, when the watchdog made this
                                                   start (a freeze: the main loop stood 8 s) or a crash's screen did (its
                                                   count new); said for 12 s after the splash, SETUP shows it whole */
        static uint32_t crash_seen __attribute__((section(".noinit")));   /* (the crash count last logged) */
        BOOT_AT(LR_B_LOG);
        if (boot_run.magic != LAST_RUN_MAGIC) boot_run.pc_n = 0;
        if (boot_safe != LR_B_LOG) {            /* (the log itself stood: left out this once) */
            frz_scan();
            if (boot_wd) {
                uint32_t fl[16] = {0};
                fl[0] = boot_run.btn;
                fl[1] = FRZ_FL_MAGIC;
                frz_add(FRZ_FREEZE, &boot_run, fl);
                *put(last_said, "FREEZE LOGGED: SETUP, SELECT") = 0;
            } else if (!(fm1_boot.p3_rst & 1u) && fm1_crash.magic == FM1_CRASH_MAGIC && fm1_crash.count != crash_seen) {
                frz_add(FRZ_CRASH, &boot_run, (const uint32_t *)(const void *)&fm1_crash);
                *put(last_said, "CRASH LOGGED: SETUP, SELECT") = 0;
            }
        }
        crash_seen = fm1_crash.count;
        if (boot_safe)                          /* (said after the splash, over the freeze's line) */
            *put(put(last_said, "SAFE START: STOOD AT "), LR_B_NAME[(boot_safe - LR_BOOT - 1u) % (LR_B_END - LR_BOOT - 1u)]) = 0;
    }
#endif
    BOOT_AT(LR_B_SOUND);
    eng.pats = useq.p;                          /* (the songs' steps load the saved patterns from here) */
    eng.pats_used = useq.used;
    if (boot_safe == LR_B_SOUND || boot_safe == LR_B_SPLASH)   /* (a start that stood at the sound or after it: the
                                                   boot patch, the first places, what is saved kept as it is; one that
                                                   stood before it keeps the sound) */
        set.patch = SD_PATCH_WORST, set.pattern = 0, set.song = 0;
    if (!patch_ok(set.patch)) set.patch = SD_PATCH_WORST;
    eng.mode = set.mode;
    eng.bpm = set.bpm;
    patch_load(set.patch, &pat);
#ifdef SD_BOOT_PAT                              /* a measure, never shipped (DINGHY_DEFS="-DSD_BOOT_PAT=2 -Ibuild"): the
                                                   patch a player's FM-1 sent over USB (F0 7D 53 44 0B F7: its bytes as a
                                                   C list in build/boot_pat.h), in the mode SD_BOOT_PAT says, for
                                                   tools/emu_strict.sh (2026-11-28) */
    {
        static const uint8_t B[] = {
#include "boot_pat.h"
        };
        if (sizeof B == sizeof pat) memcpy(&pat, B, sizeof pat);
        set.mode = (uint8_t)(SD_BOOT_PAT % SD_MODES);
        eng.mode = set.mode;
    }
#endif
    pat_took();
    push_pat();
    if (!(boot_safe == LR_B_SOUND || boot_safe == LR_B_SPLASH) && (useq.used >> set.pattern & 1u)) seqp = useq.p[set.pattern];
    else sd_pattern_default(&seqp);
    root_own(&seqp);
    seq_push();
    orb_load(boot_safe == LR_B_SOUND || boot_safe == LR_B_SPLASH ? USONGS : set.song);
    sd_pattern_empty(&seq_other);               /* track B: silent until it has notes */
    root_own(&seq_other);
    sd_engine_pattern_to(&eng, 1, &seq_other);
    eng.seqb = 1;
    if (wk.ok) work_take();                     /* (the work as it was left, over the places') */
#ifdef SD_CPU_WORST                             /* a measure, never shipped (DINGHY_DEFS=-DSD_CPU_WORST=1 ./build.sh, then
                                                   tools/emu_cpu.sh with keys held for ARP): the costliest patch with
                                                   every engine on, POLY, both tracks (B in fifths), ARP; 1: also all 8
                                                   slots on what costs most, from fast LFOs, RADAR to PITCH (quantized
                                                   each bank), ORBIT on, its lanes and macros gliding; 2: no modulation */
    {
        static const SdModSlot W[SD_MODS] = {
            {SD_MS_LFO1, SD_MD_RFREQ, 12000}, {SD_MS_LFO2, SD_MD_DSPLIT, 12000}, {SD_MS_LFO1, SD_MD_FCUT, 9000},
            {SD_MS_LFO2, SD_MD_FRES, 9000}, {SD_MS_ENV1, SD_MD_SSIZE, 9000}, {SD_MS_LFO1, SD_MD_STIME, 3000},
            {SD_MS_TUR, SD_MD_RPOS, 12000}, {SD_MS_ENV2, SD_MD_XM, 9000}};
        uint32_t i;
        pat.fx_off = 0;
        if (!pat.r_mix) pat.r_mix = 32768;
        if (!pat.d_mix) pat.d_mix = 65535;
        pat.s_dlevel = 20000; pat.s_rlevel = 20000;
        if (!pat.f_type) pat.f_type = SD_FT_LP24;
        for (i = 0; i < SD_MODS && SD_CPU_WORST == 1; i++) pat.mod[i] = W[i];
        if (SD_CPU_WORST == 1) {
            pat.lfo_rate[0] = 52000; pat.lfo_rate[1] = 44000; pat.lfo_mode[0] = pat.lfo_mode[1] = 0;
            pat.tur_set = 0x80u | 50u; pat.tur_ld = 8u; pat.tur_dst = SD_MD_PITCH; pat.tur_amt = 40;
            for (i = 0; i < 4u; i++) pat.mac[i] = 20000;
            orbp.on = 1; orbp.len = 4; orbp.glide = SD_OG_L1 | SD_OG_L2 | SD_OG_MAC;
            orbp.dst[0] = SD_MD_DTIME; orbp.dst[1] = SD_MD_RRES;
            for (i = 0; i < 4u; i++) {
                orbp.xa[i] = (int8_t)(i * 2u); orbp.xb[i] = (int8_t)(i * 3u);
                orbp.lane[0][i] = (int8_t)(i & 1u ? 60 : -60); orbp.lane[1][i] = (int8_t)(i & 1u ? -50 : 50);
                orbp.mac[0][i] = (int8_t)(i & 1u ? 60 : -40); orbp.mac[1][i] = 50; orbp.mac[2][i] = (int8_t)(i * 20u);
                orbp.mac[3][i] = (int8_t)(i & 1u ? -50 : 50);
            }
            orb_push();
        }
        set.mode = SD_MODE_POLY;
        sd_pattern_default(&seq_other);
        for (i = 0; i < SD_PSTEPS; i++) seq_other.step[i].chord[0] = 7;
        sd_engine_pattern_to(&eng, 1, &seq_other);
        eng.mode = set.mode;
        eng.arp_on = 1;
        push_pat();
    }
#endif
#ifdef SD_CPU_USER                              /* a measure, never shipped (dropouts on an FM-1:
                                                   DINGHY_DEFS="-DSD_CPU_USER=1 -DSD_PATCH_WORST=SD_P_SIGNAL"): the boot
                                                   patch as it is, POLY, both tracks (B the default in fifths), BLAST at
                                                   each 1/8 */
    {
        uint32_t i;
        set.mode = SD_MODE_POLY;
        eng.mode = set.mode;
        sd_pattern_default(&seq_other);
        for (i = 0; i < SD_PSTEPS; i++) seq_other.step[i].chord[0] = 7;
        sd_engine_pattern_to(&eng, 1, &seq_other);
        set.bl_on = 1;
        set.bl_fire = SD_BF_8;
        bl_push();
    }
#endif
#ifdef SD_CPU_BLAST                             /* a measure, never shipped (DINGHY_DEFS=-DSD_CPU_BLAST=1 ./build.sh, then
                                                   tools/emu_strict.sh): the boot patch with BLAST at each 1/8, DUCK
                                                   60 %, BOOM and DRIVE up (2: a linked NOISE, RING, SCATTER and
                                                   the three sends too; 3: NOISE a voice of its own at each 1/16, its
                                                   three sends) */
    set.bl_on = 1;
    set.bl_fire = SD_BF_8;
    set.bl.duck = 60;
    set.bl.v[SD_BL_BOOM] = 60;
    set.bl.v[SD_BL_DRIVE] = 60;
#if SD_CPU_BLAST > 1
    set.bl.x[SD_BI_RING] = 60;
    set.bl.x[SD_BI_SCATTER] = 50;
    set.bl.x[SD_BI_DIST] = 40;
    set.bl.x[SD_BI_DSEND] = 30;
    set.bl.x[SD_BI_RSEND] = 30;
    set.bl.non = 1;
    set.bl.nfire = SD_CPU_BLAST > 2 ? SD_NF_16 : SD_NF_LINK;
#endif
#if SD_CPU_BLAST > 2
    set.bl.nx[0] = 40; set.bl.nx[1] = 30; set.bl.nx[2] = 30;
#endif
    bl_push();
#endif

#ifdef DINGHY_WEB
        splash_begin();
        splash_t0 = fm1_ms;
    }
    if (splash_t0 != ~0u) {                     /* the splash, as splash() draws it: a frame each 33 ms */
        uint32_t now = fm1_ms - splash_t0;
        platform_poll();
        if (now < SPLASH_MS) {
            if (now / 33u != splash_last) { splash_last = now / 33u; splash_draw(now); }
            return;
        }
        splash_t0 = ~0u;
        lcd_fill(0, 0, 240, 240, C_BG);
        return;
    }
    do {                                        /* one pass (a millisecond) a call */
#else
#if defined(DINGHY_HOST) && defined(SD_FRZ_FAKE)  /* (a test build: a freeze in the log, to see SETUP show it) */
    {
        static const uint8_t EVK[12][3] = {{EV_BTN, BTN_PLAY, 1}, {EV_KEY, 7, 1}, {EV_KEY_UP, 7, 0}, {EV_ENC, ENC_KNOB3, 2},
                                           {EV_BTN, BTN_SEQ, 1}, {EV_ENC, ENC_ALGORITHM, 1}, {EV_KEY, 12, 1}, {EV_KEY_UP, 12, 0},
                                           {EV_BTN, BTN_GLO, 1}, {EV_BTN_UP, BTN_GLO, 0}, {EV_BTN, BTN_GLO, 1}, {EV_BTN_UP, BTN_GLO, 0}};
        LastRun r;
        uint32_t i;
        uint8_t *z = (uint8_t *)&r;
        for (i = 0; i < sizeof r; i++) z[i] = 0;
        r.magic = LAST_RUN_MAGIC; r.ms = 754321u; r.isr_ms = 761000u; r.page = PAGE_SEQ; r.cpu = 781u; r.at = LR_DRAW;
        r.st = 1u | 4u | SD_MODE_POLY << 4 | SL_STEP << 8; r.pc_n = 4u; r.pc[0] = 0xA1C4u; r.pc[3] = 0xA1D0u;   /* (not addresses: the lint) */
        last_run.ev_n = 0;
        for (i = 0; i < 12u; i++) { ev_put(EVK[i][0], EVK[i][1], EVK[i][2]); ev_ring[i].t8 = (uint16_t)((740000u + i * 1200u) >> 3); }
        r.ev_n = 12u;
        frz_add(FRZ_FREEZE, &r, 0);
    }
#endif
    last_run.ev_n = 0;                          /* (this run's inputs from here) */
    last_run.stop_ms = 0; last_run.play_ms = 0; last_run.btn = 0;   /* (btn: the start's timer marks, LastRun's note) */
#if !defined(DINGHY_HOST)
    fl_mark = &last_run.btn;                    /* (from here btn is where the last flash transaction stood: a freeze's
                                                   record keeps it, so one that stood in a transaction says at which
                                                   step; the buttons are in the inputs it keeps) */
#endif
    BOOT_AT(LR_B_SPLASH);
    if (boot_safe != LR_B_SPLASH) splash();
    LR_AT(LR_END);
    lcd_fill(0, 0, 240, 240, C_BG);

    for (;;) {
#endif
        uint32_t keys, down, up, tap, rel, b, lit = 0, sq, oq;
        int32_t oct = (int8_t)set.oct, e;
        uint32_t base = (uint32_t)((int32_t)KEY0 + 12 * oct);
        platform_poll();
#if !defined(DINGHY_HOST)
        if ((boot_trail.hist & 7u) != BS_RUNNING)
            boot_stage(BS_RUNNING);             /* (the USB rescue's record of the starts: this one got to the loop) */
#endif

#if defined(DINGHY_HOST) || defined(DINGHY_WEB)
        key_stamp();                            /* (no timer: the pass's own time) */
#endif
        rec_now = fm1_ms;
        keys = fm1_in.notes;                    /* bit k: key k (0 = F3 .. 26 = G5) */
        tap = fm1_input_note_edges() & ~keys & ~prev & 0x07FFFFFFu;   /* (pressed and let go since the last pass: a tap
                                                   it would not see, 2026-11-28: a pass took up to ~60 ms with every
                                                   engine on; played, then let go, after the others) */
        down = keys & ~prev;
        up = prev & ~keys;
        prev = keys;
        if (demo_st) {                          /* the demo plays: a key, a button or a knob stops it; nothing else
                                                   reaches the app meanwhile */
            static const uint8_t EN[7] = {ENC_SELECT, ENC_ALGORITHM, ENC_PRESETS, ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
            uint32_t rel2, bb = fm1_input_edges(&rel2), i;
            int32_t turned = 0;
            for (i = 0; i < 7u; i++) turned |= fm1_enc_take(EN[i]);
            if ((down || bb || turned) && (demo_st == DEMO_PLAY || demo_st == DEMO_TAIL)) { demo_fade = 4096; demo_st = DEMO_FADE; }
            keys = down = up = tap = 0;
        }
        if (demo_st == DEMO_RESTORE) demo_restore();
        sq = seq_page() && !seq_rec && shift();   /* SEQ: the keys play (SELECT picks the step, so the
                                                   keys try a line before REC); GLO there every one transposes */
        oq = page == PAGE_ORB && !seq_rec && shift();   /* ORBIT: the same, GLO its steps */
        if ((page == PAGE_BLAST || page == PAGE_NOISE) && shift()) {   /* BLAST, NOISE, GLO: the white keys the steps
                                                   (no synth on them) */
            if (down && (fm1_in.buttons >> BTN_GLO & 1u)) gl_used = 1;
            bl_keys(down);
            oq = 1;
        }
        if (page == 5u && shift()) {            /* MACROS, GLO: F3..F4 switch (home_toggle, home_sw): not played */
            uint32_t hk = 0;
            for (k = 0; k < 27u; k++)
                if (home_sw(k) >= 0 && (keys >> k & 1u)) {
                    uint32_t i = (uint32_t)home_sw(k);
                    if (down >> k & 1u && (fm1_in.buttons >> BTN_GLO & 1u)) gl_used = 1;   /* (GLO held for a switch:
                                                   no tap, so it does not latch; its key leaves `down` here, before the
                                                   tap's look) */
                    if (down >> k & 1u && home_toggle(i)) push_pat();
                    hk |= 1u << k;
                }
            down &= ~hk; keys &= ~hk;
        }
        if (sq) {                               /* GLO: every key transposes the track, at its next one: IN KEY its
                                                   root to the key pressed, in the key (the keys lit), CHROM from C4;
                                                   the keys as printed, whatever OCT's octave (past them: TRACK's
                                                   XPOSE, GLO + OCT) */
            if (down && (fm1_in.buttons >> BTN_GLO & 1u)) gl_used = 1;   /* (GLO held: no tap) */
            for (k = 0; k < 27u; k++)
                if (down >> k & 1u) {
                    int32_t x = (int32_t)(KEY0 + k) - (int32_t)key_none();
                    if (!key_has(KEY0 + k)) { msg("NOT IN THE KEY"); continue; }
                    eng.t[seq_trk].xpose_next = (int8_t)(x < -24 ? -24 : x > 24 ? 24 : x);
                }
        } else if (oq && page == PAGE_ORB) {    /* ORBIT, GLO: the white keys its steps */
            if (down && (fm1_in.buttons >> BTN_GLO & 1u)) gl_used = 1;
            for (k = 0; k < 27u; k++)
                if (down >> k & 1u) {
                    int32_t w = key_white(k);
                    if (w >= 0 && (uint32_t)w < SD_ORB_LEN(&orbp)) {   /* the step: picked and heard (held);
                                                   the held one again: let go, ORBIT on in time */
                        orb_cur = (uint32_t)w;
                        if (!orb_setup && eng.orb_hold != w + 1) orb_hold_step((uint32_t)w); else eng.orb_hold = 0;
                    }
                }
        }
        if (down && !sq && !oq && !seq_rec && !seq_page() && !eng.arp_on && eng.seq_run && !eng.quota[SD_SRC_HAND])
            msg(set.mode == SD_MODE_MONO ? "MONO: THE SEQ HAS THE VOICE" : "NO FREE VOICE: SEQ PLAYS");
        rec_pend_take();                        /* (REC: the next step begun, what waited for it) */
        for (k = 0; k < 27u; k++) {             /* the keys let go first, then those pressed (2026-11-28: one let go
                                                   and the next pressed in the same pass, REC saw the new one first)  */
            if (up >> k & 1u && held[k]) {
                if (seq_rec) {                  /* (REC: what is held; when it went up) */
                    rec_now = rec_last_up = rec_key_time(k, 1);
                    rec_up(sd_seq_rec_note(&eng, &eng.t[seq_trk], held[k]));
                    rec_now = fm1_ms;
                }
                sd_engine_note(&eng, held[k], 0);
                if (held_ch[k] < 16u) midi_out(0x80u | held_ch[k], held[k], 0);
                held[k] = 0;
            }
        }
        for (k = 0; k < 27u; k++) {
            if ((down | tap) >> k & 1u && !sq && !oq) {
                uint32_t others = keys & ~(1u << k) & ~down;   /* keys already held: this one joins their chord */
                held[k] = (uint8_t)(base + k);
                sd_engine_note(&eng, held[k], 100);
                held_ch[k] = set.midi_cho;      /* (SETUP's MIDI CH OUT: its note-off on the same channel) */
                if (held_ch[k] < 16u) { midi_out(0x90u | held_ch[k], held[k], 100); mo_note_at = fm1_ms ? fm1_ms : 1u; }
                if (seq_rec) {                  /* (what is heard: back by the track's transpose; when it went down) */
                    rec_now = rec_key_time(k, tap >> k & 1u ? 2u : 0u);
                    rec_live(sd_seq_rec_note(&eng, &eng.t[seq_trk], held[k]), 100u,
                             others || midi_hn || ((down | tap) & ((1u << k) - 1u)));
                    rec_now = fm1_ms;
                }
            }
            if (keys >> k & 1u) lit |= 1u << k;
        }
        for (k = 0; k < 27u; k++)               /* the taps let go, after their notes */
            if (tap >> k & 1u && held[k]) {
                if (seq_rec) {
                    rec_now = rec_last_up = rec_key_time(k, 1);
                    rec_up(sd_seq_rec_note(&eng, &eng.t[seq_trk], held[k]));
                    rec_now = fm1_ms;
                }
                sd_engine_note(&eng, held[k], 0);
                if (held_ch[k] < 16u) midi_out(0x80u | held_ch[k], held[k], 0);
                held[k] = 0;
            }

        if (seq_rec && !keys && !midi_hn) seq_keys_up();   /* REC: every key (and MIDI's) up, the next step */
        {                                       /* the song loaded a pattern (its step's, at the master's one): SEQ's
                                                   copy follows, so its page shows and edits what plays */
            static uint32_t song_seen[2];
            uint32_t k;
            for (k = 0; k < 2u && !demo_st; k++) {
                uint32_t q = eng.t[k].song_seq, n = eng.t[k].song_n;
                if (q == song_seen[k]) continue;
                song_seen[k] = q;
                if (!n || n > UPATTERNS) continue;
                if (pat_unsaved(trk_pat(k))) seq_lost_keep(k, trk_pat(k));   /* (yours, not saved: UNDO gives
                                                   it back) */
                if (k == seq_trk) {
                    seqp = useq.p[n - 1u];
                    set.pattern = (uint8_t)(n - 1u);
                    if (seq_cur >= seqp.len) seq_cur = seq_bank = 0;
                    seq_push();                 /* (the same pattern: an edit sent just before the load is undone) */
                } else {
                    seq_other = useq.p[n - 1u];
                }
            }
        }
        if (bl_dirty) { bl_dirty = 0; dirty = 1; t_change = fm1_ms; }   /* (BLAST's: kept) */
        if (set_dirty) { set_dirty = 0; dirty = 1; t_change = fm1_ms; }
#if defined(DINGHY_HOST) || defined(DINGHY_WEB)
        midi_tick();                            /* MIDI out (on the FM-1: the timer's, APP_USB_TICK) */
#endif
        if (seq_rec && eng.seq_run && rec_at != 0xFFu && (keys || midi_hn)) {   /* REC, playing: a key still held
                                                   as the steps go on, a TIE each (the note as long as it is held):
                                                   held past the middle of the next step, not a key let go a little
                                                   late; and never round the loop over its own note (else TIEs fill
                                                   the loop, more than the keys pressed) */
            const SdSeqT *tt = &eng.t[seq_trk];
            uint32_t at = tt->seq_shown;
            if (at == rec_at && rec_tie_at != rec_at) rec_tie_at = 0xFEu;   /* (round to its note: no more) */
            if (rec_tie_at != 0xFEu && at < SD_PSTEPS && at < seqp.len && at != rec_tie_at && at != rec_at &&
                seqp.step[at].type != SD_ST_SKIP && tt->seq_pos_q8 >= tt->seq_step_q8 / 2u + rec_ahead() * 256u) {
                                                /* (past the middle as heard: rec_ahead) */
                if (seq_dub && seqp.step[at].type != SD_ST_REST) rec_tie_at = 0xFEu;   /* (DUB: a held note stops
                                                   at the next note, takes nothing) */
                else if (rec_shrunk && rec_hn && rec_hold_room() >= 2u && rec_at < SD_PSTEPS) {
                    rec_hold_write(seqp.step[rec_at].vel, 1, 0, 0);   /* (a key of the chord let go: what is left goes on
                                                   alone, a HOLD in the TIE's place) */
                } else {
                    rec_shrunk = 0;
                    seqp.step[at].prob = (uint8_t)SD_PROB(&seqp.step[at]);
                    if (rec_at < SD_PSTEPS) {   /* (the held note's own: a TIE turned into a NOTE later plays it) */
                        seqp.step[at].note = seqp.step[rec_at].note;
                        seqp.step[at].vel = seqp.step[rec_at].vel;
                    }
                    seqp.step[at].type = SD_ST_TIE;
                    rec_tie_at = at;
                    rec_ties++;
                    seq_push();
                }
            }
        }
        if (eng.orb_hold && (page != PAGE_ORB || orb_setup || eng.orb_hold > SD_ORB_LEN(&orbp) ||
                             fm1_ms - orb_hold_at >= ORB_HOLD_MS))
            eng.orb_hold = 0;                   /* (ORBIT left, its SETUP, the step past LENGTH, or no edit for 2 s:
                                                   on in time) */
        if (aud_c && (eng.seq_run || seq_rec || !seq_page() || (aud_key < 27u && (up >> aud_key & 1u)) ||
                      (aud_off && (int32_t)(fm1_ms - aud_off) >= 0))) aud_stop();   /* (the step heard: done) */
        b = fm1_input_edges(&rel);
        last_run.magic = LAST_RUN_MAGIC; last_run.ms = fm1_ms; last_run.page = page;   /* (the last run's marks) */
        last_run.pc_n = 0;                      /* (a pass: not stuck) */
#ifdef SD_FREEZE_TEST                           /* (a test build, DINGHY_DEFS=-DSD_FREEZE_TEST=6000: the main loop stands
                                                   from that ms while the log is empty; the watchdog's restart logs it.
                                                   With -DSD_FREEZE_EVERY at every start: two, then the USB rescue and
                                                   its screen's why, 2026-12-06) */
#ifndef SD_FREEZE_EVERY
#define SD_FREEZE_EVERY 0
#endif
        if (fm1_ms > SD_FREEZE_TEST && (!frz_n || SD_FREEZE_EVERY)) { volatile uint32_t z = 0; LR_AT(77u); for (;;) z++; }
#endif
        last_run.st = eng.seq_run | seq_rec << 1 | (uint32_t)gl_latch << 2 | set.mode << 4 | seq_trk << 6 |
                      seq_layer << 8 | (uint32_t)seq_dub << 12 | (uint32_t)eng.arp_on << 13 | (uint32_t)lp_arm << 14;
        if (b | rel | down | up) {              /* the freeze log's inputs: each button and key, down and up */
            uint32_t q;
            for (q = 0; q < 32u; q++) {
                if (b >> q & 1u) ev_put(EV_BTN, q, 1);
                if (rel >> q & 1u) ev_put(EV_BTN_UP, q, 0);
                if (q < 27u && (down >> q & 1u)) ev_put(EV_KEY, q, 1);
                if (q < 27u && (up >> q & 1u)) ev_put(EV_KEY_UP, q, 0);
            }
        }
        LR_AT(LR_INPUT);
        {                                       /* STOP: when, and after how long a PLAY */
            static uint32_t ran, ran_at;
            if (eng.seq_run && !ran) ran_at = fm1_ms;
            if (!eng.seq_run && ran) { last_run.stop_ms = fm1_ms; last_run.play_ms = fm1_ms - ran_at; }
            ran = eng.seq_run;
        }
#if FM1_CPU1
        last_run.c1 = fm1_cpu1_on | (uint32_t)fm1_cpu1_gave_up << 8;
#endif
        if (last_said[0] && fm1_ms < 12000u) msg(last_said);
        {                                       /* GLO, the second layer: a tap latches it or lets it go */
            if (b & (1u << BTN_GLO)) { gl_at = fm1_ms; gl_used = 0; }
            else if ((fm1_in.buttons >> BTN_GLO & 1u) && (b || down)) gl_used = 1;   /* (a knob: enc_take) */
            if ((rel >> BTN_GLO & 1u) && !gl_used && fm1_ms - gl_at < GL_TAP_MS && glo_here()) gl_latch = (uint8_t)!gl_latch;
            b &= ~(1u << BTN_GLO);              /* (not a button for the rest: it closes no list) */
        }
        if (b) dlist_at = 0;                    /* (a button: the destinations' list closes) */
        if (b && browse_at) {                   /* the list open: EDIT (or OCT+) loads, HOME (or OCT-) not now; another
                                                   button closes it */
            if (b & (1u << BTN_EDIT | 1u << BTN_OCT_UP)) {
                if (browse_kind == 3u) { /* a song while it plays: at the master's one, from its step 1 */
                    if (eng.seq_run) { eng.orb_wait = 1; pat_waiting = 0x100u | (browse_to + 1u); }
                    set.song = (uint8_t)browse_to;
                    orb_load(browse_to);
                } else if (browse_kind == 2u) { /* a pattern (over one not saved: asked) */
                    if (pat_unsaved(&seqp)) nsv_ask(1u << seq_trk, NSV_LOAD, browse_to);
                    else pat_load_go(browse_to);
                }
                else if (browse_to == INIT_P) { /* INIT: over the place it is on, saved to an empty one */
                    init_sound();
                    gen = 0xFFFFFFFFu;
                    push_pat();
                } else {
                    set.patch = (uint8_t)browse_to;
                    patch_load(set.patch, &pat);
                    pat_init = 0;
                    pat_took();
                    gen = 0xFFFFFFFFu;
                    push_pat();
                }
                dirty = 1;
                t_change = fm1_ms;
            }
            b &= ~(1u << BTN_EDIT | 1u << BTN_HOME | 1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
            browse_at = 0;
        }
        if (cmp_on && (b & (1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN))) {   /* COMPARE: OCT+ keeps the saved one, OCT-
                                                   yours */
            if (b & (1u << BTN_OCT_UP)) { pat = pat_ref; msg("THE SAVED ONE KEPT"); } else msg("YOURS AGAIN");
            cmp_on = 0;
            push_pat();
            b &= ~(1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
        }
        if (b & (1u << BTN_PLAY)) {
            if (fm1_in.buttons >> BTN_GLO & 1u) panic();   /* GLO + PLAY: PANIC (GLO held: a latched GLO never) */
            else {
                eng.seq_run = (uint8_t)!eng.seq_run;   /* (STOP: the tracks and ORBIT; the loop, ARP, HOLD and RADAR
                                                   play on, in time) */
                if (eng.seq_run && eng.lp_on && lp_arm) msg("LOOP ON THE ONE");
            }
        }
        if ((b & (1u << BTN_SEL)) && (fm1_in.buttons >> BTN_GLO & 1u)) {   /* GLO + SEL: HOLD (in free
                                                   play too; one HOLD, ARP's TOOLS' the same): the notes go on after
                                                   the keys lift, the next hand starts anew */
            set.ahold = (uint8_t)!set.ahold;      /* (the engine's: with the player's ARP settings, below) */
            msg(set.ahold ? "HOLD ON" : "HOLD OFF");
            dirty = 1;
            t_change = fm1_ms;
        } else if (b & (1u << BTN_SEL)) {       /* SEL: the voices, MONO DUO POLY; MONO holds SEQ B */
            set.mode = (uint8_t)((set.mode + 1u) % SD_MODES);
            eng.mode = set.mode;
            if (set.mode == SD_MODE_MONO && !eng.t[1].mute && trk_has_notes(1)) msg("MONO: SEQ B WAITS");
            dirty = 1;
            t_change = fm1_ms;
        }
        if (nsv_at && fm1_ms - nsv_at > 10000u) nsv_at = 0;   /* (as SAVE: 10 s) */
        if (nsv_at && b) {                      /* not saved, asked: OCT+ yes, OCT- no; another button, nothing */
            if (b & (1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN)) nsv_answer((b >> BTN_OCT_UP) & 1u);
            else nsv_at = 0;
            b &= ~(1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
        }
        if (b & (1u << BTN_SAVE)) {
            if (save_mode) save_commit();
            else if (fm1_in.buttons >> BTN_GLO & 1u) cmp_toggle();   /* GLO + SAVE: COMPARE (GLO held, not latched) */
            else save_begin();
        }
        else if (save_mode && (b & (1u << BTN_OCT_UP))) { save_commit(); b &= ~(1u << BTN_OCT_UP); }   /* OCT+: yes */
        if (save_mode && ((b & (1u << BTN_HOME | 1u << BTN_OCT_DOWN)) || fm1_ms - save_at > 10000u)) {   /* HOME, OCT-:
                                                   not now */
            save_mode = 0;
            b &= ~(1u << BTN_HOME | 1u << BTN_OCT_DOWN);
        }
        if (seq_clr_at && seq_page() && (b & (1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN))) {   /* CLR asked: OCT+ yes,
                                                   OCT- no */
            if (b & (1u << BTN_OCT_UP)) seq_clear(); else seq_clr_at = 0;
            b &= ~(1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
        }
        if (lp_clr_at && (page != PAGE_LOOP || fm1_ms - lp_clr_at >= 3000u)) lp_clr_at = 0;
        if (lp_clr_at && (b & (1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN))) {   /* LOOPER's clear asked: OCT+ yes, OCT- no */
            if (b & (1u << BTN_OCT_UP)) lp_clear(); else lp_clr_at = 0;
            b &= ~(1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
        }
        if (keep_ask_at && (page != PAGE_ARP || fm1_ms - keep_ask_at > 10000u)) keep_end();   /* (as SAVE: 10 s) */
        if (keep_ask_at && (b & (1u << BTN_OCT_UP | 1u << BTN_REC | 1u << BTN_OCT_DOWN))) {   /* KEEP asked: OCT+ or
                                                   REC yes (as SAVE again), OCT- no */
            if (b & (1u << BTN_OCT_UP | 1u << BTN_REC)) arp_keep(keep_to);
            keep_end();
            b &= ~(1u << BTN_OCT_UP | 1u << BTN_REC | 1u << BTN_OCT_DOWN);
        }
        if (clr_all_at && (page != PAGE_SETUP || fm1_ms - clr_all_at >= 3000u)) clr_all_at = 0;
        if (clr_all_at && (b & (1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN))) {   /* asked: OCT+ yes, OCT- no */
            if ((b & (1u << BTN_OCT_UP)) && setup_ask >= 2u) { clr_all_at = 0; demo_go(setup_ask - 2u); }
            else if (b & (1u << BTN_OCT_UP)) clear_all();
            else clr_all_at = 0;
            b &= ~(1u << BTN_OCT_UP | 1u << BTN_OCT_DOWN);
        }
        if (b & (1u << BTN_REC)) {
            if (seq_rec) { rec_toggle(); msg("REC OFF"); }   /* SEQ recording: REC ends it on any page (never
                                                   stuck on elsewhere) */
            else if (page == PAGE_ARP) arp_keep_ask();   /* on ARP: KEEP what it played (over notes: asked) */
            else rec_toggle();
        }
        if (seq_rec && seq_page() && (b & (1u << BTN_ENV))) { seq_write(0, SD_ST_TIE); b &= ~(1u << BTN_ENV); }   /* (on
                                                   SEQ only: elsewhere ENV and LFO go to their pages) */
        if (seq_rec && seq_page() && (b & (1u << BTN_LFO))) { seq_write(0, SD_ST_REST); b &= ~(1u << BTN_LFO); }
        /* the pages, each its button's, the button again the next of them (the top line shows them): HOME the voice and
           the macros, FX the effects, ENV the envelopes and the filter, LFO the LFOs, RADAR and the matrix, ARP, SEQ
           the tracks and ORBIT */
        {
            if (b & (1u << BTN_SEQ)) {
                if (!seq_page() && page != PAGE_ORB) {   /* from another page: the one SEQ showed last */
                    if (seq_last == 2u) { page = PAGE_ORB; seq_track(0); }
                    else { page = PAGE_SEQ; seq_track(seq_last); }
                }
                else if (page == PAGE_SEQ && !seq_trk) seq_track(1);
                else if (page == PAGE_SEQ) { page = PAGE_ORB; seq_track(0); }
                else { page = PAGE_SEQ; seq_track(0); }   /* ORBIT -> SEQ A: round its own pages, as every page
                                                   button */
            }
            if (b & (1u << BTN_HOME)) page = page == 5u ? PAGE_SETUP : 5u;   /* MACROS <-> SETUP (from elsewhere:
                                                   MACROS; NAV went to ENV, 2026-11-21) */
            if (b & (1u << BTN_FX))             /* the chain in its order: REACTOR, DISTROY, TIME, SPACE (the delay into the
                                                   reverb; from elsewhere: the one it showed last) */
                page = page == 1u ? 2u : page == 2u ? PAGE_TIME : page == PAGE_TIME ? 3u : page == 3u ? 1u : fx_last;
            if (b & (1u << BTN_ENV))            /* the voice in its order: NAV, FILTER, ENV, SUB (the filter
                                                   before the amp) */
                page = page == 0u ? PAGE_FILT : page == PAGE_FILT ? PAGE_ENV : page == PAGE_ENV ? PAGE_SUB : page == PAGE_SUB ? 0u :
                       env_last;
            if (b & (1u << BTN_LFO)) {          /* LFO 1, LFO 2, RADAR, MOD (the slot picked last); from elsewhere
                                                   the one it showed last (dmod kept) */
                if (page == 4u) dmod = dmod == SD_MODS ? SD_MODS + 1u : dmod == SD_MODS + 1u ? DMOD_TUR :
                                       dmod == DMOD_TUR ? dslot : SD_MODS;
                page = 4u;
            }
            if (b & (1u << BTN_ARP))            /* ARP, LOOPER, BLAST, NOISE: what plays beside the keys (from elsewhere: the
                                                   one it showed last) */
                page = page == PAGE_ARP ? PAGE_LOOP : page == PAGE_LOOP ? PAGE_BLAST : page == PAGE_BLAST ? PAGE_NOISE :
                       page == PAGE_NOISE ? PAGE_ARP : arp_last;
            if (b & (1u << BTN_HOME | 1u << BTN_FX | 1u << BTN_ENV | 1u << BTN_LFO | 1u << BTN_ARP | 1u << BTN_SEQ))
                gl_latch = 0;                   /* a page button: a latched GLO let go (the new page
                                                   starts on its first layer; held, it is still held) */
            if (page == 1u || page == 2u || page == 3u || page == PAGE_TIME) fx_last = page;
            if (page == PAGE_ARP || page == PAGE_LOOP || page == PAGE_BLAST || page == PAGE_NOISE) arp_last = page;
            if (page == 0u || page == PAGE_ENV || page == PAGE_FILT || page == PAGE_SUB) env_last = page;
            if (page == PAGE_SEQ) seq_last = seq_trk; else if (page == PAGE_ORB) seq_last = 2u;
        }
        if (b & (1u << BTN_EDIT)) {             /* EDIT: what this page shows, on / off */
            if (page == PAGE_LOOP) {            /* EDIT on LOOPER: on, or off with its loop kept (L-LEVEL as it
                                                   is: at 0 it records, silent, then faded in) */
                lp_switch();
            } else if (edit_toggle()) push_pat();
        }
        if (seq_page() && !seq_rec && shift() && b & (1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP)) {   /* GLO + OCT on SEQ:
                                                   the track's transpose an octave, at its next one, as GLO + a key
                                                   (OCT alone is the octave there too, REC or not; the steps past 16:
                                                   ALGORITHM, the bank along) */
            int32_t x = eng.t[seq_trk].xpose_next;
            if (b & (1u << BTN_OCT_DOWN)) x = x - 12 < -24 ? x : x - 12;
            if (b & (1u << BTN_OCT_UP)) x = x + 12 > 24 ? x : x + 12;
            if (x == eng.t[seq_trk].xpose_next) msg(x < 0 ? "XPOSE: ITS LOWEST OCTAVE" : "XPOSE: ITS HIGHEST OCTAVE");
            eng.t[seq_trk].xpose_next = (int8_t)x;
            b &= ~(1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP);
        }
        if (page == PAGE_LOOP && shift() && b & (1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP)) {   /* GLO + OCT on LOOPER:
                                                   SPEED to the next octave, over GLIDE, on the loop's grid */
            lp_octave((b & (1u << BTN_OCT_UP)) != 0u);
            b &= ~(1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP);
        }
        if (b & (1u << BTN_OCT_DOWN) && oct > -OCT_MAX) { set.oct = (uint8_t)(oct - 1); dirty = 1; t_change = fm1_ms; }
        if (b & (1u << BTN_OCT_UP) && oct < OCT_MAX) { set.oct = (uint8_t)(oct + 1); dirty = 1; t_change = fm1_ms; }
        {
            uint32_t changed = 0, l = lay();
            if ((e = enc_take(ENC_SELECT)) != 0) changed = select_turn(e);   /* SELECT: which one, in a row */
            if ((e = enc_take(ENC_PRESETS)) != 0) {   /* the list (the sound as it is): EDIT loads */
                uint32_t kind = page == PAGE_ORB ? 3u : seq_page() ? 2u : 1u;   /* (SEQ: the patterns, P01..P32;
                                                   ORBIT: the songs, S01..S16; elsewhere, BLAST too, the patches) */
                if (!browse_at || browse_kind != kind) {
                    browse_kind = kind;
                    browse_to = kind == 3u ? set.song : kind == 2u ? set.pattern : pat_init ? INIT_P : set.patch;
                }
                while (e) {                     /* a detent a place (the patches past the empty user places) */
                    browse_to = browse_step(browse_to, e > 0 ? 1 : -1);
                    e += e > 0 ? -1 : 1;
                }
                browse_at = fm1_ms ? fm1_ms : 1u;
            }
            if (save_mode && (e = enc_take(ENC_ALGORITHM)) != 0) {   /* SAVE: where to */
                save_to = step_mod(save_to, e, save_places(save_mode));
                save_at = fm1_ms;
            }
            if (keep_ask_at && (e = enc_take(ENC_ALGORITHM)) != 0) {   /* KEEP asked: which track (SELECT too) */
                keep_to = (uint8_t)step_mod(keep_to, e, 2u);
                keep_ask_at = fm1_ms ? fm1_ms : 1u;
            }
            if (seq_page()) seq_knobs();        /* (it takes every encoder but PRESETS: the rest below sees 0) */
            if (page == PAGE_ORB) orb_knobs();  /* (so does ORBIT's) */
            if (page == PAGE_BLAST) bl_knobs();  /* (and BLAST's, NOISE's) */
            if (page == PAGE_NOISE) ns_knobs();
            if ((e = enc_take(ENC_ALGORITHM)) != 0) {   /* ALGORITHM: the knobs' layer, round (the row on the hint
                                                   line; SEQ's own, above: GLO there its SCALE) */
                const char *const *ln;
                uint32_t n = lay_names(&ln), was = pg_lay[page];
                if (n > 1u) lay_to(step_mod(was, e, n));
            }
            if (page == PAGE_ENV && l == LE_MORE) {   /* ENV's MORE: TRIG 1, TRIG 2 */
                if ((e = enc_take(ENC_KNOB1)) != 0) trig_turn(0, e), changed = 1;
                if ((e = enc_take(ENC_KNOB2)) != 0) trig_turn(1, e), changed = 1;
            } else if (page == PAGE_ENV || (page == PAGE_FILT && l == LF_ENV)) {   /* an envelope: A D S R, 0..127 */
                static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
                uint8_t *ev = page == PAGE_FILT ? &pat.e3_a : l == LE_ENV2 ? &pat.e2_a : &pat.e1_a;
                for (k = 0; k < 4u; k++)
                    if ((e = enc_take(KN[k])) != 0) {
                        int32_t v = (int32_t)ev[k] + enc_far(e, 64u) * 2;
                        ev[k] = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
                        changed = 1;
                    }
            } else if (page == PAGE_FILT && l == LF_MORE) {   /* FILTER's MORE: the TYPE (LP12 or LP24; a patch
                                                   without one loads off, LP12 ready: sw_fix), VEL (5 % a detent) */
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    pat.f_type = e > 0 ? SD_FT_LP24 : SD_FT_LP12;
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) {
                    int32_t v = (int32_t)pat.f_vel + e * 5;
                    pat.f_vel = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) trig_turn(2, e), changed = 1;   /* TRIG 3: ENV 3's */
            } else if (page == PAGE_FILT) {     /* FILTER: CUTOFF RES ENV KEY */
                if ((e = enc_take(ENC_KNOB1)) != 0) {   /* a quarter semitone a detent */
                    int32_t v = (int32_t)pat.f_cut + enc_far(e, 456u) * 147;   /* (65535 / 114 / 4) */
                    pat.f_cut = (uint16_t)(v < 0 ? 0 : v > 65535 ? 65535 : v);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) pat.f_res = knob_q(pat.f_res, e), changed = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0) {   /* -99 .. +99 % */
                    int32_t v = amt99(pat.f_env) + enc_far(e, 198u);
                    if (!pat.f_env && !pat.e3_a && !pat.e3_d && !pat.e3_s && !pat.e3_r)   /* (ENV3 never set: as
                                                   ENV1, so the depth sounds at once; a MOD slot's ENV3 too) */
                        pat.e3_a = pat.e1_a, pat.e3_d = pat.e1_d, pat.e3_s = pat.e1_s, pat.e3_r = pat.e1_r;
                    v = v < -99 ? -99 : v > 99 ? 99 : v;
                    pat.f_env = (int16_t)(v * 32767 / 99);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) {
                    int32_t v = (int32_t)pat.f_key + e * 5;
                    pat.f_key = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
                    changed = 1;
                }
            } else if (page == PAGE_SUB) {      /* SUB: SHAPE (2 % a detent), OCTAVE (one a detent), LEVEL */
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    int32_t v = (int32_t)pat.sub_shape + enc_far(e, 50u) * 2;
                    pat.sub_shape = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) {   /* (the octave, -3 .. +3) */
                    int32_t v = (int32_t)pat.sub_oct + e;
                    pat.sub_oct = (int8_t)(v < -2 ? -2 : v > 4 ? 4 : v);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) {   /* FOLLOWS: A, B, ROOT (ALGORITHM's till 2026-11-22) */
                    {                           /* (in SUB_ORDER) */
                        uint32_t r = 0;
                        while (r + 1u < SD_SUBS && SUB_ORDER[r] != pat.sub_src % SD_SUBS) r++;
                        pat.sub_src = SUB_ORDER[step_mod(r, e, SD_SUBS)];
                    }
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) pat.sub_lvl = knob_q(pat.sub_lvl, e), changed = 1;
            } else if (page == PAGE_ARP && l == 1u) {   /* ARP's TOOLS: HOLD, a turn right on, left off */
                if ((e = enc_take(ENC_KNOB1)) != 0 && set.ahold != (uint8_t)(e > 0)) {
                    set.ahold = (uint8_t)(e > 0);
                    dirty = 1;
                    t_change = fm1_ms;
                }
                (void)enc_take(ENC_KNOB2); (void)enc_take(ENC_KNOB3); (void)enc_take(ENC_KNOB4);
            } else if (page == PAGE_ARP) {      /* ARP: MODE RATE OCT GATE (the player's, not the patch's) */
                uint32_t d0 = dirty;
                if ((e = enc_take(ENC_KNOB1)) != 0) set.amode = (uint8_t)step_mod(set.amode % SD_AMODES, e, SD_AMODES), dirty = 1;
                if ((e = enc_take(ENC_KNOB2)) != 0) { set.adiv = (uint8_t)sdiv_step(set.adiv % SD_SDIVS, e); dirty = 1; }
                if ((e = enc_take(ENC_KNOB3)) != 0) {
                    int32_t v = (int32_t)set.aoct + e;
                    set.aoct = (uint8_t)(v < 1 ? 1 : v > 4 ? 4 : v);
                    dirty = 1;
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) {
                    int32_t v = (int32_t)set.agate + e * 5;
                    set.agate = (uint8_t)(v < 5 ? 5 : v > 100 ? 100 : v);
                    dirty = 1;
                }
                if (dirty && !d0) t_change = fm1_ms;
            } else if (page == PAGE_SETUP && l == LU_TOOLS) {   /* SETUP's TOOLS: DEMO 1, DEMO 2, CLEAR ALL (each
                                                   asked: OCT+ yes, OCT- no), LOG (the freeze log, as SELECT) */
                if ((e = enc_take(ENC_KNOB1)) != 0) setup_ask = 2u, clr_all_at = fm1_ms ? fm1_ms : 1u, setup_log = 0;
                if ((e = enc_take(ENC_KNOB2)) != 0) setup_ask = 3u, clr_all_at = fm1_ms ? fm1_ms : 1u, setup_log = 0;
                if ((e = enc_take(ENC_KNOB3)) != 0) setup_ask = 1u, clr_all_at = fm1_ms ? fm1_ms : 1u, setup_log = 0;
                if ((e = enc_take(ENC_KNOB4)) != 0) changed = select_turn(e);
            } else if (page == PAGE_SETUP && l == LU_MIDI) {   /* SETUP's MIDI (2026-11-28): K1 CLK IN, a turn right
                                                   OFF; K2 CLK OUT, a turn right OFF; K3 CH IN, K4 CH OUT, a step a
                                                   detent, no wrap */
                uint32_t d0 = dirty;
                uint8_t v;
                int32_t c;
                if ((e = enc_take(ENC_KNOB1)) != 0 && set.sync_int != (v = (uint8_t)(e > 0))) {
                    set.sync_int = v;           /* (OFF: a clock ignored; AUTO: it leads when it comes) */
                    clk_cue = 0;
                    dirty = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0 && set.midi_co != (v = (uint8_t)(e > 0))) { set.midi_co = v; dirty = 1; }
                if ((e = enc_take(ENC_KNOB3)) != 0) {
                    c = (int32_t)set.midi_ci + e;
                    c = c < 0 ? 0 : c > 17 ? 17 : c;
                    if (c != (int32_t)set.midi_ci) { set.midi_ci = (uint8_t)c; dirty = 1; }
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) {
                    c = (int32_t)set.midi_cho + e;
                    c = c < 0 ? 0 : c > 16 ? 16 : c;
                    if (c != (int32_t)set.midi_cho) { set.midi_cho = (uint8_t)c; dirty = 1; }
                }
                if (dirty && !d0) t_change = fm1_ms;
            } else if (page == PAGE_SETUP && l == LU_MORE) {   /* SETUP's MORE: K1 RESYNC; K2 CORES, a turn left 1,
                                                   right 2: at the next start; K3 CLICK */
                uint32_t d0 = dirty;
                if ((e = enc_take(ENC_KNOB1)) != 0) {   /* RESYNC: OFF MASTER 1 2 4 8 BAR, a step a detent, no wrap */
                    int32_t c = (int32_t)set.resync + e;
                    c = c < 1 ? 1 : c > (int32_t)SD_RSS ? (int32_t)SD_RSS : c;
                    if (c != (int32_t)set.resync) { set.resync = (uint8_t)c; dirty = 1; }
                }
#if FM1_CPU1
                uint8_t v;
                if ((e = enc_take(ENC_KNOB2)) != 0 && set.one_core != (v = (uint8_t)(e < 0))) {
                    set.one_core = v;
                    msg(v ? "CORES 1: AT THE NEXT START" : "CORES 2: AT THE NEXT START");
                    dirty = 1;
                }
#else
                (void)enc_take(ENC_KNOB2);
#endif
                if ((e = enc_take(ENC_KNOB3)) != 0) {   /* CLICK: OFF, REC, PLAY (a turn a step, no wrap) */
                    int32_t c = (int32_t)set.click + (e > 0 ? 1 : -1);
                    c = c < 0 ? 0 : c > 2 ? 2 : c;
                    if (c != (int32_t)set.click) { set.click = (uint8_t)c; dirty = 1; }
                }
                (void)enc_take(ENC_KNOB4);
                if (dirty && !d0) t_change = fm1_ms;   /* (only as it changes: else, while it stays, never written) */
            } else if (page == PAGE_SETUP) {    /* SETUP: TEMPO, XPOSE MASTER (a turn right the second), COLOUR (kept
                                                   in flash) */
                uint32_t d0 = dirty;
                uint8_t v;
                if ((e = enc_take(ENC_KNOB1)) != 0 && eng.clk_on) msg("TEMPO: THE MIDI CLOCK'S");
                else if (e) {                   /* the tempo, 40..240 BPM */
                    int32_t t = (int32_t)set.bpm + enc_far(e, 200u);
                    set.bpm = (uint8_t)(t < 40 ? 40 : t > 240 ? 240 : t);
                    eng.bpm = set.bpm;
                    dirty = 1;
                    if (eng.sp.pon) msg(lp_tape ? "LOOP PITCH FOLLOWS TEMPO" : "LOOP KEEPS ITS PITCH: BEATS");   /* (a
                                                   loop playing follows a new TEMPO as LOOPER's TOOLS say: SETUP says
                                                   so) */
                }
                if ((e = enc_take(ENC_KNOB2)) != 0 && set.xchrom != (v = (uint8_t)(e > 0))) set.xchrom = v, dirty = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0 && set.master != (v = (uint8_t)(e > 0))) set.master = v, dirty = 1;
                if ((e = enc_take(ENC_KNOB4)) != 0) {   /* COLOUR: the screen's accent, from a list as it turns */
                    set.accent = (uint8_t)step_mod(set.accent % SD_ACCENTS, e, SD_ACCENTS);
                    accent_set(set.accent);
                    dlist_open(DL_COL);
                    dirty = 1;
                }
                if (dirty && !d0) t_change = fm1_ms;
            } else if (page == 5u) {            /* MACROS: MUTATE MOVE BREAK CUTOFF; MORE: BODY AIR DROWN DARK */
                static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
                for (k = 0; k < 4u; k++) {
                    if ((e = enc_take(KN[k])) == 0) continue;
                    if (l == 1u) {
                        uint8_t *m = k == 1u ? &pat.mac_air : &pat.mac_drown;
                        if (k == 3u) { home_filt = knob_q(home_filt, e); eng.filt = home_filt; }
                        else if (!k) pat.mac[3] = knob_q(pat.mac[3], e), changed = 1;
                        else *m = sd_mac8(knob_q((uint16_t)(*m * 257u), e)), changed = 1;
                    } else if (k == 3u) {       /* CUTOFF as FILTER's K1: a quarter semitone a detent */
                        int32_t v = (int32_t)pat.f_cut + enc_far(e, 456u) * 147;
                        pat.f_cut = (uint16_t)(v < 0 ? 0 : v > 65535 ? 65535 : v);
                        changed = 1;
                    } else pat.mac[k] = knob_q(pat.mac[k], e), changed = 1;
                }
            } else if (page == 4u && dmod == DMOD_TUR) {   /* RADAR: SEARCH LENGTH OFFSET DIV (where it goes: MOD) */
                if ((e = enc_take(ENC_KNOB1)) != 0) {   /* SEARCH: 2 % a detent (half the travel, 2026-11-21) */
                    pat.tur_set = (uint8_t)((pat.tur_set & 0x80u) | step_lim(SD_TUR_CHANGE(&pat), 2 * enc_far(e, 51u), 101u));
                    dlist_at = 0;
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) {
                    pat.tur_ld = (uint8_t)((pat.tur_ld & 0xE0u) | (2u + step_lim(SD_TUR_LEN(&pat) - 2u, e, 15u)));
                    dlist_at = 0;
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) {   /* OFFSET: a percent a detent */
                    int32_t v = (int32_t)pat.tur_off + enc_far(e, 200u);
                    dlist_at = 0;
                    pat.tur_off = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) {   /* DIV: its clock (GLO + K2's till 2026-11-21) */
                    pat.tur_ld = (uint8_t)((pat.tur_ld & 31u) | (step_lim(SD_TUR_DIV(&pat), e, SD_TUR_DIVS) + 1u) << 5);
                    dlist_at = 0;
                    changed = 1;
                }
            } else if (page == 4u && dmod < SD_MODS) {   /* MOD, a slot: SOURCE DEST AMOUNT */
                SdModSlot *m = &pat.mod[dmod];
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    uint32_t s = src_step(m->src, e);
                    if (s == SD_MS_LFO1 || s == SD_MS_LFO2) lfo_first(s - SD_MS_LFO1);   /* (an LFO never set: from
                                                   its first slot, a sine a bar, not 0.02 Hz) */
                    m->src = (uint8_t)s, dlist_open(DL_SRC), changed = 1;
                    if (!dst_ok(m->src, m->dst)) m->dst = 0;   /* (RADAR's and RADAR 1's own: theirs only) */
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) {   /* (from RADAR or RADAR 1: their own at the list's end) */
                    m->dst = (uint8_t)dst_step(m->dst, e, m->src);
                    dlist_open(m->src == SD_MS_TUR ? DL_TUR : m->src == SD_MS_TUR1 ? DL_TUR1 : DL_MOD);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) {   /* a percent a detent */
                    int32_t v = amt99(m->amt) + enc_far(e, 198u);
                    dlist_at = 0;
                    v = v < -99 ? -99 : v > 99 ? 99 : v;
                    m->amt = (int16_t)(v * 32767 / 99);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB4)) != 0 && TG_IS(m->dst)) {   /* RADAR 1's own: ON, 1 (right) or 0 (left):
                                                   AMOUNT's sign */
                    int32_t a = m->amt < 0 ? -m->amt : m->amt;
                    dlist_at = 0;
                    m->amt = (int16_t)(e > 0 ? a : -a);
                    changed = 1;
                } else if (e && m->dst < SD_MDSTS) {   /* OFFSET: a percent a detent, -100 .. 100 (RADAR's own: none) */
                    int32_t v = (int32_t)pat.mod_off[dmod] + enc_far(e, 200u);
                    dlist_at = 0;
                    pat.mod_off[dmod] = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
                    changed = 1;
                }
            } else if (page == 4u) {            /* an LFO: SHAPE RATE, CLOCK CYCLE (its MODE; DEST and AMOUNT are MOD's
                                                   since 2026-11-25) */
                uint32_t lk = dmod - SD_MODS;
                uint32_t m = lmode_of(pat.lfo_mode[lk]), c = lcyc_of(m), sy = m & 1u || m >= 6u, m0 = m;
                if ((e = enc_take(ENC_KNOB1)) != 0) pat.lfo_shape[lk] = (uint8_t)step_mod(pat.lfo_shape[lk] % SD_LSHAPES, e, SD_LSHAPES), changed = 1;
                if ((e = enc_take(ENC_KNOB2)) != 0) {
                    if (pat.lfo_mode[lk] & SD_LM_SYNC) {   /* a division a detent */
                        int32_t d = (int32_t)((pat.lfo_rate[lk] * SD_LFO_DIVS) >> 16) + e;
                        d = d < 0 ? 0 : d > SD_LFO_DIVS - 1 ? SD_LFO_DIVS - 1 : d;
                        pat.lfo_rate[lk] = (uint16_t)((uint32_t)d * 65536u / SD_LFO_DIVS + 100u);
                    } else {                    /* 0..99 as the other knobs: 0.02 .. 40 Hz, ~8 % a detent */
                        pat.lfo_rate[lk] = knob_q(pat.lfo_rate[lk], e);
                    }
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) {   /* CLOCK: a turn right SYNC, left FREE (struck by KICK, SNARE,
                                                   RADAR, the bar: synced) */
                    if (c >= 3u) msg("STRUCK BY A BEAT: SYNCED");
                    else m = lmode_at(c, e > 0);
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) {   /* CYCLE: LOOPS NOTE ONCE BLAST RADAR 1 BAR BEAT (SNARE's
                                                   place not in the turn) */
                    uint32_t v = c < 4u ? c : c - 1u;
                    v = step_lim(v, e, 7u);
                    m = lmode_at(v < 4u ? v : v + 1u, sy);
                }
                if (m != m0) pat.lfo_mode[lk] = LMODE_BITS[m % LMODES], changed = 1;
            } else if (page == 3u) {            /* SPACE: the plate; FREEZE: FREEZE PITCH; MORE: SHIMMER */
                if (l == 2u) {
                    if ((e = enc_take(ENC_KNOB1)) != 0) {
                        int32_t sh = (int32_t)SD_SP_SHIM(&pat) + enc_far(e, 64u);
                        sh = sh < 0 ? 0 : sh > 63 ? 63 : sh;
                        pat.s_mode = (uint8_t)((pat.s_mode & 3u) | (uint32_t)sh << 2);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.s_rlow = (int8_t)lowcut_turn(pat.s_rlow, e, -125, 125), changed = 1;   /* LOW
                                                   CUT: the reverb's, 20 Hz .. 2 kHz (0: 200 Hz) */
                    (void)enc_take(ENC_KNOB3); (void)enc_take(ENC_KNOB4);
                } else if (l == 1u) {
                    if ((e = enc_take(ENC_KNOB1)) != 0 && sp_frz != (uint8_t)(e > 0)) {   /* FREEZE (the player's, not
                                                   saved): a turn right on, left off */
                        sp_frz = (uint8_t)(e > 0);
                        msg(sp_frz ? "FREEZE: THE TAIL HELD" : "FREEZE OFF");
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) {   /* PITCH: the frozen tail, -12 .. 12 semitones */
                        int32_t ps = sp_pitch + e;
                        sp_pitch = (int8_t)(ps < -12 ? -12 : ps > 12 ? 12 : ps);
                    }
                    (void)enc_take(ENC_KNOB3); (void)enc_take(ENC_KNOB4);
                } else {
                    if ((e = enc_take(ENC_KNOB1)) != 0) pat.s_size = knob_q(pat.s_size, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.s_decay = knob_q(pat.s_decay, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) pat.s_rtone = knob_q(pat.s_rtone, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) pat.s_rlevel = knob_q(pat.s_rlevel, e), changed = 1;
                }
            } else if (page == PAGE_LOOP && l == LL_TOOLS) {   /* LOOPER's TOOLS: GLIDE (how long a new SPEED
                                                   takes), REV (it plays it backwards), CLEAR (asked, OCT+ yes), TEMPO
                                                   (BEATS or TAPE); a turn right on, left off. The octave: GLO + OCT */
                if ((e = enc_take(ENC_KNOB1)) != 0) lp_glide_turn(e);
                if ((e = enc_take(ENC_KNOB2)) != 0 && lp_rev != (uint8_t)(e > 0)) {
                    lp_rev = (uint8_t)(e > 0);
                    msg(lp_rev ? "REVERSE: THE LOOP BACKWARDS" : "REVERSE OFF");
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) {
                    if (lp_arm || lp_hold) lp_clr_at = fm1_ms ? fm1_ms : 1u; else msg("NO LOOP TO CLEAR");
                }
                if ((e = enc_take(ENC_KNOB4)) != 0 && lp_tape != (uint8_t)(e > 0)) {   /* TEMPO: right TAPE, left BEATS */
                    lp_tape = (uint8_t)(e > 0);
                    msg(lp_tape ? "TAPE: PITCH FOLLOWS TEMPO" : "BEATS: PITCH KEPT");
                }
            } else if (page == PAGE_LOOP && l == LL_SLICE) {   /* LOOPER's SLICE: START (a 16th a detent on GRID, else
                                                   1/32 of one), GRID (a turn right on, left off) */
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    int32_t v = (int32_t)lp_start + enc_far(e, lp_grid ? 64u : 2048u) * (lp_grid ? 192 : 6);
                    if (lp_grid) v = (v + 96) / 192 * 192;
                    lp_start = (uint16_t)(v < 0 ? 0 : v > 64 * 192 ? 64 * 192 : v);
                }
                if ((e = enc_take(ENC_KNOB2)) != 0 && lp_grid != (uint8_t)(e > 0)) {
                    lp_grid = (uint8_t)(e > 0);
                    if (lp_grid) lp_start = (uint16_t)((lp_start + 96u) / 192u * 192u);
                    msg(lp_grid ? "GRID: START IN 16THS" : "GRID OFF: START ANYWHERE");
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) { chop_turn(e); changed = 1; }   /* CHOP */
                (void)enc_take(ENC_KNOB4);
            } else if (page == PAGE_LOOP && l == LL_SEND) {   /* LOOPER's SEND: FILTER (left a lowpass, right a
                                                   highpass, none in the middle: it stops there), R-SEND, D-SEND,
                                                   PAN */
                if ((e = enc_take(ENC_KNOB1)) != 0) {   /* (fine: 128 detents a side, faster turned further;
                                                   the engine glides between them) */
                    int32_t d = enc_far(e, 256u) * 256, was = (int32_t)lp_filt - 32768, v;
                    if (!was) v = d > 0 ? 768 + d : -768 + d;   /* (out of OFF: from where it is heard) */
                    else {
                        v = was + d;
                        if ((v > -1024 && v < 1024) || (was < 0) != (v < 0)) v = 0;   /* (back to OFF: it stops there) */
                    }
                    v += 32768;
                    lp_filt = (uint16_t)(v < 0 ? 0 : v > 65535 ? 65535 : v);
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) lp_rsend = (uint16_t)knob_q(lp_rsend, e);
                if ((e = enc_take(ENC_KNOB3)) != 0) lp_dsend = (uint16_t)knob_q(lp_dsend, e);
                if ((e = enc_take(ENC_KNOB4)) != 0) {   /* PAN: a percent a detent (faster turned further), MID
                                                   a stop on the way across */
                    int32_t v = lp_pan + enc_far(e, 99u) * 331;
                    if (lp_pan && (v < 0) != (lp_pan < 0)) v = 0;
                    lp_pan = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
                }
            } else if (page == PAGE_TIME && l == 1u) {   /* TIME's MODE: SYNC (a turn right) or FREE, PING-PONG on
                                                   (right) or off */
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    pat.s_mode = (uint8_t)(e > 0 ? pat.s_mode | SD_SP_SYNC : pat.s_mode & ~SD_SP_SYNC);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) {
                    pat.s_mode = (uint8_t)(e > 0 ? pat.s_mode | 2u : pat.s_mode & ~2u);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB3)) != 0) pat.s_dlow = (uint8_t)lowcut_turn(pat.s_dlow, e, 0, 255), changed = 1;   /* LOW
                                                   CUT: OFF, then 20 Hz .. 2 kHz in the echoes' loop */
                (void)enc_take(ENC_KNOB4);
            } else if (page == PAGE_TIME || page == PAGE_LOOP) {   /* TIME: the delay; LOOPER: the looper */
                if (page == PAGE_LOOP) {
                    if ((e = enc_take(ENC_KNOB1)) != 0 && lp_on != (uint8_t)(e > 0)) {   /* LOOP: its last LENGTH
                                                   round and round; a turn right on, left off */
                        lp_on = (uint8_t)(e > 0);
                        msg(lp_on ? (lp_arm ? "LOOP: THE LAST LENGTH HELD" : "LOOP: LOOPER OFF, EDIT ARMS") : "LOOP OFF");
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) {   /* LENGTH: a division a detent, synced whatever
                                                   TIME's MODE (else a FREE patch made 2 BAR 868 ms) */
                        uint32_t d = div_turn(sd_lp_div(lp_len), e, SD_LP_NDIV, lp_lim());
                        lp_len = (uint16_t)(d * 65536u / SD_LP_NDIV + 100u);
                    }
                    if ((e = enc_take(ENC_KNOB3)) != 0) {   /* SPEED: a semitone a detent (not
                                                   cents), -12 .. +12 */
                        int32_t s = (lp_speed + (lp_speed < 0 ? -128 : 128)) / 256 + e;
                        s = s < -12 ? -12 : s > 12 ? 12 : s;
                        lp_speed = (int16_t)(s * 256);
                    }
                    if ((e = enc_take(ENC_KNOB4)) != 0) lp_lvl = (uint16_t)knob_q(lp_lvl, e);   /* L-LEVEL: its level
                                                   only (EDIT arms it) */
                } else {
                    if ((e = enc_take(ENC_KNOB1)) != 0) {   /* TIME: a division a detent synced, ~4 ms free */
                        if (pat.s_mode & SD_SP_SYNC) {
                            uint32_t d = div_turn(sd_sp_div(pat.s_time), e, SD_SP_NDIV, dl_lim());
                            pat.s_time = (uint16_t)(d * 65536u / SD_SP_NDIV + 100u);
                        } else {
                            int32_t t = (int32_t)pat.s_time + enc_far(e, 256u) * 256;
                            pat.s_time = (uint16_t)(t < 0 ? 0 : t > 65535 ? 65535 : t);
                        }
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.s_fb = knob_q(pat.s_fb, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) pat.s_dtone = knob_q(pat.s_dtone, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) pat.s_dlevel = knob_q(pat.s_dlevel, e), changed = 1;
                }
            } else if (page == 2u) {            /* DISTROY, the band SELECT picks */
                uint32_t k2 = dband & 3u;
                if (l == LD_MIX) {              /* MIX: the band's upper SPLIT, between its neighbours; the whole's
                                                   XOVER, MIX and AFTER */
                    if ((e = enc_take(ENC_KNOB1)) != 0) {
                        uint32_t si = k2 < 3u ? k2 : 2u;
                        int32_t lo = si ? pat.d_split[si - 1u] + 256 : SD_R_LO * 256 + 256;
                        int32_t hi = si < 2u ? pat.d_split[si + 1u] - 256 : SD_R_HI * 256 - 256;
                        int32_t v = (int32_t)pat.d_split[si] + enc_far(e, (SD_R_HI - SD_R_LO) * 4u) * 64;   /* a quarter semitone a detent */
                        pat.d_split[si] = (uint16_t)(v < lo ? lo : v > hi ? hi : v);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0)
                        pat.d_xover = (uint8_t)((pat.d_xover & SD_DX_LAST) | (e > 0 ? SD_DX_LR4 : SD_DX_CMP)), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) pat.d_mix = knob_q(pat.d_mix, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) {   /* AFTER: REACTOR (before TIME, as always) or SPACE (last:
                                                   the echoes and the reverb destroyed too) */
                        pat.d_xover = (uint8_t)((pat.d_xover & SD_DX_LR4) | (e > 0 ? SD_DX_LAST : 0u));
                        changed = 1;
                    }
                } else if (l == LD_LOOP) {      /* LOOP (D3): FDBK TIME SPREAD TAME */
                    if ((e = enc_take(ENC_KNOB1)) != 0) pat.d_fb = knob_q(pat.d_fb, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.d_ftime = knob_q(pat.d_ftime, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) pat.d_spread = knob_q(pat.d_spread, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) pat.d_tame = knob_q(pat.d_tame, e), changed = 1;
                } else if (l == LD_SHAPE) {     /* SHAPE: BIAS PAN DYNAMIC BODY */
                    if ((e = enc_take(ENC_KNOB4)) != 0) {   /* BODY: where PHAT and SHARP act (GLO + ALGORITHM till
                                                   2026-11-22) */
                        pat.d_body[k2] = knob_q(pat.d_body[k2], e);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB1)) != 0) {   /* BIAS: -50 .. +50 */
                        int32_t v = pat.d_bias[k2] + enc_far(e, 100u) * 655;
                        pat.d_bias[k2] = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) {
                        int32_t v = pat.d_pan[k2] + enc_far(e, 100u) * 656;
                        pat.d_pan[k2] = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB3)) != 0) {   /* DYNAMIC: PHAT -99 .. 0 .. +99 SHARP */
                        int32_t v = pat.d_shape[k2] + enc_far(e, 198u) * 331;
                        pat.d_shape[k2] = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
                        changed = 1;
                    }
                } else {                        /* TYPE DRIVE ALT LEVEL */
                    if ((e = enc_take(ENC_KNOB1)) != 0) {
                        pat.d_type[k2] = (uint8_t)step_mod(pat.d_type[k2] % SD_DSHAPES, e, SD_DSHAPES);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.d_gain[k2] = knob_q(pat.d_gain[k2], e), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) pat.d_alt[k2] = knob_q(pat.d_alt[k2], e), changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) pat.d_level[k2] = knob_q(pat.d_level[k2], e), changed = 1;
                }
            } else if (page == 1u && r_stages) {   /* STAGE: TYPE PITCH WIDTH LEVEL; F1-F4 */
                SdReactorStage *st = &pat.stage[rst_cur % 6u];
                static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
                if (l == LR_FREQ) {
                    for (k = 0; k < 4u; k++)
                        if ((e = enc_take(KN[k])) != 0) {
                            st->pitch[k] = (uint16_t)rst_clamp((int32_t)st->pitch[k] + enc_far(e, SD_R_HI - SD_R_LO) * 256);
                            dlist_at = 0;
                            changed = 1;
                        }
                } else {
                    if ((e = enc_take(ENC_KNOB1)) != 0) {   /* TYPE: the list */
                        int32_t m = rst_match(st);
                        rst_put(st, m < 0 ? (e > 0 ? 0u : RST_N - 1u) : step_mod((uint32_t)m, e, RST_N));
                        dlist_open(DL_RST);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) rst_pitch(st, enc_far(e, SD_R_HI - SD_R_LO)), dlist_at = 0, changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) rst_width(st, enc_far(e, SD_R_HI - SD_R_LO)), dlist_at = 0, changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) rst_level(st, enc_far(e, 99u)), dlist_at = 0, changed = 1;
                }
            } else if (page == 1u && l == LR_MORE) {   /* the Reactor's MORE: TRACK (OFF KEY HARM KEY+H), LOW, how
                                                   many STAGES, 1..6 (POS's turn and the clock across those; one
                                                   for a plain monosynth) */
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    pat.r_track = (uint8_t)((pat.r_track & ~3u) | step_lim(pat.r_track & 3u, e, 4u));
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) pat.r_low = knob_q(pat.r_low, e), changed = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0) {
                    int32_t n = (int32_t)SD_R_NST(&pat) + e;
                    n = n < 1 ? 1 : n > 6 ? 6 : n;
                    pat.r_track = (uint8_t)((pat.r_track & 0x8Fu) | (n < 6 ? (uint32_t)n << 4 : 0u));
                    rst_cur = (uint8_t)(rst_cur % (uint32_t)n);
                    changed = 1;
                }
                (void)enc_take(ENC_KNOB4);
            } else if (page == 1u) {            /* the Reactor: REACT, TONE */
                if (l == LR_TONE) {
                    if ((e = enc_take(ENC_KNOB1)) != 0) {
                        int32_t f = pat.r_freq + enc_far(e, 96u) * 256;
                        pat.r_freq = (int16_t)(f < -48 * 256 ? -48 * 256 : f > 48 * 256 ? 48 * 256 : f);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.r_model = (uint8_t)step_mod(pat.r_model, e, SD_RMODELS), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) {
                        int32_t d = (int32_t)pat.r_div + e;
                        pat.r_div = (uint8_t)(d < 0 ? 0 : d > 16 ? 16 : d);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB4)) != 0) pat.r_mix = knob_q(pat.r_mix, e), changed = 1;
                } else {
                    if ((e = enc_take(ENC_KNOB1)) != 0) {   /* POS: a tenth of a stage a detent */
                        int32_t q = (int32_t)pat.r_pos + enc_far(e, 60u) * 26;
                        pat.r_pos = (uint16_t)(q < 0 ? 0 : q > 1535 ? 1535 : q);
                        changed = 1;
                    }
                    if ((e = enc_take(ENC_KNOB2)) != 0) pat.r_res = knob_q(pat.r_res, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB3)) != 0) pat.r_slew = knob_q(pat.r_slew, e), changed = 1;
                    if ((e = enc_take(ENC_KNOB4)) != 0) pat.r_drive = knob_q(pat.r_drive, e), changed = 1;
                }
            } else if (page == 0u && l == LN_BANK) {   /* NAV's BANK: the bank's routing (a list as it turns: what
                                                   each leaves heard); the oscillator's harmonic, level, fine tune */
                SdOscPatch *o = &pat.bank[ebank].osc[eosc];
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    uint32_t a = algo_of(&pat);
                    rt_take(DL_ALG);
                    a = a >= SD_ALGOS ? 0u : step_mod(a, e, SD_ALGOS);
                    routing_apply(a);           /* (always plays: rt_snap) */
                    dlist_open(DL_ALG);
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB2)) != 0) o->harm = (uint8_t)(1u + step_lim(o->harm < 1u ? 0u : o->harm - 1u, e, 32u)), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0) o->level = knob_q(o->level, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB4)) != 0) {
                    int32_t v = o->fine + e;
                    o->fine = (int8_t)(v < -99 ? -99 : v > 99 ? 99 : v);
                    dlist_at = 0; changed = 1;
                }
            } else if (page == 0u && l == LN_XY) {   /* NAV's X/Y: X Y WIDTH; ROUND, COURSE's length */
                if ((e = enc_take(ENC_KNOB1)) != 0) pat.x = knob_q(pat.x, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB2)) != 0) pat.y = knob_q(pat.y, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0) pat.width = knob_q(pat.width, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB4)) != 0) {
                    uint32_t r = step_lim(SD_COURSE_ROUND(&pat), e, SD_ROUNDS);
                    pat.course = (uint8_t)((pat.course & 0x0Fu) | r << 4);
                    changed = 1;
                }
            } else if (page == 0u && l == LN_COURSE) {   /* NAV's COURSE: the point's X Y, its time on; the point */
                if ((e = enc_take(ENC_KNOB1)) != 0) pat.cell_x[ecell] = knob_q(pat.cell_x[ecell], e), changed = 1;
                if ((e = enc_take(ENC_KNOB2)) != 0) pat.cell_y[ecell] = knob_q(pat.cell_y[ecell], e), changed = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0 && ecell < 3u) {
                    int32_t ms = pat.cell_ms[ecell], d = ms / 8 + 10;
                    ms += e * d;
                    pat.cell_ms[ecell] = (uint16_t)(ms < 10 ? 10 : ms > 20000 ? 20000 : ms);   /* (ROUND set: the
                                                   leg's share of it) */
                    changed = 1;
                }
                if ((e = enc_take(ENC_KNOB4)) != 0) ecell = step_mod(ecell, e, 4u);
            } else if (page == 0u && l == LN_TOOLS) {   /* NAV's TOOLS: a harmonic generator a detent (its list) */
                if ((e = enc_take(ENC_KNOB1)) != 0) {
                    rt_take(DL_GEN);
                    gen = gen >= SD_GENS ? 0u : step_mod(gen, e, SD_GENS);
                    gen_seed += fm1_ms;
                    gen_apply(gen);             /* (the ones at 0 opened: rt_snap) */
                    dlist_open(DL_GEN);
                    changed = 1;
                }
                (void)enc_take(ENC_KNOB2); (void)enc_take(ENC_KNOB3); (void)enc_take(ENC_KNOB4);
            } else if (page == 0u) {            /* NAV's TONE */
                if ((e = enc_take(ENC_KNOB1)) != 0) pat.xm = knob_q(pat.xm, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB2)) != 0) pat.warp = knob_q(pat.warp, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB3)) != 0) pat.fold = knob_q(pat.fold, e), dlist_at = 0, changed = 1;
                if ((e = enc_take(ENC_KNOB4)) != 0) pat.dt = knob_q(pat.dt, e), dlist_at = 0, changed = 1;
            }
            if (changed) push_pat();
        }

        midi_in();
        batt_poll();                            /* (the battery, once a second) */
        if (!demo_st) {                         /* the engine as the player set it (the demo: its own) */
        voices_guard();
        eng.rec_trk = seq_rec || seq_page() ? (uint8_t)seq_trk : 0xFFu;   /* REC, or SEQ's page: the keys may take the
                                                   track's voice (you hear what you record, or try a line over it) */
        eng.xkey = (uint8_t)!set.xchrom;        /* the transposes IN KEY (SETUP's XPOSE) */
        eng.master = set.master;                /* the track whose one leads (SETUP's MASTER) */
        eng.rs_mode = (uint8_t)((set.resync - 1u) % SD_RSS);   /* when the tracks go back to step 1 (SETUP's
                                                   RESYNC; the demo: a fresh engine's, OFF) */
        eng.sp_freeze = sp_frz;                 /* SPACE's FREEZE (ALGORITHM there) */
        eng.sp_pitch = sp_pitch;                /* its PITCH (GLO + K2 there) */
        eng.lp_len = lp_len;                    /* LOOPER's (EDIT there arms it or not: L-LEVEL) */
        eng.lp_speed = lp_speed;
        eng.lp_glide = lp_glide;
        eng.lp_start = lp_start; eng.lp_grid = lp_grid;
        eng.lp_lvl = lp_arm || lp_hold ? lp_lvl : 0;   /* (disarmed: none, so the engine's own rule, a level arms,
                                                   holds; held: its level, faded out by LOOP's own fade) */
        eng.lp_arm = lp_arm;
        eng.lp_hold = lp_hold;
        eng.lp_filt = lp_filt; eng.lp_rsend = lp_rsend; eng.lp_dsend = lp_dsend; eng.lp_pan = lp_pan;
        eng.lp_on = lp_on;
        eng.lp_rev = lp_rev;
        eng.lp_tape = lp_tape;
#if !defined(DINGHY_HOST) && defined(SD_RAM2) && SD_RAM2
        {                                       /* the RAM2 test: what it found, once after the splash */
            static uint8_t r2_said;
            static char r2[28];
            if (!r2_said && fm1_ms > 3500u) {
                char *q = put(r2, "2ND RAM: ");
                r2_said = 1;
                if (fm1_ram2_hung()) q = put(q, "THE TEST HUNG");
                else if (!ram2_size) q = put(q, "NONE");
                else { q = put_u(q, ram2_size >> 10); q = put(q, " KB OK"); }
                *q = 0;
                msg(r2);
            }
        }
#endif
        {                                       /* the brake (app_audio): blocks held back, the CPU full; or, before
                                                   it, a voice let go (sd_shed) */
            static uint32_t held_seen, held_at, shed_seen;
#ifdef SD_FAKE_OVERLOAD
            {                                   /* (the host: a block held back at this time, its screen made) */
                static uint8_t faked;
                if (!faked && fm1_ms >= (uint32_t)(SD_FAKE_OVERLOAD)) { faked = 1; aud_held++; }
            }
#endif
            if (aud_held != held_seen && fm1_ms - held_at >= 3000u) {   /* CORE OVERLOAD over the picture; where
                                                   the picture is not drawn, what eases it on the hint line */
                held_seen = aud_held; held_at = fm1_ms;
                ovl_at = fm1_ms ? fm1_ms : 1u;
                ovl_n++;
                if (browse_at || dlist_at || page_full() || save_mode || saved_at || demo_st) msg(ovl_fix());
            } else if (eng.shed_n != shed_seen && fm1_ms - held_at >= 3000u) {
                shed_seen = eng.shed_n; held_at = fm1_ms;
                msg("CPU FULL: A VOICE LET GO");
            }
        }
#if FM1_CPU1
        {                                       /* the second core off (at the start, or it gave up): said once */
            static uint8_t c1_said;
            if (eng.sp_room && !c1_said)
                c1_said = 1, msg(fm1_cpu1_gave_up == FM1_CPU1_OFF ? "CORES 1 (SETUP): THE ROOM" : "2ND CORE OFF: THE ROOM");
        }
#endif
        eng.arp_mode = set.amode; eng.arp_div = set.adiv; eng.arp_oct = set.aoct;
        eng.arp_gate = set.agate; eng.arp_hold = set.ahold;
        {                                       /* HOLD off (GLO + SEL, ARP's TOOLS), or ARP on: what the keys' HOLD
                                                   held let go (sd_engine_let) */
            static uint8_t kheld;
            uint8_t h = (uint8_t)(set.ahold && !eng.arp_on);
            if (kheld && !h) sd_engine_let(&eng);
            kheld = h;
        }
        }

        oct = (int8_t)set.oct;
        if (fm1_ms - led_at >= 10u) {           /* the lights, 100 a second (2026-11-17: every pass of the loop they
                                                   took a quarter of the first core's time, and their code pushed the
                                                   audio's out of the flash cache between its interrupts) */
            const char *what;
            uint32_t sw = sw_of(&what);
            led_at = fm1_ms;
            keys_lit(lit, (uint32_t)((int32_t)KEY0 + 12 * oct));
            fm1_led_key(BTN_OCT_DOWN, oct < 0);
            fm1_led_key(BTN_OCT_UP, oct > 0);
            fm1_led_key(BTN_PLAY, eng.seq_run && eng.t[0].seq_shown % 4u == 0u);   /* blinks on the beat */
            fm1_led_key(BTN_SEL, eng.mode_on != SD_MODE_MONO);   /* SEL lit: DUO or POLY */
            fm1_led_key(BTN_GLO, shift());      /* GLO lit: held or latched, where it does something */
            fm1_led_key(BTN_HOME, page == 5u || page == PAGE_SETUP);   /* a page's button lit: you are there */
            fm1_led_key(BTN_FX, (page >= 1u && page <= 3u) || page == PAGE_TIME);
            fm1_led_key(BTN_ENV, page == 0u || page == PAGE_ENV || page == PAGE_FILT || page == PAGE_SUB);
            fm1_led_key(BTN_LFO, page == 4u);
            fm1_led_key(BTN_ARP, page == PAGE_ARP || page == PAGE_LOOP || page == PAGE_BLAST || page == PAGE_NOISE);
            fm1_led_key(BTN_SEQ, seq_page() || page == PAGE_ORB);
            fm1_led_key(BTN_EDIT, browse_at || sw == SW_WAIT ? (fm1_ms / 200u) & 1u : sw == SW_ON || sw == SW_LOOP);   /* EDIT lit: what this page shows
                                                   is on (the list open: it blinks, it loads) */
            fm1_led_key(BTN_REC, seq_rec);
        }
        click_want = (uint8_t)(set.click == 2u || (set.click == 1u && seq_rec));

        if (saved_at && fm1_ms - saved_at > 1500u) saved_at = 0;
        if (browse_at && (fm1_ms - browse_at >= BROWSE_MS || save_mode)) browse_at = 0;   /* untouched: not now */
        if (dlist_at && (fm1_ms - dlist_at >= DLIST_MS || page != dlist_pg || browse_at || save_mode)) dlist_at = 0;
#ifdef SD_NO_DRAW                               /* a measure, never shipped (DINGHY_DEFS=-DSD_NO_DRAW=1): what the screen
                                                   costs the audio (it draws once, then not again) */
        if (frame_at == 0u && fm1_ms - frame_at >= 40u) {
#else
        if (fm1_ms - frame_at >= 40u) {         /* the screen: 25 frames a second, each region sent when it changed */
#endif
            frame_at = fm1_ms;
            idle_ok = 1;
            LR_AT(LR_DRAW);
            draw_frame();
            LR_AT(LR_DRAWN);
            idle_ok = 0;
        }

        if (save_pending && !demo_st) {         /* SAVE: written now, playing or not (a demo: after it, as it plays
                                                   its recording) */
            int bad = 0;                        /* (the device reads each save back: one that did not take says so;
                                                   the last whole copy stays, store_io.h) */
            if (save_pending & 2u) {
                LR_AT(LR_SAVE + 1);
                bad |= slot_save(1, &useq, USEQ_HALF);
                LR_AT(LR_SAVE + 2);
                bad |= slot_save(2, (uint8_t *)&useq + USEQ_HALF, sizeof useq - USEQ_HALF);
            }
            LR_AT(LR_SAVE + 3);
            if (save_pending & 4u) bad |= slot_save(3, &usong, sizeof usong);
            LR_AT(LR_SAVE + 4);
            LR_AT(LR_SAVE + 5);
            if (save_pending & 1u) bad |= slot_save(0, &upat, sizeof upat);
            if (!(store_off & 16u)) {           /* (the settings with it: the start takes the patch and pattern saved) */
                LR_AT(LR_SETTINGS);
                bad |= settings_save(&set, sizeof set);
                dirty = 0;
            }
            if (bad) msg("SAVE FAILED");
            save_pending = 0;
        }
        if (dirty && !(store_off & 16u) && !eng.seq_run && !demo_st && out_quiet() && fm1_ms - t_change > 2000u) {   /* quiet: an erase stalls the sound */
            LR_AT(LR_SETTINGS);
            if (settings_save(&set, sizeof set)) msg("SAVE FAILED");
            dirty = 0;
        }
#if SD_FLASH_STRESS == 1
        if (eng.seq_run && flash_ok && fm1_ms - fs_t >= 2u) {   /* the stress test's: a flash read (the second core
                                                   parked, the flash off and back) every 2 ms while it plays */
            static uint8_t fs_b[64];
            fs_t = fm1_ms;
            if (!st_read(WORK_AT + (fs_n & 31u) * 64u, fs_b, sizeof fs_b)) fs_n++;
        }
#endif
        if (!(store_off & 32u) && !demo_st) {   /* the work (WorkRec), kept as it goes */
            int quiet = !eng.seq_run && !save_pending && out_quiet(), r = -9;
            LR_AT(LR_WORK);
#if SD_FLASH_STRESS == 2
            if (eng.seq_run && flash_ok && st_mem.ok && !work_busy() && !wk.want && fm1_ms - fs_t >= 500u) {
                fs_t = fm1_ms;                  /* the stress test's: a change record twice a second while it plays,
                                                   its first part counted as changed (the same bytes again: the work
                                                   as it is), written in pieces as any while it plays */
                work_fill();
                wk.wsum = wk_sum(work_buf(), sizeof(WorkRec));
                st_mem.part[0] ^= 1u;
                wk.want = 1; fs_w = 1;
            }
#endif
            if (work_busy() || wk.want) {       /* a record to write, or half written: at once, or a piece now */
                if (quiet || wk_moment()) {
#ifndef DINGHY_HOST
                    uint32_t k = quiet ? 0u : work_next();
#endif
                    wk.want = 0;
                    r = work_put(sizeof(WorkRec), quiet);
#ifndef DINGHY_HOST
                    fm1_irq_on();               /* (wk_moment's off, if the piece had no flash after all) */
                    if (quiet) wk_wait_t = 0;   /* (a wait from before the stop: over) */
                    if (k) wk_off_note(k - 1u);
#endif
                }
            } else if (fm1_ms - wk.chk >= 1000u) {   /* once a second: has it changed; settled 2 s, to write */
                uint32_t sum;
                work_fill();
                sum = wk_sum(work_buf(), sizeof(WorkRec));
                if (!wk.chk) wk.done = wk.seen = sum;   /* (the first look: what the start left; kept once changed) */
                if (sum != wk.seen) wk.seen = sum, wk.t = fm1_ms;
                else if (sum != wk.done && fm1_ms - wk.t >= 2000u) wk.want = 1, wk.wsum = sum;
                wk.chk = fm1_ms | 1u;
            } else if (quiet) {                 /* the sectors ahead erased while it is quiet (one the flash would
                                                   not erase: the work left be this run); the changes past the whole
                                                   record's sector: a whole one, to free theirs */
                int p = work_prep();
                if (p < 0) store_off |= 32u;
                else if (p == 3) work_fill(), wk.wsum = wk_sum(work_buf(), sizeof(WorkRec)), wk.want = 1;
            }
            if (r == 0) wk.done = wk.wsum;      /* (written, or the same as the newest) */
#if SD_FLASH_STRESS == 2
            if (fs_w && r != -9 && r != 1) {    /* the stress's record done: written, or no room (till it is quiet) */
                if (r == 0) fs_n++;
                else { st_mem.part[0] ^= 1u; if (r == 2 && fs_full < 4095u) fs_full++; }
                fs_w = 0;
            }
#endif
        }
        LR_AT(LR_END);
#ifdef DINGHY_WEB
    } while (0);
#else
    }
#endif
}

/* (the patch's never-set parts and its switches, sw_fix and first_do: here at the end, so the main loop's code keeps
   its place against the audio's in the flash cache) */
/* An engine's switch is its fx_off bit alone (EDIT on its page, GLO + its key on MACROS): no knob, macro, MOD slot or
 * level turns one on or off, and its knobs set it while it is off. lv's bit 3 (the app's) marks a patch saved so: its
 * bits as they are, an engine on at level 0 kept on and silent. A patch without it (the factory's, INIT, a save from
 * before) had an engine at level 0 as good as off: it loads switched off, a level ready for EDIT, sounding as it did
 * (the engine zeroes an off engine's level after the matrix and the macros) */
enum { RDY_RMIX = 32768, RDY_DMIX = 65535, RDY_RLVL = 20000, RDY_DLVL = 20000, RDY_SUB = 36000 };   /* (the ready levels) */
static void sw_fix(SdPatch *p)
{
    if (p->lv & LV_SW) return;
    p->lv |= LV_SW;
    if (!p->r_mix) { p->fx_off |= SD_FX_REACTOR; p->r_mix = RDY_RMIX; }
    if (!p->d_mix) { p->fx_off |= SD_FX_DISTROY; p->d_mix = RDY_DMIX; }
    if (!p->s_rlevel) { p->fx_off |= SD_FX_SPACE; p->s_rlevel = RDY_RLVL; }
    if (!p->s_dlevel) { p->fx_off |= SD_FX_TIME; p->s_dlevel = RDY_DLVL; }
    if (!p->sub_lvl) { p->fx_off |= SD_FX_SUB; p->sub_lvl = RDY_SUB; }
    if (p->f_type == SD_FT_OFF) { p->fx_off |= SD_FX_FILTER; p->f_type = SD_FT_LP12; }   /* (no TYPE: off, LP12 ready) */
}
static void time_first(void)                    /* the delay never set (TIME, FDBK, TONE, LO CUT at 0, FREE): SYNC,
                                                   PING-PONG, 1/4D, FDBK 45, TONE 39, LO CUT off */
{
    if (pat.s_time || pat.s_fb || pat.s_dtone || pat.s_dlow || (pat.s_mode & (SD_SP_SYNC | SD_SP_PP))) return;
    pat.s_mode = (uint8_t)(pat.s_mode | SD_SP_SYNC | SD_SP_PP);
    pat.s_time = (uint16_t)(10u * 65536u / 12u + 100u);   /* (SD_SP_DIV's 1/4D) */
    pat.s_fb = 30000;
    pat.s_dtone = 26000;
}
static void space_first(void)                   /* the plate never set (SIZE, DECAY, TONE, LO CUT, SHIMMER at 0): a
                                                   big plate, SIZE 91, DECAY 79, TONE 48, LO CUT its 200 Hz */
{
    if (pat.s_size || pat.s_decay || pat.s_rtone || pat.s_rlow || SD_SP_SHIM(&pat)) return;
    pat.s_size = 60000;
    pat.s_decay = 52000;
    pat.s_rtone = 32000;
}
static void course_first(void)                  /* COURSE never set (its four points and times at 0: it would park the
                                                   nav in a corner): round the square, 1.5 s a leg */
{
    uint32_t k, any = 0;                        /* (the corners worked out, no table: .rodata's layout is the audio's
                                                   cache sets) */
    for (k = 0; k < 4u; k++) any |= pat.cell_x[k] | pat.cell_y[k] | (k < 3u ? pat.cell_ms[k] : 0u);
    if (any) return;
    for (k = 0; k < 4u; k++) {                  /* (top left, top right, bottom right, bottom left) */
        pat.cell_x[k] = (uint16_t)(k == 1u || k == 2u ? 65535u : 0u);
        pat.cell_y[k] = (uint16_t)(k < 2u ? 65535u : 0u);
    }
    for (k = 0; k < 3u; k++) pat.cell_ms[k] = 1500;
}
static void lfo_first(uint32_t k)               /* an LFO never set (RATE, SHAPE, MODE at 0: 0.02 Hz, and no MOD slot
                                                   from it): synced, a sine a bar */
{
    if (pat.lfo_rate[k] || pat.lfo_shape[k] || pat.lfo_mode[k] || lfo_slot(k) < SD_MODS) return;
    pat.lfo_mode[k] = SD_LM_SYNC;
    pat.lfo_rate[k] = (uint16_t)(7u * 65536u / SD_LFO_DIVS + 100u);   /* (LDIV_NAME's 1 BAR) */
}
/* What a never-set part of the patch starts from (the *_first above, each only where nothing is set): the page's
 * engine while it is off, COURSE while it is off, an LFO. Taken at EDIT (edit 1), at the first turn of one of the
 * page's knobs (enc_take), and drawn as such before (draw_frame), so a knob turns on from what it shows. Never while
 * it plays: what is heard does not change until the player turns or switches it */
static void first_do(uint32_t edit)
{
    uint32_t b = page_fx();
    if (b) {
        if (fx_on(b)) return;
        if (b == SD_FX_REACTOR) react_first();
        else if (b == SD_FX_DISTROY) dest_first();
        else if (b == SD_FX_SPACE) space_first();
        else if (b == SD_FX_TIME) time_first();
        else if (b == SD_FX_FILTER) filt_first();
    } else if (page == 0u) {
        if (!SD_COURSE_MODE(&pat) && (edit || lay() == LN_COURSE)) course_first();
    } else if (page == 4u && dmod >= SD_MODS && dmod < DMOD_TUR) lfo_first(dmod - SD_MODS);
}

#ifdef DINGHY_WEB
#include "../../web/app/web_lab.h"              /* the lab (web/lab/): the patch opened up to the page */
/* the console (sd_console.h, web/console/): the player's frames, as the FM-1 sends them over USB */
static uint8_t web_con[SD_CON_MAX];
WEB_EXPORT(web_con_ptr) uint8_t *web_con_ptr(void) { return web_con; }
WEB_EXPORT(web_con_frame) uint32_t web_con_frame(void) { con_until = 1u; return sd_con_frame(web_con); }
#endif
