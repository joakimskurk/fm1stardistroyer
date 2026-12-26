<p align="center">
  <img src="docs/readme/banner.png" width="880" alt="/// STAR DISTROYER">
</p>

<p align="center"><i>Metal in the void. Incomprehensible distances. Shattered destinies. Collapsing structures. Signals without receivers. Echoes of a distant past, suspended somewhere between destruction and beauty.</i></p>

<p align="center">
  <b>A starship FM synth for the M-VAVE FM-1.</b><br>
  Four banks of oscillators on an X/Y nav field · a morphing resonator · multiband destruction · delay and room
</p>

<p align="center">
  <img alt="M-VAVE FM-1 firmware" src="https://img.shields.io/badge/M--VAVE_FM--1-firmware-EB1C1C?style=flat-square&labelColor=06080C">
  <img alt="Status: a beta" src="https://img.shields.io/badge/status-beta-CDE6F0?style=flat-square&labelColor=06080C">
  <img alt="Built on Dinghy 0.5" src="https://img.shields.io/badge/built_on-Dinghy_0.5-546874?style=flat-square&labelColor=06080C">
  <img alt="Licence GPL-3.0" src="https://img.shields.io/badge/licence-GPL--3.0-546874?style=flat-square&labelColor=06080C">
</p>

<p align="center">
  <a href="https://joakimskurk.github.io/fm1stardistroyer/#install"><img src="https://img.shields.io/badge/install-from_the_browser-EB1C1C?style=for-the-badge&labelColor=06080C" alt="Install from the browser"></a>
  <a href="https://thefirmwarehub.com/firmware/stardistroyer/"><img src="https://img.shields.io/badge/install-The_Firmware_Hub-EB1C1C?style=for-the-badge&labelColor=06080C" alt="Install on The Firmware Hub"></a>
  <a href="https://joakimskurk.github.io/fm1stardistroyer/#try"><img src="https://img.shields.io/badge/play-without_an_FM--1-CDE6F0?style=for-the-badge&labelColor=06080C" alt="Play it in the browser"></a>
  <a href="https://joakimskurk.github.io/fm1stardistroyer/#hear"><img src="https://img.shields.io/badge/hear-the_demos-546874?style=for-the-badge&labelColor=06080C" alt="Hear the demos"></a>
  <a href="https://joakimskurk.github.io/fm1stardistroyer/cheat.html"><img src="https://img.shields.io/badge/cheat-sheet-546874?style=for-the-badge&labelColor=06080C" alt="The cheat sheet"></a>
</p>

<p align="center">
  <a href="https://joakimskurk.github.io/fm1stardistroyer/"><b>The page: hear it, play it in the browser, and install it →</b></a>
  <br><a href="docs/video/stardistroyer.mp4">SINGULARITY played by hand, as a video</a>
</p>

<p align="center">
  <img src="docs/readme/screen_splash.png" width="256" alt="The splash: the logo, stars streaming past and one shooting across">
  <img src="docs/readme/screen_nav.png" width="256" alt="NAV: the X/Y diamond, the bank's four oscillators, their routing to OUT">
  <img src="docs/readme/screen_radar.png" width="256" alt="RADAR: its loop as a large scope, each step a blip round it and the sweep where it is, and its bits as a matrix of lamps">
</p>

Star Distroyer turns the FM-1 into one instrument with four engines in a row. A **voice** of sixteen oscillators,
morphed across an X/Y field; a **Reactor** of four resonators that sweep through vowels, chords and combs; **DISTROY**,
which splits the sound into four bands and wrecks each its own way; and **TIME** and **SPACE**, a delay and a looper
feeding a plate. Around them
are a modulation matrix with RADAR (a loop of random steps), six macros, a two-track step sequencer with segments, and an
arpeggiator. 30 patches come with it, and 32 places of your own.

