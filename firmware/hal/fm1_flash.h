/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Changed for Star Distroyer by Joakim (joakimskurk), 2026-11; README.md lists the changes. */
/* FM-1 SPI NOR at runtime: erase / program / read. Used only when
 * FELUCCA_FLASH is 1.
 *
 * Everything that executes while the SFC (XIP) is switched off lives in
 * .ram_text and touches only SFRs, the stack and RAM buffers: no .rodata, no
 * libcalls, no XIP-resident helpers. Call the fl_*_ram() entry points with
 * interrupts disabled. Same sequence as the AC79 SDK flash driver
 * (enter_spi_code, norflash_erase, norflash_wait_ok, exit_spi_code).
 */
#pragma once
#include <stdint.h>
#include "fm1_xip.h"
#include "fm1_cpu1_stop.h"                  /* the second core: the gate in irq_save */

/* Star Distroyer: where a transaction stands, for the app's record of a run or a start that stood in one (it points
 * fl_mark at a word kept through a restart; 0: none): 10 the interrupts off, the second core asked to park, 11 it
 * parked, 20 entered, 21 the cache idle, 22 the flash controller idle and switched off, 23 the SPI read done, 24 the
 * controller idle again, 25 back on, 12 the second core let go, 13 out
 * (the interrupts on the next moment). Nothing in the update loader (it stays as it was) */
#if defined(FELUCCA_LOADER) && FELUCCA_LOADER
#define FL_MARK(v) ((void)0)
#else
static volatile uint32_t *volatile fl_mark __attribute__((section(".pool")));
#define FL_MARK(v) do { volatile uint32_t *fl_m_ = fl_mark; if (fl_m_) *fl_m_ = (v); } while (0)
#endif

#define RAMFN  __attribute__((section(".ram_text"), noinline, used))
#define RAMINL static inline __attribute__((always_inline))
#if defined(FELUCCA_LOADER) && FELUCCA_LOADER
#define FL_ONE RAMINL                           /* (the update loader: inlined, as it was) */
#else
#define FL_ONE static RAMFN                     /* one copy in the RAM code, called: the room it keeps */
#endif

/* XIP (0x02xxxxxx) -> RAM (0x01C0xxxx) is beyond the 23-bit call range:
 * call RAM code through a pointer the compiler cannot fold back. */
static inline void *fl_far(void *p) { void *volatile q = p; return q; }
#define FL_FAR(fn) ((__typeof__(&fn))fl_far((void *)&fn))

#define REG32(a) (*(volatile uint32_t *)(a))
#define SFC_CON         REG32(0x40200u)            /* bit31 busy; [11:8] read mode */
#define SFCENC_CON      (*(volatile uint8_t *)0x40300u)  /* b0 decrypt, b1 plain window */
#define SFCENC_UNENC_H  REG32(0x40308u)            /* WO, XIP (CPU) address */
#define SFCENC_UNENC_L  REG32(0x4030Cu)            /* WO, XIP (CPU) address */
#define SPI0_CON        REG32(0x11C00u)            /* b15 PND, b14 PCLR, b12 DIR=rx */
#define SPI0_BUF        REG32(0x11C08u)
#define IOMAP_CON0      REG32(0x5101Cu)            /* b5: 1 = SFC owns the flash pins */
#define PORTD_OUT       REG32(0x500C0u)            /* PD0 = flash CS# */
#define PORTD_DIR       REG32(0x500C8u)
#define CACHE_CON       REG32(0x1EEE008u)          /* b14 = cache idle */
#define T4_CNT          REG32(0x10804u)            /* TIMER4, 24 MHz free-running */

#define FL_XIP(off)     FM1_XIP(off)              /* fm1_xip.h */
#include "fm1_flash_map.h"                  /* FL_IN, FL_STORE_OK, FL_RANGE_OK, FL_GUARD, FL_JEDEC_OK; per board */

typedef struct { uint32_t sfc_con, spi_con; } fl_saved_t;

