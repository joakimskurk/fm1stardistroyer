/* SPDX-License-Identifier: GPL-3.0-only */
/* Changed for Star Distroyer by Joakim (joakimskurk), 2026-11; README.md lists the changes. */
/* Dinghy's platform: everything an FM-1 (or SMK-37) firmware needs before it can be fun, taken unchanged from
 * SLOOP / Felucca / sloopDX / OberVave and wired up here. You should not need to touch this file.
 *
 *   boot + boot guard   a firmware that crashes at boot falls back to the USB rescue, then to the ROM
 *   USB rescue          OCT- held at power-on: no audio, only the updater (the web installer still works)
 *   updater             the M-UPGRADE SysEx path: the web installer / the hub can always reach the FM-1
 *   MIDI                USB in and out, the FM-1's TRS jack in (midi_get: 1 USB, 2 TRS; midi_send); clock and
 *                       transport (F8 FA FB FC) reach the app too
 *   USB audio           the output as a class-compliant 16-bit stereo input, 44.1 or 48 kHz
 *   keys, knobs, LEDs   fm1_in.notes / buttons, fm1_input_edges, fm1_enc_take, fm1_led_key, fm1_led_key_glow
 *                       (hal/fm1_input.h; SMK-37: hal/smk_input.h, the same calls and velocity, pads, faders, wheels)
 *   screen              240 x 240, lcd_fill, draw_text_box with FONT_S (16 px) / FONT_L (32 px) (gfx.c); LCD_IDLE
 *   storage             settings, NBLOB blobs of one sector, NSLOT slots of SLOT_SECT sectors, each with a CRC (store.h)
 *   crash screen        the PC of a fault, then a reboot
 *
 * The app (dinghy.c) includes this file first and supplies:
 *   static void app_audio(int32_t *out, uint32_t n)   audio ISR: n stereo frames, L R L R, Q15 (+-32767), out is zero
 *   static void app_main(void)                        never returns; calls platform_poll() often (every few ms)
 * and may define, before the #include:
 *   LCD_IDLE()        called while the screen's DMA sends a strip (the keys, MIDI: nothing waits for a redraw)
 *   FELUCCA_UAC 0     no USB audio (MIDI only)
 */
/* the panel by name: buttons (fm1_in.buttons, fm1_input_edges, fm1_led_key: bit / id), the encoders
 * (fm1_enc_take); the 27 note keys are fm1_in.notes bit 0 (F3) .. 26 (G5), LED id 14 + key */
#ifndef BOARD_SMK37
#define BOARD_SMK37 0                           /* 1: the M-Vave SMK-37 (tools/build.py --board smk37; hal/fm1_cc.h) */
#endif
#if BOARD_SMK37
/* the M-Vave SMK-37 (docs/SMK37.md): the FM-1's buttons on the SMK buttons that mean the same (the fm1-to-smk37 kit's
 * printed-name map: PATCH = HOME, PARA = EDIT, CHORD = ENV, NOTE REPEAT = LFO, SCALE = SEL, GLOBE = GLO, BT = SAVE),
 * the four extras; K1 is the MASTER pot (hal/smk_input.h), K2 SELECT, K3 ALGORITHM, K4 PRESETS, K5..K8 KNOB 1..4.
 * The note keys have no LEDs here (the pads have colours: padled_set): KEY_LED ids are past the button LEDs and do nothing */
enum { BTN_KNOB_BANK = 0, BTN_FADER_BANK = 1, BTN_LEFT = 2, BTN_RIGHT = 3, BTN_OCT_DOWN = 4, BTN_OCT_UP = 5,
       BTN_ARP = 6, BTN_LFO = 7, BTN_SEL = 8, BTN_ENV = 9, BTN_GLO = 10, BTN_SAVE = 11, BTN_HOME = 12, BTN_EDIT = 13,
       BTN_FX = 14, BTN_SEQ = 15, BTN_PLAY = 16, BTN_REC = 17 };
enum { ENC_MASTER = 0, ENC_SELECT = 1, ENC_ALGORITHM = 2, ENC_PRESETS = 3, ENC_KNOB1 = 4, ENC_KNOB2 = 5, ENC_KNOB3 = 6,
       ENC_KNOB4 = 7 };
