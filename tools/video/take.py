#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 joakimskurk
"""The video's take (tools/video/make_video.sh): what is pressed and turned, when, on the FM-1's clock (ms from
switching on), and the captions over it. One piece that builds, played the way one person plays one FM-1, at 120 BPM
in A minor. SD_TAKE picks which:

  riff (the default)  on DISTROY, the first patch: SEQ A's riff opened by HOME's CUTOFF; a bass played into SEQ B (A,
        then F and G); RADAR switched on and sent to the CUTOFF in MOD, its SEARCH turned; MOVE and BREAK; the looper
        armed, taking two bars, the tracks off; RADAR's CHOP on the loop and the loop an octave down under a chord;
        DISTROY's top band driven; the chord let go and FREEZE holding its tail; the loop stopped under a last line;
        FREEZE let go.
  a     a calm line played by hand on HORIZON, twice, the looper taking it; ABYSS loaded under the loop (the loop plays
        on), SEQ A's riff on it opened slowly by the CUTOFF; RADAR sent to the CUTOFF; DISTROY's low and high mids
        driven; SEARCH, LOCK; a drone by hand under the riff, A, F, G, the CUTOFF wide; SEQ A off, HORIZON loaded
        again, the loop alone; FREEZE holding its tail, the loop stopped, FREEZE let go.
  b     the same shape with a held drone: a calm line on CHOIR, looped; COLOSSUS under it, A held two octaves down,
        opened slowly by the CUTOFF; RADAR on the CUTOFF; DISTROY's low and high mids; SEARCH, LOCK; MUTATE up and the
        CUTOFF wide on the held drone; the drone let go, the loop alone; FREEZE.
  singularity  the FM-1 playing its own DEMO 1, SINGULARITY (1:57, 33 bars at 72 BPM, firmware/src/sd_demo.h's
        recording): HOME (SETUP), ALGORITHM to SETUP's TOOLS layer, K1 (DEMO 1), OCT+ (yes); then nothing is touched
        (any key or knob stops a demo) until the screen says DEMO OVER and the tail has gone. The screen is the DEMO
        page throughout: the name, the time, the bar, the three latest things the performance does.
  singularity_live  SINGULARITY played by hand, simplified (2:04 at 72 BPM, 36 bars): the player's own saves (U01..U04
        AURORA VOWEL DISTROY BEACON, the patterns GLASS VA VB RIFF BASS, the song ORB) in the flash, loaded with PRESETS.
        GLASS: the arp held on a chord over AURORA's chords, the looper takes a bar; the loop alone, reversed, an octave
        down; SHIMMER, FREEZE. VOICES: VOWEL, the delay up; MOD: LFO 2 on the Reactor's POS, LFO 1 on the loop's SPEED,
        RADAR on A's notes; RADAR's page, SEARCH, LENGTH, on, watched; the loop up two octaves. THE BUILD: DISTROY, BASS
        on B, the song on ORBIT, the RIFF on A, the arp at random in 16ths. WALL: BREAK, BODY, the top band CRUSHed.
        FREEZE: the plate frozen, the rest off, the loop falls, BEACON's C in the echoes, the loop out, let go.

  python3 tools/video/take.py keys     the key script, for fm1-live's FM1_BENCH_KEYS
  python3 tools/video/take.py end      how long the take runs (ms)
  python3 tools/video/take.py poster   the poster's moment (ms)
  python3 tools/video/take.py flash    what the FM-1's flash holds as the take starts (player_saves, or nothing)

compose.py imports it for the captions, the buttons and keys drawn down, and the knobs drawn turning.
The panel's names (fm1-emu): FX SCL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCTDN OCTUP; the keys n0 (F3) to n26
(G5); the encoders e0 SELECT, e1 ALGORITHM, e2..e5 K1..K4, e6 PRESETS. sd_play.h's hand: buttons and PRESETS' detents
at least 120 ms apart, a knob at most 60 detents a second, no button that changes the page while a knob still turns."""
import os
import sys

TAKE = os.environ.get("SD_TAKE", "riff")
T0 = 3000                           # PLAY: bar 1's one (each take sets its own: T0, END, CARD, POSTER, CAPTIONS)
BAR = 2000                          # 120 BPM: a bar 2 s, a beat 500 ms, a 16th 125 ms
END = 73000                         # the take's last ms
CARD = 69400                        # the end card from here (compose.py)
POSTER = 27600                      # the poster: RADAR's scope, SEARCH turned
CAPTIONS = []                       # (from, to, title, line)
CARD_NOTE = ""                      # a line under the end card's (compose.py)
FLASH = ""                          # player_saves: the FM-1's flash holds the player's places (make_video.sh)

EVENTS = []                         # (ms, item): fm1-live's script items
DOWN = []                           # (from, to, name): what is drawn pressed
TURNS = []                          # (ms, encoder, clicks): what is drawn turning


def bar(n, beat=0.0):
    """the ms of bar n (from 1), beat (from 0) into it"""
    return round(T0 + (n - 1) * BAR + beat * BAR / 4)


def tap(t, name, hold=130):
    EVENTS.append((t, f"{name}"))
    EVENTS.append((t + hold, f"{name}^"))
    DOWN.append((t, t + hold, name))