RAMINL void fl_csync(void) { __asm__ volatile("csync" ::: "memory"); }
/* the cache idle, the flash controller idle; 2^17 reads without (a few ms: a fetch that cannot end while the flash is
 * off): given up on, -1, so a transaction that waits for it ends with the flash back on, an error, never a hang with
 * the interrupts off till the watchdog (the update loader: as it was, a wait without end) */
#if defined(FELUCCA_LOADER) && FELUCCA_LOADER
RAMINL int fl_cache_idle(void) { while (!(CACHE_CON & 0x4000u)) ; return 0; }
RAMINL int fl_sfc_idle(void) { fl_csync(); while ((int32_t)SFC_CON < 0) ; return 0; }
#else
static volatile uint32_t fl_gaveup;             /* the waits given up since the start: the cache's | the controller's
                                                   << 16 (the USB status page) */
static RAMFN int fl_sfc_idle(void)
{
    uint32_t n = 1u << 17;
    fl_csync();
    while ((int32_t)SFC_CON < 0)
        if (!--n) { fl_gaveup += 1u << 16; return -1; }
    return 0;
}
static RAMFN int fl_cache_idle(void)
{
    uint32_t n = 1u << 17;
    while (!(CACHE_CON & 0x4000u))
        if (!--n) { fl_gaveup++; return -1; }
    return 0;
}
#endif
RAMINL void fl_delay(uint32_t n) { volatile uint32_t i = n; while (i--) ; }

RAMINL void fl_cs(int high)
{
    PORTD_DIR &= ~1u;
    if (high) PORTD_OUT |= 1u; else PORTD_OUT &= ~1u;
    fl_delay(10);
}
#if defined(FELUCCA_LOADER) && FELUCCA_LOADER
#define FL_SPI_SPIN 50000000u                   /* (the loader's, as it was) */
#else
#define FL_SPI_SPIN (1u << 17)                  /* (a byte takes well under a microsecond: a few ms is a hang) */
#endif
FL_ONE int fl_spi_wait(void)
{
    uint32_t n = FL_SPI_SPIN;
    fl_csync();
    while (!(SPI0_CON & 0x8000u))
        if (--n == 0) break;
    SPI0_CON |= 0x4000u;
    return n ? 0 : -1;
}
FL_ONE void fl_tx(uint8_t b)
{
    SPI0_CON |= 8u; SPI0_CON &= ~0x1000u;
    SPI0_BUF = b; fl_spi_wait();
    SPI0_CON &= ~8u;
}
FL_ONE uint8_t fl_rx(void)
{
    uint8_t v;
    SPI0_CON |= 8u; SPI0_CON |= 0x1000u;
    SPI0_BUF = 0xFFu; fl_spi_wait();
    v = (uint8_t)SPI0_BUF;
    SPI0_CON &= ~8u;
    return v;
}
RAMINL void fl_addr(uint32_t a) { fl_tx((uint8_t)(a >> 16)); fl_tx((uint8_t)(a >> 8)); fl_tx((uint8_t)a); }
RAMINL uint8_t fl_rdsr(uint8_t cmd) { uint8_t v; fl_cs(0); fl_tx(cmd); v = fl_rx(); fl_cs(1); return v; }
RAMINL void fl_wren(void) { fl_cs(0); fl_tx(0x06); fl_cs(1); }