#define KEY_LED(k) (32u + (k))
#else
enum { BTN_OCT_DOWN = 0, BTN_OCT_UP = 1, BTN_FX = 2, BTN_SEL = 3, BTN_ENV = 4, BTN_LFO = 5, BTN_EDIT = 6,
       BTN_GLO = 7, BTN_HOME = 8, BTN_SAVE = 9, BTN_ARP = 10, BTN_SEQ = 11, BTN_PLAY = 12, BTN_REC = 13 };
enum { ENC_SELECT = 0, ENC_ALGORITHM = 1, ENC_KNOB1 = 2, ENC_KNOB2 = 3, ENC_KNOB3 = 4, ENC_KNOB4 = 5, ENC_PRESETS = 6 };
#define KEY_LED(k) (14u + (k))
#endif

#ifdef DINGHY_HOST
#ifdef DINGHY_WEB
#include "../../web/app/web_host.c"            /* in a browser: the page's FM-1 (web/app/), WebAssembly */
#else
#include "../../tests/host.c"                  /* on a computer: a fake FM-1 (tests/host.c) */
#endif
#else
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#if FM1_CPU1
#include "fm1_cpu1.h"                         /* the second core: the app defines FM1_CPU1 1 to use it */
#endif
#if BOARD_SMK37
#include "smk_input.h"                          /* keys with velocity, buttons, 8 encoders, LEDs, pads, faders, wheels */
static void fm1_led_key_glow(uint32_t id, int on) { (void)id; (void)on; }   /* (no key LEDs: the pads glow) */
#else
#define FM1_SETTLE_US 100u                      /* the boot scan (OCT- for the rescue): 10 us read no key on an FM-1, the tick waits 100 too */
#include "fm1_input.h"
static void fm1_led_key_glow(uint32_t id, int on)   /* as fm1_led_key, the dim layer (~1/24): "there is something here" */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                if (on) fm1_led_dim[p] |= (uint8_t)(1u << r);
                else fm1_led_dim[p] &= (uint8_t)~(1u << r);
            }
}
#endif
#include "fm1_timer.h"
#include "fm1_lcd_hw.h"
#include "fm1_audio.h"
#if !BOARD_SMK37
#include "fm1_adc.h"                            /* (SMK: smk_input.h stands in, MASTER = K1) */
#endif
#include "bootguard.h"

#ifndef APP_NAME
#define APP_NAME "DINGHY"
#endif
#ifndef FELUCCA_ID
#if BOARD_SMK37
#define FELUCCA_ID SMK_MODEL "_990"             /* SMK-37 Pro_99N (Elite, MKE-P37: SMK_MODEL), tools/build.py */
#else
#define FELUCCA_ID "FM-1_990"                   /* package identity: 99N = Dinghy build N (tools/build.py) */
#endif
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif

bootguard_t bootguard __attribute__((section(".noinit")));
/* What the last starts did, for the USB rescue's screen (an FM-1 can land there after installs over another
 * firmware, and nothing else says why). Kept through restarts as the boot guard is, and through the FM-1's own
 * off and on, which keeps the RAM too: each start's reset cause (P3_RST_SRC, fm1_sys.h's 7 bits) and how far it
 * came (BS_*), 10 bits a start, the newest lowest, three starts. 8 bytes: what NOINIT had left */
#define BOOT_TRAIL_MAGIC 0x31525442u            /* "BTR1" */
typedef struct { uint32_t magic, hist; } boot_trail_t;
enum { BS_START = 1, BS_SCREEN, BS_CORES, BS_AUDIO, BS_USB, BS_APP, BS_RUNNING };   /* (RUNNING: the app's own
                                                   loop says so, past its start and splash) */
boot_trail_t boot_trail __attribute__((section(".noinit")));
static void boot_stage(uint32_t s) { boot_trail.hist = (boot_trail.hist & ~7u) | s; }
static volatile uint32_t fm1_ms;                /* milliseconds since power-on (TIMER5) */

#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "libc.c"
#include "lcd.c"
#ifndef CV_MAX
#define CV_MAX (240u * 64u)                     /* the biggest text box drawn at once (canvas in RAM: 2 B a pixel) */
#endif
#include "gfx.c"

