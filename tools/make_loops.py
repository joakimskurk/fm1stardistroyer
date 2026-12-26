#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Joakim (joakimskurk)
"""The page's moving screens (web/loops/*.webp): the FM-1's own pages as they play, filmed from the host build
(tests/host.c), 240 x 240, lossless, four seconds each: two bars at 120 BPM, so the steps meet where it starts over (ORBIT's twelve: its song once round).

  python3 tools/make_loops.py            (needs Pillow; a C compiler)
  python3 tools/make_loops.py nav seq    (only those)
"""
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "web" / "loops"
FPS, SECS = 25, 4
SEL, ALGO, K1, K2, K3, K4 = 0, 1, 2, 3, 4, 5
FX, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY = 2, 4, 5, 6, 7, 8, 9, 10, 11, 12
WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]   # (the 16 white keys: a row's steps with GLO)


class Script:
    def __init__(self):
        self.t, self.lines, self.films = 1700, [], {}

    def ev(self, what, dt=70):
        self.lines.append(f"{self.t} {what}")
        self.t += dt

    def btn(self, *ids):
        for b in ids:
            self.ev(f"btn {b}")

    def enc(self, e, n):
        while n:                                        # (a turn at a time: a big one is not one event)
            d = max(-40, min(40, n))
            self.ev(f"enc {e} {d}")
            n -= d

    def steps(self, *which):                            # GLO held + the white keys: steps on
        self.ev(f"btndown {GLO}")
        for s in which:
            self.ev(f"keys {1 << WHITE[s - 1]:#x}", 30)
            self.ev("keys 0", 40)
        self.ev(f"btnup {GLO}")

    def film(self, name, settle=1000, secs=SECS):
        self.t += settle
        self.films[name] = [self.t + round(i * 1000 / FPS) for i in range(FPS * secs)]
        for t in self.films[name]:
            self.lines.append(f"{t} shot")
        self.t += secs * 1000 + 100


def play(s):
    s.btn(PLAY)
    s.enc(K1, 30); s.enc(K2, 55); s.enc(K3, 40)         # HOME: MACROS up
    return s


def chain(s):
    play(s)
    for name in ("reactor", "distroy", "", "space"):    # (TIME stands still: its picture is a still)
        s.btn(FX)
        if name:
            s.film(name)


def moves(s):
    play(s).btn(LFO, LFO, LFO, EDIT); s.film("radar", 2500)   # (on: XM moves with it)
    s.btn(SEQ); s.film("seq")
    s.btn(PLAY, ENV, EDIT); s.t += 2500                       # NAV: COURSE on, one note held: it travels
    s.ev("keys 0x1"); s.film("nav", 0)


def players(s):
    s.btn(ARP, EDIT); s.ev("keys 0x891"); s.film("arp", 2500); s.ev("keys 0"); s.btn(EDIT)
    s.btn(HOME); play(s).btn(ARP, ARP, EDIT); s.t += 4000     # LOOPER: a bar of it round
    s.enc(K1, 1); s.enc(K2, 3); s.film("looper", 3000)


def strikes(s):
    play(s).btn(ARP, ARP, ARP, EDIT); s.steps(1, 5, 8, 9, 13, 15)     # BLAST: a beat, each hit its own place
    s.enc(ALGO, 2); s.enc(K1, 40); s.enc(K2, 60); s.enc(ALGO, -2)
    s.btn(ARP, EDIT); s.steps(3, 5, 7, 10, 11, 13, 15, 16)            # NOISE: hats, and the snare on 5 and 13
    s.film("noise", 2000)
    s.btn(ARP, ARP, ARP); s.film("blast", 2000)


def song(s):
    play(s).btn(SEQ, SAVE, SAVE, SEQ)                                 # SEQ A's line P01, SEQ B's RANDOM P02
    s.enc(ALGO, 4); s.enc(K1, 1); s.enc(ALGO, -4); s.btn(SAVE); s.enc(ALGO, 1); s.btn(SAVE)
    s.btn(SEQ, EDIT)                                                  # ORBIT: four steps, transposed
    for a, b, up, loops in ((1, 0, 0, 1), (1, 2, 5, 0), (1, 2, 7, 1), (1, 0, -2, 0)):
        s.enc(K1, a); s.enc(K2, b)
        if loops:
            s.enc(K4, loops)
        if up:
            s.enc(ALGO, 1); s.enc(K1, up); s.enc(K2, up); s.enc(ALGO, -1)
        s.enc(SEL, 1)
    s.enc(SEL, -3)
    s.film("orbit", 2500, 12)


def film(exe, d, part, only):
    """one script on its own host: its screens, then its loops"""
    s = Script()
    part(s)
    s.lines.append(f"{s.t + 100} end")
    name = part.__name__
    (d / f"{name}.txt").write_text("\n".join(sorted(s.lines, key=lambda x: int(x.split()[0]))) + "\n")
    subprocess.run([str(exe), str(d / name), str(d / f"{name}.txt")], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    said = []
    for loop, times in s.films.items():
        if only and loop not in only:
            continue
        fr = [Image.open(d / f"{name}-{t}.ppm").convert("RGB") for t in times]
        out = OUT / f"{loop}.webp"
        fr[0].save(out, save_all=True, append_images=fr[1:], duration=1000 // FPS, loop=0, lossless=True,
                   quality=70, method=4)
        said.append(f"{out.relative_to(ROOT)}: {len(fr)} frames, {out.stat().st_size // 1024} KB")
    return said


def main(only):
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as d, ThreadPoolExecutor(5) as pool:
        d = Path(d)
        exe = d / "host"
        subprocess.run(["cc", "-O2", "-w", "-DDINGHY_HOST", "-DSD_HELP_MS=0", '-DAPP_VER="dev"', "-Ifirmware/hal",
                        "-Ifirmware/src", "-Ifirmware/gen", "-o", str(exe), "firmware/src/stardistroyer.c", "-lm"],
                       cwd=ROOT, check=True)
        for said in pool.map(lambda p: film(exe, d, p, only), (chain, moves, players, strikes, song)):
            print("\n".join(said))
    print(f"loops: {sum(p.stat().st_size for p in OUT.glob('*.webp')) // 1024} KB in all")


if __name__ == "__main__":
    main(set(sys.argv[1:]))