FL_ONE int fl_enter(fl_saved_t *s)
{
    uint32_t mode;
    FL_MARK(20u);
    if (fl_cache_idle()) return -2;
    FL_MARK(21u);
    s->sfc_con = SFC_CON;
    s->spi_con = SPI0_CON;
    mode = (s->sfc_con >> 8) & 0xFu;
    if (mode == 6u || mode == 7u)                 /* continuous-read XIP: not handled here */
        return -1;
    if (fl_sfc_idle()) return -2;                 /* SFC idle (given up: nothing changed yet) */
    SFC_CON = 0;                                  /* XIP OFF from here on */
    IOMAP_CON0 &= ~0x20u;                         /* pins -> SPI0 / GPIO */
    SPI0_CON = 0;
    SPI0_CON = 0x1029u;                           /* SDK default */
    fl_csync();
    FL_MARK(22u);
    return 0;
}
FL_ONE void fl_exit(const fl_saved_t *s)
{
    SPI0_CON = s->spi_con;
    IOMAP_CON0 |= 0x20u;
    fl_sfc_idle();                                /* (given up: XIP back on all the same) */
    FL_MARK(24u);
    SFC_CON = s->sfc_con;                         /* XIP back on */
    fl_csync();
    FL_MARK(25u);
}
RAMINL void fl_inval(uint32_t off, uint32_t len)
{
    uint32_t a = FL_XIP(off) & ~31u, e = FL_XIP(off) + len;
    if (fl_cache_idle()) return;                  /* (given up: lines left as they were, the read back finds it) */
    for (; a < e; a += 32u) {
        fl_csync();
        __asm__ volatile("flushinv [%0]" :: "r"(a) : "memory");
        fl_csync();
        if (fl_cache_idle()) return;
    }
}
RAMINL int fl_wait_ready(uint32_t max_us, uint32_t *took_us)
{
    uint32_t t0 = T4_CNT, dt;
    for (;;) {
        dt = (T4_CNT - t0) / 24u;
        if (!(fl_rdsr(0x05) & 1u)) { *took_us = dt; return 0; }
        if (dt > max_us) { *took_us = dt; return -4; }
    }
}

/* ---- entry points: IRQs OFF, args/buffers in RAM ---- */

static RAMFN uint32_t fl_jedec_ram(void)                 /* expect 0x856014 (FL_JEDEC_OK) */
{
    fl_saved_t s; uint32_t id;
    if (fl_enter(&s)) return 0;
    fl_cs(0); fl_tx(0x9F);
    id = (uint32_t)fl_rx() << 16; id |= (uint32_t)fl_rx() << 8; id |= fl_rx();
    fl_cs(1);
    fl_exit(&s);
    return id;
}

static RAMFN uint32_t fl_status_ram(void)                /* SR1 | SR2 << 8 */
{
    fl_saved_t s; uint32_t v;
    if (fl_enter(&s)) return 0xFFFFFFFFu;
    v = fl_rdsr(0x05) | ((uint32_t)fl_rdsr(0x35) << 8);
    fl_exit(&s);
    return v;
}

static RAMFN int fl_erase4k_ram(uint32_t off, uint32_t *took_us)
{
    fl_saved_t s; int rc;
    if (!FL_GUARD(off, 0x1000u) || (off & 0xFFFu))
        return -1;
    if (fl_enter(&s)) return -2;
    fl_wren();
    if (!(fl_rdsr(0x05) & 2u)) rc = -3;           /* WEL did not set */
    else {
        fl_cs(0); fl_tx(0x20); fl_addr(off); fl_cs(1);
        fl_inval(off, 4096u);
        rc = fl_wait_ready(500000u, took_us);     /* generic NOR max 400 ms */
    }
    fl_exit(&s);
    return rc;
}

static RAMFN int fl_prog_ram(uint32_t off, const uint8_t *src, uint32_t n, uint32_t *took_us)
{
    fl_saved_t s; int rc; uint32_t i;
    if (!FL_GUARD(off, n) ||
        n == 0 || n > 256u || ((off & 0xFFu) + n) > 256u) return -1;    /* one page, no wrap */
    if (fl_enter(&s)) return -2;
    fl_wren();
    if (!(fl_rdsr(0x05) & 2u)) rc = -3;
    else {
        fl_cs(0); fl_tx(0x02); fl_addr(off);
        for (i = 0; i < n; i++) fl_tx(src[i]);
        fl_cs(1);
        fl_inval(off, n);
        rc = fl_wait_ready(10000u, took_us);      /* generic NOR max 3 ms */
    }
    fl_exit(&s);
    return rc;
}

static RAMFN int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n)   /* 0x0B fast read */
{
    fl_saved_t s; uint32_t i;
    if (fl_enter(&s)) return -2;
    fl_cs(0); fl_tx(0x0B); fl_addr(off); fl_tx(0xFF);
    for (i = 0; i < n; i++) dst[i] = fl_rx();
    fl_cs(1);
    FL_MARK(23u);
    fl_exit(&s);
    return 0;
}

