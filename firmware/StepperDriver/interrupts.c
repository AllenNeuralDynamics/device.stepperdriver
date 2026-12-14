#include "cpu.h"
#include "hwbp_core_types.h"
#include "app_ios_and_regs.h"
#include "app_funcs.h"
#include "hwbp_core.h"

#include "stepper_control.h"
#include "homing.h"
#include "interlock.h"

/************************************************************************/
/* Declare application registers                                        */
/************************************************************************/
extern AppRegs app_regs;
extern uint8_t motors_enabled_mask;   /* app_funcs.c: drivers the host has enabled */

/************************************************************************/
/* Interrupts from Timers                                               */
/************************************************************************/
// ISR(TCC0_OVF_vect, ISR_NAKED)
// ISR(TCD0_OVF_vect, ISR_NAKED)
// ISR(TCE0_OVF_vect, ISR_NAKED)
// ISR(TCF0_OVF_vect, ISR_NAKED)
// 
// ISR(TCC0_CCA_vect, ISR_NAKED)
// ISR(TCD0_CCA_vect, ISR_NAKED)
// ISR(TCE0_CCA_vect, ISR_NAKED)
// ISR(TCF0_CCA_vect, ISR_NAKED)
// 
// ISR(TCD1_OVF_vect, ISR_NAKED)
// 
// ISR(TCD1_CCA_vect, ISR_NAKED)


uint8_t inputs_previous_read = 0;

/* InputNOpMode stops leave a homing motor alone: homing watches its own edges.
 * Any other motor is cancelled even when idle: a move acknowledged but not yet
 * launched (held for a staged profile, a pending jog, a queued follow-on) would
 * otherwise start after the stop edge. */
static void stop_unless_homing(uint8_t motor)
{
	if (!homing_is_active(motor)) axis_cancel(motor);
}

/************************************************************************/ 
/* INPUT0                                                               */
/************************************************************************/
ISR(PORTK_INT0_vect, ISR_NAKED)
{
	uint8_t inputs_current_read = inputs_previous_read;
	bool line_high = read_INPUT0 ? true : false;
	
	/* Homing first: it stops its motor at the next pulse on the endstop edge */
	homing_input_edge(0, line_high);
	
	if (line_high)
	{
		inputs_current_read &= ~B_INPUT0;
		
		if (app_regs.REG_INPUT0_OP_MODE & 0x20)	// Means it's configured to stop when falling
		{
			stop_unless_homing(app_regs.REG_INPUT0_OP_MODE & 0x03);
		}
	}
	else
	{
		inputs_current_read |= B_INPUT0;
		
		if (app_regs.REG_INPUT0_OP_MODE & 0x10)	// Means it's configured to stop when rising
		{
			stop_unless_homing(app_regs.REG_INPUT0_OP_MODE & 0x03);
		}
	}
	
	if (inputs_current_read != inputs_previous_read)
	{
		app_regs.REG_DIGITAL_INPUT_STATE = ((inputs_previous_read ^ inputs_current_read) << 4) | (inputs_current_read & 0x0F);
		core_func_send_event(ADD_REG_DIGITAL_INPUT_STATE, true);
		
		inputs_previous_read = inputs_current_read;
	}
	
	/* MotorStopped is sent by the 1 ms callback once the motor has stopped */
	
	reti();
}