#define FS 44100u                               /* the sample rate */
#define HALF_FRAMES 256u                        /* I2S half buffer: 5.8 ms (as sloopDX: the USB audio band is set for it) */
#define HALF_WORDS (HALF_FRAMES * 2u)
#define FELUCCA_OTA 1
#define FELUCCA_CDC 0
#ifndef FELUCCA_UAC
#define FELUCCA_UAC 1                           /* USB audio to the computer (0: MIDI only, as zp12) */
#endif
#ifndef FELUCCA_UAC_MIDI_LAST
#define FELUCCA_UAC_MIDI_LAST 1                 /* MIDI the last interface: macOS 13-15 see the USB audio input (as
                                                   Felucca 1.8.3; 0: the old layout, bcdDevice 3.20) */
#endif
#define FELUCCA_UART (!BOARD_SMK37)             /* the FM-1's TRS MIDI IN (SMK-37: none, PH8 is a key-matrix row) */
#if BOARD_SMK37 && FELUCCA_UART
#error "BOARD_SMK37: no UART MIDI IN (RX on PH8, a key-matrix row on the SMK)"
#endif
#include "usb.c"
#if FELUCCA_UART
#include "midi_uart.c"                          /* (sloopDX's, after Felucca Salt: the ring read by content; cable 1) */
#endif
#if FELUCCA_UAC
#define UAC_ONLY(x) x
#else
#define UAC_ONLY(x) ((void)0)
#endif

/* ---- flash: read anywhere; erase / program only the update's staging area and the app's store (store.h) */
#include "store.h"
#include "fm1_flash.h"
static uint8_t flash_ok;
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    while (n) {
        uint32_t k = n > 256u ? 256u : n, f = irq_save();
        int rc = FL_FAR(fl_read_ram)(off, d, k);
        irq_restore(f);
        if (rc)
            return rc;
        off += k;
        d += k;
        n -= k;
    }
    return 0;
}

static uint8_t recovery_active;
#if BOARD_SMK37
#define OTA_IDENTITY (recovery_active ? SMK_MODEL "_000" : FELUCCA_ID)
#else
#define OTA_IDENTITY (recovery_active ? "FM-1_000" : FELUCCA_ID)
#endif
#include "ota.c"
static void recovery_poll(void);
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void)
{
    fm1_wdt_feed();
    if (recovery_active) recovery_poll();
}
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    uint32_t took;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n))
        return -8;
    return fl_write(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
#if BOARD_SMK37   /* step 5 stays on screen while the loader writes the flash: say so */
    static const char *const STEP[] = {"", "PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "UPDATING..."};
#else
    static const char *const STEP[] = {"", "PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "RESTART"};
#endif
    if (recovery_active) return;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 92, 240, &FONT_S, "UPDATE", C_WHITE, 1);
    if (step < 9u)
        draw_text_box(0, 124, 240, &FONT_S, STEP[step < 6u ? step : 0], C_WHITE, 1);
    else
        draw_text_box(0, 124, 240, &FONT_S, code == 1 ? "DRY RUN OK" : "FAILED", C_WHITE, 1);
}
static void ota_commit(const uint8_t *parm)
{
    bootguard_clear(&bootguard);
    usb_detach();
    fm1_delay_ms(30);
    fm1_enter_update(parm);
}
#include "recovery.c"

/* ---- storage (store_io.h): each save in two copies, a cut one leaves the other. A save erases (~50 ms a sector with
 * the interrupts off: the sound drops out), so save when nothing plays, not on every knob step. Each sector wears out
 * after ~100,000 */
#include "store_io.h"
#if BOARD_SMK37
/* the store's owner (the kit's convention, store.h): our tag, load as ever; anything else (the stock settings,
 * another port's data) is cleared once and the tag written, before the audio starts */
static uint8_t smk_store_cleared, smk_trim_ok;   /* (the panel check shows them) */
static uint32_t smk_jedec;
static void smk_owner_check(void)
{
    uint8_t tag[16], want[16];
    uint32_t i, ours = 1, took;
    if (!flash_ok)
        return;
    smk_owner_tag(want);
    if (st_read(OWNER_AT, tag, 16))
        return;
    for (i = 0; i < 16u; i++)
        ours &= tag[i] == want[i];
    if (ours)
        return;
    fl_erase4k(SETTINGS_AT, &took);
    for (i = 0; i < NBLOB; i++) {
        fm1_wdt_feed();                         /* (~50 ms an erase) */
        fl_erase4k(BLOBS_AT + i * 0x1000u, &took);
    }
    for (i = 0; i < NSLOT; i++) {               /* (each slot's head; another firmware's samples go) */
        fm1_wdt_feed();
        fl_erase4k(SLOTS_AT + i * SLOT_SECT * 0x1000u, &took);
    }
    for (i = 0; i < NCOPY; i++) {               /* (the second copies after the slots, store.h) */
        fm1_wdt_feed();
        fl_erase4k(COPIES_AT + i * 0x1000u, &took);
    }
    fl_erase4k(OWNER_AT, &took);
    fl_write(OWNER_AT, want, 16);
    smk_store_cleared = 1;
}
/* the factory key / pad velocity curves (USRTRIM 0xC1000, read only; smk_input.h checks them, else its defaults) */
static void smk_trim_read(void)
{
    static uint8_t rec[0x22Cu];
    if (flash_ok && !st_read(SMK_TRIM_FLASH, rec, sizeof rec))
        smk_trim_ok = (uint8_t)smk_trim_load(rec);
}
#endif

/* ---- MIDI: USB and the TRS jack share one ring of 4-byte USB-MIDI packets (USB cable 0, the jack cable 1) */
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)   /* 1 (USB) or 2 (TRS): a message; 0: none */
{
    uint32_t pk;
    if (mi_r == mi_w)
        return 0;
    pk = midi_in_q[mi_r % MQ];
    mi_r++;
    *st = (uint8_t)(pk >> 8);
    *d1 = (uint8_t)(pk >> 16);
    *d2 = (uint8_t)(pk >> 24);
    return pk & 0xF0u ? 2 : 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2)   /* USB out, from one place only (one producer: the app's
                                                   APP_USB_TICK where it has one, else the main loop); F8 FA FB FC too */
{
    midi_out_event((st >> 4) | st << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24);
}