/* ---- XIP side (normal .text) ---- */

/* Once at boot, before any XIP read of the data region: map the data area
 * as an unencrypted XIP window (as the SDK's IOCTL_SET_VM_INFO does). */
static void fl_plain_window_init(void)
{
    SFCENC_CON &= (uint8_t)~2u;
    SFCENC_UNENC_L = FL_XIP(FL_PLAIN_LO);         /* FM-1 0x0208F000 (0x93000); SMK 0x02099000 (0x9D000) */
    SFCENC_UNENC_H = 0x07FFFFFFu;
    SFCENC_CON |= 2u;
    __asm__ volatile("cli" ::: "memory");
    fl_inval(FL_PLAIN_LO, 0x100000u - FL_PLAIN_LO);   /* drop any decrypted lines */
    __asm__ volatile("csync\n\tsti" ::: "memory");
}

/* (the flash goes off after this: a second core's job runs from it, so wait until it is idle, fm1_cpu1_stop.h) */
#if !(defined(FELUCCA_LOADER) && FELUCCA_LOADER)
/* Star Distroyer: the gate as it left the second core (C1_CON's low half, its idle word bit 16, held at the gate
 * bit 20, the cache idle bit 24), for the app's record of a start that stood in a transaction */
static inline uint32_t fl_gate_state(void)
{
    return (CACHE_CON & 0x4000u ? 1u << 24 : 0u) | (fm1_flash_cpu1_cut ? 1u << 20 : 0u) |
           (fm1_flash_cpu1_idle == 1u ? 1u << 16 : 0u) | (*(volatile uint32_t *)0x1EEE004u & 0xFFFFu);
}
/* (Star Distroyer) how long the last transaction held the interrupts off, us: the gate's wait, the flash's work and
 * the way back (the app times a piece of its saves by it, so a save while it plays leaves the sound its room) */
static volatile uint32_t fl_off_t0, fl_off_us;
#define FL_OFF_START() (fl_off_t0 = T4_CNT)
#define FL_OFF_END() (fl_off_us = (T4_CNT - fl_off_t0) / 24u)
#else
#define FL_OFF_START() ((void)0)
#define FL_OFF_END() ((void)0)
#endif
static inline uint32_t irq_save(void)
{
    __asm__ volatile("cli" ::: "memory");
    FL_OFF_START();
    FL_MARK(10u);
    fm1_flash_cpu1_gate();
    FL_MARK(11u);
    return 0;
}
static inline void irq_restore(uint32_t f)
{
    (void)f;
    FL_MARK(12u);
    fm1_flash_cpu1_ungate();
    FL_MARK(13u);
    FL_OFF_END();
    __asm__ volatile("csync\n\tsti" ::: "memory");
}

static int fl_erase4k(uint32_t off, uint32_t *took_us)
{
    uint32_t f = irq_save();
    int rc = FL_FAR(fl_erase4k_ram)(off, took_us);
    irq_restore(f);
    return rc;
}

static int fl_write(uint32_t off, const uint8_t *src_ram, uint32_t n)
{
    uint32_t took;
    while (n) {
        uint32_t chunk = 256u - (off & 0xFFu);
        int rc;
        uint32_t f;
        if (chunk > n) chunk = n;
        f = irq_save();
        rc = FL_FAR(fl_prog_ram)(off, src_ram, chunk, &took);
        irq_restore(f);
        if (rc) return rc;
        off += chunk; src_ram += chunk; n -= chunk;
    }
    return 0;
}

/* Read back through XIP (needs fl_plain_window_init) and compare. */
static int fl_verify_xip(uint32_t off, const uint8_t *ref, uint32_t n)
{
    const volatile uint8_t *p = (const volatile uint8_t *)FL_XIP(off);
    uint32_t i;
    for (i = 0; i < n; i++) if (p[i] != ref[i]) return -(int)(i + 1);
    return 0;
}
