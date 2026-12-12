/*
 * watchdog.h - the hardware watchdog, the reset record and the breadcrumbs.
 *
 * Everything the application does runs in the core's LOW-level slot interrupt
 * (TCC1). The watchdog is fed once per millisecond, as the last statement of
 * core_callback_t_1ms, so a wedge at LOW level or above, or interrupts left off,
 * resets the MCU within one watchdog period; the reset stops the step timers.
 *
 * A record in .noinit RAM survives the reset. hwbp_app_initialize evaluates it
 * (wd_boot) before the core starts, and the ResetStatus register reports it:
 * why the board last started, how many fault resets it has had since power-on,
 * and where the firmware was (stage and last register) before the reset.
 *
 * The core's EEPROM writes busy-wait for seconds inside the slot interrupt. The
 * wrapped eeprom_wr_byte makes motion safe on the first byte, lengthens the
 * period and feeds before every byte; each such save ends in a requested reset.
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

/* Breadcrumb stages (ResetStatus Stage) */
#define WD_STAGE_BEFORE_EXEC  1   /* core_callback_t_before_exec */
#define WD_STAGE_T1MS         2   /* core_callback_t_1ms entry (queued requests) */
#define WD_STAGE_HOMING       3   /* homing_tick_1ms */
#define WD_STAGE_PLANNER      4   /* motion_tick_1ms */
#define WD_STAGE_AFTER_EXEC   5   /* core_callback_t_after_exec */
#define WD_STAGE_REGISTER     6   /* inside a register read or write handler */
#define WD_STAGE_CORE         7   /* back in the core after a register handler */

/* Watchdog period while running. The overtravel after a hang scales with it
 * (WATCHDOG_PLAN.md); the core's PER_WDT_xx values. */
#define WD_PERIOD          WDT_PER_32CLK_gc
/* Period while the core writes EEPROM: longer than one byte write. */
#define WD_PERIOD_EEPROM   WDT_PER_256CLK_gc   /* the core's PER_WDT_250ms names a constant the device header lacks */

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
/* Enable the watchdog. In main, after hwbp_app_initialize, before interrupts. */
void wd_arm(void);
/* The core's halt path is about to blink until the watchdog resets the board. */
void wd_note_halt(void);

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
	return c == WD_CAUSE_TIMEOUT || c == WD_CAUSE_HALT;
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