/************************************************************************/ 
/* INPUT1                                                               */
/************************************************************************/
ISR(PORTQ_INT0_vect, ISR_NAKED)
{
	uint8_t inputs_current_read = inputs_previous_read;
	bool line_high = read_INPUT1 ? true : false;
	
	/* Homing first: it stops its motor at the next pulse on the endstop edge */
	homing_input_edge(1, line_high);
	
	if (line_high)
	{
		inputs_current_read &= ~B_INPUT1;
		
		if (app_regs.REG_INPUT1_OP_MODE & 0x20)	// Means it's configured to stop when falling
		{
			stop_unless_homing(app_regs.REG_INPUT1_OP_MODE & 0x03);
		}
	}
	else
	{
		inputs_current_read |= B_INPUT1;
		
		if (app_regs.REG_INPUT1_OP_MODE & 0x10)	// Means it's configured to stop when rising
		{
			stop_unless_homing(app_regs.REG_INPUT1_OP_MODE & 0x03);
		}
	}
	
	if (inputs_current_read != inputs_previous_read)
	{
		app_regs.REG_DIGITAL_INPUT_STATE = ((inputs_previous_read ^ inputs_current_read) << 4) | (inputs_current_read & 0x0F);
		core_func_send_event(ADD_REG_DIGITAL_INPUT_STATE, true);
		
		inputs_previous_read = inputs_current_read;
	}
	
	/* MotorStopped is sent by the 1 ms callback once the motor has stopped */
	
	reti();
}

/************************************************************************/ 
/* INPUT2                                                               */
/************************************************************************/
ISR(PORTC_INT0_vect, ISR_NAKED)
{
	uint8_t inputs_current_read = inputs_previous_read;
	bool line_high = read_INPUT2 ? true : false;
	
	/* Homing first: it stops its motor at the next pulse on the endstop edge */
	homing_input_edge(2, line_high);
	
	if (line_high)
	{
		inputs_current_read &= ~B_INPUT2;
		
		if (app_regs.REG_INPUT2_OP_MODE & 0x20)	// Means it's configured to stop when falling
		{
			stop_unless_homing(app_regs.REG_INPUT2_OP_MODE & 0x03);
		}
	}
	else
	{
		inputs_current_read |= B_INPUT2;
		
		if (app_regs.REG_INPUT2_OP_MODE & 0x10)	// Means it's configured to stop when rising
		{
			stop_unless_homing(app_regs.REG_INPUT2_OP_MODE & 0x03);
		}
	}
	
	if (inputs_current_read != inputs_previous_read)
	{
		app_regs.REG_DIGITAL_INPUT_STATE = ((inputs_previous_read ^ inputs_current_read) << 4) | (inputs_current_read & 0x0F);
		core_func_send_event(ADD_REG_DIGITAL_INPUT_STATE, true);
		
		inputs_previous_read = inputs_current_read;
	}
	
	/* MotorStopped is sent by the 1 ms callback once the motor has stopped */
	
	reti();
}

/************************************************************************/ 
/* INPUT3                                                               */
/************************************************************************/
ISR(PORTH_INT0_vect, ISR_NAKED)
{
	uint8_t inputs_current_read = inputs_previous_read;
	bool line_high = read_INPUT3 ? true : false;
	
	/* Homing first: it stops its motor at the next pulse on the endstop edge */
	homing_input_edge(3, line_high);
	
	if (line_high)
	{
		inputs_current_read &= ~B_INPUT3;
		
		if (app_regs.REG_INPUT3_OP_MODE & 0x20)	// Means it's configured to stop when falling
		{
			stop_unless_homing(app_regs.REG_INPUT3_OP_MODE & 0x03);
		}
	}
	else
	{
		inputs_current_read |= B_INPUT3;
		
		if (app_regs.REG_INPUT3_OP_MODE & 0x10)	// Means it's configured to stop when rising
		{
			stop_unless_homing(app_regs.REG_INPUT3_OP_MODE & 0x03);
		}
	}
	
	if (inputs_current_read != inputs_previous_read)
	{
		app_regs.REG_DIGITAL_INPUT_STATE = ((inputs_previous_read ^ inputs_current_read) << 4) | (inputs_current_read & 0x0F);
		core_func_send_event(ADD_REG_DIGITAL_INPUT_STATE, true);
		
		inputs_previous_read = inputs_current_read;
	}
	
	/* MotorStopped is sent by the 1 ms callback once the motor has stopped */
	
	reti();
}

