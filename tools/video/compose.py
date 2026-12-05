#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 joakimskurk
"""The video's frames and sound (tools/video/make_video.sh): fm1-live's take, laid out at 1280 x 720 in the screens'
look (near black, ice-white lines, red accents). The FM-1's screen (each frame, twice its size, pixel for pixel), its
knobs turning and its buttons and keys pressed as the take (tools/video/take.py) did them, their LEDs as fm1-live
measured them between two frames (each LED's share of the time lit: fully lit is 1/11, the matrix's columns), what
is shown as a caption beside it; from take.CARD the end card (the logo, what it is, its page) over the tail. The
sound is the take's own, shifted to the first frame, faded in and out and brought to about -15 LUFS by a gain alone
(its sample peak kept under -1 dBFS: nothing limited or clipped).

  python3 tools/video/compose.py WORK SOUND.raw VERSION OUT.mp4 [POSTER.jpg@MS]
  python3 tools/video/compose.py --sound SOUND.raw OUT.m4a|OUT.wav     the sound alone (to hear a take before its
          video is made): from half a second before take.T0 (the first note) to take.END, faded, -15 LUFS the same way

WORK is fm1-live's FM1_BENCH_FRAMES (lcd_MS.bmp and leds.txt), SOUND its FM1_BENCH_WAV (s16le stereo 44.1 kHz,
ending at take.END). The video starts with the first lit screen. POSTER: the frame nearest MS, also as a picture (the
video's poster on the page). Encodes with ffmpeg when there is one, else build/video/encode (encode.swift, a Mac)."""
import math
import random
import re
import shutil
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.dont_write_bytecode = True                   # (no __pycache__ beside the tools)
import take  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent.parent
W, H, FPS, FS = 1280, 720, 30, 44100
BG, ICE, DIM, LINE, RED = (6, 8, 12), (205, 230, 240), (84, 104, 116), (42, 52, 64), (235, 28, 28)
WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]   # the white keys among the 27, F3..G5
BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25]
ROW1, ROW2 = ["FX", "SCL", "ENV", "LFO", "EDIT", "GLO"], ["HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"]
LED = {"OCTDN": 0, "OCTUP": 1, "FX": 2, "SCL": 3, "ENV": 4, "LFO": 5, "EDIT": 6, "GLO": 7, "HOME": 8, "SAVE": 9,
       "ARP": 10, "SEQ": 11, "PLAY": 12, "REC": 13}
ENC = {0: "SELECT", 1: "ALGO", 6: "PRESETS", 2: "K1", 3: "K2", 4: "K3", 5: "K4"}
SX, SY = 400, 24                                 # the screen, 480 x 480