/* ---- the timer: 10 kHz key scan, milliseconds, USB at 2 kHz. It outranks the audio ISR; nested in a
 * render it only scans, counts, feeds the USB audio stream (as sloopDX main.c) and sends the MIDI the app says is due
 * (APP_USB_TICK_NOW: the clock as the speaker plays it; the rest of USB waits for the render's end) */
static volatile uint8_t in_audio;
static uint32_t fm1_clk[8];                     /* the clock at the boot: measured (MHz x 10), its registers
                                                   (hal/fm1_sys.h's fm1_clock_read; the diagnosis sends them) */
#if FM1_CPU1
static uint32_t fm1_supply_was, fm1_supply_now;   /* the core's supplies (CON6 | CON9 << 8) as the boot found and left
                                                   them (hal/fm1_sys.h; the app's diagnosis reads them) */
#endif
#ifndef APP_CORES
#define APP_CORES() 2                           /* (the app's choice of cores, read at the boot: 1 or 2) */
#endif
void fm1_timer5_irq(void)
{
    static uint32_t sub, owed, last, acc;
    uint32_t t0 = fm1_ticks(), usb_due = sub % 5u == 0u;
    fm1_timer5_ack();
    fm1_input_tick();
#ifdef APP_KEY_TICK
    APP_KEY_TICK();                             /* the app's key times (Star Distroyer, 2026-11-28: REC by when) */
#endif
    acc += t0 - last;
    last = t0;
    while (acc >= 1000u * FM1_TICKS_PER_US) {
        acc -= 1000u * FM1_TICKS_PER_US;
        fm1_ms++;
    }
    if (usb_due)
        owed |= 1u;
#if FELUCCA_UART
    if (sub % 5u == 2u)
        owed |= 2u;                             /* 2 kHz: <= ~7 bytes per call at 31250 baud */
#endif
    if (++sub == 10u)
        sub = 0;
#if !FELUCCA_UAC                                /* MIDI only: the USB poll keeps its 2 kHz, nested in a render too (as zp12,
                                                   whose MIDI out works on the device) */
    if (usb_due) {
#ifdef APP_USB_TICK
        APP_USB_TICK();                         /* the app's MIDI out, the clock in time (Star Distroyer, 2026-11-28) */
#endif
        usb_poll();
    }
