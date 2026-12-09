/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Changed for Star Distroyer by Joakim (joakimskurk), 2026-11; README.md lists the changes. */
/* Felucca memory map.
 * Code + constants execute in place from XIP (app.bin offset 0 = 0x02000120).
 * 0x01C00000..0x01C0B300 holds .ram_text (code that must run while the flash
 * is busy: the flash driver; the second core's idle loop, .c1_text; then the app's hot audio code, .ram_audio,
 * which may call into XIP: the audio never runs while the flash is off); above it, 256 bytes, crt0's STATUS.
 * RAM  : .data/.bss (96 KiB)
 * POOL : big zero-initialised buffers (FX lines, canvases), section .pool
 * STACKS with 256-byte guard bands; NOINIT survives resets and UBOOT entry.
 * The RAM code region is 45 KB: 13 KB of it from the main stack's bottom, which keeps 8.75 KB (the main loop's
 * deepest chain of calls, counted from the disassembly, is ~5.1 KB; ~1.8 KB measured in fm1-live). Everything
 * between the RAM code and the stacks moves up with it; the stacks' tops and NOINIT stay where they were.
 * 0x01C7FD50.. is reserved: boot_info, boot-state mailbox, vector table. */
MEMORY
{
    XIP    (rx)  : ORIGIN = 0x02000120, LENGTH = 0x8DFBC
    RAMTEXT (rwx): ORIGIN = 0x01C00000, LENGTH = 0xB300
    RAM    (rwx) : ORIGIN = 0x01C0B400, LENGTH = 96K
    POOL   (rw)  : ORIGIN = 0x01C23400, LENGTH = 0x54800
    NOINIT (rw)  : ORIGIN = 0x01C7C000, LENGTH = 0x3D50
}
SECTIONS
{
    .text : { KEEP(*(.text.crt0)) *(.text.memcpy) *(.text.memset) . = ALIGN(64); _sd_hot = .; *(.text.sd_hot)
              *fm1_isr.o(.text*) *(.text.fm1_alnk0_irq) *(.text.fm1_timer5_irq) *(.text.fm1__frame) *(.text.fm1__keys)
              *(.text.fm1__sr_word) *(.text.fm1__led_lines) *(.text.fm1__p33_xfer) *(.text.fm1__p33_op) *(.text.uac_service)
              *(.text.sie_rd) *(.text.sie_wr) *(.text.e0_chunk) *(.text.e0_send) *(.text.fm1_cpu1_run)
              *(.text.uac_render_start) *(.text.uac_tap) *(.text.uac_tap48) *(.text.uac_packet) *(.text.ep1_tx) *(.text.midi_tick)
              *(.text.midi_send) *(.text.usb_poll) *(.text.uac_ep4_reset) *(.text.fm1_cpu1_wait) *(.text.fm1_cpu1_check)
              *(.text.fm1_cpu1_retire) *(.text.fm1_ticks) *(.text.fm1_reti)
              *(.text.fm1_input_tick) *(.text.smk__key_event) *(.text.smk__pad) *(.text.smk__padq) *(.text.smk_curve)
              _sd_hot_end = .; . = _sd_hot + 0xE800; *(.rodata) *(.rodata.cst*) . = ALIGN(4); *(.rodata*) . = ALIGN(4); *(.text*)
              . = ALIGN(4); _etext = .; } > XIP
                                                /* (memcpy and memset first: the RAM code calls them directly, and a
                                                   call reaches 4 MB, the flash's first few KB from the RAM; then the
                                                   audio's flash code at a fixed place, sd_engine.h's SD_HOT, in 58 KB
                                                   of its own: what follows starts at one address whatever it holds, so
                                                   a change inside it moves nothing else. Past it the link fails (the
                                                   location counter would go back): then 8 KB more, the cache's period
                                                   (128 sets of 64 B), which keeps the tables on the same sets. The
                                                   interrupts' flash code sits in it too, after SD_HOT, by name: the ISR
                                                   stubs, the key scan, the USB service and the USB audio's taps (the
                                                   48 kHz resampler with them), MIDI, the second core's run and wait.
                                                   tools/build.py fails a build whose audio reaches a function outside
                                                   this block and the RAM code: in .text it would move with every
                                                   string and UI line) */
    .ram_text : { _rt_start = .; KEEP(*(.ram_text*)) . = ALIGN(4); _c1_start = .; KEEP(*(.c1_text*)) . = ALIGN(4);
                 _c1_end = .; _ra_start = .;
                 *(.ram_audio*) . = ALIGN(4); _ra_end = .; _rt_end = .; } > RAMTEXT AT > XIP
    _rt_load = LOADADDR(.ram_text);
    .data : { . = ALIGN(4); _data_start = .; *(.data*) *(.sdata*) . = ALIGN(4); _data_end = .; } > RAM AT > XIP
    _data_load = LOADADDR(.data);
    .bss (NOLOAD) : { _bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > RAM
    .pool (NOLOAD) : { _pool_start = .; *(.pool*) . = ALIGN(4); _pool_end = .; } > POOL
    .noinit (NOLOAD) : { *(.noinit*) } > NOINIT
    _status = ORIGIN(RAMTEXT) + LENGTH(RAMTEXT);  /* (crt0's: what the boot loader handed over, 256 bytes) */
    _guard0 = 0x01C77C00; _ustack_lo = 0x01C77D00; _ustack_top = 0x01C7A000;
    _guard1 = 0x01C7A000; _sstack_lo = 0x01C7A100; _sstack_top = 0x01C7C000;
    ASSERT(_status + 0x100 == ORIGIN(RAM) && _guard0 == ORIGIN(POOL) + LENGTH(POOL), "app.ld: the map has a gap")
    ASSERT(_ustack_top - _ustack_lo >= 0x2000, "app.ld: the main stack keeps 8 KB")
    /DISCARD/ : { *(.comment) *(.note*) }
}
