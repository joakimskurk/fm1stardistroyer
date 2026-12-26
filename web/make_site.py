#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Joakim (joakimskurk)
# its shape after SLOOP's web/make_site.py: Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments, with the changes of SLOOP (isod89)
"""Star Distroyer's site (GitHub Pages, https://joakimskurk.github.io/fm1stardistroyer/): its page, its installer
in the browser, the firmware, the demos.

  index.html                       web/index.html with fm1pkg.js and fm1ota.js (SLOOP's, unchanged) and the metadata
                                   inlined: the installer (Web MIDI, Chrome or Edge), the demos, the controls, the links
  firmware/stardistroyer-VER.fwsc  the package the page installs (its SHA-256 in the page: a damaged download is never
                                   offered)
  audio/                           SINGULARITY and RANGE (tests/run_sd.sh's renders, the firmware's own engine), AAC,
                                   and each one's spectrum as a picture (WebP), low to high, left to right
  console/                         the CONSOLE (web/console/): everything an FM-1 does at once, over USB MIDI or from
                                   the player under it (the app's files from ../app/)
  app/                             the player: the firmware as WebAssembly (web/app/build.sh: build/web/stardistroyer.wasm),
                                   its audio thread (worklet.js), its panel (player.js), the logo's font for the panel (and its licence)
  loops/                           the FM-1's pages as they play (web/loops/*.webp, from tools/make_loops.py)
  screens/                         the pictures (docs/readme: the logo's line, the screens, the signal flow; web/og.png
                                   and web/icon.png from web/make_og.py)
  .nojekyll                        (served as it is)
  (each file the page loads is referenced with ?v= and a hash of them all: a new build is fetched, not a kept one)


  tests/run_sd.sh                  (first: the renders)
  sh web/app/build.sh              (and the player)
  python3 web/make_site.py build/stardistroyer.fwsc VERSION OUT_DIR
  python3 web/make_site.py --lab-html OUT.html   (the lab, web/lab/: one file to open from the disk, not on the site;
                                                   tools/lab.sh)

The package must be an FM-1 one of Star Distroyer's (its identity FM-1_984; up to 0.4-beta FM-1_962XY) with its update
loader in it (which the installer talks to). The audio is encoded by ffmpeg, or afconvert on a Mac. After SLOOP's web/make_site.py (Copyright
(C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments; isod89).
"""
import hashlib
import json
import re
import shutil
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
BLOCKS, BLK, KEEP = 20, 0x30, 0x2F
ART = ROOT / "docs" / "readme"
PICTURES = {ART / "logo_line.png": "logo.png", ART / "logo_stack.png": "logo_stack.png", ART / "slash.png": "slash.png", ART / "chain.svg": "chain.svg",
            HERE / "og.png": "og.png", HERE / "icon.png": "icon.png"}
PLAYER = {ROOT / "build" / "web" / "stardistroyer.wasm": "stardistroyer.wasm", HERE / "app" / "worklet.js": "worklet.js",
          HERE / "app" / "player.js": "player.js", HERE / "app" / "player.css": "player.css",
          ROOT / "assets" / "fonts" / "Orbitron-VariableFont_wght.ttf": "orbitron.ttf",
          ROOT / "assets" / "fonts" / "Orbitron-OFL.txt": "orbitron-OFL.txt"}
VIDEO = {ROOT / "docs" / "video" / "stardistroyer.mp4": "stardistroyer.mp4",   # SINGULARITY by hand (tools/video/), also
         ROOT / "docs" / "video" / "poster.jpg": "poster.jpg"}                    # fmhub.json's "video"
CONSOLE = ("index.html", "console.js", "console.css", "frame.js")   # (web/console/, as they are; stamped below)
SCREENS = ("splash", "nav", "macros", "reactor", "distroy", "space", "env", "filter", "lfo", "mod", "seq", "radar", "orbit",
           "arp", "setup", "time", "sub", "lfo2", "looper", "seqb", "blast", "noise")   # (every page: CONTROLS' "The pages")
