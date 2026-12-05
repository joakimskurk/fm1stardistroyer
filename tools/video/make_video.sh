#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 joakimskurk
# The video (fmhub.json's "video", the page): Star Distroyer as it runs on an FM-1 (since 2026-12-05: SINGULARITY by
# hand), recorded in fm1-emu's fm1-live from the release package itself, unchanged: one piece played on one FM-1 (tools/video/take.py's
# take, SD_TAKE: riff, the default, on DISTROY; a and b, a calm line looped with the dirt built under it; singularity,
# DEMO 1 played back; singularity_live, the same piece played by hand on the player's saves), every press
# and turn by that script, what the firmware shows and plays is what those presses get. The screen, the sound and the
# LEDs are fm1-live's; tools/video/compose.py lays them out.
#   tools/video/make_video.sh build/stardistroyer-0.5-beta.fwsc 0.5-beta [OUT.mp4]
#             (OUT: docs/video/stardistroyer.mp4, and poster.jpg by it)
#   SD_TAKE=a tools/video/make_video.sh build/stardistroyer-0.5-beta.fwsc 0.5-beta lytt/video_a.m4a
#             (OUT .m4a or .wav: the sound alone, to hear a take before its video is made; no frames, no poster)
#             (OUT video_NAME.mp4: its poster poster_NAME.jpg by it)
#   TAKE_KEEP    a folder (made anew) to keep the take in: its keys, the frames, leds.txt and the sound (take.raw),
#                for compose.py again (another cut) without recording it again
#   TAKE_FLASH   the FM-1's flash as the take starts (fm1-live's --flash, a copy: fm1-live writes it back). A take
#                that asks for the player's saves (take.py's FLASH: singularity_live) gets them made here when it is
#                not given: the package run once, tools/video/player_saves.c's places written into what it left
#   FM1_EMU_SRC  fm1-emu's checkout (default ~/fm1-emu), copied to build/video/fm1-emu with one hunk added to
#                fm1-live's --bench: the screen and each LED's share of the time lit, 30 times a second
#                (FM1_BENCH_FRAMES)
# fm1-live runs about at the FM-1's own speed: the take takes a minute or two, the frames a few more. Encoded by
# ffmpeg if there is one, else by tools/video/encode.swift (a Mac's own H.264 and AAC).
set -e
cd "$(dirname "$0")/../.."
PKG="$1"; VER="$2"; OUT="${3:-docs/video/stardistroyer.mp4}"
[ -f "$PKG" ] && [ -n "$VER" ] || { sed -n '4,24p' "$0"; exit 2; }
PKG_ABS="$(cd "$(dirname "$PKG")" && pwd)/$(basename "$PKG")"
SRC="${FM1_EMU_SRC:-$HOME/fm1-emu}"
V=build/video
mkdir -p "$V"

# fm1-live with the frames
if [ ! -x "$V/fm1-emu/target/release/fm1-live" ] || ! grep -q FM1_BENCH_FRAMES "$V/fm1-emu/crates/fm1-live/src/main.rs"; then
    [ -d "$SRC/crates/fm1-live" ] || { echo "make_video: no fm1-emu checkout in $SRC"; exit 1; }
    rm -rf "$V/fm1-emu" && mkdir -p "$V/fm1-emu"
    (cd "$SRC" && tar cf - --exclude ./target .) | (cd "$V/fm1-emu" && tar xf -)
    python3 - "$V/fm1-emu/crates/fm1-live/src/main.rs" <<'EOF'
import sys
from pathlib import Path
p = Path(sys.argv[1]); s = p.read_text()
at = '''    let mut led_tail = false;
    while m.soc.periph.ms() < ms {
'''
if s.count(at) != 1:
    sys.exit("make_video: fm1-live's bench loop is not as it was (edb0d56): the frames cannot go in")