def font(size, bold=False):
    for path, idx in (("/System/Library/Fonts/Menlo.ttc", 1 if bold else 0),
                      ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono" + ("-Bold" if bold else "") + ".ttf", 0)):
        try:
            return ImageFont.truetype(path, size, index=idx)
        except OSError:
            pass
    return ImageFont.load_default(size)


def spaced(d, xy, text, f, fill, gap=0.0):
    """text with its letters spread (the page's headings: letter-spacing)"""
    x, y = xy
    for ch in text:
        d.text((x, y), ch, font=f, fill=fill)
        x += d.textlength(ch, font=f) + gap
    return x


def wrap(d, text, f, width):
    lines, cur = [], ""
    for word in text.split():
        t = (cur + " " + word).strip()
        if d.textlength(t, font=f) > width and cur:
            lines.append(cur)
            cur = word
        else:
            cur = t
    return lines + ([cur] if cur else [])


def sky():
    bg = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(bg)
    for y in range(H):                           # (a little light from above)
        f = max(0.0, 1 - y / 420)
        d.line([(0, y), (W, y)], fill=tuple(round(BG[i] + (14, 18, 26)[i] * f * 0.6) for i in range(3)))
    rnd = random.Random(7)
    for _ in range(140):                         # (the splash's stars, still)
        x, y, v = rnd.randrange(W), rnd.randrange(H - 200), rnd.choice((40, 60, 90, 130))
        d.point((x, y), fill=(v, v + 8, v + 14))
    return bg


def end_card(version):
    """the last seconds: the logo, what it is, where it is"""
    bg = sky()
    d = ImageDraw.Draw(bg)
    logo = Image.open(ROOT / "docs/readme/logo_line.png").convert("RGBA")
    logo = logo.resize((760, round(logo.height * 760 / logo.width)), Image.LANCZOS)
    bg.paste(logo, ((W - 760) // 2, 250), logo)
    f, fb, fs = font(22), font(22, True), font(16)
    a, b = "A starship FM synth for the ", "M-VAVE FM-1"
    x = (W - d.textlength(a, font=f) - d.textlength(b, font=fb)) / 2
    d.text((x, 344), a, font=f, fill=DIM)
    d.text((x + d.textlength(a, font=f), 344), b, font=fb, fill=ICE)
    u = "joakimskurk.github.io/fm1stardistroyer"
    fu = font(20, True)
    x = (W - d.textlength("/// ", font=fu) - d.textlength(u, font=fu)) / 2
    d.text((x, 410), "///", font=fu, fill=RED)
    d.text((x + d.textlength("/// ", font=fu), 410), u, font=fu, fill=ICE)
    v = f"version {version}"
    d.text(((W - d.textlength(v, font=fs)) / 2, 452), v, font=fs, fill=DIM)
    note = getattr(take, "CARD_NOTE", "")       # (a take's own line under it)
    if note:
        d.text(((W - d.textlength(note, font=fs)) / 2, 486), note, font=fs, fill=DIM)
    return bg


def background(version):
    bg = sky()
    d = ImageDraw.Draw(bg)
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(glow).rectangle([SX - 6, SY - 6, SX + 486, SY + 486], fill=RED + (60,))
    glow = glow.filter(ImageFilter.GaussianBlur(16))
    bg.paste(glow, (0, 0), glow)
    d = ImageDraw.Draw(bg)
    d.rectangle([SX - 4, SY - 4, SX + 483, SY + 483], fill=(0, 0, 0), outline=LINE, width=2)
    for cx, cy, sx, sy in ((SX - 12, SY - 12, 1, 1), (SX + 491, SY - 12, -1, 1), (SX - 12, SY + 491, 1, -1),
                           (SX + 491, SY + 491, -1, -1)):   # (the HUD's corners)
        d.line([(cx, cy), (cx + 22 * sx, cy)], fill=RED, width=3)
        d.line([(cx, cy), (cx, cy + 22 * sy)], fill=RED, width=3)
    logo = Image.open(ROOT / "docs/readme/logo_line.png").convert("RGBA")
    logo = logo.resize((340, round(logo.height * 340 / logo.width)), Image.LANCZOS)
    bg.paste(logo, (30, 44), logo)
    f, fb = font(15), font(15, True)
    d.text((30, 84), "A starship FM synth for the", font=f, fill=DIM)
    d.text((30, 104), "M-VAVE FM-1", font=fb, fill=ICE)
    fs = font(12)
    for i, ln in enumerate(["The FM-1's own screen, sound and", "lights, recorded in the fm1-emu",
                            f"emulator from the {version} package."]):
        d.text((30, 446 + 17 * i), ln, font=fs, fill=DIM)
    return bg


def dial(d, cx, cy, label, angle, hot, f):
    col = RED if hot else DIM
    d.ellipse([cx - 25, cy - 25, cx + 25, cy + 25], fill=(12, 16, 22), outline=col, width=2)
    a = math.radians(angle - 90)
    d.line([(cx + 7 * math.cos(a), cy + 7 * math.sin(a)), (cx + 21 * math.cos(a), cy + 21 * math.sin(a))],
           fill=ICE if hot else (150, 170, 180), width=3)
    tw = d.textlength(label, font=f)
    d.text((cx - tw / 2, cy - 46), label, font=f, fill=ICE if hot else DIM)


def button(d, g, box, label, down, lit, f):
    x0, y0, x1, y1 = box
    dy = 2 if down else 0
    d.rounded_rectangle([x0, y0 + dy, x1, y1 + dy], radius=6, width=2, outline=ICE if down else LINE,
                        fill=ICE if down else (14, 18, 24))
    if lit > 0.05:
        g.rounded_rectangle([x0 - 3, y0 - 3 + dy, x1 + 3, y1 + 3 + dy], radius=8, fill=RED + (round(170 * lit),))
        d.rounded_rectangle([x0 + 6, y0 + 5 + dy, x0 + 16, y0 + 9 + dy], radius=2, fill=(255, 90, 70))
    tw = d.textlength(label, font=f)
    d.text(((x0 + x1 - tw) / 2, y0 + 13 + dy), label, font=f, fill=BG if down else ICE)


def k_weight(x):
    """ITU-R BS.1770's K-weighting at 44.1 kHz (as tools/sd_loud.h): a high shelf +4 dB, a high pass at 38 Hz"""
    A = 10 ** (3.99984385397 / 40)
    w = 2 * math.pi * 1681.9744509555319 / FS
    c, al = math.cos(w), math.sin(w) / (2 * 0.7071752369554193)
    a0 = (A + 1) - (A - 1) * c + 2 * math.sqrt(A) * al
    s = (A * ((A + 1) + (A - 1) * c + 2 * math.sqrt(A) * al) / a0, -2 * A * ((A - 1) + (A + 1) * c) / a0,
         A * ((A + 1) + (A - 1) * c - 2 * math.sqrt(A) * al) / a0, 2 * ((A - 1) - (A + 1) * c) / a0,
         ((A + 1) - (A - 1) * c - 2 * math.sqrt(A) * al) / a0)
    w = 2 * math.pi * 38.13547087613982 / FS
    c, al = math.cos(w), math.sin(w) / (2 * 0.5003270373253953)
    a0 = 1 + al
    hp = ((1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0, -2 * c / a0, (1 - al) / a0)
    out = []
    for ch in x.T:
        for b0, b1, b2, a1, a2 in (s, hp):
            y = np.empty_like(ch)
            z1 = z2 = 0.0
            for i, v in enumerate(ch.tolist()):
                o = b0 * v + z1
                z1 = b1 * v - a1 * o + z2
                z2 = b2 * v - a2 * o
                y[i] = o
            ch = y
        out.append(ch)
    return np.stack(out, axis=1)


def lufs(x):
    """integrated loudness, gated (BS.1770-4: 400 ms blocks, 75 % overlap, -70 LUFS and -10 LU gates)"""
    k = k_weight(x)
    n, hop = int(0.4 * FS), int(0.1 * FS)
    blocks = np.array([(k[i:i + n] ** 2).mean(axis=0).sum() for i in range(0, len(k) - n, hop)])
    lk = -0.691 + 10 * np.log10(blocks + 1e-12)
    g = blocks[lk > -70]
    rel = -0.691 + 10 * np.log10(g.mean()) - 10
    g = blocks[(lk > -70) & (lk > rel)]
    return -0.691 + 10 * np.log10(g.mean())


def the_sound(raw, t0, dur):
    """the take's sound from its ms t0, dur s long, faded in and out, its gain to about -15 LUFS (its sample peak
    under -1 dBFS: a gain alone, nothing limited); each caption's part measured: its level, its quietest second (no
    hole in it) and its share above 5 kHz"""
    x = np.frombuffer(Path(raw).read_bytes(), dtype="<i2").reshape(-1, 2).astype(np.float64) / 32768
    a0 = take.END - len(x) * 1000 / FS          # (the ms of its first sample)
    i0 = round((t0 - a0) * FS / 1000)
    x = np.concatenate([np.zeros((max(0, -i0), 2)), x[max(0, i0):]])[:round(dur * FS)]
    x = np.concatenate([x, np.zeros((round(dur * FS) - len(x), 2))])
    loud = lufs(x) if len(x) > FS else -15.0  # (a few frames, a test: as it is)
    peak = 20 * math.log10(np.abs(x).max() + 1e-12)
    gain = min(-15.0 - loud, -1.0 - peak)
    x *= 10 ** (gain / 20)
    fi, fo = min(round(0.3 * FS), len(x) // 2), min(round(0.9 * FS), len(x) // 2)
    x[:fi] *= np.linspace(0, 1, fi)[:, None]
    x[-fo:] *= np.linspace(1, 0, fo)[:, None]
    print(f"compose: the sound {loud:.1f} LUFS, peak {peak:.1f} dBFS, gain {gain:+.1f} dB -> {loud + gain:.1f} LUFS, "
          f"peak {peak + gain:.1f} dBFS")
    for c in take.CAPTIONS:
        s0, s1 = max(0, round((c[0] - t0) * FS / 1000)), min(len(x), round((c[1] - t0) * FS / 1000))
        if s1 - s0 < FS:
            continue
        y = x[s0:s1]
        sec = [20 * math.log10(math.sqrt((x[i:i + FS] ** 2).mean()) + 1e-12) for i in range(s0, s1 - FS + 1, FS // 2)]
        sp = np.abs(np.fft.rfft(y.mean(axis=1))) ** 2
        hi = sp[np.fft.rfftfreq(len(y), 1 / FS) > 5000].sum() / (sp.sum() + 1e-30)
        print(f"compose:   {c[2]:<16} {20 * math.log10(math.sqrt((y ** 2).mean()) + 1e-12):6.1f} dB RMS, "
              f"its quietest second {min(sec):6.1f}, above 5 kHz {10 * math.log10(hi + 1e-12):6.1f} dB")
    return x


def write_wav(path, x):
    with wave.open(str(path), "wb") as wv:
        wv.setnchannels(2); wv.setsampwidth(2); wv.setframerate(FS)
        wv.writeframes((np.clip(x, -1, 32767 / 32768) * 32768).round().astype("<i2").tobytes())


def sound_only(raw, out):
    """the sound alone: from half a second before take.T0 to take.END; OUT.wav as it is, OUT.m4a AAC (ffmpeg, else
    a Mac's afconvert)"""
    out = Path(out)
    x = the_sound(raw, take.T0 - 500, (take.END - take.T0 + 500) / 1000)
    if out.suffix == ".wav":
        write_wav(out, x)
    else:
        tmp = out.with_suffix(".tmp.wav")
        write_wav(tmp, x)
        if shutil.which("ffmpeg"):
            enc = ["ffmpeg", "-y", "-loglevel", "error", "-i", str(tmp), "-c:a", "aac", "-b:a", "192k", str(out)]
        else:
            enc = ["afconvert", "-f", "m4af", "-d", "aac", "-b", "192000", str(tmp), str(out)]
        subprocess.run(enc, check=True)
        tmp.unlink()
    print(f"compose: {out}: {len(x) / FS:.1f} s from {take.T0 - 500} ms")


def main(work, raw, version, out, poster=None):
    work = Path(work)
    leds = {}
    for ln in (work / "leds.txt").read_text().splitlines():
        p = ln.split()
        leds[int(p[0])] = [float(x) for x in p[1:]]
    ts = sorted(t for t in leds if (work / f"lcd_{t}.bmp").exists() and t <= take.END)
    while ts and Image.open(work / f"lcd_{ts[0]}.bmp").convert("L").getextrema()[1] < 16:
        ts.pop(0)                                # (the screen still dark: the FM-1 starting)
    full_k = max(max(v[14:41]) for v in leds.values()) or 1.0
    full_b = max(max(v[:14]) for v in leds.values()) or 1.0
    dur = len(ts) / FPS

    # the sound: from the first frame, as long as the video
    tmp = Path(out).with_suffix(".tmp.wav")
    write_wav(tmp, the_sound(raw, ts[0], dur))

    if shutil.which("ffmpeg"):
        enc = ["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r",
               str(FPS), "-i", "-", "-i", str(tmp), "-map", "0:v", "-map", "1:a", "-c:v", "libx264", "-preset", "slow",
               "-crf", "24", "-tune", "animation", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "128k",
               "-movflags", "+faststart", str(out)]
    else:
        tool = ROOT / "build/video/encode"
        if not tool.exists():
            subprocess.run(["swiftc", "-O", str(ROOT / "tools/video/encode.swift"), "-o", str(tool)], check=True)
        enc = [str(tool), str(W), str(H), str(FPS), str(len(ts)), str(tmp), str(out)]
    ff = subprocess.Popen(enc, stdin=subprocess.PIPE)

    bg, card = background(version), end_card(version)
    f11, f12, f13 = font(11, True), font(12, True), font(13, True)
    ftitle, fline = font(26, True), font(16)
    KW, KX, KY, KH, BW, BH = 56, (W - 16 * 56) // 2, 532, 160, 34, 98
    xs = {k: KX + i * KW for i, k in enumerate(WHITE)}
    xs.update({k: KX + (WHITE.index(k - 1) + 1) * KW - BW // 2 - 2 for k in BLACK})
    boxes = {n: (906 + i * 57, 350, 906 + i * 57 + 50, 390) for i, n in enumerate(ROW1)}
    boxes.update({n: (906 + i * 57, 400, 906 + i * 57 + 50, 440) for i, n in enumerate(ROW2)})
    boxes.update({"OCTDN": (30, 380, 120, 420), "OCTUP": (130, 380, 220, 420)})
    names = {"OCTDN": "OCT−", "OCTUP": "OCT+"}
    dials = {2: (940, 260), 3: (1023, 260), 4: (1106, 260), 5: (1189, 260), 0: (70, 290), 1: (165, 290), 6: (260, 290)}
    pt = min(ts, key=lambda t: abs(t - poster[1])) if poster else None
    for n, t in enumerate(ts):
        fr = bg.copy()
        fr.paste(Image.open(work / f"lcd_{t}.bmp").convert("RGB").resize((480, 480), Image.NEAREST), (SX, SY))
        lay, gl = Image.new("RGBA", (W, H), (0, 0, 0, 0)), Image.new("RGBA", (W, H), (0, 0, 0, 0))
        dl, dg = ImageDraw.Draw(lay), ImageDraw.Draw(gl)
        led = leds[t]
        down = {nm for a, b, nm in take.DOWN if a <= t < b}
        # the caption
        cap = next((c for c in take.CAPTIONS if c[0] <= t < c[1]), None)
        if cap:
            a = min(1.0, (t - cap[0]) / 250)
            col = tuple(round(BG[i] + (ICE[i] - BG[i]) * a) for i in range(3))
            red = tuple(round(BG[i] + (RED[i] - BG[i]) * a) for i in range(3))
            dl.text((906, 40), "///", font=ftitle, fill=red)
            spaced(dl, (962, 40), cap[2], ftitle, col, 1.5)
            dimc = tuple(round(BG[i] + (DIM[i] + 40 - BG[i]) * a) for i in range(3))
            for i, ln in enumerate(wrap(dl, cap[3], fline, 340)):
                dl.text((906, 84 + 22 * i), ln, font=fline, fill=dimc)
        # the knobs: each turned as the take turned it (a detent 2 clicks, 15 degrees), red while it turns
        for e, (cx, cy) in dials.items():
            clicks = sum(c for tt, ee, c in take.TURNS if ee == e and tt <= t)
            hot = any(ee == e and tt <= t < tt + 350 for tt, ee, c in take.TURNS)
            dial(dl, cx, cy, ENC[e], (clicks * 7.5) % 360, hot, f12)
        # the buttons
        for name, box in boxes.items():
            lv = min(1.0, led[LED[name]] / full_b) ** 0.4
            button(dl, dg, box, names.get(name, name), name in down, lv, f11 if len(name) > 3 else f13)
        # the keys (the black over the white)
        for k in WHITE + BLACK:
            black, x0 = k in BLACK, xs[k]
            w, h = (BW, BH) if black else (KW - 4, KH)
            on = f"n{k}" in down
            dy = 3 if on else 0
            dl.rounded_rectangle([x0 + 2, KY + dy, x0 + w, KY + h + dy], radius=6, width=2,
                                 fill=ICE + (255,) if on else (8, 10, 14, 255) if black else (18, 23, 30, 255),
                                 outline=ICE + (255,) if on else (54, 66, 80, 255))
            lv = min(1.0, led[14 + k] / full_k) ** 0.4
            if lv > 0.05:
                cx, cy = x0 + 2 + w // 2, KY + dy + (h - 20 if black else h - 34)
                dg.ellipse([cx - 22, cy - 14, cx + 22, cy + 14], fill=RED + (round(220 * lv),))
                dl.rounded_rectangle([cx - 12, cy - 4, cx + 12, cy + 4], radius=4, fill=(255, 110, 90, max(round(255 * lv), 80)))
        gl = gl.filter(ImageFilter.GaussianBlur(7))
        fr.paste(gl, (0, 0), gl)
        fr.paste(lay, (0, 0), lay)
        if t >= take.CARD:                       # (the end card over the tail)
            fr = Image.blend(fr, card, min(1.0, (t - take.CARD) / 700))
        if poster and t == pt:
            fr.save(poster[0], quality=88, optimize=True)
        fade = min(1.0, n / 9, (len(ts) - 1 - n) / 24)
        if fade < 1.0:
            fr = Image.blend(Image.new("RGB", (W, H), (0, 0, 0)), fr, max(0.0, fade))
        ff.stdin.write(fr.tobytes())
    ff.stdin.close()
    if ff.wait():
        sys.exit("compose: the encoder failed")
    tmp.unlink()
    print(f"compose: {out}: {len(ts)} frames from {ts[0]} ms, {dur:.1f} s")


if __name__ == "__main__":
    a = sys.argv[1:]
    if len(a) == 3 and a[0] == "--sound" and re.fullmatch(r".+\.(m4a|wav)", a[2]):
        sound_only(a[1], a[2])
        sys.exit()
    if len(a) not in (4, 5) or (len(a) == 5 and not re.fullmatch(r".+@\d+", a[4])):
        sys.exit(__doc__)
    main(a[0], a[1], a[2], a[3], (a[4].rsplit("@", 1)[0], int(a[4].rsplit("@", 1)[1])) if len(a) == 5 else None)