def hold(t0, t1, name):
    EVENTS.append((t0, name))
    EVENTS.append((t1, name + "^"))
    DOWN.append((t0, t1, name))


def turn(t, enc, clicks, every=0):
    """clicks on an encoder: all at once (every 0, a fast spin), or one each `every` ms (a slow turn)"""
    if not every:
        EVENTS.append((t, f"e{enc}:{clicks:+d}"))
        TURNS.append((t, enc, clicks))
        return t
    s = 1 if clicks > 0 else -1
    for i in range(abs(clicks)):
        EVENTS.append((t + i * every, f"e{enc}:{s:+d}"))
        TURNS.append((t + i * every, enc, s))
    return t + abs(clicks) * every


SELECT, ALGO, K1, K2, K3, K4, PRESETS = 0, 1, 2, 3, 4, 5, 6

def riff():
    """DISTROY's riff, the bass in SEQ B, RADAR, MOVE and BREAK, the looper, CHOP, the top band, FREEZE"""
    global T0, END, CARD, POSTER, CAPTIONS
    T0, END, CARD, POSTER = 3000, 73000, 69400, 27600
    CAPTIONS = [
        (0, 2900, "SWITCHED ON", "the splash"),
        (2900, 6000, "THE RIFF", "SEQ A plays DISTROY, the first patch; HOME's CUTOFF opens it"),
        (6000, bar(8), "THE BASS", "SEQ B made two bars long, then played in: A, then F and G"),
        (bar(8), bar(14), "RADAR", "a loop of random steps on the 16ths, sent in MOD to the CUTOFF: the riff steps in "
                                   "time; SEARCH mutates it, LOCK keeps it"),
        (bar(14), bar(18), "MOVE · BREAK", "the voice jumps on the beat; BREAK wrecks the top bands first"),
        (bar(18), bar(22), "THE LOOPER", "armed, it takes the last two bars; the tracks go off, the loop plays on"),
        (bar(22), bar(26), "CHOP · OCT−", "a chord held; RADAR chops the loop on its grid, then the loop drops an octave"),
        (bar(26), bar(29), "DISTROY", "the top band driven: the chord's top wrecked"),
        (bar(29), CARD, "FREEZE", "the chord's tail held; the loop stops, a last line over it, then let go"),
    ]

    # --- the riff: POLY (SEL twice: both tracks and the hands), CUTOFF (HOME's K4) down, PLAY, CUTOFF opened
    tap(2550, "SCL")
    tap(2750, "SCL")
    turn(2650, K4, -14)
    tap(T0 - 40, "PLAY")
    for i in range(18):
        turn(3300 + i * 140, K4, 2)
    # --- the bass: SEQ B (SEQ twice), its TRACK layer (ALGORITHM), LENGTH 32 (K1: two bars; turned in bar 3's first
    # beat, it counts its two bars from bar 3's one), REC; two octaves down, A | F G
    tap(6000, "SEQ")
    tap(6400, "SEQ")
    turn(6750, ALGO, 2)
    turn(bar(3, 0.1), K1, 16)
    tap(bar(4, 2.0), "REC")
    tap(bar(4, 2.8), "OCTDN")
    tap(bar(4, 3.2), "OCTDN")
    hold(bar(5), bar(5, 3.8), "n4")     # A1
    hold(bar(6), bar(6, 1.9), "n0")     # F1
    hold(bar(6, 2), bar(6, 3.8), "n2")  # G1
    tap(bar(7, 0.1), "REC")
    tap(bar(7, 0.6), "OCTUP")
    tap(bar(7, 0.9), "OCTUP")
    # --- RADAR: LFO's third page, EDIT (on at the one: a free MOD slot to XM, 30 %); MOD: that slot's DEST to the
    # FILTER's CUTOFF, its AMOUNT up (DISTROY's own LFOs already step the FOLD, the Reactor and the warp: the CUTOFF is
    # what RADAR is heard moving); RADAR again, SEARCH towards the middle (it mutates), then down to LOCK
    tap(bar(8), "LFO")
    tap(bar(8, 0.6), "LFO")
    tap(bar(8, 1.2), "LFO")
    tap(bar(8, 2.2), "EDIT")
    tap(bar(10), "LFO")                 # MOD
    turn(bar(10, 0.8), SELECT, 6)       # slot 7 (DISTROY's own are 1 .. 6)
    turn(bar(10, 1.6), K2, 9, 110)      # DEST: XM .. FILTER CUTOFF
    turn(bar(10, 3.6), K3, 30, 50)      # AMOUNT up (to about 90 %)
    tap(bar(12), "LFO")                 # LFO 1, LFO 2, RADAR
    tap(bar(12, 0.6), "LFO")
    tap(bar(12, 1.2), "LFO")
    turn(bar(12, 2), K1, 12, 110)       # SEARCH towards the middle: it mutates
    turn(bar(13, 3), K1, -60)           # LOCK: the pattern kept
    # --- MOVE and BREAK (HOME)
    tap(bar(14), "HOME")
    turn(bar(14, 0.6), K2, 50, 60)      # MOVE
    turn(bar(16), K3, 60, 55)           # BREAK
    # --- the looper (ARP's second page): EDIT arms it, LENGTH 2 BAR (K2); LOOP (K1) a little before bar 21's line
    tap(bar(18), "ARP")
    tap(bar(18, 0.6), "ARP")
    tap(bar(18, 1.4), "EDIT")
    turn(bar(18, 2.2), K2, 16, 60)
    turn(bar(20, 3.4), K1, 2)
    # --- the tracks off (HOME, GLO + SEQ A's and SEQ B's keys); the loop plays on; a chord over it
    tap(bar(21, 0.6), "HOME")
    hold(bar(21, 1.2), bar(21, 2.4), "GLO")
    tap(bar(21, 1.5), "n2")
    tap(bar(21, 1.9), "n4")
    tap(bar(21, 3.0), "ARP")            # LOOPER again
    hold(bar(22), bar(28, 3.5), "n4")   # A3 (let go before FREEZE: the plate keeps it; held into FREEZE the
    hold(bar(22), bar(28, 3.5), "n7")   # C4  strict emulator's meter read ~100 %, let go 73 %)
    hold(bar(22), bar(28, 3.5), "n11")  # E4
    # --- CHOP (SLICE's K3): RADAR on the loop's START; then GLO + OCT-: an octave down
    turn(bar(22, 1), ALGO, 1)
    turn(bar(22, 2), K3, 8, 120)
    hold(bar(24, 3.4), bar(25, 0.4), "GLO")
    tap(bar(24, 3.7), "OCTDN")
    # --- DISTROY (FX: REACTOR, DISTROY): the TOP band (SELECT), its DRIVE (K2) up
    tap(bar(26), "FX")
    tap(bar(26, 0.6), "FX")
    turn(bar(26, 1.2), SELECT, 3)
    turn(bar(26, 2), K2, 40, 70)
    # --- SPACE (FX: TIME, SPACE), its FREEZE layer; the chord let go, FREEZE ON half a beat later; PLAY stops the loop
    # as a last line comes in over the held tail (the strict emulator's meter: a note over FREEZE with the loop 90-92 %,
    # without it 86-89 %)
    tap(bar(28, 2), "FX")
    tap(bar(28, 2.6), "FX")
    turn(bar(28, 3.2), ALGO, 1)
    turn(bar(29, 0.5), K1, 2)
    tap(bar(30), "PLAY")
    hold(bar(30), bar(30, 1.9), "n23")  # E5
    hold(bar(30, 2), bar(30, 2.9), "n21")   # D5
    hold(bar(30, 3), bar(31, 0.9), "n19")   # C5
    hold(bar(31, 1), bar(31, 1.9), "n18")   # B4
    hold(bar(31, 2), bar(32, 3.5), "n16")   # A4
    # --- the end: FREEZE off: the tail falls; the end card over it
    turn(bar(33, 2), K1, -2)