# the demos: each one FM-1 played by one person in a single take (tools/sd_play.h's rules); only SINGULARITY and RANGE
# on the page, the others' renders stay in tests/run_sd.sh
DEMOS = [
    {"id": "singularity", "wav": "build/audio/singularity/star_distroyer_singularity.wav", "title": "SINGULARITY",
     "about": "One take on one FM-1, nothing layered: F minor at 72 BPM, POLY throughout. AURORA's glass looped, "
              "played backwards and frozen; VOWEL's voices over it, RADAR moving their notes; then DISTROY's wall, "
              "ORBIT stepping the chords and the destroyed band, the loop an octave up; at the end the wall's plate "
              "frozen and the loop two octaves down."},
    {"id": "range", "wav": "build/audio/range/star_distroyer_range.wav", "title": "RANGE",
     "about": "The span in one take on one FM-1, never stopping, on the presets as they ship, each playing what it "
              "is made for: A minor at 104 BPM. STARDUST's arp over the hands, DARK opening; GRAVITY's drop, its "
              "filter, SUB and MOVE, two bars of it looped; SIGNAL's lead over that loop; NOVA's chords in POLY; then "
              "COLOSSUS's low brass in long chords, ORBIT stepping them, RADAR and a crushed top band inside them; its "
              "plate frozen, SOLAR's last notes over it."},
]
# the spectrum's picture: 40 Hz .. 16 kHz on a log scale, 75 dB of range, in the screen's ice
SPEC_W, SPEC_H, SPEC_N = 1600, 240, 8192
SPEC_LO, SPEC_HI, SPEC_DB = 40.0, 16000.0, 75.0
ICE = [(0.00, (6, 8, 12)), (0.30, (13, 28, 40)), (0.55, (48, 84, 102)), (0.78, (143, 190, 210)),
       (0.92, (205, 230, 240)), (1.00, (255, 255, 255))]


def product_of(raw):
    """the package identity: one marker byte after each of the first 20 blocks (fm1pkg.js productOf)"""
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def strip_module(src):
    src = re.sub(r"^export\s+", "", src, flags=re.M)
    return re.sub(r"^import .*?;\n", "", src, flags=re.M)


def read_wav(path):
    with wave.open(str(path)) as f:
        if f.getsampwidth() != 2:
            raise SystemExit(f"{path}: not 16-bit")
        ch, fs = f.getnchannels(), f.getframerate()
        x = np.frombuffer(f.readframes(f.getnframes()), dtype="<i2").astype(np.float32)
    return x.reshape(-1, ch).mean(axis=1) / 32768.0, fs


def spectrum(x, fs, pic):
    """the piece's spectrum, left to right: a column a slice, the louder the whiter"""
    win = np.hanning(SPEC_N).astype(np.float32)
    x = np.concatenate([x, np.zeros(SPEC_N, np.float32)])
    hop = (len(x) - 2 * SPEC_N) / (SPEC_W - 1)
    freqs = np.fft.rfftfreq(SPEC_N, 1.0 / fs)
    edges = np.geomspace(SPEC_LO, SPEC_HI, SPEC_H + 1)
    lo = np.searchsorted(freqs, edges[:-1])
    cut = np.append(lo, np.searchsorted(freqs, edges[-1]))
    db = np.empty((SPEC_H, SPEC_W), np.float32)
    for c in range(SPEC_W):
        s = int(c * hop)
        m = np.abs(np.fft.rfft(x[s:s + SPEC_N] * win))
        db[:, c] = 20.0 * np.log10(np.maximum.reduceat(m, cut)[:-1] + 1e-9)   # each row: its bins' loudest
    ref = np.percentile(db, 99.8)
    t = np.clip((db - (ref - SPEC_DB)) / SPEC_DB, 0.0, 1.0)[::-1] ** 1.25   # high at the top; the floor darker
    rgb = np.zeros(t.shape + (3,), np.float32)
    for (t0, c0), (t1, c1) in zip(ICE, ICE[1:]):
        k = ((t >= t0) & (t <= t1))[..., None]
        f = ((t - t0) / (t1 - t0))[..., None]
        rgb = np.where(k, np.array(c0) + f * (np.array(c1) - np.array(c0)), rgb)
    Image.fromarray(rgb.astype(np.uint8), "RGB").save(pic, quality=84, method=6)   # (WebP: a fifth of a PNG)