> **Status:** beta, tested on the FM-1 ([releases](https://github.com/joakimskurk/fm1stardistroyer/releases)).
> Install it only if you are ready to take the way back (Install, below). Saves may change before 1.0.
> Found a bug, or tried it on your FM-1? Tell me in [Issues](https://github.com/joakimskurk/fm1stardistroyer/issues).

<p align="center">
  <img src="docs/readme/chain.svg" width="880" alt="The signal chain: KEYS and MIDI, SEQ A and B, and ARP play the voices; VOICE into REACTOR into DISTROY into TIME and SPACE, to the stereo out; the modulation matrix with RADAR and six macros reach every engine">
</p>

## <img src="docs/readme/slash.png" height="14" alt=""> The sound

<table>
<tr>
<td width="264" valign="top"><img src="docs/readme/screen_nav.png" width="256" alt="NAV"></td>
<td valign="top">

**VOICE**: four banks of four oscillators.
- Each oscillator is a harmonic 1–32 of the note with a fine tune, and a carrier or a modulator (series or
  parallel), read left to right.
- **XM** sets the FM, **WARP** turns sine → triangle → saw → pulse, **FOLD** folds, **DETUNE** spreads.
- The **NAV** X/Y blends the four banks (MONO); in DUO a note takes the two X/Y is nearest, in POLY the one.
- NAV's layers (ALGORITHM): **X/Y** (X, Y, WIDTH, ROUND) · **BANK** (ROUTING, HARM, LEVEL, FINE of the oscillator
  SELECT is on, A1 to D4) · **TONE** (XM, WARP, FOLD, DETUNE) · **COURSE** (the point's X, Y and TIME on to the next;
  SELECT or K4 the point) · **TOOLS** (GEN). An oscillator at LEVEL 0 is off; LEVEL opens it.
- **COURSE** travels four points: EDIT on NAV turns it **ON** (from each note, once round, held on the last), **LOOP**
  (round and round on its own, back to the first; a note does not start it again, PLAY does, in time with the
  sequencer) or OFF. A patch without points starts round the square, 1.5 s a leg. **ROUND** sets one round: **FREE** (the points' own times) or ½, 1, 2, 4, 8, 16 or 32 bars at the tempo
  (or a MIDI clock's), the legs keeping their shares. While COURSE runs it moves X/Y, so X and Y are grey.
- Harmonic generators re-roll the bank (GEN on NAV's TOOLS): ALL, ODD, RND, CLUST, 14 chords, CPY, from a list as the
  knob turns, each with the harmonics it sets; an oscillator at 0 opens, so a chord sounds as a chord.
- **ROUTING always plays**: each turn starts from the bank as the list found it (turn back and it is as it was);
  the carriers keep its loudness (one carrier where there were four plays as loud, one at 0 gets its share),
  a modulator at 0 opens at 30, and XM at 0 comes up to 30 when there are modulators to hear (the screen says so);
  turned back, XM is back where it was too, while nothing else has changed the bank.
- NAV's picture shows what sounds. On the left the field, the picture's whole height, as a scope: its edges bearing
  scales, X and Y read out in its corners, X/Y a reticle with a short trail, COURSE's points and its way with arrows,
  the banks' mix (POLY: the quarter of the bank the next note gets); A to D beacons on its corners, lit red in play,
  an outline if they can sound, dark if silent, the edited one framed, a lamp by each a voice playing it. On the
  right the edited bank's four oscillators as rows (the one SELECT is on framed): lit when they are heard, dark when
  they are off or feed nothing; what modulates what as patch cables on their left (S into the next, P into the next
  carrier; the longer further out, so none cross), the carriers bending into a trunk down to /// and **OUT**, a
  slanted tab (lit: the bank sounds; dark red: it would, but is not in play now; out: it is silent). COURSE's layer draws the round as a line in time, a tick a point, where it is
  now in red. ROUTING's list says what each routing leaves heard with the bank's levels (SILENT when none).
- **MONO**, **DUO** or **POLY**, the banks spread by WIDTH round the middle of what sounds (never more than 6 dB to a
  side; a corner's bank alone in the middle), and gentle aliasing tracking up high.

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_reactor.png" width="256" alt="REACTOR"></td>
<td valign="top">

**REACTOR**: a quad morphing resonator after the voice.
- Four filters of one model: BP6, BP12, a variable BPF, KP combs, delay allpasses (AP1) or IIR allpasses (AP2).
- Six stages hold every filter's pitch and level. **POS** moves through them, and **SLEW** jumps or glides.
- A stage clock (forwards, backwards, ping-pong, random) and key tracking. **HARM** snaps the filters to the note's
  harmonics.
- **MIX** keeps the dry voice whole up to the middle, and **LOW** lets the lows pass by. At 0 it is not there.
- A patch without stages starts from six vowels on POS (A, E, EE, AW, OO, ER), so the knobs are heard at once.
- Its layers (ALGORITHM): **REACT** (POS RES SLEW DRIVE), **TONE** (FREQ MODEL DIV MIX), **STAGE**, **F1-F4** and
  **MORE** (TRACK, LOW, and **STAGES**, how many it uses, 1 to 6: POS's whole turn and the stage clock then go through
  those only, at 1 a monosynth's fixed body, nothing to copy).
- **STAGE** edits what each stage holds: it opens on the stage POS is on, the one you hear; SELECT picks another (POS goes there, so you hear it), **K1
  TYPE** puts one of 13 vowels or 18 chords in it from a list (among them MAJ9, MIN11, the dark PHRYG, a CLUSTER and SUS24), **K2 PITCH** moves it, **K3 WIDTH** spreads or closes
  it, **K4 LEVEL**; **F1-F4** its four filters one by one. The keys play all the while. SAVE keeps it with the patch.
- The picture: the filters as peaks across the frequency range, and under them the six stages as a piano roll, each
  its four filters as notes at their pitch, the one playing red; a stage not in use is a dotted frame.

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_distroy.png" width="256" alt="DISTROY"></td>
<td valign="top">

**DISTROY**: multiband destruction.
- Four bands, LOW, LO-MID, HI-MID and TOP (LR4 or complementary crossovers). SELECT picks one, framed red in the
  picture.
- Its layers (ALGORITHM): **BAND**, the band's **TYPE** (NONE SOFT HARD FOLD CRUSH), **DRIVE**, what the type does
  (**KNEE**, **SPACING** or **DEPTH**) and **LEVEL**; **SHAPE**, its **BIAS**, **PAN**, **DYNAMIC** and **BODY**;
  **MIX**, its **SPLIT** (its upper edge, in Hz), the crossover (**XOVER**), the whole's **MIX** and **AFTER**,
  where it stands: after REACTOR (the default) or after SPACE, last in the chain, so the echoes, the reverb, the
  LOOPER and FREEZE are destroyed too (kept in the patch; about a point more CPU); **LOOP**, the feedback loop's
  FDBK TIME SPREAD TAME.
- Dynamics in each band: **PHAT** lifts quiet parts and tails, **SHARP** spits transients, and **BODY** sets where.
- HI-MID and TOP are shaped at twice the rate, so SOFT, HARD and FOLD up high do not fold back as noise: a HARD
  top at 3 kHz leaves −44 dB of it (−21 at the plain rate; CRUSH keeps its grit on purpose).
- **The levels**: DRIVE shapes the sound and adds only a little level. Turned from 0 to the top, a band grows by
  about +1 to +3 dB, all four together by about +5. The Reactor's DRIVE past 1x and RES on BP6 and BP12 hold back the
  same way. DISTROY's own safety limiter lets go in 0.2 s. The factory patches play at the same loudness as each
  other. Your own saved patches keep their sound: only the knobs' travel is new.
- The picture: the bands on a frequency axis, as tall as their drive, the splits in Hz under them. A patch with no
  bands starts from four that sound (split at 200 Hz, 1.2 kHz and 5 kHz, each SOFT with a little drive).
- A feedback loop (1–20 ms, spread) with **TAME** to darken it, and a safety limiter so it never blows up. It lets
  go when nothing plays, so a driven band (PHAT lifting its quiet tail) cannot keep it ringing after the last note:
  once no voice has sounded for ¾ s, the loop fades out over ⅓ s, back with the next note.

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_space.png" width="256" alt="SPACE"></td>
<td valign="top">

**TIME** and **SPACE**: a delay and a looper into a plate, last in the chain (FX: REACTOR, DISTROY, TIME, SPACE; the looper on ARP, beside the arpeggiator), unless DISTROY's **AFTER** puts it after them.
- **TIME** is the delay: stereo or ping-pong, free (1 ms – 1 s) or on the beat (1/32 … 1/2, triplets, dotted), with
  **FDBK**, **TONE** and **D-LEVEL**; its **MODE** layer: **FREE** or **SYNC**, **PING**-pong, and **LO CUT**:
  OFF, or a highpass from 20 Hz to 2 kHz inside the echoes' loop, so each echo is thinner than the last. Ping-pong
  comes in pairs: an echo on the left, then one as loud on the right. On the beat it stays on the beat: a division
  longer than its 1 s (1/2 under 120 BPM, 1/4D under 90) plays at half, 1/2 as 1/4 and 1/4D as 1/8D. TIME turns red
  and the hint line says what plays. TIME always turns from what plays: up the next longer division that fits, down
  the next shorter, so turning it is always shorter one way and longer the other, never a jump back. A patch without
  a delay starts from SYNC, **PING**-pong, 1/4D, FDBK 45, TONE 39 and D-LEVEL 30.
- The **looper** (its own page, **LOOPER**, ARP's second: **LOOP**, **LENGTH**, **SPEED**, **L-LEVEL**; EDIT arms it; EDIT again, or LOOP's switch on HOME, turns it off with its loop **KEPT** (the top line says KEPT): it fades out and stops recording, but its head goes on round, silent and in time (the window dim on the screen), so it comes back the same loop, where it would have been, when switched on (LOOP turned on while it is off takes the loop it stopped on, in time too); **CLEAR** on its **TOOLS** layer clears it, asked, OCT+ yes, and the delay has its whole line again) records what you hear
  before the reverb, always. **LOOP** (K1, on the first layer) plays its last LENGTH round and round, while the delay goes on with what you
  play over it: a loop layer in the background. Synced, while the sequencer plays, LOOP locks on the beat: pressed a
  little late, the loop ends on the line you just passed and goes on at once; a little early, it waits for the line.
  The bar lines draw it most (a bar long: up to 60 % into the bar it takes the one just passed). **STOP** stops the sequencer, not the loop: it
  plays on, in time on the FM-1's own tempo, and **PLAY** puts its start on the one (a MIDI clock's START and STOP
  too). Taken synced, the sequencer's clock leads it while it plays: a MIDI clock read a little off, or a little drift, is taken back unheard (the loop a few cents faster or slower
  for a moment); a new **TEMPO** while it loops it follows as TOOLS' K4 **TEMPO** says: **BEATS** (first) keeps its
  pitch and takes each of its 16ths again where the new tempo puts it (slower: a little of each 16th's start twice;
  faster: each 16th's end cut), **TAPE** follows as a tape would, its pitch with it, up to two octaves either way
  (SETUP says which as you turn TEMPO under a loop), and **LENGTH** turned while it loops it takes at once, reaching back into what it recorded before LOOP
  (halved till its memory holds it, as LOOP does). To play on over the loop without the sequencer, press
  **STOP**. **SPEED** takes it up to an octave up or down, a semitone a detent (the pitch
  and the length together, as a tape's), and **REV** (TOOLS' K2) plays it backwards, its attacks turned
  into swells, before it loops or while it does. **GLO + OCT−/OCT+** takes it to the next octave, and **GLIDE**
  (TOOLS' K1) is how long a new speed takes (OFF: at once, or 1/32 … 4 bars): an octave lands on the loop's own grid, gliding
  onto its beats and then crossfading into its place, so back at its pitch it plays exactly where it was. It goes
  into the reverb as the synth does (**R-SEND** on its **SEND** layer: how much), and into the delay if you want
  (**D-SEND**), and **FILTER** (SEND's K1) is one knob, a lowpass to the left, a highpass to the right,
  none in the middle, no resonance; fine detents, and the cutoff glides between them (~12 ms), and between the steps
  of RADAR on it. **PAN** (SEND's K4) places the loop, MID a stop on the way across; at L99 or R99 the far side is
  still a quarter (−12 dB), never one side alone. It glides too (~6 ms), so RADAR on it steps the loop round the
  room without a click; its echoes and reverb stay as wide as they were. **SLICE** (its second layer) chooses where in the recording the loop
  plays: **START** moves it back from where LOOP took it, in 16ths with **GRID** on (as it starts) or anywhere with
  GRID off (shown in ms), as far back as the memory holds (red past that); the head crossfades there (~12 ms) and keeps
  its place in the bar. START is a MOD destination too, so RADAR's steps on it chop the loop on the grid. **CHOP**
  (SLICE's K3) does that on one knob: 1 to 16 16ths back, a MOD slot of its own (SOURCE RADAR, DEST
  L-START, up only), heard while RADAR is on (grey while it is off); the matrix's START is always in whole 16ths, so the chops land on the
  grid, GRID on or off. **CLEAR** while the loop plays fades it out first. **EDIT** arms it, at any **L-LEVEL**, 0
  too: take a loop with it silent and fade it in. The picture is a tape running past its head on the right: what it records drawn as it comes, the grid it
  locks to over it (the master's bars, the beats), the LENGTH LOOP takes framed with its ends on that grid; LOOP
  stops the tape and its head runs through the loop, red. With CHOP the frame holds the loop at its START out to as
  far back as CHOP reaches and stands still: the piece a step plays is red in it, the head with it. Armed, it borrows the delay line's second half, which with the RAM's last 24 KB holds 5.1 s, mono at half
  rate in 8 bits (mu-law: a light tape), while the delay keeps the first half, 0.5 s (a longer division plays at half,
  TIME red); let go, the delay has its whole second again. Arming or letting go fades the echoes out and in, the
  line cleared. **LENGTH** is always in time, whatever TIME's MODE: 1/32 … 4 bars of the tempo, so a new patch with
  TIME FREE leaves it as it was. It reaches 4 bars, and turns as TIME does, from what it plays, never past what it
  holds (the end of LOOPER's scale). A loop keeps the level it had when you took it, whatever patch you load over it
  (each patch has its own **TRIM** in the output; the loop keeps its own). Its R-SEND and D-SEND go with it; GLIDE
  follows TIME's MODE, and an octave lands on the loop's grid under any patch. It is the player's, not saved with
  the patch.
- **SPACE** is the reverb, a **plate**: four diffusers into a tank of two branches in a figure of eight, its lines
  gently moving, so a long tail stays alive and never rings metallic. **SIZE** stretches it 0.35–1.75 x (turned, it
  glides there like tape), **DECAY** is its tail, 0.3 s to about 40 s, whatever the SIZE, **TONE** darkens it and
  **R-LEVEL** is how much. The echoes and the loop go into it. A patch without a plate starts from SIZE 91, DECAY 79,
  TONE 48 and R-LEVEL 30.
- **FREEZE** (K1 of SPACE's FREEZE layer) closes the plate's input and holds its tail as it is, for as long as you like; play
  over it, turn K1 back and it dies away. What you play over it goes into a room beside the plate, and so does the
  frozen tail itself: one space for both, ringing as long and as loud as the plate would at that DECAY
  and SIZE. It is the player's, not saved with the patch, and the frozen tail keeps the level it had whatever patch
  you load over it (its TRIM; the new patch's R-LEVEL is still its level); let go, it dies away from
  there, and what you play after goes into the plate as loud as ever. **PITCH** (K2 there)
  takes the frozen tail up or down, up to an octave each way in semitones, without a break; back at 0, or the
  freeze let go, it is the plate's own again. In the matrix it is **FREEZE PITCH**: SEQ A or B there at
  100 % plays the frozen tail as a melody, the track's notes from its root (with PITCH and ORBIT's, two octaves each
  way at most).
- **SHIMMER** (K1 on SPACE's **MORE** layer) sends an octave up of the tail back into it, a little more each pass:
  it climbs and fades, and stays stable at any DECAY.
- **LO CUT** (K2 there) is the reverb's low cut, 20 Hz to 2 kHz, at 200 Hz to start with (an older patch plays as
  it did).
- **Two cores:** the plate (and the looper) run on the FM-1's **second core**, a block of 5.8 ms at a
  time beside the audio, and it takes half of every sub-block of the voices too (banks 3 and 4, two of REACTOR's
  resonators, DISTROY's right channel), the same sound bit for bit: on a real FM-1 an hour of SEQ A and B, ARP,
  the looper and the drums in POLY read 63 % (one core's half, 85). Before it starts, the FM-1's core supplies are raised to where M-VAVE's own firmware keeps them (1.60 V
  and 1.38 V; the boot loader leaves 1.40 and 1.26 V): at the boot loader's, the second core corrupted the first
  core's memory on a real FM-1 within a minute, at M-VAVE's it ran clean, the heaviest playing at 97 %. Every job
  carries a check, and at the first sign of trouble (a misread, a job that does not come back, a fault) the second core is held until the power is off and a **room** plays in the plate's place
  (**ROOM** on SPACE's screen; it has no FREEZE or SHIMMER). **SETUP**'s **CORES** (K2 of its MORE layer) chooses one core from the
  next start: the room, and the supplies left as the boot loader set them. The SMK-37 runs one core.
- **One core left**: the first core alone would read 103 % with everything the second has, a gap in the sound every
  few blocks. So DISTROY's upper bands go to the plain rate (a little more alias at the top) and it fits: 89–90 %,
  no gap. With two cores nothing changes.

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_filter.png" width="256" alt="FILTER"></td>
<td valign="top">

**ENV and FILTER**
- **ENV 1** shapes the level and **ENV 2** the FM amount.
- **TRIG** (ENV's **MORE**: TRIG 1 and TRIG 2; FILTER's MORE: TRIG 3) picks what starts each envelope again while a
  note is held: **NOTE** (only the note, as always), **RADAR** (each 1 of RADAR's pattern), **1/16**, **1/8**,
  **1/4**, **BAR** (on the tempo, stopped too) or **BLAST** (each of its hits). It starts again from where it is, so it never clicks; let the note
  go and it releases as always. With a low SUSTAIN each one is a new attack: ENV 1 on RADAR chops a held chord in
  RADAR's rhythm, ENV 3 on 1/8 gives the filter a hit each eighth. Older patches have NOTE.
- A lowpass on each voice, LP12 or LP24, with **CUTOFF**, **RES**, its own envelope (ENV 3), key and velocity. It is
  on from the start, at 12 kHz, where it is as good as open, so CUTOFF works at once; open it costs nothing (it is
  worked out only once you hear it: CUTOFF lower, or RES, ENV, KEY or VEL).
- **SUB** (ENV's fourth page): one oscillator under the note, for more weight at the bottom.
  **FOLLOWS** (K3) picks what it follows: **A** (while SEQ A plays, its notes only, and the keys REC writes into it;
  stopped, the keys and the ARP too), **B** (SEQ B's), **KEYS** (the keys, and the track REC writes them into),
  **ARP** (the ARP's notes) or **ROOT** (the key's root under the lowest of the keys, SEQ A and the ARP). Under a
  chord it takes the lowest note, with that note's own envelope and glide. It goes in clean after REACTOR, DISTROY
  and SPACE, so the low end stays tight. **SHAPE** (K1) runs from a sine to a triangle, whose overtones carry on small speakers; **OCTAVE** (K2) sets where it sits, from three octaves under the note to three
  over (an octave under unless you turn it; past 4 kHz it drops an octave, so it never folds back); **LEVEL** is on
  K4 (a patch without it: a sine an octave under A, LEVEL 54). EDIT turns it on; it is saved with the patch; playing, it costs too little to measure.

</td>
</tr>
</table>

## <img src="docs/readme/slash.png" height="14" alt=""> Movement

<table>
<tr>
<td width="264" valign="top"><img src="docs/readme/screen_macros.png" width="256" alt="MACROS"></td>
<td valign="top">

**Three macros and the CUTOFF** on HOME, and four more a layer down. For the macros, 0 is the patch as programmed.
- **MUTATE**: the voice's FM, warp, fold and detune.
- **MOVE**: the nav in orbit or jumping on the beat, the Reactor's POS, the width, the cutoff and the FM moved with it.
- **BREAK**: the Reactor's drive and DISTROY's gain, ALT, bias, feedback, fold and warp, the top bands first.
- **CUTOFF** (K4): the synth's own, FILTER's K1 on the front page.
- A macro moves what is on: an engine switched off stays off (BREAK does not bring in DISTROY, nor DROWN TIME or SPACE).
- **MORE** (ALGORITHM): **BODY** (detune, fold, the top down), **AIR** (the top up, warp), **DROWN** (the
  room) each on its own knob, all three at once if you like, and **DARK**: every filter at once, turned up darker:
  the voices' FILTER from where it is set to ~200 Hz, DISTROY's TAME, SPACE's two TONEs, the Reactor an octave. DARK
  is yours, not the patch's: it stays where you left it as patches change, and CLEAR ALL opens it. An older patch
  with MACRO 4 as BODY, AIR or DROWN loads with it on that knob.
- The first time a page opens after power-on, the line at the bottom says what it is for 2.5 s.
- **Switches**: GLO and a key turn things on and off from MACROS, as EDIT on their own pages, all in the lowest
  keys, as the screen has them: on top the chain, FILTER, REACTOR, DISTROY, TIME and SPACE, on the black keys
  F♯3–D♯4; under it, on the white keys F3–F4, two rows: what plays the notes, in the panel's order, ARP, SEQ A,
  SEQ B and ORBIT; then what plays beside them and is done to the sound, **SUB**, **BLAST** (the kick), the LOOPER
  and RADAR (SPACE's **FREEZE** is on its own FREEZE layer). The picture draws each as a panel button (lit red
  on, blinking till the one, an outline off): the chain in its order as a trace to OUT (an engine off: the trace
  dotted round it; DISTROY after SPACE drawn last, and the key under its box takes it), the players in the knobs'
  columns, four a row; with GLO the keys light the same.
- HOME is **MACROS ↔ SETUP**: what you play with and the FM-1's settings. NAV, the voice's oscillators, is the ENV
  button's first page (NAV → FILTER → ENV → SUB).

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_mod.png" width="256" alt="MOD"></td>
<td valign="top">

**The modulation matrix**: twelve slots a patch (an older save loads with slots 9–12 empty), from a source onto a
destination by −99 … +99 %, and each slot's **OFFSET** (K4, −100 … +100 %): at 0 it swings both ways round the value
you set, at +100 % only up from it, at −100 % only down, its reach on that side kept (an older save loads with every
OFFSET at 0). The page is a table: a row a slot, its columns the knobs' (SOURCE, DEST, AMOUNT as a bar, OFFSET), the
slot SELECT picks red and framed, the one the knobs turn; its AMOUNT as a number on the hint line. Eight rows show at a time, moving as
SELECT leaves them, each with its slot's number at the right.
- **Sources:** ENV 1, ENV 2, ENV 3, LFO 1, LFO 2, RADAR, **RADAR 1** (the bit of RADAR's step, a 1 full
  and a 0 none, ~6 ms from one to the other), NAV X, NAV Y, VELOCITY, KEY TRACK, WHEEL (CC 1),
  AFTERTOUCH and RANDOM (each note). The engines feed it too: SEQ A's STEP and SEGMENT, the Reactor's STAGE,
  DISTROY's LOW and TOP BAND, TIME's ECHOES, and **SEQ A** and **SEQ B**: the note the track plays, from
  its key's root; to PITCH, SPACE's FREEZE PITCH or the looper's SPEED at 100 % it follows the notes exactly, a
  semitone a semitone (at 50 % half as far); a track switched OFF still sends the notes its steps would play, so its
  line can move the frozen tail without being heard. SOURCE turns a list as DEST does, each with where it comes from.
- **Destinations:** 117, each named by the page its knob is on and the knob's name there, in the pages' order (and on
  each page its layers' knobs, K1–K4): every knob a modular player would patch. PITCH; NAV (XM …
  WIDTH); SUB (SHAPE, LEVEL); FILTER (CUTOFF, RES, ENV, KEY) and ENV 3; ENV 1 and ENV 2 (ATTACK, DECAY, SUSTAIN,
  RELEASE); REACTOR (POS, RES, SLEW, DRIVE, FREQ, MIX, LOW); DISTROY (DRIVE, all four bands' or each band's; each
  band's ALT, LEVEL and PAN; BIAS, DYNAMIC and BODY on all four; each band's SPLIT: a crossover moved past another goes
  through it, the band between closing and opening again on its other side; and its loop: FDBK, TIME, SPREAD, TAME,
  MIX); TIME (the delay's TIME, FDBK, TONE, D-LEVEL and LO CUT); LOOPER (SPEED, ±12 semitones, free: an LFO on it a
  tape's wobble, the loop's grid following it and taking it back after; from RADAR on the master key's notes from its
  root, as if the loop sat on the root (a held note looped: a second line in the key), through GLIDE;
  START, 64 16ths at a full source, in 16ths with GRID: RADAR there chops the loop; and its L-LEVEL, FILTER, R-SEND,
  D-SEND and PAN); SPACE (SIZE, DECAY, TONE, R-LEVEL, LO CUT; **FREEZE** as a gate, frozen while the sum
  is over half, beside the player's own; **FREEZE PITCH**, the frozen tail's, ±24 semitones at 100 %, whole ones;
  **FREEZE LEVEL**, the frozen tail's level, down only, to silence at −100 %; SHIMMER); LFO 1 and LFO 2 (RATE);
  RADAR (SEARCH, OFFSET); MOD (**AMOUNT 1 … 12**: a slot's AMOUNT moved by another, its whole range at a full source at
  100 %, so a slot at 0 % opened by the wheel is a VCA on the cable); MACROS (MUTATE, MOVE, BREAK, BODY, AIR, DROWN);
  ARP (GATE); SYNTH (VOLUME: the synth's level after its FX, down only; **PAN**: the synth's place, a full source at
  100 % to one side, the far side never under a quarter, gliding ~6 ms; before SPACE, so its echoes and reverb stay
  where each note played: RADAR on it steps the synth from side to side and the room fills behind it); BLAST (B TUNE,
  B DECAY, B PUNCH, B BOOM, B SWEEP, B DRIVE, B LEVEL: B PUNCH and B SWEEP go past the knobs' kick, up to 5
  octaves and a fall of about a second: a zap or a laser from a slot); NOISE (N DECAY, N COLOR, N LEVEL: RADAR on
  N DECAY opens some hats and not others). ORBIT's lanes go everywhere but the slots'
  AMOUNTs (the matrix has run before them). Turning DEST
  brings up the list, as PRESETS does: the page and the knob,
  the one picked in the middle. It plays as it turns and goes after 1.5 s. ORBIT's lanes use the same list. A slot
  from RADAR has one more at its end: **NOTES** (SEQ A's notes moved in the pattern's scale as they play, ±12
  degrees at full, the pattern never rewritten). Where RADAR goes is set here only. A slot from
  **RADAR 1** has six more at its end, each on RADAR's 1s (AMOUNT +) or its 0s (AMOUNT −; K4 **ON** 1
  or 0 turns it), AMOUNT how often (99: every one): **RESTART** (the held notes' three envelopes start again from
  where they are), **NEXT** (the Reactor's stage clock a stage on, in its range and order, its own DIV still counting
  if set), **SEQ A**, **SEQ B** and **ARP** (they play only there, a step off it a rest), and **REPEAT** (the looper
  plays the slice of RADAR's step before again, on and on while it stays there, a stutter; off it, back where the
  loop had come to, in sync). The table says ON 1 or ON 0 in OFFSET's place.
- **Two LFOs:** SINE TRI SAW RAMP SQUARE S&H, free (0.02–40 Hz) or synced (1/16 … 4 bars, from the one at PLAY),
  restarted by a note, or ONE cycle a note, or one cycle struck by the beat: **ON RADAR 1** (an envelope RADAR
  plays), **EACH BAR** or **EACH BEAT** (a ramp down each beat pumps). An LFO's own page is one
  layer: **SHAPE**, **RATE**, **CLOCK** FREE or SYNC, and **CYCLE**, when it starts: LOOPS (it runs on), NOTE
  (restarts each note), ONCE (one cycle a note), or one cycle struck by BLAST, RADAR 1, the BAR or the BEAT (those synced). Where it
  goes is MOD's: a slot with SOURCE LFO 1 or 2; the picture says where the matrix sends it. An LFO never set starts
  synced, a sine a bar, not 0.02 Hz.

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_radar.png" width="256" alt="RADAR"></td>
<td valign="top">

**RADAR**, LFO's third page: a loop of random steps, a modulation source
of the patch. Off until you switch it on.
- A loop of **LENGTH** bits (K2, 2–16, 16 at first) steps on the tempo at its **DIV** (K4, 1/32 … 1/4); DIV turned
  while it plays stays on the beat, its next step on the new division's grid. As each
  bit comes round, **SEARCH** (K1, 2 % a detent) is the chance it flips, the knob saying it: most in the middle
  (50 %), less towards either end, and at both ends **LOCK** in red, the loop held as it is (PLAY starts it from its
  1 again, as it was there: the same pattern after STOP). Turn it towards the
  middle to look for a pattern, then to the nearer end to keep it.
- Its 8 newest bits are the output: a stepped value, every step a new one. **OFFSET** (K3, −100 … +100 %) moves its
  middle, as a MOD slot's OFFSET does, for everything it feeds.
- Where it goes is **MOD**'s: a slot with SOURCE RADAR, to anywhere the matrix goes, or to NOTES; its
  bits as gates and triggers from SOURCE **RADAR 1** (RESTART, NEXT, SEQ A, SEQ B, ARP, REPEAT). To **PITCH** it is quantized first: every voice lands on a note of SEQ A's scale from its key
  (CHROM: whole semitones). The first EDIT, with RADAR sent nowhere yet, takes a free slot to XM at 30 % and says
  which. An older patch has its RADAR DEST moved into a free slot as it loads, sounding as it did.
- The picture, in two: the scope, the full height (down into the hint's row, as big as the room beside the bits
  allows, the hint over its foot only when there is one), its 1 at 12 o'clock, a mark (START plays it from there;
  switched on while the tracks play, it takes its place on the master's grid at once, each step with theirs), each
  place's value a blip held over its arc (further out higher, the dotted ring 0), the lines between the blips drawn,
  no edge ring but its bearings ticked round it, and the sweep turning through each step with a faint trail fading
  behind it, as a real radar's. Beside it, small so the scope leads, the loop's bits as a readout in a frame, its 16 places in four rows from the top left: a 1 a small digit on a dim lamp, a 0 the digit alone, the
  place now red with a pointer at its row, past LENGTH a dot; a bit SEARCH just flipped has a red point until the
  sweep comes round.

</td>
</tr>
</table>

## <img src="docs/readme/slash.png" height="14" alt=""> Playing it

<table>
<tr>
<td width="264" valign="top"><img src="docs/readme/screen_seq.png" width="256" alt="SEQ A"></td>
<td valign="top">

**Two sequencer tracks on one sound**: a melody on A and a bass line on B, one tempo and one PLAY.
- Up to 64 steps: NOTE (or a SLIDE into it), HOLD, TIE, REST or SKIP. Each has velocity, gate (1–100 %: 100 the whole step, up to
  the next), **RATCHET** (2 or 3 hits; on a SLIDE its **SLIDE** time instead, 30 ms up to 1 s) and **PROB**, and
  can hold a chord of up to four notes.
- **HOLD** (TYPE, after NOTE): a chord that goes on from the step before: the notes they share go on
  unstruck, the ones it lacks stop, its new ones start. Hold a chord and change one note, and only that note changes.
- **The picture**: each note a line at its pitch, as long as it sounds, lit where it starts and fading as it is held;
  the step's note ice, a chord's red; behind them the key's notes as faint lanes, its root's brighter. Playing, the
  step that plays is lit and a red line goes through it.
- **ALGORITHM picks what the knobs do**, a row of buttons on the bottom line, the one in use lit: **STEP** (NOTE VEL
  GATE TYPE of the step picked), **MORE** (RATCHET PROB MOVE LENGTH), **TRACK** (LENGTH DIV SWING XPOSE), **PARTS**
  (PARTS REPEAT ORDER LENGTH) and **TOOLS** (RANDOM UNDO CLEAR REC). No key has a job on SEQ: the keys play.
- **SELECT** picks the step, on PARTS the part. Stopped, the step picked sounds (SELECT or its NOTE turned), so you
  hear what you edit.
- **The key** is the master's: GLO + ALGORITHM its scale (MINOR, MAJOR, DORIAN, PHRYG, PENTA−, PENTA+, CHROM, LYDIAN,
  MIXO, HMINOR, PHRDOM, DBLHRM, WHOLE, HIRA and BLUES), **GLO + SELECT its root** (the hint line says SELECT ROOT
  with GLO held). The notes stay as written. An older pattern keeps the key it had (its step 1's note), and writing
  step 1 does not move it.
- **MORE**: the step's RATCHET (a SLIDE's: how long it slides) and PROB, and the note heard there: **MOVE** a step earlier or later and
  **LENGTH**, how many steps it holds (its TIEs). A join stays a join: a note played legato into the next keeps its
  end when it moves, and the note before holds into the step it leaves. It never takes another note's place.
- **PARTS A–F:** up to six parts of the pattern: K1 how many (evenly), and the one SELECT picks (framed, the others
  dim) its REPEAT, ORDER (forwards, reverse, ping-pong, random, or SKIP: left out) and LENGTH; the screen says how
  they play (PLAYS A B<x2 C D).
  The loop keeps to the pattern's LENGTH: repeats play inside it, and when it has played its LENGTH it starts at step 1.
  SETUP's **RESYNC** brings A and B back to step 1 together (the other track at the master's one at first; OFF lets each loop its own LENGTH).
- **TOOLS**: turn **RANDOM** for a new line in the key, a new one each detent (UNDO brings back the line before the
  turn); **UNDO** takes back the last RANDOM, CLEAR, recording or KEEP, or gives back a pattern not saved that a load
  or the song replaced, on its own track (and again: forth); **CLEAR** asks, OCT+ empties
  the track; **REC** says how REC writes: **MONO** (the first, kept) one note a step, a line (a key while another is
  held is the next note, legato), **POLY** (kept) chords and HOLDs (below), and **DUB** adds: a key on a step with a note joins its chord, as far as the voices allow (four notes a step), on
  an empty step it is the note, and nothing is written over.
- **REC** (lit while it is on; REC on any page ends it, and away from SEQ ENV and LFO go to their pages; the line
  under the steps says REC MONO, REC POLY or DUB, STEP or LIVE) records from the keys, and from a MIDI keyboard at its velocity (USB or the TRS jack): stopped, step by
  step (keys held together, a chord, in POLY); playing, into the step nearest where you heard it (the engine runs ~10 ms ahead
  of the speaker; that is taken back, so a note a little early for the next step lands on it, and it sounds once), and
  a key held on past the middle of the next step writes a TIE into it, and so on, and its last step's **GATE** is how long you held it in that step
  (held past it: 100 %, the whole step), so a note is as long as you held it (a key let go a little late writes
  none, and a held key never writes over its own note round the loop). Legato (the next key down while one is held,
  MONO) gives the note before 100 %, up to the next. Each key is timed where the keyboard scan sees it go down and
  up, not where the FM-1 gets round to it, which with every engine on can be 50 ms later. In POLY keys within 70 ms
  of a chord's first are its chord, wherever the step's middle falls; a new key while others are held comes in with them, a **HOLD** (they go on;
  in MONO the next note, legato), and a chord's key let go leaves the rest holding on (a HOLD in the next step).
  A key held from before and let go within 100 ms of the next is a change, not a chord: it leaves the new key's step
  (keys pressed together are never trimmed, so a short chord stays one).
  Play over a wrong note and it is replaced. It writes what you hear: under a transpose
  (GLO's, or ORBIT's XPOSE) a key goes in back by it, so the step plays the note you played.
- **One key, the master's:** its step 1 is the root and its SCALE (GLO + ALGORITHM on its page) the scale; the hint
  line shows it with GLO held (A MINOR). The other track has none of its own: what it plays is pulled to the nearest
  note of the key, and on its page the hint line says whose key it follows (KEY SEQ A).
- **GLO held** transposes a track from the keys, every one of them, taken at its next one: the keys in the
  key are lit, and the root goes to the one you press (the root itself: no transpose). The keys stay as printed
  whatever OCT's octave (OCT is the playing's), and GLO + OCT moves the transpose an octave (to ±24; TRACK's XPOSE
  sets any).
- **The voices** on the bottom line, a box each after MONO, DUO or POLY: lit with who holds it (A, B, R for the
  ARP), an empty frame free for the keys. POLY's four, A A A B: full.
- **IN KEY** (the default): a transpose moves the notes in degrees of the key, and a chord moves tone by tone (C minor
  up a third in C minor: E♭ major); K4 XPOSE and ORBIT's XPOSE count the same, +5 up a fourth in the key, +7 a fifth.
  **SETUP**'s XPOSE switches to **CHROM**: each track as written, transposed in semitones (from C4, every key lit).
- **COLOUR** (on **SETUP**, K4): the screen's accent, red by default, or orange, pink, magenta, violet, blue, cyan
  or green, from a list; the whole screen takes it at once, kept when switched off.
- **MASTER** (on **SETUP**, K3): A or B, the track whose one leads; its tab is underlined. While the master plays, the other track and ORBIT switched on come in at its next
  one, from their step 1 (ON blinks until then); off is at once. ORBIT counts the master's loops (RESYNC sending the
  master back to step 1 starts a new one); the key (IN KEY) is the master's, and RADAR's NOTES stay SEQ A's. The
  other track's RND writes its line in the master's key too (its root and scale are set on the master's page only).
- **RESYNC** (on **SETUP**'s MORE, K1): when the tracks go back to their step 1. **OFF**: each loops its own
  LENGTH, and they come back in step only when a LENGTH changes. **MASTER** (the default): the other track starts again
  from its step 1 at each of the master's ones; the master is never cut. **1**, **2**, **4** or **8 BAR**: both go
  back to step 1 every that many bars (4 beats) from START, so a pattern longer than that is cut, counted on the master's steps (on a dotted DIV, at its first step after
  the bar line). Step 1 is the pattern's beginning, part A with PARTS. A track at the start of a step goes on from
  step 1 as at its loop's end (a TIE, SLIDE or HOLD into step 1 holds on); in the middle of a step, its notes end
  there. The master sent back is at its one: ORBIT counts a loop, and a pattern or song step waiting for the one comes
  in. At the bars BLAST's and NOISE's rows go back with them; at MASTER they keep their own round. ARP, RADAR and the
  looper stay on the grid from START. Kept when switched off; the demos play with OFF.

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_orbit.png" width="256" alt="ORBIT"></td>
<td valign="top">

**ORBIT**, SEQ's third page: the song, a sequencer over the sequencer.
- Up to **16 steps**, one on each white key (with GLO), in two rows of eight. Each step lasts **1 to 8 loops** of the
  master (SEQ A unless you choose B); a step changes at its one.
- Each step: **SEQ A** and **SEQ B**, the pattern each plays there (a saved P01–P32, loaded at the one from its step
  1; **--** leaves the track as it plays: your own pattern, your edits), and **LOOPS**. The picture is a
  **timeline**: the song left to right, each step a block as wide as its LOOPS (you see how long each
  part lasts), a row each for SEQ A and SEQ B (the pattern's number in the block where it fits; a line: as it
  plays), the steps' ticks and numbers under them, and under those the transposes and lanes as curves over
  the whole song (held, or with GLIDE a slope to the next step). The step picked is red, a red line shows where the
  song plays now. In PITCH, LANE and MACRO the blocks become a thin strip and their curves come up.
- **The layers** (ALGORITHM, as on every page): **SONG** (the step's SEQ A, SEQ B, LOOPS); **PITCH**: **XPOS A**
  and **XPOS B** (±24), and the **LOOP**'s and the **FREEZE**'s pitch (±12 semitones: the looper over its
  GLIDE, the frozen tail as SPACE's PITCH); **LANE**: **DEST 1**, **LANE 1**, **DEST 2**, **LANE 2**: two free lanes,
  each to its DEST (any matrix destination, a list) and its amount at the step (±100 %); **MACRO** MUTATE, MOVE, BREAK
  and the CUTOFF changed; **SETUP**: LENGTH (1–16), **END** (LOOP, or STOP: PLAY stops after the last step, the red square), **GLIDE**,
  the lanes that glide (JUMP, LANE 1, LANE 2 or BOTH), and **MACROS**, whether the macros do (jump at the step, or
  glide through it to the next). Every value is a change from where you are: 0 changes nothing. EDIT switches ORBIT on and off.
  Older songs keep everything, the pitches 0.
- **A pattern not saved is never lost.** EDIT on ORBIT while SEQ A or B holds one the song would replace asks first:
  OCT+ saves it into the first empty place (the screen says which), OCT− switches ORBIT on as it is. Loading a pattern
  from PRESETS over one asks too (OCT+ loads). If the song still replaces one (edited while it plays), it goes to
  **UNDO** (SEQ's TOOLS, K2) and the screen says so.
- **The step you pick is the one you hear:** SELECT or a white key with GLO (or a knob turned on it) holds ORBIT on
  that step while it plays, so you hear your edit (a pattern at the next one); the same key again, or leaving ORBIT,
  lets it go on, in time, where it would have been.
- **BLAST** (ARP's third page, or GLO + D4 on HOME) is a kick: a sine that falls to its note, an octave under it and
  a click, worked out on the first core. **EDIT** switches it on or off (kept over a restart). **ALGORITHM**'s layers:
  **BODY** TUNE (27.5–110 Hz), DECAY (to about 4 s), PUNCH (how far the pitch falls: up to
  3 octaves), BOOM (one knob over the rest: longer, heavier, harder; the note stays) · **TONE** SWEEP (how fast it falls: within about
  120 ms at most, so the low lands at once), CLICK, DRIVE, SUB ·
  **HIT** RING (the hull ringing
  where it is struck, 50 to 400 ms: a metal's two tones, the first three octaves over the kick's note, so it stays in
  tune with it, FOLLOW too; no tail: the room is R-SEND's), SCATTER (each hit its own angle and point on the hull: a
  steep hit punches harder, a glancing one scrapes; where the hull is thin it rings higher, brighter and longer, where
  it is heavy deeper and shorter, with more SUB (with FOLLOW on, the note stays the track's: only the colour moves);
  an accent comes in straight; at 0 every hit the same; RING at 0 no ring wherever it strikes), DUCK, LEVEL ·
  **SEND** DIST (a copy through DISTROY, and through
  what follows DISTROY in the patch; past its middle the dry kick fades, and at 100 all of the kick goes through
  DISTROY), D-SEND (into TIME's echoes), R-SEND (into SPACE's reverb), PAN · **TRACK** LENGTH, DIV, FIRE, FOLLOW ·
  **STEP** VEL, PITCH, PROB, ROLL. The sends start at 0, so BLAST is dry until you turn them up; up to DIST's middle
  the dry kick stays whole, a send adds the patch's own sound to it (grey while its engine is off; with DISTROY off
  the dry stays whole). **FIRE** picks what strikes it: its own **STEPS**, each **1/4**, each **1/8**, each 1 of
  **RADAR**, or **SEQ A**'s or **SEQ B**'s notes; it plays with PLAY, on the tempo and its swing.
- **LENGTH** and **DIV** (TRACK's K1 and K2, on BLAST and on NOISE, each its own) work as SEQ's do: how many of the 16
  steps play before the row starts again (1–16), and how long a step is (1/64 to 1/2, with triplets and dotted ones). A
  row of 5 or 12 runs against the bar from PLAY on, so the beat keeps shifting; **RESYNC** at 1–8 BAR (SETUP) takes it
  back to step 1 on the bar line, with SEQ A and B. Both are grey while FIRE is not STEPS (1/4, 1/8 and 1/16 stay on
  the bar) and on a linked NOISE.
- **BLAST's steps:** **GLO** + a white key switches its step on or off and picks it (SELECT picks one too, framed in
  the row). The **STEP** layer sets the picked step, as SEQ's steps are set: **VEL** (1–100 %; from 90 an accent:
  louder, more punch; VEL is how high its red bar stands in the row), **PITCH** (−12 to +12 semitones from TUNE), **PROB** (how often it plays: 100 %
  always; under 100 its box is an outline) and **ROLL** (1–4 hits in the step, on the swing: a roll into the next
  one, its bar cut in as many). The STEP layer is grey while FIRE is not STEPS or the step is off.
- **FOLLOW** (TRACK's K4) ties BLAST's pitch to a track, so the kick stays in tune with a bass line: **ROOT A** or
  **ROOT B** plays that track's root, its key as the track plays it now (transposed with GLO + a key on SEQ or
  ORBIT's XPOS, IN KEY as its notes are), **NOTE A** or **NOTE B** the note that track plays at the hit. The octave
  stays nearest TUNE, and a step's PITCH adds to it; BOOM and SCATTER leave the note as it is. **OFF** keeps TUNE.
- **DUCK** (HIT's K3) pulls the synth down under each hit, never the kick: with DIST up it dips what goes into DISTROY before the
  kick joins it, so a kick sent through DISTROY keeps its full hit, and the synth through the chain still makes room.
  A knob turned or a step set while BLAST is on and does not play lets you hear one hit (off, it stays silent).
- **NOISE** (ARP's fourth page) is a burst of noise that plays hat and snare beside the kick, or the kick's own debris.
  **EDIT** switches it on or off (kept over a restart); it plays with BLAST off too. **NOISE** DECAY (8 ms to 0.8 s),
  COLOR (dark, white at the middle, bright), LEVEL, FIRE: short and bright is a hat, longer and darker a snare.
  **FIRE** picks what strikes it: **LINK** (with each of BLAST's hits, through BLAST's sends and PAN, longer where a
  hit scrapes), its own **STEPS**, each **1/8**, each **1/16**, each 1 of **RADAR**, or **SEQ A**'s or **SEQ B**'s
  notes. **SEND** DIST, D-SEND, R-SEND, PAN are its own: a snare in SPACE's reverb while the kick stays dry (grey on
  LINK), and so are **TRACK** LENGTH and DIV. **STEP** sets the step SELECT picks: VEL, DECAY and COLOR (added to the knobs'), ROLL (1–4 hits), so a row
  holds both hats and snares; **GLO** + a white key switches a step on or off. It is one voice: a snare cuts an open
  hat still ringing. DUCK follows BLAST alone. A knob turned while nothing plays lets you hear one hit. A sound made
  when the debris was on BLAST's HIT layer starts linked and plays as it did.
- **The picture**, the same on BLAST and NOISE, is the shield seen face on, a grid of cells with one column over each step
  of the rows below. At rest it is a map of the beat: a red cell for each of the kick's steps, higher for a higher
  PITCH, an outlined cell for each of NOISE's, higher for a brighter COLOR. As a step plays, its own cell is struck: the
  kick a shot from the top and a ring of red cells spreading from where it lands, further and longer with VEL and DECAY,
  its rim lit while RING rings; NOISE a flash of the cell's outline, a snare the cells around it too. SCATTER, FOLLOW
  and B TUNE move where the kick lands. Under it both rows of steps, **B** and **N**: a red bar is a step's VEL, cut in
  as many as its ROLL; past LENGTH a short line; the red line under a row is the step it plays. A row that RADAR or a
  track strikes is hollow, filled where it struck.
- In **MOD**: SOURCE **BLAST** (each hit, its envelope; AMOUNT − ducks what it goes to) and **PUMP** (DUCK's curve,
  rising at each hit), DEST **B TUNE**, **B DECAY**, **B PUNCH**, **B BOOM**, **B SWEEP**, **B DRIVE** and
  **B LEVEL**, **N DECAY**, **N COLOR** and **N LEVEL** (B TUNE from RADAR plays it in the key; B PUNCH and B SWEEP past the knobs' kick: a zap or a laser from
  a slot, the knobs keep it deep at the hit). An envelope's **TRIG** and an LFO's **CYCLE** can be BLAST: they start
  again at each hit. (The older drums' code is kept for the tools: `DINGHY_DEFS=-DSD_DRUMS=1`.)
- **Songs of their own:** PRESETS on ORBIT lists the songs (S01–S16), SAVE there saves one. While it plays, a song
  you load comes in at the master's one. An edit to a pattern the song plays is heard until the song moves on; SAVE
  on SEQ keeps it. (An older save kept ORBIT with SEQ A's patterns: those with something in them are your first
  songs, each playing its pattern on step 1.)

</td>
</tr>
<tr>
<td valign="top"><img src="docs/readme/screen_arp.png" width="256" alt="ARP"></td>
<td valign="top">

**ARP**: UP, DOWN, UP-DN, RND, ORDER, IN (from both ends in), OUT (from the middle out), PEDAL (the
lowest between each) or UPx2 (each twice), over 1–4 octaves, RATE 1/64 … 1/2 (triplets and dotted too), GATE and HOLD (also GLO + SEL, on any page;
with ARP off it holds the keys' own notes), on the tempo. **STOP leaves it playing**: a held list, or the keys held, goes on in time
on the FM-1's own tempo, and **PLAY** puts its first note on the one. While the patterns play, ARP sits on the same grid as them, counted from START and set again by the
master's steps, so a new TEMPO or a MIDI clock's drift never moves it off them: a hand put down just
after a step plays at once and the next note lands on the grid; one put down later waits for the next step. Stopped,
a new hand runs from its key. **REC on ARP keeps what it just played**: the last bar at its RATE becomes a SEQ track's pattern, at
that DIV, so you can save a run you liked after the fact. It goes into SEQ A if A is empty, else into SEQ B if B is;
when both have notes it asks which one to replace, as SAVE asks for a place: ALGO or SELECT picks SEQ A
or SEQ B, OCT+ (or REC again) keeps, OCT− not, and the bar you pressed REC on is the one kept. The bottom line says
where REC goes: KEEP IN A, KEEP IN B, or KEEP A/B? when it will ask. Press REC on the one and you keep the bar that just ended. UNDO on SEQ
takes it back, and SAVE there keeps it.

**The voices are shared by rules.** MONO has 1, DUO 2, POLY 4, and a sound is the same in each: DUO and POLY play
the banks MONO weighs most where X / Y is (at each note), and a note is as loud as in MONO (the voices sharing the
level by how loud each sounds, so a chord is no louder than four voices always were). A playing track takes its widest chord, ARP takes one,
and the keys take the rest. No source cuts another's note. What does not fit is refused with a short message.

The keys remember what is held: in MONO, hold a note, play a second and let it go, and the first sounds again,
legato.

**MIDI clock**, over USB or the TRS jack, leads while it comes (CLK IN AUTO): both tracks, ORBIT, ARP, RADAR, the
synced LFOs and MOVE move by its pulses, so they cannot drift from the other gear, and SPACE's synced echoes take its
tempo. START or CONTINUE plays from step 1 at the next pulse, STOP stops the tracks as STOP does, and the status line shows the clock's tempo
with **CLK**. Without pulses for half a second, the FM-1's own tempo takes over. **SETUP**'s **MIDI** layer:
**CLK IN** AUTO or OFF (a clock not heard), **CLK OUT** ON or OFF, **CH IN** ALL, one channel 1–16, or OFF (the
notes, CC 1 and pressure only from it), **CH OUT** the keys' channel, 1–16 or OFF; a lamp
under each lights as a clock or a note goes by (a note from another channel dim, its channel under it). With two clocks at once (USB and the jack, or two MIDI inputs in the browser), the first
leads until it stops.

**Over USB the FM-1 leads too**, while no clock comes in: it sends a clock (24 a quarter, its TEMPO), START with
PLAY's one and STOP when it stops, and the keys' notes (CH OUT, channel 1 at first). Each pulse leaves as the sound
reaches it, steady to about half a millisecond, so a computer that follows holds the tempo. The FM-1 shows on USB as
**Felucca**, the name its lineage gave it.

**With a computer**, one of the two leads. For the computer to follow, turn on its external sync with Felucca as the
source and MIDI clock as the type (not MTC). For the FM-1 to follow, let the computer send MIDI clock to Felucca
(often called master sync) and leave CLK IN on AUTO. Not both on the same port at once.

</td>
</tr>
</table>

### The controls

Every page is laid out the same, from the top: the patch's line (its name, the key, the master's, as IN KEY
transposes in it, the battery, three bars, and its place, P01 or U01); its button's pages (the current one the red tab, EDIT's lamp and ON /
OFF on the right; a page button brings back the page it showed last, and again the next; HOME always starts at
MACROS, where the FM-1 starts too); K1–K4 in a row like the knobs, each name and value with a bar under it, dark to
lit as it turns (its end red on a knob that turns the sound ugly: DRIVE, FDBK, RES, GAIN), **grey
while it is not heard** (the page's engine off, X/Y while COURSE moves it, an oscillator at 0, SPACE's DECAY, TONE
and SHIMMER while frozen, PITCH while not, SUB at LEVEL 0, an LFO or RADAR no MOD slot uses, a MOD slot's AMOUNT
without SOURCE or DEST, …): a grey knob still sets its value, and a turn says why on the bottom line; the picture, the page's room, 120 rows (SEQ's steps in it); the hint line, **ALGORITHM's row**:
the page's layers as buttons, the one the knobs do lit (where the row is short, the page's other word on the right:
FREEZE's lamp, REC KEEP, OFF; with GLO held on SEQ and ORBIT, what GLO does); the status. Halfway between a
starship's screen and a synth's panel: boxes with soft corners, lamps, scales; red is the patch, where you are, what
is on and what plays. Each picture is an *instrument* that shows the sound as it moves (HUD corners, its readouts in
them) or a *panel* of settings (framed rows, lamps, keys), and what moves is sound: NAV's scope and its oscillators'
circuit, TIME as a sonar of its echoes, SPACE as a bloom and its tail, REACTOR's half dial with its stages and the
filters as peaks, DISTROY's bands as heat columns, FILTER's cutoff as a laser, ENV's stage lit as it plays, MACROS's
engines on one trace to OUT. The key LEDs show what the keys do. The status line: PLAY's square (red while it plays), the tempo (**CLK** while a MIDI clock
leads), the octave and MONO, DUO or POLY (always) with who holds the voices (**A** and **B** the tracks, **R** the ARP, **-**
the keys). The CPU is on SETUP.

| Control | What it does |
| --- | --- |
| **HOME** | MACROS (MUTATE MOVE BREAK CUTOFF; MORE: BODY AIR DROWN DARK; GLO + F♯3–D♯4 the chain's switches, GLO + F3–F4 ARP SEQ A SEQ B ORBIT, then SUB BLAST LOOPER RADAR, drawn as those keys with their lamps) → SETUP (TEMPO, XPOSE IN KEY or CHROM, MASTER A or B, COLOUR: one knob each, kept, each knob's choices drawn as buttons under its name, the lit one the setting; MORE: **RESYNC**, when SEQ A and B go back to their step 1: OFF, MASTER (the other track at the master's one) or every 1, 2, 4 or 8 BAR (MASTER the default), CORES 2 or 1, from the next start, and **CLICK**, a metronome: OFF, REC (while SEQ records) or PLAY (whenever it plays), a tick a beat and a higher one on the bar's one, after the whole sound (never in the looper or the FX), drawn the same; **MIDI**: CLK IN AUTO or OFF, CLK OUT ON or OFF, CH IN ALL, 1–16 or OFF, CH OUT 1–16 or OFF, a lamp under each for what goes by; TOOLS: the **DEMOS**, played on the FM-1 itself (K1 DEMO 1, SINGULARITY; K2 DEMO 2, ARMADA; then OCT+; any key or knob stops it, and your sound, patterns and song come back), K3 **CLEAR**, a start from scratch: SEQ A, B and ORBIT empty, the MOD slots, RADAR, the macros and COURSE back to none, ARP, the looper and FREEZE off, OCT+ yes, the sound itself kept; the CPU in a strip of its own under them, a lamp for each core (the second red if it gave up: the reverb then the room's), the worst since the start (a mark on the gauge, **MAX** under it) and, in red, **GAP** n if the sound ever broke up (an audio interrupt past its time: a click), on MORE the battery's volts). From 90 % the top line warns: **CPU 96%** in red in the patch number's place, blinking from 100 % (time to turn something off or SAVE). Past 100 % three times in a row, the sound skips a block (every other one while it stays over) so the panel and the keys still answer, and the screen says **CPU FULL: TURN AN ENGINE OFF**. If it ever freezes (the watchdog restarts it 8 s later: wait for that before switching it off) or crashes, the start after it says **FREEZE LOGGED** and keeps it in the **freeze log**, in the flash (the last 16): **SELECT** on SETUP (or TOOLS' K4 LOG) shows them, the newest first, each the time since the start, PLAY or REC, GLO latched, the page (on SEQ its track and layer), the CPU, where the main loop stood and where it was stuck (the PCs the sound interrupted once it had stood a second), and the last 24 buttons, keys and knobs before it, the newest first: a photo of it says what stopped (`build/fm1_diag -l` reads them over USB) |
| **FX** | REACTOR → DISTROY → TIME → SPACE: the chain in its order (the delay into the reverb); DISTROY's AFTER SPACE: REACTOR → TIME → SPACE → DISTROY |
| **ENV** | NAV → FILTER → ENV → SUB: the voice in its order, the filter before the amp. SUB joins after the effects, clean |
| **LFO** | LFO 1 → LFO 2 → RADAR → MOD (SELECT: SLOT 1 … 12) |
| **ARP** | ARP → LOOPER → BLAST → NOISE: the arpeggiator, the looper, the kick and the hats, what plays beside the keys (not saved in the patch) |
| **SEQ** | SEQ A → SEQ B → ORBIT |
| **K1–K4** | the four values in the row on top; on the FM-1 a fast turn goes further (slow, a step a detent; a fast spin crosses a level, an amount or the cutoff in about a turn), a list, a note or a semitone still one a detent |
| **GLO** | what the keys do instead of playing (no knob layers), only on SEQ, ORBIT, BLAST, NOISE, MACROS and LOOPER (there GLO + OCT the loop's octave; elsewhere it neither latches nor lights): held, or a tap latches it (GLO lit) and a tap again, or a page button, lets it go; on SEQ, the keys transpose the track, in the master's key, the keys in it lit, OCT moves it an octave, ALGORITHM the scale, SELECT the root; on ORBIT, BLAST and NOISE the white keys the steps; on MACROS the switches |
| **ALGORITHM** | **the knobs' layer**, on every page, a row of buttons on the bottom line, the one in use lit: the first the page's main four, **MORE** the rest of its settings, **TOOLS** what acts and its switches; each page keeps its own. NAV X/Y BANK TONE COURSE TOOLS · REACTOR REACT TONE STAGE F1-F4 MORE · DISTROY BAND SHAPE MIX LOOP · TIME DELAY MODE · SPACE PLATE FREEZE MORE · FILTER FILTER ENV 3 MORE · ENV ENV 1 ENV 2 · LFO LFO MODE · ARP ARP TOOLS · LOOPER LOOPER SLICE SEND TOOLS · SEQ STEP MORE TRACK PARTS TOOLS · ORBIT SONG PITCH LANE MACRO SETUP · MACROS MACROS MACRO 4 · SETUP SETUP MORE TOOLS (SUB, RADAR and MOD have one) |
| **EDIT** | ON / OFF of what the page shows: COURSE (OFF, ON, LOOP), REACTOR, DISTROY, SPACE, TIME, LOOPER (armed), FILTER, SUB, ARP, a track, ORBIT, RADAR (a track or ORBIT, while the master plays: in at its one). EDIT is the switch, or GLO + its key on MACROS: no knob, macro or MOD slot turns anything on or off, and a level at 0 is on and silent. Off, the knobs are grey, still set it and show what it starts from when switched on, and the hint line says OFF where the row leaves room (not on SEQ and ORBIT, where you write a part while it is off). A factory patch or an older save with an engine at level 0 loads with it off and a level ready, sounding the same |
| **PRESETS** | the patch (on SEQ the pattern, on ORBIT the song; the list says PATCHES, PATTERNS or SONGS): a list as it turns, the sound as it is; **EDIT** or **OCT+** loads, **OCT−** or HOME not now. One turn left of P01 is **NEW · INIT**: one sine on A1, every engine and FX off, a place to start; it shows NEW where the place is, and SAVE puts it in an empty one. A red lamp before the place (P01) means the sound has changed since it was loaded or saved. A pattern or a song loaded while it plays comes in at the one, from its step 1 (the hint line blinks P02: AT THE ONE till then) |
| **SELECT** · **SEL** (SCALE on the SMK-37) | which one, where a page has them in a row: SEQ's step (PARTS: the part), ORBIT's step, REACTOR's stage (STAGE, F1-F4), DISTROY's band, NAV's oscillator (A1 to D4; COURSE: its point), MOD's slot, SETUP's freeze log, SAVE's place · MONO → DUO → POLY. **GLO + SEL** (GLO held) is **HOLD**: the notes go on after you lift the keys, and the next key once every key is up starts a new hand; with ARP on it holds ARP's notes (the same switch as ARP's TOOLS HOLD). The status line says HOLD while it is on |
| **PLAY** · **REC** · **SAVE** | the sequencer (**STOP** stops SEQ A, SEQ B and ORBIT only: the loop, ARP, HOLD and RADAR play on in time, and PLAY puts them on the one) · recording · a place of your own (32 patches, 32 patterns, 16 songs). **GLO + SAVE** (GLO held) is **COMPARE**: the saved sound is heard (the place says SAVED, blinking) while yours is kept; GLO + SAVE again, OCT−, or any knob turned, and yours is back; **OCT+** keeps the saved one. **GLO + PLAY** (GLO held) is **PANIC**: it stops everything: the tracks stop, every voice goes out, ARP's held list and what HOLD holds are let go, LOOP and the LOOPER go off (its loop kept), FREEZE off, and the echoes and the reverb fade out and empty in about a second; the sound itself stays as it is. SAVE: it plays on, and the save goes into the flash at once (playing, the sound holds a moment while it writes); the settings go with it, so the next start has the patch and pattern saved. What you play is also kept as you go, saved or not: switched off (or restarted), the FM-1 starts as you left it, the patch as the knobs left it (its place's saved one stays COMPARE's), SEQ A and SEQ B, ORBIT's song, the tempo and the settings, ARP and the tracks on or off; written a couple of seconds after the last change, while it plays without a pause in the sound. The looper's recording and FREEZE are the moment's: not kept. The flash keeps each save twice and writes over the older one: switched off (or restarted) in the middle of a save, the FM-1 starts with the save before it. Each save is read back; one the flash did not take says **SAVE FAILED** |
| **OCT−** · **OCT+** | the keys' octave, −3 to +3 (F0 to G8), on every page (on SEQ, GLO + OCT the transpose's; on LOOPER, the loop's); to a question (the list, SAVE, CLEAR) **OCT+** is yes and **OCT−** no |
| **The keys** | play, on every page (on SEQ and ORBIT too: SELECT picks the step, so a line can be tried before REC; there they take the track's voice); on SEQ, with GLO, every key the track's transpose; on ORBIT, with GLO, the white keys its steps (16). No key is a page's tool: those are TOOLS' knobs |
| **MIDI in** | USB or the TRS jack, any channel: notes play as the keys do on every page (into ARP while it is on; REC writes them, at their velocity), CC 1 the WHEEL, channel pressure AFTER, and a clock |
| **MIDI out** | USB: the keys' notes, and while no clock comes in, a clock, START and STOP (the FM-1's TEMPO and PLAY) |
| **MASTER** | the volume |

**Watch the CPU.** Everything can run at once: four voices, both tracks, the arp, ORBIT, RADAR, the looper and every
engine, and with all of it on, a big patch can reach the FM-1's limit. From 90 % the top line shows the CPU in red
where the patch number is, blinking from 100 %. Over it, a voice is let go first, then the sound skips a little (a
click): the screen tears for a moment and **CORE OVERLOAD** fills the picture for 3 s with the load, a word to ease
off and what frees the most where you are (CORES 2 if SETUP has one core, DUO for POLY, else the heaviest engine
that is on); it never freezes. To make room, turn an engine off: REACTOR, DISTROY, TIME, SPACE or BLAST (EDIT on its
page, or GLO + its key on HOME). SETUP shows the load on both cores and
the worst since the start.

The whole map is at the top of [`firmware/src/stardistroyer.c`](firmware/src/stardistroyer.c).

## <img src="docs/readme/slash.png" height="14" alt=""> The patches

| | |
|---|---|
| **First** | `DISTROY` `VOYAGE` |
| **Bass** | `GROWL` `GRAVITY` `CHROME` `ABYSS` `NEON` `CORE` |
| **Lead** | `NOVA` `SOLAR` `LASER` `SIGNAL` |
| **Pad** | `AURORA` `NEBULA` `MASS` `OVERTONE` `HORIZON` `CHOIR` `STRINGS` |
| **Pluck** | `STARDUST` `CIRCUIT` `PLUCKS` `PULSAR` |
| **Film** | `BRAAM` `COLOSSUS` `RISER` `DRONE` `TICKER` `WARP` |
| **Last** | `SKURK` |

DISTROY is the one it starts on: everything at once.

The sixteen below each have four banks of their own and move inside the note: COURSE and the envelopes carry them
from bank to bank, the Reactor sweeps, and the hands play them (the wheel, aftertouch and velocity each have a job).
They snap at the attack, have grit in the mids, and none steps on the beat by itself: MOVE and RADAR give steps
when you want them. SIGNAL, NEON, STARDUST, CIRCUIT and TICKER have RADAR on, so their timbre steps in a pattern
on the tempo, played or sequenced.
- **GRAVITY:** the growl bass. A wobble on the tempo says "yow"; the wheel speeds it up, aftertouch turns it to metal.
- **CHROME:** a rubbery bass: each note goes from a metal ping to a sine in 350 ms, bending down into it; held, it
  slowly glints back toward the ping.
- **ABYSS:** wide and dark: a held note rises, grits and hollows over five seconds.
- **NEON:** the retro bass: soft notes two saws, hard ones a square; in a sequence each 16th gets its own pluck.
- **CORE:** the sub that can growl: aftertouch warms it, the wheel folds it; held, it breathes toward its octave.
- **NOVA:** the bright chord lead, pumping on the quarters.
- **SOLAR:** the soaring, open lead: each note blooms from glass to saws to a buzz; aftertouch bends it up.
- **LASER:** the bright pulse lead: each note chirps, its width drifting.
- **SIGNAL:** the sci-fi lead: FM through four vowels, "wow-yeah" in each note; held, the vowels keep drifting, and
  in a sequence they step on the eighths.
- **MASS:** the fullest pad: saws shining over combs on the octave and the fifth, SUB under, the plate at its
  largest.
- **OVERTONE:** the overtones sing, stepping on the harmonics by themselves, free of the beat.
- **HORIZON:** the warm retro pad, swelling in its filter.
- **CHOIR:** a choir opening from OO to AH as each chord swells.
- **STARDUST:** the wide pluck for arpeggios, with a sparkle at the attack; in an arpeggio each 16th leans toward
  glass or away.
- **CIRCUIT:** a sci-fi blip: metal to sine in 200 ms; in a sequence each blip gets its own snap.
- **PLUCKS:** each note rings out a chord in four combs; aftertouch moves the chord.

The film's five, made the same way:
- **COLOSSUS:** a wall of low brass: each note swells for a second and a half and opens from OO to AH; the wheel
  makes it roar, aftertouch opens it more.
- **RISER:** one held note becomes the build: over four bars it climbs an octave and grows brighter and dirtier, and a
  pulse on the beat speeds up from half notes to 16ths; let go, it falls into the room.
- **DRONE:** one dark note for minutes: it goes round its four banks on its own, half a minute a turn, combs on the
  octave and the fifth drifting under a metal undertone; the wheel opens it, aftertouch gives it edge.
- **TICKER:** the clock under a scene: a short, dry tick for 16ths, the echoes in dotted eighths; velocity brightens
  it, the wheel lets the echoes build; in a sequence each tick gets its own wood or metal.
- **WARP:** the jump: each note falls from two octaves up into itself with a jet's sweep and a phaser; short notes zap,
  long ones land.
- **SKURK**: made by hand on an FM-1 and read off it over USB. An FM stack over three plain banks, the
  Reactor's combs driven hard, and DISTROY last, after SPACE, so the echoes and the reverb are crushed too; velocity
  and aftertouch move it round the nav, the wheel opens the filter.

In POLY each voice keeps the bank it starts on, so the pads begin in their richest bank and move in the filter, the
vowels and the combs; played one note at a time they travel between the banks too. The demos still play the patches
they were made with.

Two patches start from a plain FM sound and carry the Star Distroyer edge: the body stays as it was, only the top
band is destroyed, and something steps on the beat.
- **GROWL:** its top is destroyed in time with its fold; a short room gives it shoulders.
- **AURORA:** a glass pad, a little warped, its top folded to a sheen that takes a new depth each bar and breathes
  slowly.

The patches live in [`firmware/src/sd_patches.h`](firmware/src/sd_patches.h).

### The lab

The lab is Star Distroyer as one window on this computer, the way a software instrument has it: every section of the patch at once, in the order the sound goes, with no pages to turn. NAV's
field to drag between the four banks, the oscillators, VOICE and MACROS; the three envelopes drawn, the filter's curve,
the LFOs; the Reactor's six stages on the pitch; DISTROY's four bands on the spectrum, their splits to drag; TIME with
its echoes and the looper (its loop drawn, the head going round), SPACE, RADAR (its register stepping) and the mod
matrix; then the SEQUENCER (the tempo, the voices, ARP; SEQ A and B, their steps, their segments, the step picked) and
ORBIT's lanes, the firmware's own patterns. The keys are along the bottom (the mouse, the computer's keyboard or a MIDI
keyboard), and the FM-1's own panel opens behind its button: its knobs and the window set the same patch, so each
follows the other.
- **A / B** against the patch as loaded, **UNDO** and **REDO**, **RESET**; a double click puts a control back as
  loaded, and a red dot marks what has changed.
- **KEEP** puts it in a library in this browser; **EXPORT** and **IMPORT** move it as JSON.
- **C** gives it as an entry of `SD_PATCH[]` in `sd_patches.h` (its name goes in `SD_PATCH_NAME[]`).
- **● REC** records the firmware's own frames, as they leave it, to a WAV.

Its sound is the firmware's: the same C, built as WebAssembly. `tests/lab_test.mjs` plays a script through it a
millisecond at a time and through `tests/host.c`, and the two are the same sample for sample; the C it exports
compiles back to the same bytes, for every factory patch and for one with every field at random. It is not on the
site: `tools/lab.sh` builds it from the source as it is into one file, `build/star_distroyer_lab.html` (the firmware,
its worklet, the font and the pictures inside it; nothing fetched), and opens it. The file runs from the disk in
Chrome, Edge or Brave and can be copied anywhere; EXPORT moves a patch between browsers.

### The console

The site's **CONSOLE** (`console/`) shows everything at once on one big screen, as it plays: a ship's
bridge laid out sound first. Across the middle the chain, VOICE (the four banks' oscillators, the ones the nav is
nearest lit) → REACTOR (its stages round a ring, where it is) → DISTROY (the four bands' levels between their splits,
each one's shaper) → TIME (the echoes as they ring, the looper's head round its loop) → SPACE (the plate's tail,
FREEZE and SHIMMER) → OUT (the level and the limiter); NAV's field with the dot and its trail on the left; the macros
and RADAR's scope with its bits on the right; under them SEQ A and B with their playheads, ORBIT's song and ARP's
run, and the matrix: each slot's source, where it goes and what it sends now, the LFOs and the envelopes. The panel
of the page the FM-1 shows is lit red.
- **From an FM-1:** Chrome or Edge on a computer (Web MIDI with SysEx, as the installer), *FM-1 over USB*. The page
  asks each second (`F0 7D 53 44 07 01 F7`) and the FM-1 sends its state 25 times a second while asked
  (`F0 7D 53 44 08 … F7`, `firmware/src/sd_console.h`): from the main loop, never the audio interrupt, each frame
  only when the last has left (a page that stops reading stops it; the FM-1 never waits), under 192 bytes. It only
  reads: nothing is written to the FM-1.
- **Without one:** the player under it, the firmware in the browser, hands over the same frames.
- **Edit**: drag on NAV's field, the macros, DISTROY's bands, the Reactor's ring, TIME and SPACE to set
  the patch now playing, the FM-1's own or the player's (over USB: `F0 7D 53 44 09 <offset> <n> <bytes> F7`, written
  into the patch as a knob does; nothing in the flash until SAVE on the FM-1). **Patch → file** saves the patch now
  playing as a `.sdpatch` (its bytes, its size and its name), **File → patch** puts one back. Both only when the FM-1
  has the same patch layout as the page's firmware (it says its size first: `F0 7D 53 44 0B F7`).

`tests/console_test.mjs` reads the player's frames with the page's own reader (every field, every part), checks that
they follow what plays and that the sound is the same sample for sample with them on.

## <img src="docs/readme/slash.png" height="14" alt=""> Install

The beta is on [GitHub](https://github.com/joakimskurk/fm1stardistroyer/releases): the newest release's `.fwsc`, the FM-1's (the SMK-37's are
not released: not yet tried on one; build them yourself, below). [The page](https://joakimskurk.github.io/fm1stardistroyer/) installs the newest release
from the browser (Chrome or Edge, over USB MIDI), and so does [its card on the FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/stardistroyer/); or build
the package yourself (below) and install it with `tools/fm1_install.py`. Either way, installing it is on you.

1. **Back up your FM-1's flash first**, with M-Flasher or MvaveFM1Unbricker. Star Distroyer saves where the Felucca
   family keeps its data (settings at 0xFC000, patches and patterns from 0x97000). It reads only its own saves, and
   its first SAVE can overwrite another firmware's projects.
2. Install it from [the page](https://joakimskurk.github.io/fm1stardistroyer/#install), or the package over USB:

   ```sh
   pip3 install mido python-rtmidi
   python3 tools/fm1_install.py build/stardistroyer.fwsc     # it asks before it writes
   ```

   Or with [M-Flasher](https://github.com/jvitkauskas/m-flasher) (Windows, macOS, Linux): it puts the FM-1 in its USB
   download mode, saves the whole flash, then installs the `.fwsc` (*Install firmware*), the boot area kept
   ([its guide](https://github.com/jvitkauskas/m-flasher/blob/main/docs/usage.md)).
3. **The way back:** install any firmware from the [FM-1 Firmware Hub](https://thefirmwarehub.com/), or hold **OCT−** while switching on for the USB
   rescue. If even that does not start, the FM-1's own boot ROM still updates over USB
   ([FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter)).

The package accepts both FM-1 flash chips: the first units' Puya P25Q80 (0x856014) and the UC25HQ80 (0xB36014) in
units sold since autumn 2026. It identifies as `FM-1_984`, every build and release (up to 0.4-beta: `FM-1_962XY`,
0.4-beta `FM-1_96204`): an install cut off can be finished, plug in again and press Install.

## <img src="docs/readme/slash.png" height="14" alt=""> Build from source

The toolchain, the JieLi SDK and the host mode are as Dinghy sets them up:
[docs/DINGHY.md](docs/DINGHY.md#2-set-up-once).

```sh
tests/run_sd.sh                              # the engine's tests (also under ASan/UBSan) and the renders
tests/run_host.sh tests/scripts/q1.txt       # the whole firmware on the host: a WAV and the screens
./build.sh                                   # -> build/stardistroyer.fwsc
tools/emu_strict.sh build/stardistroyer.fwsc # the chip's load as the FM-1 has it (fm1-live)
cc -O2 -o build/fm1_diag tools/fm1_diag.c -framework CoreMIDI -framework CoreFoundation
build/fm1_diag -w 250 -o build/diag.txt      # a Mac: what the FM-1 does, read over USB MIDI four times a second
build/fm1_diag -l                            # the freeze log the FM-1 keeps in its flash, the newest first
sh tests/run_tests.sh                        # the update path, the loader, the installer, the flash maps, the
                                             # store's two copies, the button masher
sh web/app/build.sh                          # the player: the firmware as WebAssembly (clang + lld, wasm32)
node tests/web_test.mjs build/web/stardistroyer.wasm   # ... boots, plays, turns pages, saves
tests/run_host.sh tests/scripts/lab.txt && \
  node tests/lab_test.mjs build/web/stardistroyer.wasm build/host/stardistroyer.wav   # the lab: the host's sound
tools/lab.sh                                 # the lab on this computer: one HTML file, built and opened
```

The page's player (`web/app/`) is the same `firmware/src/stardistroyer.c`, built on `web/app/web_host.c` (an FM-1 for
the browser, as `tests/host.c` is one for a computer) instead of the chip: no imports, no C library. It runs in the
page's audio thread (`worklet.js`), its main loop a pass for each millisecond its sound is worth; `player.js` draws
the FM-1's panel around its screen. Without a wasm32 clang here, any Docker image with clang and lld builds it:
`docker run --rm -v "$PWD":/w -w /w IMAGE sh web/app/build.sh`.

`tests/run_sd.sh` also renders the demos into `build/audio/`. Each is played the way one person plays one FM-1: a
stock patch, the app's own controls and the voice rules.
- **DERELICT** (`derelict/`, ~1:41, C minor at 84 BPM): an overture of four themes in four-bar turns, four such
  passes on one FM-1 layered, never more than four at once, with each pass's stem and every gesture in
  `performance.txt`.
- **The song** (`song/`, ~3:25, D minor at 112 BPM).
- **RANGE** (`range/`, ~2:02, A minor at 104 BPM, on the site): the instrument's span in one take, one stem,
  nothing layered and never stopping, on the factory presets as the FM-1 ships them (the other demos keep the set
  they were made with), each playing what it is made for. STARDUST's arp over the hands while MORE's DARK opens;
  GRAVITY's drop (its filter on, SUB, HOME's CUTOFF, MOVE), two bars of it (A, F) looped as the harmony under SIGNAL's
  lead and NOVA's chords in POLY; then the loop let go and COLOSSUS's low brass in open fifths, each chord swelling
  over two bars, ORBIT stepping them (Am F C G Am) with the nav, MOVE and BREAK, RADAR on the FOLD and the top band
  CRUSHed inside them; the wall's plate frozen on its A, SOLAR's E B A over it. The loop is never moved off its
  pitch: on the looper pitch is speed, and a few semitones off it is off the bar too. Every gesture in
  `performance.txt`. (The first RANGE, seven scenes with a stop between each, is in git's history.)
- **CINEMATIC** (`cine/`, ~69 s, D minor at 84 BPM): a cue, eight parts layered as a multitrack, with their stems.
- **FIRST CONTACT** (`contact/`, ~3:35, D minor at 72 BPM): a cue, a signal from far away, a ship that
  answers, a pulse, the contact and what is left. Ten parts layered as a multitrack (`tools/sd_contact.c`), each the
  FM-1's own engine: the synth's patches as the demos keep them, and the drum engine (built with `SD_DRUMS=1`, off in the
  firmware) for the heartbeat, the sonar's pings and the data's bursts.
- **TAPESTRY** (`tapestry/`, ~88 s, D minor at 84 BPM): the looper building the bed. PRISM's falling sixteenths in
  the plate, looped, played backwards and taken down an octave; AURORA's slow line over it, FREEZE and SHIMMER on the
  plate. One pass, every gesture in `performance.txt`, the looper on the FM-1's own memory (armed before LOOP).
- **HELIOPAUSE** (`heliopause/`, ~1:47, E minor at 80 BPM): a cue, ambient for sixteen bars, then a wall, then its
  freeze. Everything the first RANGE played (the nav and its generators, the acid with RADAR on the CUTOFF, the Reactor's vowels,
  the arpeggiator over the chords, DISTROY's riff and macros, RADAR's NOTES, the delay's echoes) in four passes on one
  FM-1 layered, the patches saved wet, the looper as its texture: the bed's last bar held, backwards, an octave down
  under a FREEZE that SHIMMER takes an octave up, an LFO on its SPEED for a tape's wobble, then two octaves up over two
  bars into the wall, and two back down under the wall's frozen plate. Each pass's stem and every gesture in
  `performance.txt`; the looper on the FM-1's own memory, as TAPESTRY's.
- **SINGULARITY** (`singularity/`, ~1:57, F minor at 72 BPM): one take, one stem, nothing layered: one FM-1 at
  full. What sounds over what is the instrument's own: the looper holding a bar of one patch while the next plays,
  FREEZE holding the plate's tail across a patch change, the delay. AURORA's glass chords and arp, looped, backwards,
  an octave down under SHIMMER and FREEZE; VOWEL on SEQ A and B, RADAR's NOTES, LFOs on the Reactor's vowels and the
  loop's SPEED; the loop two octaves up into a wall of DISTROY with all four of POLY's voices busy (SEQ A's riff, SEQ
  B's bass, the arp), ORBIT stepping both, RADAR on the FOLD, BREAK, BODY and CRUSH; then the wall frozen and the
  loop falling. Every gesture in `performance.txt`; the looper on the FM-1's own memory, as TAPESTRY's.
  It is on the FM-1 too, as its first **demo** (SETUP's TOOLS: DEMO 1, then OCT+): the take recorded as what it
  did to the engine, 28 KB of events (`tools/make_demo.sh`), played back sample for sample as rendered here
  (`tests/demo_test.c`), the screen showing what the player does.
- **ARMADA** (`armada/`, ~2:19, D minor rising to E minor at 96 BPM): one take, one stem, nothing layered. One theme
  told three times, then lifted. AURORA's chords under SHIMMER, frozen; DRIVE's D-pedal ostinato, held by the looper
  under all that follows; STRINGS with the theme; VOYAGE's counter-line over the arpeggiator, the FILTER opening; TITAN with the
  theme in octaves, ORBIT stepping both tracks, MOVE and BREAK up; ORBIT's second step taking it all a whole step up, the arp's hand
  with it, MUTATE; the last chord frozen, the looper holding it backwards and an octave down. MASTER from quiet to
  full. Every gesture in `performance.txt`. It is the FM-1's second demo (SETUP: DEMO 2), 33 KB of events, played
  back sample for sample.
- The second cue (`epic/`, its parts layered as engines, with its stems), and the loops of the identity patches.

Screens and banner: `tools/make_readme_art.sh`. The logo comes only from `tools/gen_logo.py`.

## <img src="docs/readme/slash.png" height="14" alt=""> Under the hood

- **Integers only:** fixed point throughout, no float and no 64-bit division in the audio. It renders in 32-frame
  sub-blocks inside the FM-1's audio interrupt, with modulation at the control rate.
- **The reverb has a low cut:** its tail rolls off from about 200 Hz, so it never muddies the low end; the dry
  sound keeps all of it.
- **Headroom:** nothing inside clips hard. Every ceiling a signal can meet (the voice filter, the Reactor's lines,
  DISTROY's sum, SPACE's return and the plate, TIME and the looper) rounds off instead of cutting, the banks' sum
  loses what is under 30 Hz before the FX, and the output its DC. `test_headroom` plays every patch, as made and with
  everything at full, and fails if a ceiling is pushed deep, the output reaches its shoulder, or DC is left.
- **CPU:** the app's own meter (the worst audio interrupt of a second) in fm1-live's realistic mode, which times each
  instruction and the flash cache's misses as the chip does (`tools/emu_strict.sh`; it matched a real FM-1):
  DISTROY's loop 51.7 %, the looper armed 53.6 %, everything at once (POLY with a chord, both tracks, ARP, all FX,
  all eight slots, RADAR and ORBIT) 58.9 %, with the second core taking half of every sub-block (see above). The
  audio's hot code runs from RAM; from the flash on one core it read 98 % (113 % everything at once). On one core,
  the room in the plate's place: DISTROY's loop 79.7 %, the looper with its FILTER and sends 86.7 % (two cores, the
  plate there: 76.7 %). The drums, worked out on the first core each sub-block from the flash, pushed the synth's
  code out of the flash's cache: DISTROY's loop went from 82 % to 111 %. With the second core working out a block of
  them ahead, once a block, with the plate: 79 % without them, 81 % with them; with the second core's half, 57.5 %
  and 58.8 %; with DISTROY's upper bands at twice the rate, 65.8 % and 66.9 %, SINGULARITY at worst 66 %; 68–69 %
  at worst with the drums, POLY and a chord, inside that the first core waiting up to 7–9 % for the second's halves;
  one core left 89–90 % (DISTROY at the plain rate). BLAST, the kick, runs in the RAM code on the first core (its
  values from the knobs and a hit's scatter in the flash, worked out only at a hit or when one moves): at each 1/8
  with DUCK, about 63.7 → 67.5 %; with RING, SCATTER, a linked NOISE and every send up, 69.4 % (most of it DISTROY at work on the kick's lows through
  DIST); with NOISE its own voice at each 1/16, its three sends up, 71.3 %. On this chip a
  branch taken costs about six plain instructions, so the audio's per-frame loops keep the usual way straight
  (`__builtin_expect` in the soft ceiling, a min and a max for a clamp), the plate's half-band read is written out
  tap by tap for both sides, a ramp steps by a shift, not a division, and a buffer is cleared eight words a pass
  (`sd_zero`): together 3 points off the first core (66.3 → 63.3 % with BLAST off). ARMADA played back as the FM-1's demo
  (`DINGHY_DEFS=-DSD_CPU_LOG=1`: the worst of each half second): 81 % at worst in its climax, 88 % for a moment as
  FREEZE comes on over its last chord (the room beside the frozen plate starts: about 10 points, each time). A real
  FM-1 read over USB as it played (`tools/fm1_diag.c`): SIGNAL in POLY, SEQ A and B and the drums 95–104 %, the sound
  breaking up, where the emulator read 66 %; the drums off, 94 → 78 %. Their code, from the flash on the second core
  every block, costs the first core far more on the chip than the emulator shows: they are out of this version
  (SD_DRUMS 0). Dinghy's [rules](docs/RULES.md) ask for under half, because USB, the key scan and the screen need the rest.
- **The output:** a limiter that looks 1.45 ms ahead turns a peak down before it comes, to −1.4 dBFS, so extreme
  modulation, the macros at full or a loud POLY chord never square off; a soft shoulder after it is the last safety.
- **Generated:** the oscillator's laws are tables from `tools/gen_tables.py`.
- **The plans:** [the sound](docs/sd/Star_Distroyer_FM1_Sound_Plan.md) and
  [the sequencer](docs/sd/Star_Distroyer_FM1_Sequencer_Plan.md): the design, what each step decided, the numbers
  now.
- **The platform's docs:** [API](docs/API.md), [rules](docs/RULES.md), [SMK-37](docs/SMK37.md) and
  [make it yours](docs/MAKE-IT-YOURS.md).
- **Departures from Dinghy 0.5's own files:**
  - `assets/logo.svg`, `logo.png`: Dinghy's logo (all rights reserved, not under the GPL) is not in this repository,
    nor in `docs/DINGHY.md`, and neither is its screen's picture (`docs/screen.png`). The JieLi files in the package come with their licence's text, `LICENSES/Apache-2.0.txt`.
  - `firmware/src/gfx.c`: the canvas without a `.pool` section on a macOS host and in the browser.
  - `firmware/src/lcd.c` (Dinghy 0.6.1's fix ported): the FM-1's screen gets M-VAVE's own register values in
    M-VAVE's order at the start (porch, gate, VCOM, the supplies, 60 Hz, both gammas, full brightness), so the newer
    FM-1s (the FM-1/M-VAVE logo under the screen) are not washed out, without reds, or blank; the first units look
    the same.
  - `firmware/src/platform.c`: the timer's USB poll lets the app send its MIDI first (`APP_USB_TICK`: the clock
    in time, the notes through one producer), and nested in a render, when the app says a clock pulse is due
    (`APP_USB_TICK_NOW`), sends it and the MIDI endpoint at once (as the speaker plays it, not at the render's end);
    with `DINGHY_WEB`, the browser's FM-1 (`web/app/web_host.c`) in place of `tests/host.c`;
    the crash screen shows the whole record for 20 s (the guards' causes, SP, the last branches, the second core's
    own), not only the vector, PC and RETS for 8 s; that second core's record is also kept through the restart
    (`fm1_c1_last`, `.noinit`), and `platform_poll` lets the app see a SysEx first (`APP_SYSEX_HOOK`: the
    diagnosis below), before the installer's handshake. At the boot it asks the app how many cores (`APP_CORES`:
    SETUP's CORES) and, for two, raises the core supplies before the second core starts. OCT- for the USB rescue is
    looked for twice (one look alone could miss it on a real FM-1): at power-on, and again once the LCD and
    the inputs are set up as they play, before the second core, the audio and USB; `firmware/src/recovery.c`'s
    `recovery_key` keeps what each look read (`recovery_seen`) for the diagnosis below. `recovery_main` first
    finishes the screen's last transfer (`lcd_sync`): after the second look it found one pending, its SPI reset
    cleared the flag, and the panel's first command waited for it until the watchdog sent the FM-1 to ROM. The
    rescue's screen says why it started: OCT- at the first or the second look, or two starts in a row that ended
    within 30 s, each with how far it came (the screen, the second core, the audio, USB, the app, its loop) and
    what ended it (the next start's reset cause: the watchdog, a restart, the power key), and a crash's PC; each start
    leaves that in `boot_trail` (`.noinit`, 8 bytes), which the FM-1 keeps through restarts and its own off and on.
  - `firmware/hal/fm1_sys.h`: `fm1_supply_stock`, the core supplies (VDC14 and SYSVDD, P3_ANA_CON6 and CON9) raised
    to M-VAVE's own (V15: 7 and 15, 1.60 and 1.38 V, as found by fc79 in the stock firmware,
    [charlesvestal/fm1-x0x#21](https://github.com/charlesvestal/fm1-x0x/issues/21)), VDC14 first, a level each
    100 µs, never lowered; `fm1_supply_read` for the diagnosis; `fm1_clock_read`, the CPU's clock as the boot loader
    leaves it (nothing here writes it), measured at the boot (dependent adds against TIMER4) with its registers read,
    for the diagnosis.
  - `firmware/src/usb.c` (from felucca-bsp and Felucca 1.8.3): `FELUCCA_UAC_MIDI_LAST`, on in
    `platform.c`: the interfaces audio control 0, audio streaming 1, MIDI streaming 2 (Dinghy's MIDI 1, audio
    streaming 2: macOS 13 to 15 then show no USB audio device, MIDI still works; felucca-bsp cd76d43), the
    collection in that order, the endpoints unmoved, bcdDevice 3.A0 (Dinghy's 3.20) so a host reads the new layout;
    and a SETUP that came while a STALL was being cleared is answered in the same pass (it waited for the host's
    timeout: felucca-bsp 3c80360, #28); and MIDI out to a host that does not read (macOS with no app on the port):
    after 50 ms the notes and the clock that wait are dropped, not sent later as a stale burst (felucca-bsp 4649f1e,
    7f86288). The update loader keeps Dinghy's code there, byte for byte.
  - `firmware/hal/fm1_flash_map.h`: a build-time check that both FM-1 flash parts pass.
  - `firmware/hal/fm1_audio.h` (against a pop at every switch-on): the codec's control line PC6 stays low
    through the bring-up, so the codec settles on zeros; `fm1_audio_unmute` lets the output out
    and `platform.c`'s `platform_poll` calls it once, 1 s after the start (the splash is silent); `fm1_audio_stop`
    takes PC6 low again before the DMA stops.
  - The store: `firmware/src/store_io.h` is new, the reads and writes that were `platform.c`'s, each
    save in two copies (the newer number wins, a save goes over the older copy, its header last, then it is read
    back: a cut in the middle leaves one whole; an older save still loads). `firmware/src/store.h` places the
    second copies: slots 5..7 hold slots 0..2's, and three sectors after the slots (0xB7000 on the FM-1, 0xE2000 on
    the SMK-37, in the allow-list) slots 3 and 4's and the settings'; the blobs keep one copy (on the FM-1 they lie in
    the stock firmware's USR area, its patch settings at 0xFA000: Star Distroyer writes none). The SMK-37's owner
    check clears those three sectors too. `tests/store_test.c` is new (the power cut at every step of a save, on a
    simulated flash); `tests/smk_flash_test.c` counts the three sectors. `store.h` also places the
    freeze log, two sectors after the copies (0xBA000 on the FM-1, 0xE5000 on the SMK-37, in the allow-list),
    and the work's ring after it (0xBC000, 24 sectors, on the FM-1; 0xA6000, 8 sectors after the blobs, on the
    SMK-37): `store_io.h`'s `work_*`, a log round the ring: a whole record, then changes (only the 128-byte parts
    that differ from what the flash holds: a knob turned is one), each record's head after its bytes and its magic
    last. The sectors ahead are read at the start and erased while nothing plays, so a record written while it plays
    only programs, a piece at a time between the audio's blocks; while nothing plays a whole record starts the log
    anew and the sectors behind it are erased. `sector_load`'s buffer is the work's record's (`WORK_MAX`).
    `tests/store_test.c` cuts the power at every step of a whole record and of a change too, written at once or in
    pieces, and runs the ring round with the sectors worn alike.
  - `firmware/hal/fm1_irq.h` (the freeze log): `fm1_reti`, the PC an interrupt came in on, read in its
    body (the audio samples it when the main loop has stood a second: where a freeze is stuck).
  - `tests/host.c`: the work's store (`work_*`: one record, the newest); `HOST_POLL_HOOK` and `HOST_BLOCK_HOOK`, a test's own look each millisecond and each block, and
    `HOST_NO_FILES` for a long run without screens or a WAV (`tests/app_fuzz_test.c`, the button masher: random fast
    input on every page under ASan, no hang and no stuck note; three seeds in `tests/run_tests.sh`).
  - `tools/build.py`: the identity FM-1_984 (the SMK-37's SMK-37 Pro_962XY); it assembles `hal/fm1_cpu1.S`, and its check of the RAM code lets
    the second core's loop make its one call, the job, the audio's code in RAM (`.ram_audio`) call as any code, and
    the flash driver's RAM code call its own (a call into `.ram_text` never reaches the flash). It fails a build whose
    RAM code, the audio's aside, names an address in the flash at all (a constant, a table, a branch target): that
    code runs with the flash off, where such a read never ends.
    It fails a build whose audio code (`.ram_audio` and the flash's pinned block, `_sd_hot`) calls or takes the
    address of a function outside those two places, and reports the stacks' sizes.
  - `firmware/app.ld`: the RAM code region runs to 0x01C0B300 (was 0x01C06000), crt0's STATUS right above it, and
    the audio's hot code (`.ram_audio`: the voices, REACTOR, DISTROY, SPACE, the render, the control tick) is linked
    after the second core's loop: from the flash it missed the cache, which both cores share, and the FM-1 read 90 to
    100 %. In the flash, after crt0: memcpy and memset (the RAM code calls them directly, and a call reaches only the
    flash's first KB), then the rest of the audio's flash code (`.text.sd_hot`: the sequencer, the notes, the plate's
    job, the drums, and the interrupts' flash code by name) in 58 KB of its own, then the tables (`.rodata`) before
    the rest of the code, so the flash cache sees the audio at one place whatever else changes. The pool is 2 KB
    longer (0x54800: twelve MOD slots in the saved patches) and the RAM code 13 KB, both from the bottom of the main
    stack, which keeps 8.75 KB (its deepest chain of calls is ~5 KB); what lies between them moves up with them, the
    stacks' tops and NOINIT stay. `tools/build.py` reports the stacks.
  - `firmware/crt0.S`: STATUS, what the boot loader hands over, at app.ld's `_status` (above the RAM code) instead of
    a fixed address the RAM code now covers.
  - Each of these files says at its top that it was changed for Star Distroyer.
  - The second core, from felucca-bsp (MPL-2.0, [LICENSING.md](LICENSING.md)): `firmware/hal/fm1_cpu1.h`,
    `fm1_cpu1.S` and `fm1_cpu1_stop.h` are new. `firmware/app.ld` links its loop (`.c1_text`) into the RAM code;
    `firmware/hal/fm1_flash.h`'s `irq_save` waits for it to be idle before the flash goes off; `fm1_irq.h`'s
    `fm1_fault_c` hands it a fault first; `fm1_sys.h` holds it before a reset or an update; `platform.c` holds it
    first thing at boot and, with `FM1_CPU1`, starts it before the audio. Its idle loop reads a word that holds 0
    and counts what else it reads (`fm1_cpu1_probe`: a misread, the flaw some units have), for the diagnosis.
    Its loop runs from the flash, as its jobs, and its stack, mailbox and probe are in the pool: in RAM, beside the
    audio's code there (`.ram_audio`), it faulted now and then on a real FM-1 (in its own loop, its stack limit and a
    bus read) and the FM-1 crashed; with the audio's code in the flash it ran clean. The flash gate parks it in RAM
    (`fm1_cpu1_park`, the one piece of it in `.c1_text`; `fm1_cpu1_stop.h`'s `fm1_flash_cpu1_park`; whether it
    runs is `C1_CON` bit 1, as felucca-bsp's gate reads it since its #58: bit 3 always reads 0 on an FM-1; the gates
    that waited for it are counted on the USB status page); `fm1_flash.h`'s
    `irq_restore` lets it go and waits till it has left the park, so the next flash transaction a few
    instructions on never reads the park it is leaving and turns the flash off under it). `fm1_flash.h` also marks
    where a transaction stands (`FL_MARK`, through a pointer the app sets: nothing in the loader; the gate's steps
    too, in `irq_save` and `irq_restore`) and says how the gate left the second core (`fl_gate_state`), for the
    freeze log: a start that stood in its read, and a run that stood in a save, say at which step. Its waits for the
    flash cache, the flash controller and each SPI byte give up after 2^17 reads (`fl_cache_idle`, `fl_sfc_idle`,
    `fl_spi_wait`), so a transaction ends with the flash back on and an error the save retries, never a hang with the
    interrupts off; the waits given up are counted (`fl_gaveup`, on the USB status page). Its entry, exit and SPI
    byte code is one copy each in the RAM code, called (`FL_ONE`), not inlined into each transaction (the loader's
    all as they were, byte for byte). Each transaction times how long it holds the interrupts off (`fl_off_us`,
    TIMER4 from `irq_save` to `irq_restore`; nothing in the loader): the work log's pieces while it plays go only
    where that time fits before the audio's next block is due. The debug unit's write limits watch what one writer must never touch (the first core's stacks and the RAM code for the second core and the DMA,
    the second core's stacks for the first and the DMA), each core keeps its whole record at a fault (`fm1_dump`,
    `.noinit`: registers, last branches, causes, whose bus access), and `FM1_CPU1_OFF` says it was never started (the
    app's choice).
  - `firmware/hal/fm1_ram2.h` is new: the RAM2 test build's look for a second RAM bank (it sets nothing up; no
    firmware for the FM-1 is known to use one).
  - `.github/workflows/release.yml`: it also runs on every push to `main`, and publishes the page (`web/`) with the
    player built and tested, and the lab's test; a tag with a suffix (`v0.1-beta`) is a pre-release.

## <img src="docs/readme/slash.png" height="14" alt=""> Credits and licence

Star Distroyer is by [joakimskurk](https://github.com/joakimskurk), inspired by some of my favourite Eurorack modules
and concepts. It is built on
[Dinghy](https://github.com/zvenson/dinghy) by zvenson, which is based on
[Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments), with its platform as
[SLOOP](https://github.com/isod89/sloop-fm1) (isod89) carries it. The logo's letters are
[Orbitron](https://github.com/theleagueof/orbitron) (The League of Moveable Type, SIL Open Font License). Who made
which part is in [LICENSING.md](LICENSING.md).

GPL-3.0-only: you may change and share it, and whoever gets your firmware gets its source. "M-VAVE" and "FM-1"
belong to their owners. Star Distroyer is not made or endorsed by them.