#if FELUCCA_UART
    if (owed & 2u)
        uart_midi_poll();
#endif
    owed = 0;
    return;
#endif
    if (in_audio) {
        if (usb_due) {
            UAC_ONLY(uac_service());
#ifdef APP_USB_TICK_NOW
            if (usb.up && usb.config && APP_USB_TICK_NOW()) {   /* the app's MIDI due now (its clock), sent now
                                                   (Star Distroyer, 2026-12-06: the clock waited for the render's
                                                   end, on the blocks) */
                APP_USB_TICK();
                ep1_tx();
            }
#endif
        }
        return;
    }
    if (owed & 1u) {
#ifdef APP_USB_TICK
        APP_USB_TICK();                         /* the app's MIDI out, the clock in time (Star Distroyer, 2026-11-28) */
#endif
        usb_poll();
    }
#if FELUCCA_UART
    if (owed & 2u)
        uart_midi_poll();
#endif
    owed = 0;
}
extern void isr_timer5(void);

/* ---- the sound: ALNK0 I2S, two halves; the app renders, the MASTER knob scales, Q15 -> 24 bit (-6 dBFS ceiling) */
static int32_t abuf[2u * HALF_WORDS] __attribute__((aligned(4)));
static volatile int32_t master_q12 = 2048;
static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);

void fm1_alnk0_irq(void)                       /* via isr_alnk0 (hal/fm1_isr.S) */
{
    uint8_t p;
    in_audio = 1;
    p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        int32_t *o = &abuf[fm1_audio_free_half() * HALF_WORDS];
        uint32_t i, b;
        for (i = 0; i < HALF_WORDS; i++)
            o[i] = 0;
        UAC_ONLY(uac_render_start());
        app_audio(o, HALF_FRAMES);
        for (i = 0; i < HALF_WORDS; i++) {
            int32_t v = (o[i] * master_q12) >> 12;
            o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
        }
        for (b = 0; b < HALF_FRAMES; b += 32u)
            UAC_ONLY(uac_tap(o + 2u * b, 32u));   /* the computer records what the speaker plays */
        for (i = 0; i < HALF_WORDS; i++)
            o[i] <<= 7;
        fm1_audio_ack_half();
    }
    in_audio = 0;
}
extern void isr_alnk0(void);

/* ---- the main loop's duties: watchdog, USB, the installer's update request, the MASTER knob */
static void platform_poll(void)
{
    static int32_t knob_avg = 512 * 16;
    int32_t a;
    fm1_wdt_feed();
    usb_retry(fm1_ms);
#ifdef APP_SYSEX_HOOK
    APP_SYSEX_HOOK();                           /* (the app's own SysEx first: Star Distroyer's read-only diagnosis;
                                                   what it leaves goes on to the installer's handshake) */
#endif
    ota_service();
    if (usb.ota_req) {
        usb.ota_req = 0;
        if (flash_ok)
            ota_session();                      /* returns only if nothing was committed */
    }
    if (usb.uboot_req) {
        fm1_audio_stop();
        lcd_fill(0, 0, 240, 240, C_BLACK);
        draw_text_box(0, 110, 240, &FONT_S, "UBOOT (USB)", C_WHITE, 1);
        usb_detach();
        fm1_delay_ms(30);
        bootguard.pending = 0;
        fm1_enter_uboot();
    }
    if (fm1_ms >= 30000u && bootguard.pending)
        bootguard_clear(&bootguard);            /* 30 s up: this firmware boots */
    {                                           /* the output let out once the codec has settled on zeros (hal/fm1_audio.h:
                                                   at once it popped at every power-on; the splash is silent) */
        static uint8_t open;
        if (!open && fm1_ms >= 1000u) {
            fm1_audio_unmute();
            open = 1;
        }
    }
    if ((a = fm1_adc_read(FM1_ADC_MASTER)) >= 0) {
        uint32_t k10;
        knob_avg += (a * 16 - knob_avg) / 8;
        k10 = (uint32_t)(knob_avg / 16);
        master_q12 = (int32_t)((k10 * k10) >> 8);
    }
}