p.write_text(s.replace(at, '''    let mut led_tail = false;
    // (Star Distroyer's video: FM1_BENCH_FRAMES=DIR, the screen as DIR/lcd_MS.bmp and each LED's share of the time
    // lit since the frame before as a line of DIR/leds.txt, FM1_BENCH_FPS (30) frames a second)
    let frames_dir = std::env::var("FM1_BENCH_FRAMES").ok();
    let fps: u64 = std::env::var("FM1_BENCH_FPS").ok().and_then(|v| v.parse().ok()).unwrap_or(30);
    let mut frame_k: u64 = 0;
    if frames_dir.is_some() { let _ = m.soc.periph.led_take(); }
    while m.soc.periph.ms() < ms {
        if let Some(dir) = &frames_dir {
            while m.soc.periph.ms() >= frame_k * 1000 / fps {
                let at = frame_k * 1000 / fps;
                let _ = fm1_soc::write_bmp(&format!("{dir}/lcd_{at}.bmp"), &m.soc.lcd.fb, m.soc.lcd.inverted);
                let l = m.soc.periph.led_take();
                let line: Vec<String> = l.iter().map(|v| format!("{v:.3}")).collect();
                use std::io::Write as _;
                if let Ok(mut f) = std::fs::OpenOptions::new().create(true).append(true).open(format!("{dir}/leds.txt")) {
                    let _ = writeln!(f, "{at} {}", line.join(" "));
                }
                frame_k += 1;
            }
        }
''', 1))
EOF
    (cd "$V/fm1-emu" && cargo build -q --release -p fm1-live)
fi
LIVE="$PWD/$V/fm1-emu/target/release/fm1-live"

# the take (each its own folder: two can run at once)
TK="$V/take${SD_TAKE:+-$SD_TAKE}"
END=$(python3 tools/video/take.py end)
rm -rf "$TK" && mkdir -p "$TK/work"
python3 tools/video/take.py keys > "$TK/keys"
cp "$PKG_ABS" "$TK/pkg.fwsc"
FLASH=""
if [ -n "$TAKE_FLASH" ]; then cp "$TAKE_FLASH" "$TK/flash.bin"; FLASH="--flash flash.bin"
elif [ "$(python3 tools/video/take.py flash)" = player_saves ]; then
    cc -O2 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -Ifirmware/src -Ifirmware/hal -Itools \
        -o "$V/player_saves" tools/video/player_saves.c -lm
    (cd "$TK" && FM1_BENCH_NOKEYS=1 "$LIVE" --fwsc pkg.fwsc --flash base.bin --bench 2500 > /dev/null)
    "$V/player_saves" "$TK/base.bin" "$TK/flash.bin" && rm -f "$TK/base.bin"
    FLASH="--flash flash.bin"
fi
echo "make_video: the take (${SD_TAKE:-riff}), $((END / 1000)) s on the FM-1's clock"

# the sound alone
case "$OUT" in
*.m4a|*.wav)
    (cd "$TK" && FM1_BENCH_KEYS=@keys FM1_BENCH_WAV="$PWD/take.raw" \
        "$LIVE" --fwsc pkg.fwsc $FLASH --bench "$END" > take.log 2>&1) || { tail -5 "$TK/take.log"; exit 1; }
    tail -1 "$TK/take.log"
    mkdir -p "$(dirname "$OUT")"
    python3 tools/video/compose.py --sound "$TK/take.raw" "$OUT"
    if [ -n "$TAKE_KEEP" ]; then rm -rf "$TAKE_KEEP" && mv "$TK" "$TAKE_KEEP"; else rm -rf "$TK"; fi
    ls -l "$OUT"
    exit 0;;
esac
(cd "$TK" && FM1_LCD_TIMED=1 FM1_BENCH_FRAMES="$PWD/work" FM1_BENCH_KEYS=@keys FM1_BENCH_WAV="$PWD/take.raw" \
    "$LIVE" --fwsc pkg.fwsc $FLASH --bench "$END" > take.log 2>&1) || { tail -5 "$TK/take.log"; exit 1; }
tail -1 "$TK/take.log"

# the video, its poster (take.py's POSTER)
mkdir -p "$(dirname "$OUT")"
B="$(basename "$OUT" .mp4)"
case "$B" in video_*) PJ="$(dirname "$OUT")/poster_${B#video_}.jpg" ;; *) PJ="$(dirname "$OUT")/poster.jpg" ;; esac
python3 tools/video/compose.py "$TK/work" "$TK/take.raw" "$VER" "$OUT" "$PJ@$(python3 tools/video/take.py poster)"
if [ -n "$TAKE_KEEP" ]; then rm -rf "$TAKE_KEEP" && mv "$TK" "$TAKE_KEEP"; else rm -rf "$TK"; fi
rm -f "$OUT".sb-*                                # (a sandbox's copies of the encoder's temporary file, if any)
ls -l "$OUT" "$PJ"