/************************************************************************/ 
/* ERROR_M0                                                             */
/************************************************************************/
ISR(PORTC_INT1_vect, ISR_NAKED)
{
	io_pin2in(&PORTC, 2, PULL_IO_UP, SENSE_IO_NO_INT_USED);
	io_set_int(&PORTC, INT_LEVEL_OFF, 1, (1<<2), false);
	
	uint8_t prev_reg = app_regs.REG_MOTOR_RAISED_ERROR;	
	
	clr_DRIVE_ENABLE_M0;
	motors_enabled_mask &= (uint8_t)~B_MOTOR0;   /* a faulted driver is not switched back on (interlock recovery) */
	axis_cancel(0);   /* reported by the 1 ms callback */
	homing_lost(B_MOTOR0);
	clr_LED_M0;
		
	app_regs.REG_MOTOR_RAISED_ERROR |= B_MOTOR0;
		
	if (prev_reg != app_regs.REG_MOTOR_RAISED_ERROR)
	{
		core_func_send_event(ADD_REG_MOTOR_RAISED_ERROR, true);
	}
	
	reti();
}

/************************************************************************/ 
/* ERROR_M1                                                             */
/************************************************************************/
ISR(PORTD_INT1_vect, ISR_NAKED)
{
	io_pin2in(&PORTD, 2, PULL_IO_UP, SENSE_IO_NO_INT_USED);
	io_set_int(&PORTD, INT_LEVEL_OFF, 1, (1<<2), false);
	
	uint8_t prev_reg = app_regs.REG_MOTOR_RAISED_ERROR;
	
	clr_DRIVE_ENABLE_M1;
	motors_enabled_mask &= (uint8_t)~B_MOTOR1;   /* a faulted driver is not switched back on (interlock recovery) */
	axis_cancel(1);   /* reported by the 1 ms callback */
	homing_lost(B_MOTOR1);
	clr_LED_M1;
		
	app_regs.REG_MOTOR_RAISED_ERROR |= B_MOTOR1;
		
	if (prev_reg != app_regs.REG_MOTOR_RAISED_ERROR)
	{
		core_func_send_event(ADD_REG_MOTOR_RAISED_ERROR, true);
	}
	
	reti();
}

/************************************************************************/ 
/* ERROR_M2                                                             */
/************************************************************************/
ISR(PORTE_INT1_vect, ISR_NAKED)
{
	io_pin2in(&PORTE, 2, PULL_IO_UP, SENSE_IO_NO_INT_USED);
	io_set_int(&PORTE, INT_LEVEL_OFF, 1, (1<<2), false);
	
	uint8_t prev_reg = app_regs.REG_MOTOR_RAISED_ERROR;
	
	clr_DRIVE_ENABLE_M2;
	motors_enabled_mask &= (uint8_t)~B_MOTOR2;   /* a faulted driver is not switched back on (interlock recovery) */
	axis_cancel(2);   /* reported by the 1 ms callback */
	homing_lost(B_MOTOR2);
	clr_LED_M2;
	
	app_regs.REG_MOTOR_RAISED_ERROR |= B_MOTOR2;
	
	if (prev_reg != app_regs.REG_MOTOR_RAISED_ERROR)
	{
		core_func_send_event(ADD_REG_MOTOR_RAISED_ERROR, true);
	}
	
	reti();
}

/************************************************************************/ 
/* ERROR_M3                                                             */
/************************************************************************/
ISR(PORTJ_INT1_vect, ISR_NAKED)
{
	io_pin2in(&PORTJ, 5, PULL_IO_UP, SENSE_IO_NO_INT_USED);
	io_set_int(&PORTJ, INT_LEVEL_OFF, 1, (1<<5), false);
	
	uint8_t prev_reg = app_regs.REG_MOTOR_RAISED_ERROR;
		
	clr_DRIVE_ENABLE_M3;
	motors_enabled_mask &= (uint8_t)~B_MOTOR3;   /* a faulted driver is not switched back on (interlock recovery) */
	axis_cancel(3);   /* reported by the 1 ms callback */
	homing_lost(B_MOTOR3);
	clr_LED_M3;
		
	app_regs.REG_MOTOR_RAISED_ERROR |= B_MOTOR3;		
		
	if (prev_reg != app_regs.REG_MOTOR_RAISED_ERROR)
	{
		core_func_send_event(ADD_REG_MOTOR_RAISED_ERROR, true);
	}
	
	reti();
}