def encode(wav, m4a):
    if shutil.which("ffmpeg"):
        cmd = ["ffmpeg", "-loglevel", "error", "-y", "-i", str(wav), "-c:a", "aac", "-b:a", "160k", "-movflags",
               "+faststart", str(m4a)]
    elif shutil.which("afconvert"):
        cmd = ["afconvert", "-f", "m4af", "-d", "aac", "-b", "160000", str(wav), str(m4a)]
    else:
        raise SystemExit("make_site: no ffmpeg or afconvert for the audio")
    subprocess.run(cmd, check=True)


def whole_names(html):
    """Names with a hyphen (FM-1, R-LEVEL, 1-16) kept on one line: a span around each, in the page's text only."""
    parts = re.split(r"(<(script|style|title)\b.*?</\2>|<[^>]*>)", html, flags=re.S)   # text, tag, (its name), text...
    name = re.compile(r"\b[A-Z0-9][A-Z0-9]{0,3}[-–][A-Za-z0-9]+\b")
    for i in range(0, len(parts), 3):
        parts[i] = name.sub(r'<span class="nw">\g<0></span>', parts[i])
    return "".join(p for i, p in enumerate(parts) if i % 3 != 2)


def lab_html(out):
    """The lab as one file to open from the disk: its page with the player's style, the font and the two pictures
    inlined, and one script holding the lab's modules, the player, the worklet (a data: URL) and the firmware
    (base64). Nothing in it is fetched."""
    import base64
    out = Path(out)
    for src in PLAYER:
        if not src.exists():
            raise SystemExit(f"{src.relative_to(ROOT)}: missing (sh web/app/build.sh makes the player)")
    b64 = lambda p: base64.b64encode(Path(p).read_bytes()).decode("ascii")
    logo = "data:image/png;base64," + b64(ART / "logo_line.png")
    icon = "data:image/png;base64," + b64(HERE / "icon.png")
    font = "data:font/ttf;base64," + b64(ROOT / "assets" / "fonts" / "Orbitron-VariableFont_wght.ttf")

    def swap(text, old, new, what, n=1):          # one replacement, exactly where it is expected (or the build stops)
        if text.count(old) != n:
            raise SystemExit(f"lab: {what}: {old[:60]!r} found {text.count(old)} times, not {n}")
        return text.replace(old, new)

    def module(name, src, imports):               # an ES module as a function's scope: its exports returned
        exports = re.findall(r"^export (?:const|let|function) (\w+)", src, re.M)
        src = re.sub(r"^export (const|let|function) ", r"\1 ", src, flags=re.M)
        for line, names in imports:
            src = swap(src, line, f"const {{ {names} }} = {name_of(line)};", f"{name}'s import")
        return f"const __{name} = (() => {{\n{src}\nreturn {{ {', '.join(exports)} }};\n}})();\n"

    def name_of(line):
        return "__" + re.search(r"'\./(\w+)\.js'", line).group(1)

    def imports_of(src):                          # import { a, b } from './x.js'; (over one line or more)
        return [(m.group(0), " ".join(m.group(1).split())) for m in re.finditer(r"import \{([^}]*)\} from '\./\w+\.js';", src)]

    patch = (HERE / "lab" / "patch.js").read_text(encoding="utf-8")
    ui = (HERE / "lab" / "ui.js").read_text(encoding="utf-8")
    seq = (HERE / "lab" / "seq.js").read_text(encoding="utf-8")
    lab = (HERE / "lab" / "lab.js").read_text(encoding="utf-8")
    player = (HERE / "app" / "player.js").read_text(encoding="utf-8")
    worklet = (HERE / "app" / "worklet.js").read_text(encoding="utf-8")
    player = swap(player, "const BASE = new URL('./', import.meta.url).href;", "const BASE = '';", "the player's BASE")
    player = swap(player, "const VER = new URL(import.meta.url).search;", "const VER = '';", "the player's stamp")
    player = swap(player, "${BASE}../screens/logo.png${VER}", logo, "the panel's logo")
    player = swap(player, "fetch(BASE + 'stardistroyer.wasm' + VER).then((r) => { if (!r.ok) throw new Error(`stardistroyer.wasm: ${r.status}`); return r.arrayBuffer(); })",
                  "Promise.resolve(Uint8Array.from(atob(SD_WASM), (c) => c.charCodeAt(0)).buffer)", "the firmware's fetch")
    player = swap(player, "ac.audioWorklet.addModule(BASE + 'worklet.js' + VER)",
                  "ac.audioWorklet.addModule(SD_WORKLET)", "the worklet's module")   # (a data: URL: a blob from a
                                                   # file:// page has no origin, and a worklet will not load it)
    script = (f"const SD_WASM = \"{b64(ROOT / 'build' / 'web' / 'stardistroyer.wasm')}\";\n"
              f"const SD_WORKLET = 'data:text/javascript;base64,{base64.b64encode(worklet.encode('utf-8')).decode('ascii')}';\n"
              + module("patch", patch, [])
              + module("ui", ui, imports_of(ui))
              + module("seq", seq, imports_of(seq))
              + "{\n" + player + "\n}\n"
              + "{\n" + module("lab", lab, imports_of(lab)) + "}\n")
    css = (HERE / "app" / "player.css").read_text(encoding="utf-8")
    css = swap(css, 'url("orbitron.ttf")', f'url("{font}")', "the font")
    html = (HERE / "lab" / "index.html").read_text(encoding="utf-8")
    html = swap(html, '<link rel="stylesheet" href="../app/player.css">', "<style>\n" + css + "</style>", "the player's style")
    html = swap(html, 'href="../screens/icon.png"', f'href="{icon}"', "the icon")
    html = swap(html, 'src="../screens/logo.png"', f'src="{logo}"', "the logo", n=2)
    html = swap(html, '<script type="module" src="../app/player.js"></script>\n<script type="module" src="lab.js"></script>',
                '<script type="module">\n' + script.replace("</script", "<\\/script") + "</script>", "the scripts")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(html, encoding="utf-8")
    print(f"lab: {out} ({len(html.encode('utf-8')) // 1024} KB, one file: open it in Chrome, Edge or Brave)")


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_984|FM-1_962\d\d", product):
        raise SystemExit(f"{pkg}: identity {product!r} is not Star Distroyer's FM-1 one (FM-1_984, FM-1_962XY before)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it: the installer could not write it")
    for d in DEMOS:
        if not (ROOT / d["wav"]).exists():
            raise SystemExit(f"{d['wav']}: missing (tests/run_sd.sh renders it)")
    for src in PLAYER:
        if not src.exists():
            raise SystemExit(f"{src.relative_to(ROOT)}: missing (sh web/app/build.sh makes the player)")
    name = f"stardistroyer-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    if out.exists():
        shutil.rmtree(out)
    for sub in ("firmware", "screens", "loops", "audio", "app", "console", "video"):
        (out / sub).mkdir(parents=True)
    for f in CONSOLE:
        shutil.copy(HERE / "console" / f, out / "console" / f)
    shutil.copy(pkg, out / "firmware" / name)
    for src, dst in PICTURES.items():
        shutil.copy(src, out / "screens" / dst)
    for src, dst in VIDEO.items():
        shutil.copy(src, out / "video" / dst)
    for src, dst in PLAYER.items():
        shutil.copy(src, out / "app" / dst)
    for src in sorted((HERE / "loops").glob("*.webp")):
        shutil.copy(src, out / "loops" / src.name)
    for s in SCREENS:
        shutil.copy(ART / f"screen_{s}.png", out / "screens" / f"{s}.png")
    demos = []
    for d in DEMOS:
        x, fs = read_wav(ROOT / d["wav"])
        spectrum(x, fs, out / "audio" / f"{d['id']}.webp")
        encode(ROOT / d["wav"], out / "audio" / f"{d['id']}.m4a")
        demos.append({"id": d["id"], "title": d["title"], "about": d["about"], "src": f"audio/{d['id']}.m4a",
                      "spectrum": f"audio/{d['id']}.webp", "secs": round(len(x) / fs, 1)})
    # the stamp: every file the page loads, hashed; on each reference to them (?v=...), and the player passes its own
    # on to what it fetches (player.js: VER), so a browser that kept an older build fetches this one
    h = hashlib.sha256()
    for f in sorted(p for p in out.rglob("*") if p.is_file()):
        h.update(f.relative_to(out).as_posix().encode()); h.update(f.read_bytes())
    stamp = "?v=" + h.hexdigest()[:10]
    for d in demos:
        d["src"] += stamp; d["spectrum"] += stamp
    meta = json.dumps({"version": version, "product": product, "pkg": "firmware/" + name,
                       "sha256": hashlib.sha256(raw).hexdigest(), "size": len(raw)})
    lib = strip_module((HERE / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((HERE / "fm1ota.js").read_text(encoding="utf-8"))
    html = (HERE / "index.html").read_text(encoding="utf-8")
    for mark in ("/*LIB*/", "/*META*/", "/*DEMOS*/"):
        if html.count(mark) != 1:
            raise SystemExit(f"web/index.html must hold {mark} once")
    html = whole_names(html).replace("/*LIB*/", lib).replace("/*META*/", meta).replace("/*DEMOS*/", json.dumps(demos))
    html, n = re.subn(r'((?:src|href|poster|srcset)="(?:screens|loops|app|video)/[^"?]+)"', lambda m: m.group(1) + stamp + '"', html)
    if not re.search(r'src="app/player\.js\?v=', html):
        raise SystemExit("web/index.html: the player's script not stamped")
    og = "?v=" + hashlib.sha256((HERE / "og.png").read_bytes()).hexdigest()[:10]   # the link preview by its own hash:
    #   a chat app keeps a card by the picture's address, so a new picture gets a new one (else the old preview
    #   stays); the same picture, the same address, so a card is not fetched for nothing
    html, no = re.subn(r'(<meta property="og:image" content="[^"?]+/screens/og\.png)"', lambda m: m.group(1) + og + '"', html)
    if no != 1:
        raise SystemExit("web/index.html: og:image not found once")
    (out / "index.html").write_text(html, encoding="utf-8")
    cheat = (HERE / "cheat.html").read_text(encoding="utf-8")   # the cheat sheet (fmhub.json's "cheat"), stamped as the page
    cheat, nch = re.subn(r'((?:src|href)="(?:screens|app)/[^"?]+)"', lambda m: m.group(1) + stamp + '"', cheat)
    if nch < 3:
        raise SystemExit(f"web/cheat.html: {nch} references stamped, not the three or more expected")
    (out / "cheat.html").write_text(cheat, encoding="utf-8")
    con = (out / "console" / "index.html").read_text(encoding="utf-8")   # the console: its references stamped too
    con, nc = re.subn(r'((?:src|href)="(?:\.\./(?:screens|app)/|console\.|frame\.)[^"?]+)"', lambda m: m.group(1) + stamp + '"', con)
    if nc < 5:
        raise SystemExit(f"web/console/index.html: {nc} references stamped, not the five or more expected")
    (out / "console" / "index.html").write_text(con, encoding="utf-8")
    cjs = (out / "console" / "console.js").read_text(encoding="utf-8")
    if cjs.count("from './frame.js';") != 1:
        raise SystemExit("web/console/console.js: its import of frame.js not found once")
    (out / "console" / "console.js").write_text(cjs.replace("from './frame.js';", f"from './frame.js{stamp}';"), encoding="utf-8")
    (out / ".nojekyll").write_text("")
    size = sum(p.stat().st_size for p in out.rglob("*") if p.is_file())
    print(f"site: {out}: index.html ({len(html)} B, {n} references stamped {stamp}), firmware/{name} ({len(raw)} B, {product}), "
          f"{len(demos)} demos, {len(PICTURES) + len(SCREENS)} pictures, the player "
          f"({(out / 'app' / 'stardistroyer.wasm').stat().st_size} B), {size // 1024} KB in all")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--lab-html":
        lab_html(sys.argv[2])
    elif len(sys.argv) == 4:
        main(*sys.argv[1:])
    else:
        sys.exit(__doc__)