def line(n, notes):
    """a two-bar line by hand from bar n: (beat, beats held, key)"""
    for beat, d, k in notes:
        t = bar(n, beat)
        hold(t, t + round(d * BAR / 4), k)


def setup(presets, patch_t):
    """POLY (SEL twice), the patch (PRESETS, EDIT), SEQ A off (HOME: GLO + its key; on at switching on), the looper
    armed (ARP twice: LOOPER; EDIT), LENGTH 2 BAR (K2: the longest that fits); PLAY"""
    tap(2550, "SCL")
    tap(2750, "SCL")
    turn(2900, PRESETS, presets, 125)
    tap(patch_t, "EDIT")
    hold(patch_t + 200, patch_t + 600, "GLO")
    tap(patch_t + 350, "n2")
    tap(patch_t + 750, "ARP")
    tap(patch_t + 950, "ARP")
    tap(patch_t + 1150, "EDIT")
    turn(patch_t + 1300, K2, 16, 20)
    tap(T0 - 40, "PLAY")


def calm_a():
    """a calm line on HORIZON, looped; ABYSS's riff under it, built up; a drone by hand; the loop alone; FREEZE"""
    global T0, END, CARD, POSTER, CAPTIONS
    T0 = 7000
    END, CARD, POSTER = bar(32, 2), bar(29, 2.8), bar(16, 2)   # (HORIZON's plate: a long tail)
    CAPTIONS = [
        (0, 2500, "SWITCHED ON", "the splash"),
        (2500, T0, "SET UP", "POLY; HORIZON, a soft pad; SEQ A off; the looper armed, two bars long"),
        (T0, bar(4, 3.4), "THE LINE", "HORIZON by hand: a calm line in A minor, played twice"),
        (bar(4, 3.4), bar(7), "THE LOOP", "LOOP takes the last two bars and plays them on; a new patch under it: ABYSS"),
        (bar(7), bar(10), "THE RIFF", "SEQ A on ABYSS, low and dark under the loop, HOME's CUTOFF opening it"),
        (bar(10), bar(12, 2), "RADAR", "random steps on the 16ths, sent in MOD to the CUTOFF: the riff steps in time"),
        (bar(12, 2), bar(15, 2), "DISTROY", "the low mids driven harder, then the high mids folded"),
        (bar(15, 2), bar(18, 2), "SEARCH", "RADAR's pattern mutates, then LOCK keeps it"),
        (bar(18, 2), bar(23), "THE CLIMAX", "a drone by hand two octaves down, A, F, G; the CUTOFF opened wide"),
        (bar(23), bar(27), "THE LINE ALONE", "SEQ A off, HORIZON loaded again: the loop as it began"),
        (bar(27), CARD, "FREEZE", "SPACE holds the tail; PLAY stops the loop; FREEZE let go"),
    ]
    setup(16, 4950)                     # HORIZON
    # --- the line twice; LOOP (the looper's K1) before its end: the last two bars looped
    for n in (1, 3):
        line(n, [(0, 1.4, "n23"), (1.5, 0.4, "n21"), (2, 1.9, "n19"), (4, 0.9, "n18"), (5, 0.9, "n14"),
                 (6, 1.9, "n16")])      # E5 D5 C5 B4 G4 A4
    turn(bar(4, 3.4), K1, 2, 20)
    # --- ABYSS (PRESETS, EDIT: the loop plays on); HOME: CUTOFF down, SEQ A on (in at bar 7), the CUTOFF opened
    # slowly (85 ms a detent: a quarter semitone each)
    turn(bar(5, 0.6), PRESETS, -11, 125)
    tap(bar(6), "EDIT")
    tap(bar(6, 0.6), "HOME")
    turn(bar(6, 1.0), K4, -13, 25)
    hold(bar(6, 2.4), bar(6, 3.2), "GLO")
    tap(bar(6, 2.6), "n2")
    turn(bar(7), K4, 60, 85)
    # --- RADAR (LFO's third page, EDIT: on, a free MOD slot to XM); MOD: slot 7's DEST to the CUTOFF, AMOUNT up
    tap(bar(10), "LFO")
    tap(bar(10, 0.6), "LFO")
    tap(bar(10, 1.2), "LFO")
    tap(bar(10, 1.8), "EDIT")
    tap(bar(10, 2.4), "LFO")            # MOD
    turn(bar(10, 2.8), SELECT, 6, 125)  # slot 7 (ABYSS's own are 1 .. 6)
    turn(bar(11, 0.2), K2, 9, 110)      # DEST: XM .. FILTER CUTOFF
    turn(bar(11, 2.6), K3, 30, 50)      # AMOUNT up
    # --- DISTROY (FX: REACTOR, DISTROY): LO-MID's drive (HARD, +14 to about +20 dB), then HI-MID's (FOLD)
    tap(bar(12, 2), "FX")
    tap(bar(12, 2.6), "FX")
    turn(bar(12, 3.2), SELECT, 1)
    turn(bar(13), K2, 18, 110)
    turn(bar(14, 2.2), SELECT, 1)
    turn(bar(14, 2.6), K2, 22, 70)
    # --- RADAR: SEARCH towards the middle (it mutates), then down to LOCK
    for b in (2, 2.5, 3, 3.5):
        tap(bar(15, b), "LFO")
    turn(bar(16), K1, 12, 110)
    turn(bar(18), K1, -60, 20)
    # --- the climax: HOME; two octaves down, a drone by hand under the riff (A, F, G); the CUTOFF opened wide
    tap(bar(18, 2.4), "HOME")
    tap(bar(18, 2.9), "OCTDN")
    tap(bar(18, 3.3), "OCTDN")
    hold(bar(19), bar(20, 3.9), "n4")   # A1
    turn(bar(19, 1.0), K4, 50, 60)
    hold(bar(21), bar(21, 3.9), "n0")   # F1
    hold(bar(22), bar(22, 3.8), "n2")   # G1
    # --- SEQ A off (GLO + its key): the loop alone; HORIZON again (the loop through its own SPACE, as it began; and
    # a plate for FREEZE to hold: ABYSS's small one held almost nothing); SPACE's FREEZE layer (FX: DISTROY, TIME,
    # SPACE; ALGORITHM); FREEZE on, PLAY stops the loop under it, FREEZE let go
    hold(bar(23) - 200, bar(23) + 300, "GLO")
    tap(bar(23) - 50, "n2")
    tap(bar(23, 1.2), "OCTUP")
    tap(bar(23, 1.6), "OCTUP")
    turn(bar(24), PRESETS, 11, 125)     # HORIZON
    tap(bar(25), "EDIT")
    tap(bar(26), "FX")
    tap(bar(26, 0.6), "FX")
    tap(bar(26, 1.2), "FX")
    turn(bar(26, 1.8), ALGO, 1)
    turn(bar(27), K1, 2, 60)
    tap(bar(27, 2), "PLAY")
    turn(bar(29), K1, -2, 60)