/* The crash screen: the whole record, 20 s (a photo of it is the report). Left the CPU's: the vector, PC, RETS (as
 * before), the guards' causes (EMU_MSG, DBG_MSG), SP, PSR, ICFG, the time up (ms), the count (early << 16), the core
 * that took it; right the last four branches (ETM) and the second core's own: why it gave up, its faults, PC, RETS,
 * DBG, EMU (fm1_cpu1.h; a fault there can raise CPU0's exception too). Star Distroyer's, 2026-11-17 (README) */
#if FM1_CPU1
/* the second core's own record at the crash, kept through the restart (.noinit) for the diagnosis over USB (the app's
 * sd_diag_service): its fault, why it gave up, the mailbox's refusals and the zero word's misreads */
#define FM1_C1_LAST_MAGIC 0x4331414Cu          /* "C1AL" */
struct { uint32_t magic, count, dbg, emu, pc, rets, gave_up, rejected, misread, probe_bad, probe_last; }
    fm1_c1_last __attribute__((section(".noinit")));
#endif
static void fm1_fault(const fm1_crash_t *c)
{
    static const char L[21][4] = {"VEC", "PC ", "RET", "EMU", "DBG", "SP ", "PSR", "ICF", "UPT", "CNT", "COR",
                                  "ET0", "ET1", "ET2", "ET3", "C1G", "C1N", "C1P", "C1R", "C1D", "C1E"};
    char b[16];
    uint32_t i, t0, v[21] = {c->vec, c->pc, c->rets, c->emu, c->dbg, c->sp, c->psr, c->icfg, c->uptime_ms,
                             c->count | c->early << 16, 0, c->etm[0], c->etm[1], c->etm[2], c->etm[3]};
#if FM1_CPU1
    fm1_c1_last.magic = FM1_C1_LAST_MAGIC;
    fm1_c1_last.count = fm1_cpu1_fault.count;
    fm1_c1_last.dbg = fm1_cpu1_fault.dbg;
    fm1_c1_last.emu = fm1_cpu1_fault.emu;
    fm1_c1_last.pc = fm1_cpu1_fault.pc;
    fm1_c1_last.rets = fm1_cpu1_fault.rets;
    fm1_c1_last.gave_up = fm1_cpu1_gave_up;
    fm1_c1_last.rejected = fm1_cpu1_mb.rejected;
    fm1_c1_last.misread = fm1_cpu1_mb.misread;
    fm1_c1_last.probe_bad = fm1_cpu1_probe.bad;
    fm1_c1_last.probe_last = fm1_cpu1_probe.last;
    v[10] = fm1_cnum();
    v[15] = (uint32_t)fm1_cpu1_gave_up | (uint32_t)fm1_cpu1_on << 16;
    v[16] = fm1_cpu1_fault.count;
    v[17] = fm1_cpu1_fault.pc;
    v[18] = fm1_cpu1_fault.rets;
    v[19] = fm1_cpu1_fault.dbg;
    v[20] = fm1_cpu1_fault.emu;
#endif
    fm1_audio_stop();
    lcd_fill(0, 0, 240, 240, RGB(160, 0, 0));
    draw_text_box(0, 20, 240, &FONT_S, APP_NAME " CRASH", C_WHITE, 1);
    for (i = 0; i < 21u; i++) {
        uint32_t k;
        for (k = 0; k < 3u; k++) b[k] = L[i][k];
        b[3] = ' ';
        for (k = 0; k < 8u; k++) b[4u + k] = "0123456789ABCDEF"[(v[i] >> (28u - 4u * k)) & 15u];
        b[12] = 0;
        draw_text_box(i < 11u ? 2u : 122u, 44u + (i % 11u) * 17u, 116, &FONT_S, b, C_WHITE, 0);
    }
    t0 = fm1_ticks();
    while ((uint32_t)(fm1_ticks() - t0) < 20000u * 1000u * FM1_TICKS_PER_US)
        fm1_wdt_feed();
    fm1_reboot();
}