/************************************************************************/ 
/* EMERGENCY (interlock, see interlock.h)                               */
/************************************************************************/
/* 0: the debounce has completed and the drivers may be on. Otherwise the
 * drivers are off and this counts 10 ms steps of uninterrupted permission. */
uint8_t enable_counter = 1;

bool interlock_permits(void)
{
	if (app_regs.REG_INTERLOCK_ENABLED == GM_INTERLOCK_ENABLED_CONFIG_CLOSED)
		return read_EMERGENCY ? false : true;    /* connector closed */
	return read_EMERGENCY ? true : false;        /* connector open */
}

bool interlock_ready(void)
{
	return enable_counter == 0 && interlock_permits();
}

static bool any_driver_on(void)
{
	/* DRIVE_ENABLE is active low: a pin that reads low is a driver switched on */
	return !read_DRIVE_ENABLE_M0 || !read_DRIVE_ENABLE_M1 || !read_DRIVE_ENABLE_M2 || !read_DRIVE_ENABLE_M3;
}

/* All drivers off, all motion dropped, homing lost. Safe to call again. */
static void interlock_trip(void)
{
	bool was_ready = (enable_counter == 0);
	enable_counter = 1;

	/* Stops are reported by the 1 ms callback */
	axis_cancel(0);
	axis_cancel(1);
	axis_cancel(2);
	axis_cancel(3);
	homing_lost(B_MOTOR0 | B_MOTOR1 | B_MOTOR2 | B_MOTOR3);

	clr_DRIVE_ENABLE_M0; clr_LED_M0;
	clr_DRIVE_ENABLE_M1; clr_LED_M1;
	clr_DRIVE_ENABLE_M2; clr_LED_M2;
	clr_DRIVE_ENABLE_M3; clr_LED_M3;

	if (was_ready)
	{
		app_regs.REG_DEVICE_STATE = GM_DEVICE_STATE_MODE_DISABLED;
		core_func_send_event(ADD_REG_DEVICE_STATE, true);
	}
}

void interlock_check(void)
{
	if (interlock_permits()) return;
	if (enable_counter == 0 || any_driver_on()) interlock_trip();
	enable_counter = 1;   /* restart the re-enable debounce */
}

/* The debounce has completed: switch the enabled drivers back on, except those
 * with a latched fault. */
static void enable_motors(void)
{
	app_read_REG_MOTOR_RAISED_ERROR();   /* sample the fault lines as well */
	motors_enabled_mask &= (uint8_t)~app_regs.REG_MOTOR_RAISED_ERROR;

	if (motors_enabled_mask & B_MOTOR0) set_DRIVE_ENABLE_M0;
	if (motors_enabled_mask & B_MOTOR1) set_DRIVE_ENABLE_M1;
	if (motors_enabled_mask & B_MOTOR2) set_DRIVE_ENABLE_M2;
	if (motors_enabled_mask & B_MOTOR3) set_DRIVE_ENABLE_M3;
	
	app_regs.REG_DEVICE_STATE = GM_DEVICE_STATE_MODE_ENABLED;
	core_func_send_event(ADD_REG_DEVICE_STATE, true);
}

void interlock_tick(bool ten_ms)
{
	if (!interlock_permits())
	{
		interlock_check();
		return;
	}
	if (enable_counter && ten_ms)
	{
		if (++enable_counter > ENABLE_DEVICE_DEBOUNCE_TICKS)
		{
			enable_counter = 0;
			enable_motors();
		}
	}
}

ISR(PORTQ_INT1_vect, ISR_NAKED)
{
	/* Losing permission acts at once; regaining it is debounced by interlock_tick */
	interlock_check();
	reti();
}