def calm_b():
    """a calm line on CHOIR, looped; COLOSSUS held under it, built up; the drone moves; the loop alone; FREEZE"""
    global T0, END, CARD, POSTER, CAPTIONS
    T0 = 7000
    END, CARD, POSTER = bar(31, 3), bar(29, 2.8), bar(16, 2)   # (COLOSSUS's large plate: a longer tail)
    CAPTIONS = [
        (0, 2500, "SWITCHED ON", "the splash"),
        (2500, T0, "SET UP", "POLY; CHOIR, soft voices; SEQ A off; the looper armed, two bars long"),
        (T0, bar(4, 3.4), "THE LINE", "CHOIR by hand: a calm line in A minor, played twice"),
        (bar(4, 3.4), bar(7), "THE LOOP", "LOOP takes the last two bars and plays them on; a new patch under it: "
                                          "COLOSSUS"),
        (bar(7), bar(10), "THE DRONE", "A held two octaves down, HOME's CUTOFF opening it slowly"),
        (bar(10), bar(12, 2), "RADAR", "random steps on the 16ths, sent in MOD to the CUTOFF: the drone steps in time"),
        (bar(12, 2), bar(15, 2), "DISTROY", "the low mids driven harder, then the high mids"),
        (bar(15, 2), bar(18, 3), "SEARCH", "RADAR's pattern mutates, then LOCK keeps it"),
        (bar(18, 3), bar(23), "THE CLIMAX", "MUTATE up, the CUTOFF opened wide: the drone at its roughest"),
        (bar(23), bar(27), "THE LINE ALONE", "the drone let go: the loop as it began"),
        (bar(27), CARD, "FREEZE", "SPACE holds the tail; PLAY stops the loop; FREEZE let go"),
    ]
    setup(17, 5050)                     # CHOIR
    for n in (1, 3):
        line(n, [(0, 1.9, "n16"), (2, 0.9, "n19"), (3, 0.9, "n23"), (4, 1.4, "n21"), (5.5, 0.4, "n18"),
                 (6, 1.9, "n19")])      # A4 C5 E5 D5 B4 C5
    turn(bar(4, 3.4), K1, 2, 20)
    # --- COLOSSUS (PRESETS, EDIT: the loop plays on); HOME: CUTOFF down, two octaves down; A1 held from bar 7 to the
    # climax's end, the CUTOFF opened slowly (85 ms a detent: a quarter semitone each). One note, held: on the strict
    # emulator's meter its fifth (E2) as well read 88 % under the loop and 93 % at the climax; the drone moving F, G,
    # A there 91 % (COLOSSUS's long release: two voices at each change); MONO 89 %; one held note 83 %
    turn(bar(5, 0.6), PRESETS, 7, 125)
    tap(bar(6), "EDIT")
    tap(bar(6, 0.6), "HOME")
    turn(bar(6, 1.0), K4, -15, 25)
    tap(bar(6, 1.8), "OCTDN")
    tap(bar(6, 2.3), "OCTDN")
    hold(bar(7), bar(22, 3.0), "n4")    # A1
    turn(bar(7, 0.4), K4, 60, 85)
    # --- RADAR (LFO's third page, EDIT: on, a free MOD slot to XM); MOD: slot 8's DEST to the CUTOFF, AMOUNT up
    tap(bar(9, 3.0), "LFO")
    tap(bar(9, 3.6), "LFO")
    tap(bar(10, 0.2), "LFO")
    tap(bar(10, 0.8), "EDIT")
    tap(bar(10, 1.4), "LFO")            # MOD
    turn(bar(10, 1.8), SELECT, 7, 125)  # slot 8 (COLOSSUS's own are 1 .. 7)
    turn(bar(11, 0.4), K2, 9, 110)      # DEST: XM .. FILTER CUTOFF
    turn(bar(11, 2.6), K3, 30, 50)      # AMOUNT up
    # --- DISTROY (FX: REACTOR, DISTROY): LO-MID's drive (HARD), then HI-MID's (SOFT)
    tap(bar(12, 2), "FX")
    tap(bar(12, 2.6), "FX")
    turn(bar(12, 3.2), SELECT, 1)
    turn(bar(13), K2, 18, 110)
    turn(bar(14, 2.2), SELECT, 1)
    turn(bar(14, 2.6), K2, 22, 70)
    # --- RADAR: SEARCH towards the middle (it mutates), then down to LOCK
    for b in (2, 2.5, 3, 3.5):
        tap(bar(15, b), "LFO")
    turn(bar(16), K1, 12, 110)
    turn(bar(17, 0.4), K1, -60, 20)
    # --- the climax: HOME; MUTATE up, the CUTOFF opened wide
    tap(bar(18, 3.4), "HOME")
    turn(bar(19), K1, 30, 85)
    turn(bar(20, 1.4), K4, 45, 70)
    # --- the drone let go: the loop alone; SPACE's FREEZE layer (FX: DISTROY, TIME, SPACE; ALGORITHM); FREEZE on,
    # PLAY stops the loop under it, FREEZE let go
    tap(bar(23), "OCTUP")
    tap(bar(23, 0.4), "OCTUP")
    tap(bar(26), "FX")
    tap(bar(26, 0.6), "FX")
    tap(bar(26, 1.2), "FX")
    turn(bar(26, 1.8), ALGO, 1)
    turn(bar(27), K1, 2, 60)
    tap(bar(27, 2), "PLAY")
    turn(bar(29), K1, -2, 60)


