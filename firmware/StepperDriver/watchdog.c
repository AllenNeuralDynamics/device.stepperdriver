/*
 * watchdog.c - see watchdog.h.
 */
#include <avr/io.h>
#include "cpu.h"
#include "watchdog.h"
#include "app_ios_and_regs.h"
#include <avr/interrupt.h>

#define WD_MAGIC 0x57D6u

/* Kept across resets (not cleared by the C start-up code) */
wd_record_t wd_record __attribute__((section(".noinit")));

static uint8_t boot_flags;
static uint8_t boot_stage;
static uint8_t boot_register;
static uint8_t state;   /* WD_ARMED | WD_SETTLED | WD_EEPROM_SAFE */
#define WD_ARMED        1
#define WD_SETTLED      2
#define WD_EEPROM_SAFE  4

static uint8_t record_check(void)
{
	return (uint8_t)(0xA5 ^ wd_record.cause ^ (uint8_t)(wd_record.fault_count << 1) ^ (uint8_t)(wd_record.intent << 3));
}

static void record_seal(void)
{
	wd_record.check = record_check();
}

static void fault(uint8_t cause)
{
	wd_record.cause = cause;
	if (wd_record.fault_count != 0xFF) wd_record.fault_count++;
}

void wd_boot(void)
{
	uint8_t flags = RST.STATUS;
	RST.STATUS = flags;   /* the flags are cleared by writing them back */
	boot_flags = flags;

	uint8_t valid = wd_record.magic == WD_MAGIC && wd_record.check == record_check();

	if (!valid || (flags & (RST_PORF_bm | RST_BORF_bm)))
	{
		/* Power-on (or a record the bootloader did not leave intact) */
		wd_record.magic = WD_MAGIC;
		wd_record.cause = WD_CAUSE_POWER_ON;
		wd_record.fault_count = 0;
		wd_record.stage = 0;
		wd_record.last_reg = 0;
	}
	else if ((flags & RST_WDRF_bm) || flags == 0)
	{
		/* A watchdog reset. flags == 0: something before the app (the bootloader)
		   cleared them, so the record alone decides. */
		if (wd_record.intent == WD_CAUSE_REQUESTED)  wd_record.cause = WD_CAUSE_REQUESTED;
		else if (wd_record.intent == WD_CAUSE_HALT)  fault(WD_CAUSE_HALT);
		else if (wd_record.intent == WD_CAUSE_MOTION) fault(WD_CAUSE_MOTION);
		else                                         fault(WD_CAUSE_TIMEOUT);
	}
	else
	{
		/* External, PDI, software or spike reset: not a fault, keep the count */
		wd_record.cause = WD_CAUSE_POWER_ON;
	}

	boot_stage = wd_record.stage;
	boot_register = wd_record.last_reg;
	if (wd_record.cause == WD_CAUSE_POWER_ON) boot_stage = boot_register = 0;

	wd_record.intent = 0;
	wd_record.stage = 0;
	wd_record.last_reg = 0;
	record_seal();
}

static void wait_sync(void)
{
	while (WDT.STATUS & WDT_SYNCBUSY_bm);
}

/* CTRL writes are ignored while a previous one is still synchronising to the
 * watchdog clock (a few ms), so wait before and after each. */
static void set_period(uint8_t per)
{
	wait_sync();
	wdt_enable(per);   /* the core's: protected write of PER | ENABLE | CEN */
	wait_sync();
}

void wd_arm(void)
{
	set_period(WD_PERIOD_BOOT);   /* enabling starts the count from zero: no feed needed */
	state |= WD_ARMED;
}

void wd_settle(void)
{
	if (state & WD_SETTLED) return;
	if (WDT.STATUS & WDT_SYNCBUSY_bm) return;   /* never wait inside the slot */
	wdt_enable(WD_PERIOD);
	state |= WD_SETTLED;
}

void wd_note_halt(void)
{
	wd_record.intent = WD_CAUSE_HALT;
	record_seal();
}

/* Step timers off, drivers off, and the interlock will not switch them back on */
static void motion_safe(void)
{
	extern uint8_t motors_enabled_mask;
	timer_type0_stop(&TCC0);
	timer_type0_stop(&TCD0);
	timer_type0_stop(&TCE0);
	timer_type0_stop(&TCF0);
	motors_enabled_mask = 0;
	clr_DRIVE_ENABLE_M0;
	clr_DRIVE_ENABLE_M1;
	clr_DRIVE_ENABLE_M2;
	clr_DRIVE_ENABLE_M3;
}

void wd_motion_fault(uint8_t code)
{
	motion_safe();
	wd_record.stage = code;   /* the breadcrumb is known: the 1 ms callback, after the planner */
	wd_record.intent = WD_CAUSE_MOTION;
	record_seal();
	cli();
	while (1);   /* no feed: the watchdog resets the board */
}

uint8_t wd_cause(void)            { return wd_record.cause; }
uint8_t wd_fault_count(void)      { return wd_record.fault_count; }
uint8_t wd_reported_stage(void)   { return boot_stage; }
uint8_t wd_reported_register(void){ return boot_register; }
uint8_t wd_reset_flags(void)      { return boot_flags; }

/************************************************************************/
/* The core's calls, wrapped (-Wl,--wrap=...)                            */
/************************************************************************/
void __real_wdt_reset_device(void);
void __real_eeprom_wr_byte(uint16_t addr, uint8_t byte);

/* Every reset the core asks for (ResetDevice, the reset after any EEPROM save) */
void __wrap_wdt_reset_device(void)
{
	wd_record.intent = WD_CAUSE_REQUESTED;
	record_seal();
	__real_wdt_reset_device();
}

/* The core writes EEPROM inside the slot interrupt, a byte at a time, each
 * waiting for the previous one: seconds for a register save, with no feed. Make
 * motion safe first (the save always ends in a reset), then feed every byte. */
void __wrap_eeprom_wr_byte(uint16_t addr, uint8_t byte)
{
	if (state & WD_ARMED)
	{
		if (!(state & WD_EEPROM_SAFE))
		{
			state |= WD_EEPROM_SAFE;
			motion_safe();
			set_period(WD_PERIOD_EEPROM);
			state |= WD_SETTLED;   /* keep the long period until the reset that follows */
		}
		wd_feed();
	}
	__real_eeprom_wr_byte(addr, byte);
}

#ifdef MOTION_PROFILE_1MS
static uint16_t last_feed;
static uint8_t  have_last_feed;
static uint8_t  gap_max;

/* Called right before the feed in core_callback_t_1ms */
void wd_feed_gap_sample(void)
{
	uint8_t sreg = SREG;
	cli();
	uint16_t now = TCC1.CNT;   /* 32 us ticks, period 31250 (1 s) */
	SREG = sreg;
	if (have_last_feed)
	{
		uint16_t gap = now >= last_feed ? (uint16_t)(now - last_feed) : (uint16_t)(now + 31250u - last_feed);
		uint8_t g = gap > 255 ? 255 : (uint8_t)gap;
		if (g > gap_max) gap_max = g;
	}
	last_feed = now;
	have_last_feed = 1;
}

uint8_t wd_take_feed_gap_max(void)
{
	uint8_t g = gap_max;
	gap_max = 0;
	return g;
}
#endif
