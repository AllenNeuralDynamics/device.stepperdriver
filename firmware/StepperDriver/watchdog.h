/*
 * watchdog.h - the hardware watchdog, the reset record and the breadcrumbs.
 *
 * Everything the application does runs in the core's LOW-level slot interrupt
 * (TCC1). The watchdog is fed once per millisecond, as the last statement of
 * core_callback_t_1ms, so a wedge at LOW level or above, or interrupts left off,
 * resets the MCU within one watchdog period; the reset stops the step timers.
 *
 * main arms it with a long period (WD_PERIOD_BOOT): the core starts TCC1 before
 * core_callback_initialize_hardware, which takes over 500 ms, so the first slot
 * interrupt waits for TCC1 to wrap, up to 1 s after interrupts are enabled. The
 * first core_callback_t_1ms sets the running period (wd_settle).
 *
 * A record in .noinit RAM survives the reset. hwbp_app_initialize evaluates it
 * (wd_boot) before the core starts, and the ResetStatus register reports it:
 * why the board last started, how many fault resets it has had since power-on,
 * and where the firmware was (stage and last register) before the reset.
 *
 * The core's EEPROM writes busy-wait for seconds inside the slot interrupt. The
 * wrapped eeprom_wr_byte makes motion safe on the first byte, lengthens the
 * period (WD_PERIOD_EEPROM) and feeds before every byte; each such save ends in
 * a requested reset.
 */
#ifndef _WATCHDOG_H_
#define _WATCHDOG_H_
#include <stdint.h>
#include <avr/io.h>

/* ResetStatus Cause */
#define WD_CAUSE_POWER_ON   0   /* power-on, brown-out or external reset */
#define WD_CAUSE_REQUESTED  1   /* the core's reset: ResetDevice, or after a register save */
#define WD_CAUSE_TIMEOUT    2   /* watchdog timeout: the firmware stopped running */
#define WD_CAUSE_HALT       3   /* the core's halt path (a slot overran) */
#define WD_CAUSE_MOTION     4   /* motion_check failed: Stage is 16 * check + motor */

/* Breadcrumb stages (ResetStatus Stage) */
#define WD_STAGE_BEFORE_EXEC  1   /* core_callback_t_before_exec */
#define WD_STAGE_T1MS         2   /* core_callback_t_1ms entry (queued requests) */
#define WD_STAGE_HOMING       3   /* homing_tick_1ms */
#define WD_STAGE_PLANNER      4   /* motion_tick_1ms */
#define WD_STAGE_AFTER_EXEC   5   /* core_callback_t_after_exec */
#define WD_STAGE_REGISTER     6   /* inside a register read or write handler */
#define WD_STAGE_CORE         7   /* back in the core after a register handler */

/* Watchdog period while running: the shortest the chip offers. The overtravel
 * after a hang scales with it (WATCHDOG_PLAN.md). The longest feed gap measured
 * under the bench loads is 1.18 ms (15_slot_margins.py, 10_planner_timing.py). */
#define WD_PERIOD          WDT_PER_8CLK_gc
/* Period from main to the first slot: longer than one TCC1 period (1 s) at the
 * oscillator's worst tolerance. */
#define WD_PERIOD_BOOT     WDT_PER_2KCLK_gc
/* Period while the core writes EEPROM (a register save, a restore to defaults, a
 * device name). The writes overrun the slot, so TCC1 passes its next compare and
 * the next slot (and feed) waits for TCC1 to wrap: up to 1 s after the handler
 * returns. Motion is already safe and a reset always follows. */
#define WD_PERIOD_EEPROM   WDT_PER_2KCLK_gc

typedef struct
{
	uint16_t magic;
	uint8_t  check;        /* over cause, fault_count and intent */
	uint8_t  cause;
	uint8_t  fault_count;
	uint8_t  intent;       /* set just before a reset the firmware means to make */
	volatile uint8_t stage;      /* breadcrumbs, not covered by the check */
	volatile uint8_t last_reg;
} wd_record_t;

extern wd_record_t wd_record;

/* Evaluate the record and the reset flags. First thing in hwbp_app_initialize. */
void wd_boot(void);
/* Enable the watchdog (WD_PERIOD_BOOT). In main, after hwbp_app_initialize,
 * before interrupts. */
void wd_arm(void);
/* Set the running period once: called every ms from core_callback_t_1ms, right
 * after the feed, so the count is near zero when the short period takes effect.
 * Never waits: while a watchdog write is still synchronising (a few ms) it tries
 * again the next ms. */
void wd_settle(void);
/* The core's halt path is about to blink until the watchdog resets the board. */
void wd_note_halt(void);
/* motion_check failed (code: 16 * check + motor): stop the step timers, drivers
 * off, record it and withhold the feed; the watchdog resets the board. */
void wd_motion_fault(uint8_t code) __attribute__((noreturn));

/* Values reported by ResetStatus, fixed at boot */
uint8_t wd_cause(void);
uint8_t wd_fault_count(void);
uint8_t wd_reported_stage(void);
uint8_t wd_reported_register(void);
/* The RST.STATUS flags seen at boot, before they were cleared */
uint8_t wd_reset_flags(void);
/* The cause is a fault (watchdog timeout or halt): the drivers stay off */
static inline uint8_t wd_fault_reset(void)
{
	uint8_t c = wd_cause();
	return c == WD_CAUSE_TIMEOUT || c == WD_CAUSE_HALT || c == WD_CAUSE_MOTION;
}

/* Breadcrumbs: a store each, cheap enough for every slot */
#define wd_stage(s)        (wd_record.stage = (s))
#define wd_register(add)   (wd_record.last_reg = (add))

/* The feed. Only core_callback_t_1ms and the EEPROM wrapper call it. */
#define wd_feed()          __asm__ __volatile__("wdr" ::: "memory")

#ifdef MOTION_PROFILE_1MS
/* Profiling build: the longest interval between feeds since the last call, in
 * TCC1 ticks (32 us), saturated at 255; clears it. */
uint8_t wd_take_feed_gap_max(void);
void wd_feed_gap_sample(void);
#endif

#endif /* _WATCHDOG_H_ */