def singularity():
    """DEMO 1 from SETUP's TOOLS, played through untouched"""
    global T0, END, CARD, POSTER, CAPTIONS
    T0 = 4660                           # the demo's bar 1 (OCT+ at 4400; the recording's 40 settling blocks after;
                                        # the screen's BAR 2 from 8000, BAR 12 from 41333)
    BPM = 72
    def dbar(n):                        # (the demo's bars, 3.33 s)
        return round(T0 + (n - 1) * 4 * 60000 / BPM)
    END, CARD, POSTER = 128000, 123400, dbar(21)   # (its tail gone by 121 s; DEMO OVER on the screen 122.1 .. 123.5 s)
    CAPTIONS = [
        (0, T0, "DEMO 1 · SINGULARITY", "the FM-1 plays its own demo, one take: SETUP's TOOLS, DEMO 1, OCT+"),
        (T0, dbar(9), "GLASS", "AURORA's chords and the arpeggiator; the looper takes a bar, an octave down"),
        (dbar(9), dbar(17), "VOICES", "VOWEL's long notes over the frozen glass; the loop two octaves up"),
        (dbar(17), dbar(27), "WALL", "DISTROY, four voices full; ORBIT and RADAR stepping it; BREAK and BODY up"),
        (dbar(27), CARD, "FREEZE", "the wall's plate frozen as it stood; the loop falls two octaves"),
    ]
    tap(2600, "HOME")                   # MACROS -> SETUP
    turn(3000, ALGO, 3, 125)            # SETUP, MORE, MIDI, TOOLS
    turn(3700, K1, 1)                   # DEMO 1 SINGULARITY? OCT+ YES
    tap(4400, "OCTUP")