void fm1_cstart(void)
{
    extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
    extern uint32_t _pool_start[], _pool_end[], _rt_start[], _rt_end[], _rt_load[];
    uint32_t *s, *d, p3, boot_mode;
    fm1_cpu1_stop();                            /* (a reset that left the second core running: registers only) */
    fm1_time_init();
    fm1_reset_reason();
    p3 = fm1_boot.p3_rst;
    fm1_wdt_arm(0x0D);
    if (boot_trail.magic != BOOT_TRAIL_MAGIC) {
        boot_trail.magic = BOOT_TRAIL_MAGIC;
        boot_trail.hist = 0;
    }
    boot_trail.hist = (boot_trail.hist << 10 | (p3 & 0x7Fu) << 3 | BS_START) & 0x3FFFFFFFu;   /* (this start) */
    if ((p3 & 1u) && !(p3 & (4u | 0x40u)))
        bootguard_clear(&bootguard);
    boot_mode = bootguard_begin(&bootguard);
    if (boot_mode == BOOT_ROM)
        fm1_enter_uboot();
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++) *d = 0;
    for (d = _pool_start; d < _pool_end; d++) *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++) *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++) *d = *s;
    fm1_mailbox_clear();
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    fm1_boot.p3_rst = (uint8_t)p3;
    if (boot_mode == BOOT_RECOVERY)
        recovery_why = RW_STARTS;               /* (two starts in a row ended early: the boot guard) */
    else if (recovery_key(recovery_seen))
        recovery_why = RW_KEY1;                 /* OCT- at power-on */
    if (recovery_why)
        recovery_main();                        /* the USB rescue */
#if BOARD_SMK37
    smk_jedec = FL_FAR(fl_jedec_ram)();         /* (the panel check shows it: units may carry another part) */
    flash_ok = FL_JEDEC_OK(smk_jedec);
#else
    flash_ok = FL_JEDEC_OK(FL_FAR(fl_jedec_ram)());
#endif
    ota_boot_cleanup();
    lcd_init();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    boot_stage(BS_SCREEN);
    fm1_input_init();
    fm1_adc_init();
    if (recovery_key(recovery_seen + 4)) {      /* OCT- held: a second look, with the LCD and the inputs as they play
                                                   (an FM-1 has started as ever with OCT- held at power-on);
                                                   before the second core, the audio and USB */
        recovery_why = RW_KEY2;
        recovery_main();
    }
#if BOARD_SMK37
    smk_trim_read();                            /* (after fm1_input_init: it sets the defaults first) */
    smk_owner_check();
#endif
    fm1_clock_read(fm1_clk);                    /* (before the second core and the audio: nothing else runs) */
    boot_stage(BS_CORES);
#if FM1_CPU1
    fm1_supply_was = fm1_supply_now = fm1_supply_read();
    if (APP_CORES() < 2) {                      /* (the app's choice, one: the supplies as they are, none started) */
        fm1_cpu1_gave_up = FM1_CPU1_OFF;
    } else {                                    /* two: the core's supplies to the stock firmware's first
                                                   (hal/fm1_sys.h: at the SPL's a second core corrupted the first's
                                                   stack on a real FM-1), the second core then, before
                                                   the audio and the timers (its start that works); barred (it failed
                                                   since power-on) it stays held */
        fm1_supply_stock();
        fm1_delay_ms(2u);
        fm1_supply_now = fm1_supply_read();
        {
            const char *v = APP_NAME " " APP_VER;
            uint32_t h = 2166136261u;
            while (*v) h = (h ^ (uint8_t)*v++) * 16777619u;
            fm1_cpu1_bar_build(h);              /* (a new build: two cores again) */
            fm1_cpu1_start();
        }
    }
#endif
    boot_stage(BS_AUDIO);
    fm1_audio_init(abuf, HALF_WORDS, isr_alnk0, 3);   /* (abuf is zero: .bss) */
    boot_stage(BS_USB);
    usb_start();
#if FELUCCA_UART
    uart_midi_init();                           /* before TIMER5: PORTH read-modify-write */
#endif
    fm1_timer5_start(isr_timer5, 4);
    fm1_guard_lock_top();
    fm1_irq_enable_all();
    boot_stage(BS_APP);
    app_main();
    for (;;)
        platform_poll();
}
#endif