def singularity_live():
    """SINGULARITY played by hand on the FM-1's own controls, on the player's saved sounds, patterns and song"""
    global T0, END, CARD, POSTER, CAPTIONS, CARD_NOTE, FLASH
    T0 = 7600
    Q = 60000 / 72                      # a beat at 72 BPM
    def b(n, beat=0.0):                 # bar n (from 1), beat into it
        return round(T0 + ((n - 1) * 4 + beat) * Q)
    def glo(t, *keys, gap=260):         # GLO held, keys tapped under it (HOME's switches; LOOPER's octave)
        hold(t, t + 320 + gap * (len(keys) - 1), "GLO")
        for i, k in enumerate(keys):
            tap(t + 120 + i * gap, k)
    def presets(t, n, every=150):
        return turn(t, PRESETS, n, every)
    END, CARD, POSTER = b(38), b(36, 2), b(15, 2)   # (the card 5 s, over MASTER's fade; the poster: RADAR)
    FLASH = "player_saves"             # U01..U04, P01..P05 and S01 as the player saved them (player_saves.c)
    CARD_NOTE = "played by hand on the player's own saved sounds, patterns and song"
    CAPTIONS = [
        (0, T0, "SINGULARITY", "one FM-1, one take on its own controls: POLY, TEMPO 72, the player's saved AURORA "
                               "(U01); their GLASS chords on SEQ A"),
        (T0, b(5), "GLASS", "the arp in eighths, up and down two octaves, held on an Fm7 over the chords; the looper "
                            "takes the last bar"),
        (b(5), b(9), "THE LOOP", "the glass alone, reversed, an octave down; the voices' patterns on A and B; SHIMMER, "
                                 "then FREEZE"),
        (b(9), b(14), "VOICES", "VOWEL's long notes over the frozen glass, the delay up; in MOD: LFO 2 on the "
                                "Reactor's POS, LFO 1 wobbling the loop's SPEED, RADAR on SEQ A's notes"),
        (b(14), b(16), "RADAR", "a loop of random bits on the 16ths: SEARCH 20 % flips one now and then, and SEQ A's "
                                "notes move with them; LENGTH 8, then on"),
        (b(16), b(17), "VOICES", "the loop up two octaves; the glass let go, A and B off"),
        (b(17), b(21), "THE BUILD", "DISTROY (U03); BASS on SEQ B, the song on ORBIT, the RIFF on A; the arp at random "
                                    "in 16ths over a held chord"),
        (b(21), b(27), "WALL", "the riff in, ORBIT stepping F, Db, Ab, Eb; BREAK and BODY up; "
                               "DISTROY's top band CRUSHed"),
        (b(27), CARD, "FREEZE", "the wall's plate frozen, the rest off; the loop falls two octaves and plays its "
                                "rounds through; BEACON's last C in the echoes; let go"),
    ]
    # --- the player's preparation: POLY, TEMPO 72, SEQ B off, AURORA (U01); GLASS (P01) on SEQ A as left
    tap(2700, "SCL")
    tap(2950, "SCL")                    # POLY
    tap(3300, "HOME")                   # SETUP
    turn(3650, K1, -22, 40)             # TEMPO 120 -> 72 (a quick turn, then by the detent)
    turn(4750, K1, -1)
    tap(5400, "HOME")                   # MACROS
    glo(5750, "n4")                     # SEQ B off (the arp's voice)
    presets(6250, -5)                   # P01, NEW, U04, U03, U02, U01
    tap(7150, "EDIT")
    tap(T0 - 40, "PLAY")
    # --- GLASS: the arp set while the chords play, on, HOLD; Fm7 by hand
    tap(b(1, 1), "ARP")
    turn(b(1, 1.6), K1, 2, 160)         # UP-DN
    turn(b(1, 2.2), K2, 3, 160)         # 1/16, 1/8T, 1/16D, 1/8
    turn(b(1, 3.0), K3, 1)              # OCTAVES 2
    turn(b(1, 3.5), K4, 4, 130)         # GATE 70
    tap(b(2, 2), "EDIT")                # ARP ON
    glo(b(2, 2.8), "SCL")               # HOLD
    for i, k in enumerate(("n12", "n15", "n19", "n22")):
        hold(b(3) + i * 15, b(3, 0.6), k)
    tap(b(3, 1.5), "ARP")               # LOOPER
    turn(b(3, 2.0), K2, 7, 120)         # LENGTH 1 BAR
    tap(b(3, 3.2), "EDIT")              # armed
    turn(b(3, 3.6), ALGO, 3, 125)       # TOOLS
    turn(b(4, 0.6), K1, 13, 80)         # GLIDE 1 BAR
    turn(b(4, 2.6), ALGO, -3, 125)      # LOOPER
    turn(b(5) + 10, K1, 1)              # LOOP: the last bar held
    tap(b(5, 0.5), "HOME")
    glo(b(5, 1.0), "n0", "n2")          # ARP off, SEQ A off
    tap(b(5, 2.6), "ARP")               # LOOPER
    turn(b(5, 3.0), ALGO, 3, 125)       # TOOLS
    turn(b(5, 3.6), K2, 1)              # REV
    glo(b(6) - 120, "OCTDN")            # an octave down over GLIDE
    tap(b(6, 1.5), "SEQ")               # SEQ A
    presets(b(6, 2.0), 1)
    tap(b(6, 2.5), "EDIT")              # P02: VA, at A's one
    tap(b(6, 3.2), "SEQ")               # SEQ B
    presets(b(6, 3.7), 1)
    tap(b(7, 0.2), "EDIT")              # P03: VB
    tap(b(7, 0.7), "EDIT")              # B on: at A's one
    for i in range(4):
        tap(b(7, 1.2 + 0.5 * i), "FX")
    turn(b(7, 3.1), ALGO, 2, 125)       # MORE
    turn(b(7, 3.5), K1, 30, 70)         # SHIMMER 47 %
    turn(b(8, 2.2), ALGO, -1)           # FREEZE
    turn(b(8, 2.6), K1, 1)              # FREEZE ON
    presets(b(8, 3.0), 1)               # U02 VOWEL
    tap(b(8, 3.35), "EDIT")
    tap(b(8, 3.6), "HOME")
    glo(b(9) - 230, "n2")               # A on
    # --- VOICES: the delay up (TIME's D-LEVEL); MOD: LFO 2 on the Reactor's POS, LFO 1 on the loop's SPEED, RADAR on
    # A's notes; the LFOs' RATEs; RADAR on, watched; the loop up two octaves; the glass let go, A and B off
    for i in range(4):
        tap(b(9, 0.5 + 0.4 * i), "FX")  # SPACE, REACTOR, DISTROY, TIME
    turn(b(9, 2.1), K4, 18, 60)         # D-LEVEL 38 -> 56
    for i in range(4):
        tap(b(9, 3.6 + 0.4 * i), "LFO") # LFO 1, LFO 2, RADAR, MOD
    turn(b(10, 1.2), SELECT, 2, 150)    # slot 3
    turn(b(10, 1.8), K1, 5, 100)        # LFO2
    turn(b(10, 2.6), K2, 27, 35)        # R POS
    turn(b(11, 0.0), K3, 23, 60)        # 45 %
    turn(b(11, 1.9), SELECT, 1)         # slot 4
    turn(b(11, 2.3), K1, 4, 100)        # LFO1
    turn(b(11, 2.9), K2, -39, 35)       # LOOP SPEED
    turn(b(12, 0.8), K3, 2, 120)        # 2 %
    turn(b(12, 1.3), SELECT, 1)         # slot 5
    turn(b(12, 1.7), K1, 6, 100)        # RADAR
    turn(b(12, 2.6), K2, -1)            # NOTES
    turn(b(12, 3.0), K3, 15, 60)        # 30 %
    tap(b(13, 0.4), "LFO")              # LFO 1
    turn(b(13, 0.8), K2, 21, 40)        # RATE ~0.5 Hz
    tap(b(13, 2.1), "LFO")              # LFO 2
    turn(b(13, 2.5), K2, 20, 60)        # RATE ~0.1 Hz
    tap(b(14, 0.2), "LFO")              # RADAR
    turn(b(14, 0.6), K1, 10, 110)       # SEARCH 20 %
    turn(b(14, 2.1), K2, -8, 100)       # LENGTH 8
    tap(b(14, 3.4), "EDIT")             # RADAR ON
    tap(b(16, 0.0), "ARP")              # LOOPER (its TOOLS, as left)
    turn(b(16, 0.8), K2, -1)            # REV off
    glo(b(16, 1.6), "OCTUP", "OCTUP", gap=480)   # to its pitch, and on to +12
    tap(b(16, 2.7), "HOME")
    glo(b(16, 3.0), "n9", "n2", "n4", gap=200)   # FREEZE off, A off, B off
    # --- the wall built: DISTROY (U03); BASS (P05) on B, on; the song (S01) on ORBIT, on; RIFF (P04) on A; the arp at
    # random in 16ths; MASTER up; A on at the one
    presets(b(17, 0.0), 1)              # U03 DISTROY
    tap(b(17, 0.4), "EDIT")
    tap(b(17, 1.0), "SEQ")              # SEQ B
    presets(b(17, 1.5), 2)              # P05 BASS
    tap(b(17, 2.2), "EDIT")
    tap(b(17, 2.7), "EDIT")             # B on: at A's one
    tap(b(17, 3.2), "SEQ")              # ORBIT
    presets(b(17, 3.7), 1)
    presets(b(18, 0.0), -1)             # S01
    tap(b(18, 0.4), "EDIT")
    tap(b(18, 0.9), "EDIT")             # ORBIT on: at A's one
    tap(b(18, 1.5), "SEQ")              # SEQ A
    presets(b(18, 2.0), -1)             # P04 RIFF
    tap(b(18, 2.5), "EDIT")
    tap(b(18, 3.2), "ARP")              # (LOOPER, the one it showed last)
    tap(b(18, 3.6), "ARP")              # ARP
    turn(b(19, 0.0), K1, 1)             # RND
    turn(b(19, 0.5), K2, -3, 150)       # 1/16
    turn(b(19, 1.2), K4, -7, 130)       # GATE 35
    tap(b(19, 2.2), "EDIT")             # ARP ON
    for i, k in enumerate(("n12", "n15", "n19")):
        hold(b(19, 3.0) + i * 15, b(19, 3.6), k)   # Fm, held
    tap(b(20, 2.0), "HOME")
    glo(b(21) - 230, "n2")              # A on
    # --- the wall: BREAK, BODY (MORE), the top band CRUSHed and driven
    turn(b(21, 1.5), K3, 40, 60)        # BREAK, moderate
    turn(b(22, 0.6), ALGO, 1)           # MORE
    turn(b(22, 1.2), K1, 55, 60)        # BODY
    for i in range(3):
        tap(b(24, 1.0 + 0.4 * i), "FX") # (TIME,) SPACE, REACTOR, DISTROY
    tap(b(24, 2.2), "FX")
    turn(b(24, 2.7), SELECT, 3, 150)    # band 4, the top
    turn(b(25, 0.0), K1, 2, 200)        # HARD -> FOLD -> CRUSH
    turn(b(25, 1.0), K2, 48, 60)        # its DRIVE
    tap(b(26, 1.2), "HOME")
    glo(b(26, 2.0), "n0")               # ARP off
    # --- FREEZE: the plate frozen as the wall stands, the rest off; the loop falls; BEACON (U04), one C, its echoes up;
    # the loop's two rounds two octaves down, whole (bars 30-32 and 32-34: its head on the grid), then LOOP off in the
    # last round's gap (2026-12-05, the user: faded out over its round, it stopped before the round was through);
    # PLAY off; FREEZE let go, MASTER down
    glo(b(27) - 200, "n9", "n2", "n4", "n6", "n5", gap=240)
    tap(b(27, 2.5), "ARP")              # ARP
    tap(b(27, 2.9), "ARP")              # LOOPER (TOOLS)
    turn(b(27, 3.4), ALGO, -3, 125)     # its LOOPER layer
    glo(b(28, 0.0), "OCTDN")
    glo(b(28, 1.0), "OCTDN")
    presets(b(28, 2.0), 1)              # U04 BEACON
    tap(b(28, 2.4), "EDIT")
    hold(b(29), b(31), "n19")           # C5
    tap(b(29, 0.6), "FX")               # DISTROY
    tap(b(29, 1.0), "FX")               # TIME
    turn(b(29, 1.5), K2, 15, 85)        # FDBK
    tap(b(30, 1.0), "ARP")              # LOOPER
    turn(b(34) - 120, K1, -1)           # LOOP OFF: the second round through (its last note let go, in its gap)
    tap(b(34, 0.6), "PLAY")             # stop
    tap(b(34, 1.5), "HOME")
    glo(b(35) - 150, "n9")              # FREEZE off
    # MASTER (the pot: 900 as fm1-live starts): low for the glass, full for the wall, BEACON a little under
    def pot(t0, t1, v0, v1, steps):
        for i in range(steps + 1):
            EVENTS.append((round(t0 + (t1 - t0) * i / steps), f"pot:{round(v0 + (v1 - v0) * i / steps)}"))
    pot(1000, 1100, 900, 750, 1)
    pot(b(19), b(21), 750, 1023, 20)
    pot(b(28, 2), b(29), 1023, 933, 6)
    pot(b(35), b(37), 933, 0, 30)


{"riff": riff, "a": calm_a, "b": calm_b, "singularity": singularity,
 "singularity_live": singularity_live}[TAKE]()

def keys():
    return ",".join(f"{t}:{what}" for t, what in sorted(EVENTS, key=lambda e: e[0]))


if __name__ == "__main__":
    if sys.argv[1:] == ["keys"]:
        print(keys())
    elif sys.argv[1:] == ["end"]:
        print(END)
    elif sys.argv[1:] == ["poster"]:
        print(POSTER)
    elif sys.argv[1:] == ["flash"]:
        print(FLASH)
    else:
        sys.exit(__doc__)
