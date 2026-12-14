#include "app_funcs.h"
#include "app_ios_and_regs.h"
#include "hwbp_core.h"

#include "i2c.h"
#include "stepper_control.h"
#include "quick_movement.h"
#include "homing.h"
#include "interlock.h"
#include "watchdog.h"
#include <avr/interrupt.h>
#ifndef F_CPU
#define F_CPU 32000000UL
#endif
#include <util/delay.h>
#include <avr/pgmspace.h>

#define PERIOD_LIMIT 10      /* us between pulses; 100k pulses/s */

/************************************************************************/
/* Create pointers to functions                                         */
/************************************************************************/
extern AppRegs app_regs;

// https://www.amci.com/industrial-automation-resources/plc-automation-tutorials/stepper-motor-drivers-rms-or-peak-current/

#define MIN_RREF_VALUE 12.0
#define MAX_RREF_VALUE 60.0

#define KIFS_3_AMP_PEAK 36.0
#define KIFS_2_AMP_PEAK 24.0
#define KIFS_1_AMP_PEAK 11.75

#define RREF_HW_OFFSET 12.0

uint8_t calculate_max_current_configuration_data (uint8_t *cfg_2_and_3, float rms)
{
	float KFIS;
	float IFS;
	float RREF;
	
	float digi_pot_value;
	
	/* Calculate current peak */
	IFS = rms * 1.414213562373095 /* sqrt(2) */;
	
	/* Apply boundaries */
	if (IFS < KIFS_1_AMP_PEAK/MAX_RREF_VALUE) IFS = KIFS_1_AMP_PEAK/MAX_RREF_VALUE;
	if (IFS > KIFS_3_AMP_PEAK/MIN_RREF_VALUE) IFS = KIFS_3_AMP_PEAK/MIN_RREF_VALUE;
	
	/* Find KFIS and set CFG2 and CFG3 */
	if (IFS < 0.95)
	{
		KFIS = KIFS_1_AMP_PEAK;
		*cfg_2_and_3 = 0;
	}
	else if (IFS < 1.95)
	{
		KFIS = KIFS_2_AMP_PEAK;
		*cfg_2_and_3 = 1;
	}
	else
	{
		KFIS = KIFS_3_AMP_PEAK;		
		*cfg_2_and_3 = 2;
	}
	
	/* Calculate external resistor RREF value */
	RREF = KFIS / IFS;
	
	/* Apply boundaries */
	if (RREF < MIN_RREF_VALUE) RREF = MIN_RREF_VALUE;
	if (RREF > MAX_RREF_VALUE) RREF = MAX_RREF_VALUE;
	
	/* Calculate digital word to be written to digital potentiometer */
	digi_pot_value = (RREF - RREF_HW_OFFSET) * 5.12 - 1.6384;
	
	/* Apply boundaries */
	if (digi_pot_value < 0)   digi_pot_value = 0;
	if (digi_pot_value > 255) digi_pot_value = 255;
	
	return (uint8_t) digi_pot_value;
}

/************************************************************************/
/* Globals                                                              */
/************************************************************************/
extern int32_t user_requested_steps[];
extern bool absolute_pending[];
extern int32_t absolute_target[];

/************************************************************************/
/* Registers                                                            */
/************************************************************************/


/* Dispatch tables live in flash: only app.c reads them (via pgm_read_word). */
void (* const app_func_rd_pointer[])(void) PROGMEM = {
	&app_read_REG_ENABLE_DRIVER,
	&app_read_REG_DISABLE_DRIVER,
	&app_read_REG_ENABLE_ENCODERS,
	&app_read_REG_DISABLE_ENCODERS,
	&app_read_REG_ENABLE_DIGITAL_INPUTS,
	&app_read_REG_DISABLE_DIGITAL_INPUTS,
	&app_read_REG_MOTOR0_OPERATION_MODE,
	&app_read_REG_MOTOR1_OPERATION_MODE,
	&app_read_REG_MOTOR2_OPERATION_MODE,
	&app_read_REG_MOTOR3_OPERATION_MODE,
	&app_read_REG_MOTOR0_MICROSTEP_RESOLUTION,
	&app_read_REG_MOTOR1_MICROSTEP_RESOLUTION,
	&app_read_REG_MOTOR2_MICROSTEP_RESOLUTION,
	&app_read_REG_MOTOR3_MICROSTEP_RESOLUTION,
	&app_read_REG_MOTOR0_MAXIMUM_RUN_CURRENT,
	&app_read_REG_MOTOR1_MAXIMUM_RUN_CURRENT,
	&app_read_REG_MOTOR2_MAXIMUM_RUN_CURRENT,
	&app_read_REG_MOTOR3_MAXIMUM_RUN_CURRENT,
	&app_read_REG_MOTOR0_HOLD_CURRENT_REDUCTION,
	&app_read_REG_MOTOR1_HOLD_CURRENT_REDUCTION,
	&app_read_REG_MOTOR2_HOLD_CURRENT_REDUCTION,
	&app_read_REG_MOTOR3_HOLD_CURRENT_REDUCTION,
	&app_read_REG_MOTOR0_STEP_INTERVAL,
	&app_read_REG_MOTOR1_STEP_INTERVAL,
	&app_read_REG_MOTOR2_STEP_INTERVAL,
	&app_read_REG_MOTOR3_STEP_INTERVAL,
	&app_read_REG_MOTOR0_MAXIMUM_STEP_INTERVAL,
	&app_read_REG_MOTOR1_MAXIMUM_STEP_INTERVAL,
	&app_read_REG_MOTOR2_MAXIMUM_STEP_INTERVAL,
	&app_read_REG_MOTOR3_MAXIMUM_STEP_INTERVAL,
	&app_read_REG_MOTOR0_STEP_ACCELERATION_INTERVAL,
	&app_read_REG_MOTOR1_STEP_ACCELERATION_INTERVAL,
	&app_read_REG_MOTOR2_STEP_ACCELERATION_INTERVAL,
	&app_read_REG_MOTOR3_STEP_ACCELERATION_INTERVAL,
	&app_read_REG_ENCODER_MODE,
	&app_read_REG_ENCODER_SAMPLING_RATE,
	&app_read_REG_INPUT0_OP_MODE,
	&app_read_REG_INPUT1_OP_MODE,
	&app_read_REG_INPUT2_OP_MODE,
	&app_read_REG_INPUT3_OP_MODE,
	&app_read_REG_INTERLOCK_ENABLED,
	&app_read_REG_ACCUMULATED_STEPS_SAMPLING_RATE,
	&app_read_REG_MOTOR_STOPPED,
	&app_read_REG_MOTOR_OVER_VOLTAGE_DETECTION,
	&app_read_REG_MOTOR_RAISED_ERROR,
	&app_read_REG_ENCODERS,
	&app_read_REG_DIGITAL_INPUT_STATE,
	&app_read_REG_DEVICE_STATE,
	&app_read_REG_MOVE_RELATIVE,
	&app_read_REG_MOTOR0_MOVE_RELATIVE,
	&app_read_REG_MOTOR1_MOVE_RELATIVE,
	&app_read_REG_MOTOR2_MOVE_RELATIVE,
	&app_read_REG_MOTOR3_MOVE_RELATIVE,
	&app_read_REG_MOVE_ABSOLUTE,
	&app_read_REG_MOTOR0_MOVE_ABSOLUTE,
	&app_read_REG_MOTOR1_MOVE_ABSOLUTE,
	&app_read_REG_MOTOR2_MOVE_ABSOLUTE,
	&app_read_REG_MOTOR3_MOVE_ABSOLUTE,
	&app_read_REG_ACCUMULATED_STEPS,
	&app_read_REG_MOTOR0_ACCUMULATED_STEPS,
	&app_read_REG_MOTOR1_ACCUMULATED_STEPS,
	&app_read_REG_MOTOR2_ACCUMULATED_STEPS,
	&app_read_REG_MOTOR3_ACCUMULATED_STEPS,
	&app_read_REG_MAX_POSITION,
	&app_read_REG_MOTOR0_MAX_POSITION,
	&app_read_REG_MOTOR1_MAX_POSITION,
	&app_read_REG_MOTOR2_MAX_POSITION,
	&app_read_REG_MOTOR3_MAX_POSITION,
	&app_read_REG_MIN_POSITION,
	&app_read_REG_MOTOR0_MIN_POSITION,
	&app_read_REG_MOTOR1_MIN_POSITION,
	&app_read_REG_MOTOR2_MIN_POSITION,
	&app_read_REG_MOTOR3_MIN_POSITION,
	&app_read_REG_STEP_RELATIVE,
	&app_read_REG_MOTOR0_STEP_RELATIVE,
	&app_read_REG_MOTOR1_STEP_RELATIVE,
	&app_read_REG_MOTOR2_STEP_RELATIVE,
	&app_read_REG_MOTOR3_STEP_RELATIVE,
	&app_read_REG_STOP_MOTORS,
	&app_read_REG_RESET_MOTORS,
	&app_read_REG_RESET_ENCODERS,
	&app_read_REG_RESERVED0,
	&app_read_REG_RESERVED1,
	&app_read_REG_RESERVED2,
	&app_read_REG_RESERVED3,
	&app_read_REG_RESERVED4,
	&app_read_REG_RESERVED5,
	&app_read_REG_RESERVED6,
	&app_read_REG_RESERVED7,
	&app_read_REG_RESERVED8,
	&app_read_REG_RESERVED9,
	&app_read_REG_RESERVED10,
	&app_read_REG_RESERVED11,
	&app_read_REG_RESERVED12,
	&app_read_REG_RESERVED13,
	&app_read_REG_RESERVED14,
	&app_read_REG_RESERVED15,
	&app_read_REG_RESERVED16,
	&app_read_REG_TRIGGER_QUICK_MOVEMENT,
	&app_read_REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE,
	&app_read_REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE,
	&app_read_REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED,
	&app_read_REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED,
	&app_read_REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED,
	&app_read_REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED,
	&app_read_REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION,
	&app_read_REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION,
	&app_read_REG_MOTOR1_QUICK_MOVEMENT_DISTANCE,
	&app_read_REG_MOTOR2_QUICK_MOVEMENT_DISTANCE,
	&app_read_REG_MOTOR0_ACCELERATION,
	&app_read_REG_MOTOR1_ACCELERATION,
	&app_read_REG_MOTOR2_ACCELERATION,
	&app_read_REG_MOTOR3_ACCELERATION,
	&app_read_REG_HOME_MOTORS,
	&app_read_REG_HOMING_STATE,
	&app_read_REG_HOMING_CONFIG,
	&app_read_REG_HOMING_STEP_INTERVAL,
	&app_read_REG_HOMING_SLOW_STEP_INTERVAL,
	&app_read_REG_HOMING_SEARCH_DISTANCE,
	&app_read_REG_HOMING_BACKOFF,
	&app_read_REG_RESET_STATUS
};

bool (* const app_func_wr_pointer[])(void*) PROGMEM = {
	&app_write_REG_ENABLE_DRIVER,
	&app_write_REG_DISABLE_DRIVER,
	&app_write_REG_ENABLE_ENCODERS,
	&app_write_REG_DISABLE_ENCODERS,
	&app_write_REG_ENABLE_DIGITAL_INPUTS,
	&app_write_REG_DISABLE_DIGITAL_INPUTS,
	&app_write_REG_MOTOR0_OPERATION_MODE,
	&app_write_REG_MOTOR1_OPERATION_MODE,
	&app_write_REG_MOTOR2_OPERATION_MODE,
	&app_write_REG_MOTOR3_OPERATION_MODE,
	&app_write_REG_MOTOR0_MICROSTEP_RESOLUTION,
	&app_write_REG_MOTOR1_MICROSTEP_RESOLUTION,
	&app_write_REG_MOTOR2_MICROSTEP_RESOLUTION,
	&app_write_REG_MOTOR3_MICROSTEP_RESOLUTION,
	&app_write_REG_MOTOR0_MAXIMUM_RUN_CURRENT,
	&app_write_REG_MOTOR1_MAXIMUM_RUN_CURRENT,
	&app_write_REG_MOTOR2_MAXIMUM_RUN_CURRENT,
	&app_write_REG_MOTOR3_MAXIMUM_RUN_CURRENT,
	&app_write_REG_MOTOR0_HOLD_CURRENT_REDUCTION,
	&app_write_REG_MOTOR1_HOLD_CURRENT_REDUCTION,
	&app_write_REG_MOTOR2_HOLD_CURRENT_REDUCTION,
	&app_write_REG_MOTOR3_HOLD_CURRENT_REDUCTION,
	&app_write_REG_MOTOR0_STEP_INTERVAL,
	&app_write_REG_MOTOR1_STEP_INTERVAL,
	&app_write_REG_MOTOR2_STEP_INTERVAL,
	&app_write_REG_MOTOR3_STEP_INTERVAL,
	&app_write_REG_MOTOR0_MAXIMUM_STEP_INTERVAL,
	&app_write_REG_MOTOR1_MAXIMUM_STEP_INTERVAL,
	&app_write_REG_MOTOR2_MAXIMUM_STEP_INTERVAL,
	&app_write_REG_MOTOR3_MAXIMUM_STEP_INTERVAL,
	&app_write_REG_MOTOR0_STEP_ACCELERATION_INTERVAL,
	&app_write_REG_MOTOR1_STEP_ACCELERATION_INTERVAL,
	&app_write_REG_MOTOR2_STEP_ACCELERATION_INTERVAL,
	&app_write_REG_MOTOR3_STEP_ACCELERATION_INTERVAL,
	&app_write_REG_ENCODER_MODE,
	&app_write_REG_ENCODER_SAMPLING_RATE,
	&app_write_REG_INPUT0_OP_MODE,
	&app_write_REG_INPUT1_OP_MODE,
	&app_write_REG_INPUT2_OP_MODE,
	&app_write_REG_INPUT3_OP_MODE,
	&app_write_REG_INTERLOCK_ENABLED,
	&app_write_REG_ACCUMULATED_STEPS_SAMPLING_RATE,
	&app_write_REG_MOTOR_STOPPED,
	&app_write_REG_MOTOR_OVER_VOLTAGE_DETECTION,
	&app_write_REG_MOTOR_RAISED_ERROR,
	&app_write_REG_ENCODERS,
	&app_write_REG_DIGITAL_INPUT_STATE,
	&app_write_REG_DEVICE_STATE,
	&app_write_REG_MOVE_RELATIVE,
	&app_write_REG_MOTOR0_MOVE_RELATIVE,
	&app_write_REG_MOTOR1_MOVE_RELATIVE,
	&app_write_REG_MOTOR2_MOVE_RELATIVE,
	&app_write_REG_MOTOR3_MOVE_RELATIVE,
	&app_write_REG_MOVE_ABSOLUTE,
	&app_write_REG_MOTOR0_MOVE_ABSOLUTE,
	&app_write_REG_MOTOR1_MOVE_ABSOLUTE,
	&app_write_REG_MOTOR2_MOVE_ABSOLUTE,
	&app_write_REG_MOTOR3_MOVE_ABSOLUTE,
	&app_write_REG_ACCUMULATED_STEPS,
	&app_write_REG_MOTOR0_ACCUMULATED_STEPS,
	&app_write_REG_MOTOR1_ACCUMULATED_STEPS,
	&app_write_REG_MOTOR2_ACCUMULATED_STEPS,
	&app_write_REG_MOTOR3_ACCUMULATED_STEPS,
	&app_write_REG_MAX_POSITION,
	&app_write_REG_MOTOR0_MAX_POSITION,
	&app_write_REG_MOTOR1_MAX_POSITION,
	&app_write_REG_MOTOR2_MAX_POSITION,
	&app_write_REG_MOTOR3_MAX_POSITION,
	&app_write_REG_MIN_POSITION,
	&app_write_REG_MOTOR0_MIN_POSITION,
	&app_write_REG_MOTOR1_MIN_POSITION,
	&app_write_REG_MOTOR2_MIN_POSITION,
	&app_write_REG_MOTOR3_MIN_POSITION,
	&app_write_REG_STEP_RELATIVE,
	&app_write_REG_MOTOR0_STEP_RELATIVE,
	&app_write_REG_MOTOR1_STEP_RELATIVE,
	&app_write_REG_MOTOR2_STEP_RELATIVE,
	&app_write_REG_MOTOR3_STEP_RELATIVE,
	&app_write_REG_STOP_MOTORS,
	&app_write_REG_RESET_MOTORS,
	&app_write_REG_RESET_ENCODERS,
	&app_write_REG_RESERVED0,
	&app_write_REG_RESERVED1,
	&app_write_REG_RESERVED2,
	&app_write_REG_RESERVED3,
	&app_write_REG_RESERVED4,
	&app_write_REG_RESERVED5,
	&app_write_REG_RESERVED6,
	&app_write_REG_RESERVED7,
	&app_write_REG_RESERVED8,
	&app_write_REG_RESERVED9,
	&app_write_REG_RESERVED10,
	&app_write_REG_RESERVED11,
	&app_write_REG_RESERVED12,
	&app_write_REG_RESERVED13,
	&app_write_REG_RESERVED14,
	&app_write_REG_RESERVED15,
	&app_write_REG_RESERVED16,
	&app_write_REG_TRIGGER_QUICK_MOVEMENT,
	&app_write_REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE,
	&app_write_REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE,
	&app_write_REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED,
	&app_write_REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED,
	&app_write_REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED,
	&app_write_REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED,
	&app_write_REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION,
	&app_write_REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION,
	&app_write_REG_MOTOR1_QUICK_MOVEMENT_DISTANCE,
	&app_write_REG_MOTOR2_QUICK_MOVEMENT_DISTANCE,
	&app_write_REG_MOTOR0_ACCELERATION,
	&app_write_REG_MOTOR1_ACCELERATION,
	&app_write_REG_MOTOR2_ACCELERATION,
	&app_write_REG_MOTOR3_ACCELERATION,
	&app_write_REG_HOME_MOTORS,
	&app_write_REG_HOMING_STATE,
	&app_write_REG_HOMING_CONFIG,
	&app_write_REG_HOMING_STEP_INTERVAL,
	&app_write_REG_HOMING_SLOW_STEP_INTERVAL,
	&app_write_REG_HOMING_SEARCH_DISTANCE,
	&app_write_REG_HOMING_BACKOFF,
	&app_write_REG_RESET_STATUS
};



/************************************************************************/
/* REG_ENABLE_DRIVER                                                    */
/************************************************************************/
uint8_t motors_enabled_mask = 0;

void app_read_REG_ENABLE_DRIVER(void)
{
	app_regs.REG_ENABLE_DRIVER = motors_enabled_mask;
}

bool app_write_REG_ENABLE_DRIVER(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	app_read_REG_MOTOR_RAISED_ERROR();
	
	if (!interlock_permits()) return false;
	if (reg & app_regs.REG_MOTOR_RAISED_ERROR & 0x0F) return false;   /* a driver with a latched fault */
	
	motors_enabled_mask |= reg;
	
	/* While the interlock's re-enable debounce is still counting, the drivers stay
	 * off: the debounce switches every enabled driver on when it completes. */
	if (interlock_ready())
	{
		if (reg & B_MOTOR0) set_DRIVE_ENABLE_M0;
		if (reg & B_MOTOR1) set_DRIVE_ENABLE_M1;
		if (reg & B_MOTOR2) set_DRIVE_ENABLE_M2;
		if (reg & B_MOTOR3) set_DRIVE_ENABLE_M3;
	}

	app_regs.REG_ENABLE_DRIVER = reg;
	return true;
}


/************************************************************************/
/* REG_DISABLE_DRIVER                                                   */
/************************************************************************/
void app_read_REG_DISABLE_DRIVER(void)
{
	app_regs.REG_DISABLE_DRIVER = 0;
}

bool app_write_REG_DISABLE_DRIVER(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	homing_lost(reg & 0x0F);   /* the motor can move freely without holding torque */
	
	if (reg & B_MOTOR0)
	{
		clr_DRIVE_ENABLE_M0;
		clr_LED_M0;
		axis_cancel(0);
		motors_enabled_mask &= ~B_MOTOR0;
	}
	if (reg & B_MOTOR1)
	{
		clr_DRIVE_ENABLE_M1;
		clr_LED_M1;
		axis_cancel(1);
		motors_enabled_mask &= ~B_MOTOR1;
	}
	if (reg & B_MOTOR2)
	{
		clr_DRIVE_ENABLE_M2;
		clr_LED_M2;
		axis_cancel(2);
		motors_enabled_mask &= ~B_MOTOR2;
	}
	if (reg & B_MOTOR3)
	{	clr_DRIVE_ENABLE_M3;
		clr_LED_M3;
		axis_cancel(3);
		motors_enabled_mask &= ~B_MOTOR3;
	}

	app_regs.REG_DISABLE_DRIVER = reg;
	return true;
}


/************************************************************************/
/* REG_ENABLE_ENCODERS                                                  */
/************************************************************************/
uint8_t encoders_enabled_mask = 0;

void app_read_REG_ENABLE_ENCODERS(void)
{
	app_regs.REG_ENABLE_ENCODERS = encoders_enabled_mask;
}

bool app_write_REG_ENABLE_ENCODERS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & B_ENCODER0) encoders_enabled_mask |= B_ENCODER0;
	if (reg & B_ENCODER1) encoders_enabled_mask |= B_ENCODER1;
	if (reg & B_ENCODER2) encoders_enabled_mask |= B_ENCODER2;

	app_regs.REG_ENABLE_ENCODERS = reg;
	return true;
}


/************************************************************************/
/* REG_DISABLE_ENCODERS                                                 */
/************************************************************************/
void app_read_REG_DISABLE_ENCODERS(void)
{
	app_regs.REG_DISABLE_ENCODERS = 0;
}

bool app_write_REG_DISABLE_ENCODERS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & B_ENCODER0) encoders_enabled_mask &= ~B_ENCODER0;
	if (reg & B_ENCODER1) encoders_enabled_mask &= ~B_ENCODER1;
	if (reg & B_ENCODER2) encoders_enabled_mask &= ~B_ENCODER2;

	app_regs.REG_DISABLE_ENCODERS = reg;
	return true;
}


/************************************************************************/
/* REG_ENABLE_DIGITAL_INPUTS                                                    */
/************************************************************************/
void app_read_REG_ENABLE_DIGITAL_INPUTS(void) {}
bool app_write_REG_ENABLE_DIGITAL_INPUTS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg)
	{
		/* Update state of the inputs */
		app_read_REG_DIGITAL_INPUT_STATE();
	}
	
	if (reg & B_INPUT0)
	{
		io_pin2in(&PORTK, 5, PULL_IO_UP, SENSE_IO_EDGES_BOTH);		
		io_set_int(&PORTK, INT_LEVEL_LOW, 0, (1<<5), false);
	}
	
	if (reg & B_INPUT1)
	{
		io_pin2in(&PORTQ, 2, PULL_IO_UP, SENSE_IO_EDGES_BOTH);
		io_set_int(&PORTQ, INT_LEVEL_LOW, 0, (1<<2), false);
	}
	
	if (reg & B_INPUT2)
	{
		io_pin2in(&PORTC, 5, PULL_IO_UP, SENSE_IO_EDGES_BOTH);
		io_set_int(&PORTC, INT_LEVEL_LOW, 0, (1<<5), false);
	}
	
	if (reg & B_INPUT3)
	{
		io_pin2in(&PORTH, 7, PULL_IO_UP, SENSE_IO_EDGES_BOTH);		
		io_set_int(&PORTH, INT_LEVEL_LOW, 0, (1<<7), false);
	}

	app_regs.REG_ENABLE_DIGITAL_INPUTS = reg;
	return true;
}


/************************************************************************/
/* REG_DISABLE_DIGITAL_INPUTS                                                   */
/************************************************************************/
void app_read_REG_DISABLE_DIGITAL_INPUTS(void)
{
	app_regs.REG_DISABLE_DIGITAL_INPUTS = 0;
}

bool app_write_REG_DISABLE_DIGITAL_INPUTS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	/* A homing axis would search its full distance without its endstop interrupt */
	if (reg & homing_input_mask()) return false;
	
	if (reg & B_INPUT0)
	{
		io_pin2in(&PORTK, 5, PULL_IO_UP, SENSE_IO_NO_INT_USED);
		io_set_int(&PORTK, INT_LEVEL_OFF, 0, (1<<5), false);
	}
	
	if (reg & B_INPUT1)
	{
		io_pin2in(&PORTQ, 2, PULL_IO_UP, SENSE_IO_NO_INT_USED);
		io_set_int(&PORTQ, INT_LEVEL_OFF, 0, (1<<2), false);
	}
	
	if (reg & B_INPUT2)
	{
		io_pin2in(&PORTC, 5, PULL_IO_UP, SENSE_IO_NO_INT_USED);
		io_set_int(&PORTC, INT_LEVEL_OFF, 0, (1<<5), false);
	}
	
	if (reg & B_INPUT3)
	{
		io_pin2in(&PORTH, 7, PULL_IO_UP, SENSE_IO_NO_INT_USED);
		io_set_int(&PORTH, INT_LEVEL_OFF, 0, (1<<7), false);
	}

	app_regs.REG_DISABLE_DIGITAL_INPUTS = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR0_OPERATION_MODE                                            */
/************************************************************************/
void app_read_REG_MOTOR0_OPERATION_MODE(void) {}
bool app_write_REG_MOTOR0_OPERATION_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MOTOR_OPERATION_MODE_QUIET_MODE) set_CFG5_M0;
	else if (reg == GM_MOTOR_OPERATION_MODE_DYNAMIC_MOVEMENTS) clr_CFG5_M0;
	else return false;

	app_regs.REG_MOTOR0_OPERATION_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_OPERATION_MODE                                            */
/************************************************************************/
void app_read_REG_MOTOR1_OPERATION_MODE(void) {}
bool app_write_REG_MOTOR1_OPERATION_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MOTOR_OPERATION_MODE_QUIET_MODE) set_CFG5_M1;
	else if (reg == GM_MOTOR_OPERATION_MODE_DYNAMIC_MOVEMENTS) clr_CFG5_M1;
	else return false;

	app_regs.REG_MOTOR1_OPERATION_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_OPERATION_MODE                                            */
/************************************************************************/
void app_read_REG_MOTOR2_OPERATION_MODE(void) {}
bool app_write_REG_MOTOR2_OPERATION_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MOTOR_OPERATION_MODE_QUIET_MODE) set_CFG5_M2;
	else if (reg == GM_MOTOR_OPERATION_MODE_DYNAMIC_MOVEMENTS) clr_CFG5_M2;
	else return false;

	app_regs.REG_MOTOR2_OPERATION_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_OPERATION_MODE                                            */
/************************************************************************/
void app_read_REG_MOTOR3_OPERATION_MODE(void) {}
bool app_write_REG_MOTOR3_OPERATION_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MOTOR_OPERATION_MODE_QUIET_MODE) set_CFG5_M3;
	else if (reg == GM_MOTOR_OPERATION_MODE_DYNAMIC_MOVEMENTS) clr_CFG5_M3;
	else return false;

	app_regs.REG_MOTOR3_OPERATION_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MICROSTEP_RESOLUTION                                      */
/************************************************************************/
void app_read_REG_MOTOR0_MICROSTEP_RESOLUTION(void) {}
bool app_write_REG_MOTOR0_MICROSTEP_RESOLUTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP8) {clr_CFG0_M0; clr_CFG1_M0;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP16) {set_CFG0_M0; clr_CFG1_M0;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP32) {clr_CFG0_M0; set_CFG1_M0;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP64) {set_CFG0_M0; set_CFG1_M0;}
	else return false;

	app_regs.REG_MOTOR0_MICROSTEP_RESOLUTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MICROSTEP_RESOLUTION                                      */
/************************************************************************/
void app_read_REG_MOTOR1_MICROSTEP_RESOLUTION(void) {}
bool app_write_REG_MOTOR1_MICROSTEP_RESOLUTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP8) {clr_CFG0_M1; clr_CFG1_M1;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP16) {set_CFG0_M1; clr_CFG1_M1;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP32) {clr_CFG0_M1; set_CFG1_M1;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP64) {set_CFG0_M1; set_CFG1_M1;}
	else return false;

	app_regs.REG_MOTOR1_MICROSTEP_RESOLUTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MICROSTEP_RESOLUTION                                      */
/************************************************************************/
void app_read_REG_MOTOR2_MICROSTEP_RESOLUTION(void) {}
bool app_write_REG_MOTOR2_MICROSTEP_RESOLUTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP8) {clr_CFG0_M2; clr_CFG1_M2;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP16) {set_CFG0_M2; clr_CFG1_M2;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP32) {clr_CFG0_M2; set_CFG1_M2;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP64) {set_CFG0_M2; set_CFG1_M2;}
	else return false;

	app_regs.REG_MOTOR2_MICROSTEP_RESOLUTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MICROSTEP_RESOLUTION                                      */
/************************************************************************/
void app_read_REG_MOTOR3_MICROSTEP_RESOLUTION(void) {}
bool app_write_REG_MOTOR3_MICROSTEP_RESOLUTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP8) {clr_CFG0_M3; clr_CFG1_M3;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP16) {set_CFG0_M3; clr_CFG1_M3;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP32) {clr_CFG0_M3; set_CFG1_M3;}
	else if (reg == GM_MICROSTEP_RESOLUTION_MICROSTEP64) {set_CFG0_M3; set_CFG1_M3;}
	else return false;

	app_regs.REG_MOTOR3_MICROSTEP_RESOLUTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MAXIMUM_RUN_CURRENT                                       */
/************************************************************************/
void app_read_REG_MOTOR0_MAXIMUM_RUN_CURRENT(void) {}
bool app_write_REG_MOTOR0_MAXIMUM_RUN_CURRENT(void *a)
{
	float reg = *((float*)a);
	
	uint8_t cfg_2_and_3;
	uint8_t digital_pot;
	
	digital_pot = calculate_max_current_configuration_data (&cfg_2_and_3, reg);
	
	if (cfg_2_and_3 & 1) set_CFG2_M0; else clr_CFG2_M0;
	if (cfg_2_and_3 & 2) set_CFG3_M0; else clr_CFG3_M0;	

	app_write_REG_RESERVED4(&digital_pot);

	app_regs.REG_MOTOR0_MAXIMUM_RUN_CURRENT = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MAXIMUM_RUN_CURRENT                                       */
/************************************************************************/
void app_read_REG_MOTOR1_MAXIMUM_RUN_CURRENT(void) {}
bool app_write_REG_MOTOR1_MAXIMUM_RUN_CURRENT(void *a)
{
	float reg = *((float*)a);
	
	uint8_t cfg_2_and_3;
	uint8_t digital_pot;
	
	digital_pot = calculate_max_current_configuration_data (&cfg_2_and_3, reg);
	
	if (cfg_2_and_3 & 1) set_CFG2_M1; else clr_CFG2_M1;
	if (cfg_2_and_3 & 2) set_CFG3_M1; else clr_CFG3_M1;	

	app_write_REG_RESERVED5(&digital_pot);

	app_regs.REG_MOTOR1_MAXIMUM_RUN_CURRENT = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MAXIMUM_RUN_CURRENT                                       */
/************************************************************************/
void app_read_REG_MOTOR2_MAXIMUM_RUN_CURRENT(void) {}
bool app_write_REG_MOTOR2_MAXIMUM_RUN_CURRENT(void *a)
{
	float reg = *((float*)a);
	
	uint8_t cfg_2_and_3;
	uint8_t digital_pot;
	
	digital_pot = calculate_max_current_configuration_data (&cfg_2_and_3, reg);
	
	if (cfg_2_and_3 & 1) set_CFG2_M2; else clr_CFG2_M2;
	if (cfg_2_and_3 & 2) set_CFG3_M2; else clr_CFG3_M2;	

	app_write_REG_RESERVED6(&digital_pot);

	app_regs.REG_MOTOR2_MAXIMUM_RUN_CURRENT = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MAXIMUM_RUN_CURRENT                                       */
/************************************************************************/
void app_read_REG_MOTOR3_MAXIMUM_RUN_CURRENT(void) {}
bool app_write_REG_MOTOR3_MAXIMUM_RUN_CURRENT(void *a)
{
	float reg = *((float*)a);
	
	uint8_t cfg_2_and_3;
	uint8_t digital_pot;
	
	digital_pot = calculate_max_current_configuration_data (&cfg_2_and_3, reg);
	
	if (cfg_2_and_3 & 1) set_CFG2_M3; else clr_CFG2_M3;
	if (cfg_2_and_3 & 2) set_CFG3_M3; else clr_CFG3_M3;	

	app_write_REG_RESERVED7(&digital_pot);

	app_regs.REG_MOTOR3_MAXIMUM_RUN_CURRENT = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR0_HOLD_CURRENT_REDUCTION                                    */
/************************************************************************/
void app_read_REG_MOTOR0_HOLD_CURRENT_REDUCTION(void) {}
bool app_write_REG_MOTOR0_HOLD_CURRENT_REDUCTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_HOLD_CURRENT_REDUCTION_NO_REDUCTION) {clr_CFG6_M0; clr_CFG7_M0;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO50_PERCENT) {set_CFG6_M0; clr_CFG7_M0;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO25_PERCENT) {clr_CFG6_M0; set_CFG7_M0;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO12_PERCENT) {set_CFG6_M0; set_CFG7_M0;}
	else return false;

	app_regs.REG_MOTOR0_HOLD_CURRENT_REDUCTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_HOLD_CURRENT_REDUCTION                                    */
/************************************************************************/
void app_read_REG_MOTOR1_HOLD_CURRENT_REDUCTION(void) {}
bool app_write_REG_MOTOR1_HOLD_CURRENT_REDUCTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_HOLD_CURRENT_REDUCTION_NO_REDUCTION) {clr_CFG6_M1; clr_CFG7_M1;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO50_PERCENT) {set_CFG6_M1; clr_CFG7_M1;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO25_PERCENT) {clr_CFG6_M1; set_CFG7_M1;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO12_PERCENT) {set_CFG6_M1; set_CFG7_M1;}
	else return false;

	app_regs.REG_MOTOR1_HOLD_CURRENT_REDUCTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_HOLD_CURRENT_REDUCTION                                    */
/************************************************************************/
void app_read_REG_MOTOR2_HOLD_CURRENT_REDUCTION(void) {}
bool app_write_REG_MOTOR2_HOLD_CURRENT_REDUCTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_HOLD_CURRENT_REDUCTION_NO_REDUCTION) {clr_CFG6_M2; clr_CFG7_M2;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO50_PERCENT) {set_CFG6_M2; clr_CFG7_M2;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO25_PERCENT) {clr_CFG6_M2; set_CFG7_M2;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO12_PERCENT) {set_CFG6_M2; set_CFG7_M2;}
	else return false;

	app_regs.REG_MOTOR2_HOLD_CURRENT_REDUCTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_HOLD_CURRENT_REDUCTION                                    */
/************************************************************************/
void app_read_REG_MOTOR3_HOLD_CURRENT_REDUCTION(void) {}
bool app_write_REG_MOTOR3_HOLD_CURRENT_REDUCTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg == GM_HOLD_CURRENT_REDUCTION_NO_REDUCTION) {clr_CFG6_M3; clr_CFG7_M3;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO50_PERCENT) {set_CFG6_M3; clr_CFG7_M3;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO25_PERCENT) {clr_CFG6_M3; set_CFG7_M3;}
	else if (reg == GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO12_PERCENT) {set_CFG6_M3; set_CFG7_M3;}
	else return false;

	app_regs.REG_MOTOR3_HOLD_CURRENT_REDUCTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR0_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR0_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR0_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	

	if (!profile_write_allowed(0, reg, app_regs.REG_MOTOR0_MAXIMUM_STEP_INTERVAL)) return false;
	

	app_regs.REG_MOTOR0_STEP_INTERVAL = reg;
	refresh_motor_profile(0);
	return true;
}


/************************************************************************/
/* REG_MOTOR1_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR1_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR1_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	

	if (!profile_write_allowed(1, reg, app_regs.REG_MOTOR1_MAXIMUM_STEP_INTERVAL)) return false;
	

	app_regs.REG_MOTOR1_STEP_INTERVAL = reg;
	refresh_motor_profile(1);
	return true;
}


/************************************************************************/
/* REG_MOTOR2_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR2_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR2_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	

	if (!profile_write_allowed(2, reg, app_regs.REG_MOTOR2_MAXIMUM_STEP_INTERVAL)) return false;
	

	app_regs.REG_MOTOR2_STEP_INTERVAL = reg;
	refresh_motor_profile(2);
	return true;
}


/************************************************************************/
/* REG_MOTOR3_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR3_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR3_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	

	if (!profile_write_allowed(3, reg, app_regs.REG_MOTOR3_MAXIMUM_STEP_INTERVAL)) return false;
	

	app_regs.REG_MOTOR3_STEP_INTERVAL = reg;
	refresh_motor_profile(3);
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MAXIMUM_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR0_MAXIMUM_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR0_MAXIMUM_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	
	
	if (!profile_write_allowed(0, app_regs.REG_MOTOR0_STEP_INTERVAL, reg)) return false;
	
	
	app_regs.REG_MOTOR0_MAXIMUM_STEP_INTERVAL = reg;
	refresh_motor_profile(0);
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MAXIMUM_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR1_MAXIMUM_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR1_MAXIMUM_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	
	
	if (!profile_write_allowed(1, app_regs.REG_MOTOR1_STEP_INTERVAL, reg)) return false;
	
	
	app_regs.REG_MOTOR1_MAXIMUM_STEP_INTERVAL = reg;
	refresh_motor_profile(1);
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MAXIMUM_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR2_MAXIMUM_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR2_MAXIMUM_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	
	
	if (!profile_write_allowed(2, app_regs.REG_MOTOR2_STEP_INTERVAL, reg)) return false;
	
	
	app_regs.REG_MOTOR2_MAXIMUM_STEP_INTERVAL = reg;
	refresh_motor_profile(2);
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MAXIMUM_STEP_INTERVAL                                     */
/************************************************************************/
void app_read_REG_MOTOR3_MAXIMUM_STEP_INTERVAL(void) {}
bool app_write_REG_MOTOR3_MAXIMUM_STEP_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < PERIOD_LIMIT) return false;
	if (reg > 16000) return false;
	
	
	if (!profile_write_allowed(3, app_regs.REG_MOTOR3_STEP_INTERVAL, reg)) return false;
	
	
	app_regs.REG_MOTOR3_MAXIMUM_STEP_INTERVAL = reg;
	refresh_motor_profile(3);
	return true;
}


/************************************************************************/
/* REG_MOTOR0_STEP_ACCELERATION_INTERVAL                                */
/************************************************************************/
void app_read_REG_MOTOR0_STEP_ACCELERATION_INTERVAL(void) {}
bool app_write_REG_MOTOR0_STEP_ACCELERATION_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < 2) return false;
	if (reg > 2000) return false;
	
	
	/* Deprecated register: converted to the equivalent constant acceleration
	 * (Acceleration) in a staged step, about 0.5 ms later */
	if (quick_profile_busy(0)) return false;
	app_regs.REG_MOTOR0_STEP_ACCELERATION_INTERVAL = reg;
	legacy_accel_request(0);
	return true;
}


/************************************************************************/
/* REG_MOTOR1_STEP_ACCELERATION_INTERVAL                                */
/************************************************************************/
void app_read_REG_MOTOR1_STEP_ACCELERATION_INTERVAL(void) {}
bool app_write_REG_MOTOR1_STEP_ACCELERATION_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < 2) return false;
	if (reg > 2000) return false;
	
	
	/* Deprecated register: converted to the equivalent constant acceleration
	 * (Acceleration) in a staged step, about 0.5 ms later */
	if (quick_profile_busy(1)) return false;
	app_regs.REG_MOTOR1_STEP_ACCELERATION_INTERVAL = reg;
	legacy_accel_request(1);
	return true;
}


/************************************************************************/
/* REG_MOTOR2_STEP_ACCELERATION_INTERVAL                                */
/************************************************************************/
void app_read_REG_MOTOR2_STEP_ACCELERATION_INTERVAL(void) {}
bool app_write_REG_MOTOR2_STEP_ACCELERATION_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < 2) return false;
	if (reg > 2000) return false;
	
	
	/* Deprecated register: converted to the equivalent constant acceleration
	 * (Acceleration) in a staged step, about 0.5 ms later */
	if (quick_profile_busy(2)) return false;
	app_regs.REG_MOTOR2_STEP_ACCELERATION_INTERVAL = reg;
	legacy_accel_request(2);
	return true;
}


/************************************************************************/
/* REG_MOTOR3_STEP_ACCELERATION_INTERVAL                                */
/************************************************************************/
void app_read_REG_MOTOR3_STEP_ACCELERATION_INTERVAL(void) {}
bool app_write_REG_MOTOR3_STEP_ACCELERATION_INTERVAL(void *a)
{
	uint16_t reg = *((uint16_t*)a);
	
	if (reg < 2) return false;
	if (reg > 2000) return false;
	
	
	/* Deprecated register: converted to the equivalent constant acceleration
	 * (Acceleration) in a staged step, about 0.5 ms later */
	if (quick_profile_busy(3)) return false;
	app_regs.REG_MOTOR3_STEP_ACCELERATION_INTERVAL = reg;
	legacy_accel_request(3);
	return true;
}


/************************************************************************/
/* REG_ENCODER_MODE                                                    */
/************************************************************************/
void app_read_REG_ENCODER_MODE(void)
{
	//app_regs.REG_ENCODER_MODE = 0;

}

bool app_write_REG_ENCODER_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_ENCODER_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_ENCODER_SAMPLING_RATE                                             */
/************************************************************************/
void app_read_REG_ENCODER_SAMPLING_RATE(void) {}
bool app_write_REG_ENCODER_SAMPLING_RATE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_ENCODER_SAMPLING_RATE = reg;
	return true;
}


/************************************************************************/
/* REG_INPUT0_OP_MODE                                            */
/************************************************************************/
void app_read_REG_INPUT0_OP_MODE(void) {}
bool app_write_REG_INPUT0_OP_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_INPUT0_OP_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_INPUT1_OP_MODE                                            */
/************************************************************************/
void app_read_REG_INPUT1_OP_MODE(void) {}
bool app_write_REG_INPUT1_OP_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_INPUT1_OP_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_INPUT2_OP_MODE                                            */
/************************************************************************/
void app_read_REG_INPUT2_OP_MODE(void) {}
bool app_write_REG_INPUT2_OP_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_INPUT2_OP_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_INPUT3_OP_MODE                                            */
/************************************************************************/
void app_read_REG_INPUT3_OP_MODE(void) {}
bool app_write_REG_INPUT3_OP_MODE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_INPUT3_OP_MODE = reg;
	return true;
}


/************************************************************************/
/* REG_INTERLOCK_ENABLED                                         */
/************************************************************************/
void app_read_REG_INTERLOCK_ENABLED(void) {}
bool app_write_REG_INTERLOCK_ENABLED(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & ~(GM_INTERLOCK_ENABLED_CONFIG_CLOSED | GM_INTERLOCK_ENABLED_CONFIG_OPEN))
		return false;

	app_regs.REG_INTERLOCK_ENABLED = reg;
	interlock_check();   /* the connector may no longer permit the drivers: no edge will say so */
	return true;
}


/************************************************************************/
/* REG_ACCUMULATED_STEPS_SAMPLING_RATE                                    */
/************************************************************************/
void app_read_REG_ACCUMULATED_STEPS_SAMPLING_RATE(void) {}
bool app_write_REG_ACCUMULATED_STEPS_SAMPLING_RATE(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_ACCUMULATED_STEPS_SAMPLING_RATE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR_STOPPED                                                   */
/************************************************************************/
void app_read_REG_MOTOR_STOPPED(void)
{
	app_regs.REG_MOTOR_STOPPED = 0;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
	{
		if (!motion_is_running(i)) app_regs.REG_MOTOR_STOPPED |= (1 << i);
	}
}

bool app_write_REG_MOTOR_STOPPED(void *a)
{
	return false;
}


/************************************************************************/
/* REG_MOTOR_OVER_VOLTAGE_DETECTION                                     */
/************************************************************************/
void app_read_REG_MOTOR_OVER_VOLTAGE_DETECTION(void)
{
	//app_regs.REG_MOTOR_OVER_VOLTAGE_DETECTION = 0;

}

bool app_write_REG_MOTOR_OVER_VOLTAGE_DETECTION(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_MOTOR_OVER_VOLTAGE_DETECTION = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR_RAISED_ERROR                                          */
/************************************************************************/
void app_read_REG_MOTOR_RAISED_ERROR(void)
{
	/* This register only goes up, it's sticky.                   */
	/* Once an error is found, only a power cycle can recover it. */
	app_regs.REG_MOTOR_RAISED_ERROR |= (!read_ERROR_M0) ? B_MOTOR0 : 0;
	app_regs.REG_MOTOR_RAISED_ERROR |= (!read_ERROR_M1) ? B_MOTOR1 : 0;
	app_regs.REG_MOTOR_RAISED_ERROR |= (!read_ERROR_M2) ? B_MOTOR2 : 0;
	app_regs.REG_MOTOR_RAISED_ERROR |= (!read_ERROR_M3) ? B_MOTOR3 : 0;
}

bool app_write_REG_MOTOR_RAISED_ERROR(void *a) { return false; }


/************************************************************************/
/* REG_ENCODERS                                                         */
/************************************************************************/
// This register is an array with 3 positions
void app_read_REG_ENCODERS(void)
{
	//app_regs.REG_ENCODERS[0] = 0;

}

bool app_write_REG_ENCODERS(void *a)
{
	int16_t *reg = ((int16_t*)a);

	app_regs.REG_ENCODERS[0] = reg[0];
	return true;
}


/************************************************************************/
/* REG_DIGITAL_INPUT_STATE                                             */
/************************************************************************/
extern uint8_t inputs_previous_read;

void app_read_REG_DIGITAL_INPUT_STATE(void)
{
	app_regs.REG_DIGITAL_INPUT_STATE = 0;
	app_regs.REG_DIGITAL_INPUT_STATE |= (read_INPUT0) ? 0 : B_INPUT0;
	app_regs.REG_DIGITAL_INPUT_STATE |= (read_INPUT1) ? 0 : B_INPUT1;
	app_regs.REG_DIGITAL_INPUT_STATE |= (read_INPUT2) ? 0 : B_INPUT2;
	app_regs.REG_DIGITAL_INPUT_STATE |= (read_INPUT3) ? 0 : B_INPUT3;
	
	inputs_previous_read = app_regs.REG_DIGITAL_INPUT_STATE;
}

bool app_write_REG_DIGITAL_INPUT_STATE(void *a)
{
	return false;
}


/************************************************************************/
/* REG_DEVICE_STATE                                              */
/************************************************************************/
void app_read_REG_DEVICE_STATE(void)
{
	/* Enabled only once the interlock permits the drivers and its re-enable debounce
	 * has completed, the same condition the drivers follow (not the connector alone) */
	app_regs.REG_DEVICE_STATE = interlock_ready() ? GM_DEVICE_STATE_MODE_ENABLED : GM_DEVICE_STATE_MODE_DISABLED;
}

bool app_write_REG_DEVICE_STATE(void *a)
{
	return false;
}


/************************************************************************/
/* REG_MOVE_RELATIVE                                                     */
/************************************************************************/
void app_read_REG_MOVE_RELATIVE(void) {}
bool app_write_REG_MOVE_RELATIVE(void *a)
{	
	int32_t *reg = ((int32_t*)a);
	
	if ((reg[0] != 0) && read_DRIVE_ENABLE_M0) return false;
	if ((reg[1] != 0) && read_DRIVE_ENABLE_M1) return false;
	if ((reg[2] != 0) && read_DRIVE_ENABLE_M2) return false;
	if ((reg[3] != 0) && read_DRIVE_ENABLE_M3) return false;
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] != 0 && homing_is_active(i)) return false;
	
	/* the motors start together: admit them together */
	uint8_t mask = 0;
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] != 0) mask |= (uint8_t)(1u << i);
	if (mask && !motion_admit_mask(mask)) return false;
	
	if (reg[0] != 0) app_write_REG_MOTOR0_MOVE_RELATIVE(reg+0);
	if (reg[1] != 0) app_write_REG_MOTOR1_MOVE_RELATIVE(reg+1);
	if (reg[2] != 0) app_write_REG_MOTOR2_MOVE_RELATIVE(reg+2);
	if (reg[3] != 0) app_write_REG_MOTOR3_MOVE_RELATIVE(reg+3);	

	app_regs.REG_MOVE_RELATIVE[0] = reg[0];
	app_regs.REG_MOVE_RELATIVE[1] = reg[1];
	app_regs.REG_MOVE_RELATIVE[2] = reg[2];
	app_regs.REG_MOVE_RELATIVE[3] = reg[3];
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MOVE_RELATIVE                                                     */
/************************************************************************/
void app_read_REG_MOTOR0_MOVE_RELATIVE(void) {}
bool app_write_REG_MOTOR0_MOVE_RELATIVE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(0)) return false;   /* homing owns the motor; StopMotors cancels it */

	if (reg != 0)
	{
		if (read_DRIVE_ENABLE_M0)
		{
			return false;
		}
	
		if (!motion_admit(0))
		{
			return false;   /* would exceed the CPU budget for pulse generation */
		}
	}
	
	user_requested_steps[0] += reg;

	app_regs.REG_MOTOR0_MOVE_RELATIVE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MOVE_RELATIVE                                                     */
/************************************************************************/
void app_read_REG_MOTOR1_MOVE_RELATIVE(void) {}
bool app_write_REG_MOTOR1_MOVE_RELATIVE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(1)) return false;   /* homing owns the motor; StopMotors cancels it */

	if (reg != 0)
	{
		if (read_DRIVE_ENABLE_M1)
		{
			return false;
		}
	
		if (!motion_admit(1))
		{
			return false;   /* would exceed the CPU budget for pulse generation */
		}
	}
	
	user_requested_steps[1] += reg;

	app_regs.REG_MOTOR1_MOVE_RELATIVE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MOVE_RELATIVE                                                     */
/************************************************************************/
void app_read_REG_MOTOR2_MOVE_RELATIVE(void) {}
bool app_write_REG_MOTOR2_MOVE_RELATIVE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(2)) return false;   /* homing owns the motor; StopMotors cancels it */

	if (reg != 0)
	{
		if (read_DRIVE_ENABLE_M2)
		{
			return false;
		}
		
		if (!motion_admit(2))
		{
			return false;   /* would exceed the CPU budget for pulse generation */
		}
	}
	
	user_requested_steps[2] += reg;

	app_regs.REG_MOTOR2_MOVE_RELATIVE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MOVE_RELATIVE                                                     */
/************************************************************************/
void app_read_REG_MOTOR3_MOVE_RELATIVE(void) {}
bool app_write_REG_MOTOR3_MOVE_RELATIVE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(3)) return false;   /* homing owns the motor; StopMotors cancels it */

	if (reg != 0)
	{
		if (read_DRIVE_ENABLE_M3)
		{
			return false;
		}
		
		if (!motion_admit(3))
		{
			return false;   /* would exceed the CPU budget for pulse generation */
		}
	}
	
	user_requested_steps[3] += reg;

	app_regs.REG_MOTOR3_MOVE_RELATIVE = reg;
	return true;
}


/************************************************************************/
/* REG_MOVE_ABSOLUTE                                            */
/************************************************************************/
void app_read_REG_MOVE_ABSOLUTE(void) {}
bool app_write_REG_MOVE_ABSOLUTE(void *a)
{
	int32_t *reg = ((int32_t*)a);
	
	if ((reg[0] != app_regs.REG_ACCUMULATED_STEPS[0]) && read_DRIVE_ENABLE_M0) return false;
	if ((reg[1] != app_regs.REG_ACCUMULATED_STEPS[1]) && read_DRIVE_ENABLE_M1) return false;
	if ((reg[2] != app_regs.REG_ACCUMULATED_STEPS[2]) && read_DRIVE_ENABLE_M2) return false;
	if ((reg[3] != app_regs.REG_ACCUMULATED_STEPS[3]) && read_DRIVE_ENABLE_M3) return false;
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] != app_regs.REG_ACCUMULATED_STEPS[i] && homing_is_active(i)) return false;
	/* the motors start together: admit them together */
	uint8_t mask = 0;
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] != app_regs.REG_ACCUMULATED_STEPS[i]) mask |= (uint8_t)(1u << i);
	if (mask && !motion_admit_mask(mask)) return false;
	
	if (reg[0] != app_regs.REG_ACCUMULATED_STEPS[0]) app_write_REG_MOTOR0_MOVE_ABSOLUTE(reg+0);
	if (reg[1] != app_regs.REG_ACCUMULATED_STEPS[1]) app_write_REG_MOTOR1_MOVE_ABSOLUTE(reg+1);
	if (reg[2] != app_regs.REG_ACCUMULATED_STEPS[2]) app_write_REG_MOTOR2_MOVE_ABSOLUTE(reg+2);
	if (reg[3] != app_regs.REG_ACCUMULATED_STEPS[3]) app_write_REG_MOTOR3_MOVE_ABSOLUTE(reg+3);

	app_regs.REG_MOVE_ABSOLUTE[0] = reg[0];
	app_regs.REG_MOVE_ABSOLUTE[1] = reg[1];
	app_regs.REG_MOVE_ABSOLUTE[2] = reg[2];
	app_regs.REG_MOVE_ABSOLUTE[3] = reg[3];
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MOVE_ABSOLUTE                                            */
/************************************************************************/
void app_read_REG_MOTOR0_MOVE_ABSOLUTE(void) {}
bool app_write_REG_MOTOR0_MOVE_ABSOLUTE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(0)) return false;   /* homing owns the motor; StopMotors cancels it */
	
	if (reg != app_regs.REG_ACCUMULATED_STEPS[0])
	{
		if (read_DRIVE_ENABLE_M0)
		{
			return false;
		}
		if (!motion_admit(0))
		{
			return false;
		}
	}	
	
	/* A running move stops first; the 1 ms callback then issues the exact delta */
	absolute_target[0] = reg;
	absolute_pending[0] = true;

	app_regs.REG_MOTOR0_MOVE_ABSOLUTE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MOVE_ABSOLUTE                                            */
/************************************************************************/
void app_read_REG_MOTOR1_MOVE_ABSOLUTE(void) {}
bool app_write_REG_MOTOR1_MOVE_ABSOLUTE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(1)) return false;   /* homing owns the motor; StopMotors cancels it */
	
	if (reg != app_regs.REG_ACCUMULATED_STEPS[1])
	{
		if (read_DRIVE_ENABLE_M1)
		{
			return false;
		}
		if (!motion_admit(1))
		{
			return false;
		}
	}
	
	/* A running move stops first; the 1 ms callback then issues the exact delta */
	absolute_target[1] = reg;
	absolute_pending[1] = true;

	app_regs.REG_MOTOR1_MOVE_ABSOLUTE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MOVE_ABSOLUTE                                            */
/************************************************************************/
void app_read_REG_MOTOR2_MOVE_ABSOLUTE(void) {}
bool app_write_REG_MOTOR2_MOVE_ABSOLUTE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(2)) return false;   /* homing owns the motor; StopMotors cancels it */
	
	if (reg != app_regs.REG_ACCUMULATED_STEPS[2])
	{
		if (read_DRIVE_ENABLE_M2)
		{
			return false;
		}
		if (!motion_admit(2))
		{
			return false;
		}
	}
	
	/* A running move stops first; the 1 ms callback then issues the exact delta */
	absolute_target[2] = reg;
	absolute_pending[2] = true;

	app_regs.REG_MOTOR2_MOVE_ABSOLUTE = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MOVE_ABSOLUTE                                            */
/************************************************************************/
void app_read_REG_MOTOR3_MOVE_ABSOLUTE(void) {}
bool app_write_REG_MOTOR3_MOVE_ABSOLUTE(void *a)
{
	int32_t reg = *((int32_t*)a);

	if (homing_is_active(3)) return false;   /* homing owns the motor; StopMotors cancels it */
	
	if (reg != app_regs.REG_ACCUMULATED_STEPS[3])
	{
		if (read_DRIVE_ENABLE_M3)
		{
			return false;
		}
		if (!motion_admit(3))
		{
			return false;
		}
	}
	
	/* A running move stops first; the 1 ms callback then issues the exact delta */
	absolute_target[3] = reg;
	absolute_pending[3] = true;

	app_regs.REG_MOTOR3_MOVE_ABSOLUTE = reg;
	return true;
}


/************************************************************************/
/* REG_ACCUMULATED_STEPS                                                */
/************************************************************************/
void app_read_REG_ACCUMULATED_STEPS(void) {}
bool app_write_REG_ACCUMULATED_STEPS(void *a)
{
	int32_t *reg = ((int32_t*)a);	

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
	{
		motion_set_position(i, reg[i]);
	}
	return true;
}


/************************************************************************/
/* REG_MOTOR0_ACCUMULATED_STEPS                                         */
/************************************************************************/
void app_read_REG_MOTOR0_ACCUMULATED_STEPS(void)
{
	app_regs.REG_MOTOR0_ACCUMULATED_STEPS = app_regs.REG_ACCUMULATED_STEPS[0];
}

bool app_write_REG_MOTOR0_ACCUMULATED_STEPS(void *a)
{
	int32_t reg = *((int32_t*)a);
	
	motion_set_position(0, reg);
	app_regs.REG_MOTOR0_ACCUMULATED_STEPS = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_ACCUMULATED_STEPS                                         */
/************************************************************************/
void app_read_REG_MOTOR1_ACCUMULATED_STEPS(void)
{
	app_regs.REG_MOTOR1_ACCUMULATED_STEPS = app_regs.REG_ACCUMULATED_STEPS[1];
}

bool app_write_REG_MOTOR1_ACCUMULATED_STEPS(void *a)
{
	int32_t reg = *((int32_t*)a);
	
	motion_set_position(1, reg);
	app_regs.REG_MOTOR1_ACCUMULATED_STEPS = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR2_ACCUMULATED_STEPS                                         */
/************************************************************************/
void app_read_REG_MOTOR2_ACCUMULATED_STEPS(void)
{
	app_regs.REG_MOTOR2_ACCUMULATED_STEPS = app_regs.REG_ACCUMULATED_STEPS[2];
}

bool app_write_REG_MOTOR2_ACCUMULATED_STEPS(void *a)
{
	int32_t reg = *((int32_t*)a);


	motion_set_position(2, reg);
	app_regs.REG_MOTOR2_ACCUMULATED_STEPS = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR3_ACCUMULATED_STEPS                                         */
/************************************************************************/
void app_read_REG_MOTOR3_ACCUMULATED_STEPS(void)
{
	app_regs.REG_MOTOR3_ACCUMULATED_STEPS = app_regs.REG_ACCUMULATED_STEPS[3];
}

bool app_write_REG_MOTOR3_ACCUMULATED_STEPS(void *a)
{
	int32_t reg = *((int32_t*)a);

	motion_set_position(3, reg);
	app_regs.REG_MOTOR3_ACCUMULATED_STEPS = reg;
	return true;
}


/************************************************************************/
/* REG_MAX_POSITION                                     */
/************************************************************************/
void app_read_REG_MAX_POSITION(void) {}
bool app_write_REG_MAX_POSITION(void *a)
{
	int32_t *reg = ((int32_t*)a);

	app_regs.REG_MOTOR0_MAX_POSITION = reg[0];
	app_regs.REG_MOTOR1_MAX_POSITION = reg[1];
	app_regs.REG_MOTOR2_MAX_POSITION = reg[2];
	app_regs.REG_MOTOR3_MAX_POSITION = reg[3];
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) refresh_motor_limits(i);

	app_regs.REG_MAX_POSITION[0] = reg[0];
	app_regs.REG_MAX_POSITION[1] = reg[1];
	app_regs.REG_MAX_POSITION[2] = reg[2];
	app_regs.REG_MAX_POSITION[3] = reg[3];
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MAX_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR0_MAX_POSITION(void) {}
bool app_write_REG_MOTOR0_MAX_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR0_MAX_POSITION = reg;
	refresh_motor_limits(0);
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MAX_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR1_MAX_POSITION(void) {}
bool app_write_REG_MOTOR1_MAX_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR1_MAX_POSITION = reg;
	refresh_motor_limits(1);
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MAX_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR2_MAX_POSITION(void) {}
bool app_write_REG_MOTOR2_MAX_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR2_MAX_POSITION = reg;
	refresh_motor_limits(2);
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MAX_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR3_MAX_POSITION(void) {}
bool app_write_REG_MOTOR3_MAX_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR3_MAX_POSITION = reg;
	refresh_motor_limits(3);
	return true;
}


/************************************************************************/
/* REG_MIN_POSITION                                     */
/************************************************************************/
void app_read_REG_MIN_POSITION(void) {}
bool app_write_REG_MIN_POSITION(void *a)
{
	int32_t *reg = ((int32_t*)a);
	
	app_regs.REG_MOTOR0_MIN_POSITION = reg[0];
	app_regs.REG_MOTOR1_MIN_POSITION = reg[1];
	app_regs.REG_MOTOR2_MIN_POSITION = reg[2];
	app_regs.REG_MOTOR3_MIN_POSITION = reg[3];
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) refresh_motor_limits(i);

	app_regs.REG_MIN_POSITION[0] = reg[0];
	app_regs.REG_MIN_POSITION[1] = reg[1];
	app_regs.REG_MIN_POSITION[2] = reg[2];
	app_regs.REG_MIN_POSITION[3] = reg[3];
	return true;
}


/************************************************************************/
/* REG_MOTOR0_MIN_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR0_MIN_POSITION(void) {}
bool app_write_REG_MOTOR0_MIN_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR0_MIN_POSITION = reg;
	refresh_motor_limits(0);
	return true;
}


/************************************************************************/
/* REG_MOTOR1_MIN_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR1_MIN_POSITION(void) {}
bool app_write_REG_MOTOR1_MIN_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR1_MIN_POSITION = reg;
	refresh_motor_limits(1);
	return true;
}


/************************************************************************/
/* REG_MOTOR2_MIN_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR2_MIN_POSITION(void) {}
bool app_write_REG_MOTOR2_MIN_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR2_MIN_POSITION = reg;
	refresh_motor_limits(2);
	return true;
}


/************************************************************************/
/* REG_MOTOR3_MIN_POSITION                                     */
/************************************************************************/
void app_read_REG_MOTOR3_MIN_POSITION(void) {}
bool app_write_REG_MOTOR3_MIN_POSITION(void *a)
{
	int32_t reg = *((int32_t*)a);

	app_regs.REG_MOTOR3_MIN_POSITION = reg;
	refresh_motor_limits(3);
	return true;
}


/************************************************************************/
/* REG_STEP_RELATIVE and REG_MOTORn_STEP_RELATIVE                      */
/************************************************************************/
/* Constant-speed rotation: |reg| is the pulse interval in us, the sign the
 * direction, 0 stops. Values below PERIOD_LIMIT also stop (kept from earlier
 * firmware). Above 16000 us the 16-bit pulse timer cannot go slower (it would
 * run at 16.38 ms instead), so those are refused, like the other intervals. */
#define STEP_RELATIVE_MAX_US 16000

static bool step_relative_is_stop(int32_t reg) { return reg > -PERIOD_LIMIT && reg < PERIOD_LIMIT; }
static bool step_relative_in_range(int32_t reg) { return reg >= -STEP_RELATIVE_MAX_US && reg <= STEP_RELATIVE_MAX_US; }
static uint16_t step_relative_us(int32_t reg) { return (uint16_t)(reg < 0 ? -reg : reg); }   /* in range */

static bool step_relative(uint8_t i, int32_t reg)
{
	if (homing_is_active(i)) return false;   /* homing owns the motor; StopMotors cancels it */
	if (reg && motor_driver_off(i)) return false;
	if (!step_relative_in_range(reg)) return false;

	if (step_relative_is_stop(reg))
	{
		motion_jog_stop(i);
	}
	else if (!motion_jog_us(i, step_relative_us(reg), reg > 0))
	{
		return false;   /* would exceed the CPU budget for pulse generation */
	}

	(&app_regs.REG_MOTOR0_STEP_RELATIVE)[i] = reg;
	return true;
}

void app_read_REG_STEP_RELATIVE(void) {}
bool app_write_REG_STEP_RELATIVE(void *a)
{
	int32_t *reg = ((int32_t*)a);
	uint8_t jog_mask = 0;

	/* Validate all four before changing any: a refused array leaves every axis as it
	 * was. A 0 asks for nothing on that axis (it only stops a jog), so it is accepted
	 * for a homing motor and leaves the homing alone; any other value for it is refused. */
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
	{
		if (reg[i] == 0) continue;
		if (motor_driver_off(i) || homing_is_active(i) || !step_relative_in_range(reg[i])) return false;
		if (!step_relative_is_stop(reg[i])) jog_mask |= (uint8_t)(1u << i);
	}

	/* The motors start together: admit them together, once. Each jog replaces what
	 * its motor does now; a 0 only stops a jog, so those motors keep counting as they
	 * are. Checking each motor again (motion_jog_us) cost ~700 cycles a motor, and with
	 * four fast jogs running that pushed this write's slot past its deadline. */
	uint16_t cost[MOTORS_QUANTITY];
	if (jog_mask)
	{
		motion_load_t load;
		motion_load_running(&load, jog_mask);
		for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		{
			if (!(jog_mask & (1u << i))) continue;
			cost[i] = motion_cost_us(step_relative_us(reg[i]));
			motion_load_add(&load, motion_jog_set_cost(i, cost[i]));
		}
		if (!motion_load_fits(&load)) return false;
	}

	/* Nothing below can fail: everything was checked above, so the reply matches
	 * what the axes do. */
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
	{
		if (jog_mask & (1u << i))
		{
			motion_jog_us_admitted(i, step_relative_us(reg[i]), cost[i], reg[i] > 0);
			(&app_regs.REG_MOTOR0_STEP_RELATIVE)[i] = reg[i];
		}
		else if (!homing_is_active(i))
		{
			step_relative(i, reg[i]);   /* a stop: in range, and its driver checked if nonzero */
		}
	}

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) app_regs.REG_STEP_RELATIVE[i] = reg[i];
	return true;
}

void app_read_REG_MOTOR0_STEP_RELATIVE(void) {}
bool app_write_REG_MOTOR0_STEP_RELATIVE(void *a) { return step_relative(0, *((int32_t*)a)); }

void app_read_REG_MOTOR1_STEP_RELATIVE(void) {}
bool app_write_REG_MOTOR1_STEP_RELATIVE(void *a) { return step_relative(1, *((int32_t*)a)); }

void app_read_REG_MOTOR2_STEP_RELATIVE(void) {}
bool app_write_REG_MOTOR2_STEP_RELATIVE(void *a) { return step_relative(2, *((int32_t*)a)); }

void app_read_REG_MOTOR3_STEP_RELATIVE(void) {}
bool app_write_REG_MOTOR3_STEP_RELATIVE(void *a) { return step_relative(3, *((int32_t*)a)); }


/************************************************************************/
/* REG_STOP_MOTORS                                             */
/************************************************************************/
void app_read_REG_STOP_MOTORS(void) {}
bool app_write_REG_STOP_MOTORS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	homing_cancel(reg);
	if (reg & B_MOTOR0) axis_cancel(0);
	if (reg & B_MOTOR1) axis_cancel(1);
	if (reg & B_MOTOR2) axis_cancel(2);
	if (reg & B_MOTOR3) axis_cancel(3);

	app_regs.REG_STOP_MOTORS = reg;
	return true;
}


/************************************************************************/
/* REG_RESET_MOTORS                                     */
/************************************************************************/
void app_read_REG_RESET_MOTORS(void)
{
	//app_regs.REG_RESET_MOTORS = 0;

}

bool app_write_REG_RESET_MOTORS(void *a)
{
	uint8_t reg = *((uint8_t*)a);

	app_regs.REG_RESET_MOTORS = reg;
	return true;
}


/************************************************************************/
/* REG_RESET_ENCODERS                                                   */
/************************************************************************/
void app_read_REG_RESET_ENCODERS(void)
{
	app_regs.REG_RESET_ENCODERS = 0;
}

bool app_write_REG_RESET_ENCODERS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & B_ENCODER0) TCE1_CNT = 0x8000;
	if (reg & B_ENCODER1) TCF1_CNT = 0x8000;
	if (reg & B_ENCODER2) TCD1_CNT = 0x8000;

	app_regs.REG_RESET_ENCODERS = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED0                                                        */
/************************************************************************/
void app_read_REG_RESERVED0(void) 
{
	app_regs.REG_RESERVED0 = 0;
	app_regs.REG_RESERVED0 |= (read_CFG0_M0) ? 1 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG1_M0) ? 2 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG2_M0) ? 4 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG3_M0) ? 8 : 0;
	app_regs.REG_RESERVED0 |= 16;
	app_regs.REG_RESERVED0 |= (read_CFG5_M0) ? 32 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG6_M0) ? 64 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG7_M0) ? 128 : 0;
}

bool app_write_REG_RESERVED0(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & 1)   set_CFG0_M0; else clr_CFG0_M0;
	if (reg & 2)   set_CFG1_M0; else set_CFG1_M0;
	if (reg & 4)   set_CFG2_M0; else set_CFG2_M0;
	if (reg & 8)   set_CFG3_M0; else set_CFG3_M0;
	if (reg & 32)  set_CFG5_M0; else set_CFG5_M0;
	if (reg & 64)  set_CFG6_M0; else set_CFG6_M0;
	if (reg & 128) set_CFG7_M0; else set_CFG7_M0;	

	app_regs.REG_RESERVED0 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED1                                                        */
/************************************************************************/
void app_read_REG_RESERVED1(void)
{
	app_regs.REG_RESERVED0 = 0;
	app_regs.REG_RESERVED0 |= (read_CFG0_M1) ? 1 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG1_M1) ? 2 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG2_M1) ? 4 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG3_M1) ? 8 : 0;
	app_regs.REG_RESERVED0 |= 16;
	app_regs.REG_RESERVED0 |= (read_CFG5_M1) ? 32 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG6_M1) ? 64 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG7_M1) ? 128 : 0;
}

bool app_write_REG_RESERVED1(void *a)
{
 	uint8_t reg = *((uint8_t*)a);
	
	if (reg & 1)   set_CFG0_M1; else clr_CFG0_M1;
	if (reg & 2)   set_CFG1_M1; else set_CFG1_M1;
	if (reg & 4)   set_CFG2_M1; else set_CFG2_M1;
	if (reg & 8)   set_CFG3_M1; else set_CFG3_M1;
	if (reg & 32)  set_CFG5_M1; else set_CFG5_M1;
	if (reg & 64)  set_CFG6_M1; else set_CFG6_M1;
	if (reg & 128) set_CFG7_M1; else set_CFG7_M1;

	app_regs.REG_RESERVED1 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED2                                                        */
/************************************************************************/
void app_read_REG_RESERVED2(void)
{
	app_regs.REG_RESERVED0 = 0;
	app_regs.REG_RESERVED0 |= (read_CFG0_M2) ? 1 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG1_M2) ? 2 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG2_M2) ? 4 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG3_M2) ? 8 : 0;
	app_regs.REG_RESERVED0 |= 16;
	app_regs.REG_RESERVED0 |= (read_CFG5_M2) ? 32 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG6_M2) ? 64 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG7_M2) ? 128 : 0;
}

bool app_write_REG_RESERVED2(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & 1)   set_CFG0_M2; else clr_CFG0_M2;
	if (reg & 2)   set_CFG1_M2; else set_CFG1_M2;
	if (reg & 4)   set_CFG2_M2; else set_CFG2_M2;
	if (reg & 8)   set_CFG3_M2; else set_CFG3_M2;
	if (reg & 32)  set_CFG5_M2; else set_CFG5_M2;
	if (reg & 64)  set_CFG6_M2; else set_CFG6_M2;
	if (reg & 128) set_CFG7_M2; else set_CFG7_M2;	

	app_regs.REG_RESERVED2 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED3                                                        */
/************************************************************************/
void app_read_REG_RESERVED3(void)
{
	app_regs.REG_RESERVED0 = 0;
	app_regs.REG_RESERVED0 |= (read_CFG0_M3) ? 1 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG1_M3) ? 2 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG2_M3) ? 4 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG3_M3) ? 8 : 0;
	app_regs.REG_RESERVED0 |= 16;
	app_regs.REG_RESERVED0 |= (read_CFG5_M3) ? 32 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG6_M3) ? 64 : 0;
	app_regs.REG_RESERVED0 |= (read_CFG7_M3) ? 128 : 0;
}

bool app_write_REG_RESERVED3(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	if (reg & 1)   set_CFG0_M3; else clr_CFG0_M3;
	if (reg & 2)   set_CFG1_M3; else set_CFG1_M3;
	if (reg & 4)   set_CFG2_M3; else set_CFG2_M3;
	if (reg & 8)   set_CFG3_M3; else set_CFG3_M3;
	if (reg & 32)  set_CFG5_M3; else set_CFG5_M3;
	if (reg & 64)  set_CFG6_M3; else set_CFG6_M3;
	if (reg & 128) set_CFG7_M3; else set_CFG7_M3;	

	app_regs.REG_RESERVED3 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED4                                                        */
/************************************************************************/
i2c_dev_t digi_pot_M0_M1;
i2c_dev_t digi_pot_M2_M3;

void app_read_REG_RESERVED4(void) {}
bool app_write_REG_RESERVED4(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	digi_pot_M0_M1.reg = 0x00;		// Pot 1
	digi_pot_M0_M1.reg_val = reg;
	
	bool ok = i2c0_wReg(&digi_pot_M0_M1);

	app_regs.REG_RESERVED4 = reg;
	return ok;
}


/************************************************************************/
/* REG_RESERVED5                                                        */
/************************************************************************/
void app_read_REG_RESERVED5(void) {}
bool app_write_REG_RESERVED5(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	digi_pot_M0_M1.reg = 0x80;		// Pot 2
	digi_pot_M0_M1.reg_val = reg;
	
	bool ok = i2c0_wReg(&digi_pot_M0_M1);

	app_regs.REG_RESERVED5 = reg;
	return ok;
}


/************************************************************************/
/* REG_RESERVED6                                                        */
/************************************************************************/
void app_read_REG_RESERVED6(void) {}
bool app_write_REG_RESERVED6(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	digi_pot_M2_M3.reg = 0x00;		// Pot 1
	digi_pot_M2_M3.reg_val = reg;
	
	bool ok = i2c0_wReg(&digi_pot_M2_M3);

	app_regs.REG_RESERVED6 = reg;
	return ok;
}


/************************************************************************/
/* REG_RESERVED7                                                        */
/************************************************************************/
void app_read_REG_RESERVED7(void) {}
bool app_write_REG_RESERVED7(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	
	digi_pot_M2_M3.reg = 0x80;		// Pot 2
	digi_pot_M2_M3.reg_val = reg;
	
	bool ok = i2c0_wReg(&digi_pot_M2_M3);

	app_regs.REG_RESERVED7 = reg;
	return ok;
}


/************************************************************************/
/* REG_RESERVED8                                                        */
/************************************************************************/
#ifdef MOTION_PROFILE_1MS
/* Slot timing instrumentation (-DMOTION_PROFILE_1MS builds only, see app.c): Reserved8..15 report it. */
extern volatile uint16_t prof_t1ms_max, prof_slot_max, prof_slot_ticks, prof_lat_max, prof_margin_min, prof_margin_ovf_min;
extern volatile int16_t prof_late, prof_ovf_slots;
void app_read_REG_RESERVED8(void)  { app_regs.REG_RESERVED8 = prof_t1ms_max; prof_t1ms_max = 0; }
void app_read_REG_RESERVED9(void)  { app_regs.REG_RESERVED9 = prof_slot_max; prof_slot_max = 0; }
void app_read_REG_RESERVED10(void) { app_regs.REG_RESERVED10 = prof_slot_ticks; }
void app_read_REG_RESERVED11(void) { app_regs.REG_RESERVED11 = prof_lat_max; prof_lat_max = 0; }
void app_read_REG_RESERVED12(void) { app_regs.REG_RESERVED12 = prof_margin_min; prof_margin_min = 0xFFFF; }
void app_read_REG_RESERVED13(void) { app_regs.REG_RESERVED13 = prof_margin_ovf_min; prof_margin_ovf_min = 0xFFFF; }
void app_read_REG_RESERVED14(void) { app_regs.REG_RESERVED14 = prof_late; prof_late = 0; }
void app_read_REG_RESERVED15(void) { app_regs.REG_RESERVED15 = prof_ovf_slots; prof_ovf_slots = 0; }
extern volatile uint16_t prof_cmd_slot_max;
/* Reserved16 (U8): longest command slot since the last read, in 4 us units (16 ticks of 0.25 us).
   After a write of WD_DRILL_FEED_GAP (16), the next read reports instead the longest
   interval between watchdog feeds since the last such read, in TCC1 ticks (32 us). */
static uint8_t r16_feed_gap;
void app_read_REG_RESERVED16(void)
{
	if (r16_feed_gap) { r16_feed_gap = 0; app_regs.REG_RESERVED16 = wd_take_feed_gap_max(); return; }
	uint16_t t = (uint16_t)((prof_cmd_slot_max + 15u) / 16u); app_regs.REG_RESERVED16 = t > 255 ? 255 : (uint8_t)t; prof_cmd_slot_max = 0;
}
#else
/* Release build: Reserved8 reads the RST.STATUS flags seen at boot (watchdog.c) */
void app_read_REG_RESERVED8(void) { app_regs.REG_RESERVED8 = wd_reset_flags(); }
#endif
bool app_write_REG_RESERVED8(void *a)
{
	uint16_t reg = *((uint16_t*)a);

	app_regs.REG_RESERVED8 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED9                                                        */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED9(void) {}
#endif
bool app_write_REG_RESERVED9(void *a)
{
	uint16_t reg = *((uint16_t*)a);

	app_regs.REG_RESERVED9 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED10                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED10(void) {}
#endif
bool app_write_REG_RESERVED10(void *a)
{
	uint16_t reg = *((uint16_t*)a);

	app_regs.REG_RESERVED10 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED11                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED11(void) {}
#endif
bool app_write_REG_RESERVED11(void *a)
{
	uint16_t reg = *((uint16_t*)a);

	app_regs.REG_RESERVED11 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED12                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED12(void) {}
#endif
bool app_write_REG_RESERVED12(void *a)
{
	uint16_t reg = *((uint16_t*)a);

	app_regs.REG_RESERVED12 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED13                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED13(void) {}
#endif
bool app_write_REG_RESERVED13(void *a)
{
	uint16_t reg = *((uint16_t*)a);

	app_regs.REG_RESERVED13 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED14                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED14(void) {}
#endif
bool app_write_REG_RESERVED14(void *a)
{
	int16_t reg = *((int16_t*)a);

	app_regs.REG_RESERVED14 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED15                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED15(void) {}
#endif
bool app_write_REG_RESERVED15(void *a)
{
	int16_t reg = *((int16_t*)a);

	app_regs.REG_RESERVED15 = reg;
	return true;
}


/************************************************************************/
/* REG_RESERVED16                                                       */
/************************************************************************/
#ifndef MOTION_PROFILE_1MS
void app_read_REG_RESERVED16(void) {}
#else
/* Watchdog fire drill, profiling build only: a write of one of these hangs the
   firmware on purpose (the board then resets; see ResetStatus). */
#define WD_DRILL_IRQ_OFF   1   /* interrupts off, spin */
#define WD_DRILL_SPIN_1MS  2   /* spin in the 1 ms callback after the planner, interrupts on */
#define WD_DRILL_OVERRUN   3   /* overrun this slot and return: the core's halt path */
#define WD_DRILL_SPIN_REG  4   /* spin in this handler, interrupts on */
#define WD_DRILL_FEED_GAP  0x10   /* not a hang: the next Reserved16 read is the feed gap */
extern volatile uint8_t wd_drill_spin_1ms;
#endif
bool app_write_REG_RESERVED16(void *a)
{
	uint8_t reg = *((uint8_t*)a);

#ifdef MOTION_PROFILE_1MS
	switch (reg)
	{
		case WD_DRILL_IRQ_OFF:  cli(); while (1); break;
		case WD_DRILL_SPIN_1MS: wd_drill_spin_1ms = 1; break;
		case WD_DRILL_OVERRUN:  _delay_us(1000); break;
		case WD_DRILL_SPIN_REG: while (1); break;
		case WD_DRILL_FEED_GAP: r16_feed_gap = 1; return true;
		default: break;
	}
#endif
	app_regs.REG_RESERVED16 = reg;
	return true;
}


/************************************************************************/
/* REG_TRIGGER_QUICK_MOVEMENT                                             */
/************************************************************************/
void app_read_REG_TRIGGER_QUICK_MOVEMENT(void)
{
	app_regs.REG_TRIGGER_QUICK_MOVEMENT = 0;
}

bool app_write_REG_TRIGGER_QUICK_MOVEMENT(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	int32_t pulses[2] = {0, 0};
	uint16_t cost[2] = {0, 0};

	/* Validate both motors before moving either, and admit them together */
	if (reg & (B_MOTOR0 | B_MOTOR3)) return false;
	if (reg & homing_active_mask()) return false;
	motion_load_t load;
	motion_load_running(&load, reg & (B_MOTOR1 | B_MOTOR2));
	if (reg & B_MOTOR1)
	{
		if (read_DRIVE_ENABLE_M1 || quick_profile_busy(1) || motion_is_jogging(1)) return false;
		if (!quick_movement_prepare(1, &pulses[0], &cost[0])) return false;
		motion_load_add(&load, cost[0]);
	}
	if (reg & B_MOTOR2)
	{
		if (read_DRIVE_ENABLE_M2 || quick_profile_busy(2) || motion_is_jogging(2)) return false;
		if (!quick_movement_prepare(2, &pulses[1], &cost[1])) return false;
		motion_load_add(&load, cost[1]);
	}
	if (!motion_load_fits(&load)) return false;

	/* the profiles are applied staged; the moves start once they are in place */
	if (reg & B_MOTOR1) { quick_profile_request(1, cost[0]); user_requested_steps[1] += pulses[0]; }
	if (reg & B_MOTOR2) { quick_profile_request(2, cost[1]); user_requested_steps[2] += pulses[1]; }

	app_regs.REG_TRIGGER_QUICK_MOVEMENT = reg;
	return true;
}


/************************************************************************/
/* REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE                                      */
/************************************************************************/
void app_read_REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE(void) {}
bool app_write_REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(1)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE = reg;
	
	//m1_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE                                      */
/************************************************************************/
void app_read_REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE(void) {}
bool app_write_REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(2)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE = reg;
	
	//m2_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED                                       */
/************************************************************************/
void app_read_REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED(void) {}
bool app_write_REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(1)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED = reg;
	
	//m1_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED                                       */
/************************************************************************/
void app_read_REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED(void) {}
bool app_write_REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(2)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED = reg;
	
	//m2_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED                                         */
/************************************************************************/
void app_read_REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED(void) {}
bool app_write_REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(1)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED = reg;
	
	//m1_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED                                         */
/************************************************************************/
void app_read_REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED(void) {}
bool app_write_REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(2)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED = reg;
	
	//m2_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION                                        */
/************************************************************************/
void app_read_REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION(void) {}
bool app_write_REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(1)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION = reg;
	
	//m1_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION                                        */
/************************************************************************/
void app_read_REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION(void) {}
bool app_write_REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION(void *a)
{
	float reg = *((float*)a);

	if (quick_profile_busy(2)) return false;   /* a triggered Quick move is still being applied */

	app_regs.REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION = reg;
	
	//m2_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR1_QUICK_MOVEMENT_DISTANCE                                            */
/************************************************************************/
void app_read_REG_MOTOR1_QUICK_MOVEMENT_DISTANCE(void) {}
bool app_write_REG_MOTOR1_QUICK_MOVEMENT_DISTANCE(void *a)
{
	float reg = *((float*)a);

	app_regs.REG_MOTOR1_QUICK_MOVEMENT_DISTANCE = reg;
	
	//m1_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR2_QUICK_MOVEMENT_DISTANCE                                            */
/************************************************************************/
void app_read_REG_MOTOR2_QUICK_MOVEMENT_DISTANCE(void) {}
bool app_write_REG_MOTOR2_QUICK_MOVEMENT_DISTANCE(void *a)
{
	float reg = *((float*)a);

	app_regs.REG_MOTOR2_QUICK_MOVEMENT_DISTANCE = reg;
	
	//m1_recalc_internal_paramenters();
	
	return true;
}


/************************************************************************/
/* REG_MOTOR0_ACCELERATION                                              */
/************************************************************************/
void app_read_REG_MOTOR0_ACCELERATION(void) {}
bool app_write_REG_MOTOR0_ACCELERATION(void *a)
{
	uint32_t reg = *((uint32_t*)a);

	if (reg == 0) return false;

	if (quick_profile_busy(0)) return false;

	app_regs.REG_MOTOR0_ACCELERATION = reg;
	legacy_accel_cancel(0);
	refresh_motor_profile(0);
	return true;
}


/************************************************************************/
/* REG_MOTOR1_ACCELERATION                                              */
/************************************************************************/
void app_read_REG_MOTOR1_ACCELERATION(void) {}
bool app_write_REG_MOTOR1_ACCELERATION(void *a)
{
	uint32_t reg = *((uint32_t*)a);

	if (reg == 0) return false;

	if (quick_profile_busy(1)) return false;

	app_regs.REG_MOTOR1_ACCELERATION = reg;
	legacy_accel_cancel(1);
	refresh_motor_profile(1);
	return true;
}


/************************************************************************/
/* REG_MOTOR2_ACCELERATION                                              */
/************************************************************************/
void app_read_REG_MOTOR2_ACCELERATION(void) {}
bool app_write_REG_MOTOR2_ACCELERATION(void *a)
{
	uint32_t reg = *((uint32_t*)a);

	if (reg == 0) return false;

	if (quick_profile_busy(2)) return false;

	app_regs.REG_MOTOR2_ACCELERATION = reg;
	legacy_accel_cancel(2);
	refresh_motor_profile(2);
	return true;
}


/************************************************************************/
/* REG_MOTOR3_ACCELERATION                                              */
/************************************************************************/
void app_read_REG_MOTOR3_ACCELERATION(void) {}
bool app_write_REG_MOTOR3_ACCELERATION(void *a)
{
	uint32_t reg = *((uint32_t*)a);

	if (reg == 0) return false;

	if (quick_profile_busy(3)) return false;

	app_regs.REG_MOTOR3_ACCELERATION = reg;
	legacy_accel_cancel(3);
	refresh_motor_profile(3);
	return true;
}




/************************************************************************/
/* Homing                                                               */
/************************************************************************/
static void enable_input_interrupt(uint8_t input)
{
	switch (input)
	{
		case 0: io_pin2in(&PORTK, 5, PULL_IO_UP, SENSE_IO_EDGES_BOTH); io_set_int(&PORTK, INT_LEVEL_LOW, 0, (1<<5), false); break;
		case 1: io_pin2in(&PORTQ, 2, PULL_IO_UP, SENSE_IO_EDGES_BOTH); io_set_int(&PORTQ, INT_LEVEL_LOW, 0, (1<<2), false); break;
		case 2: io_pin2in(&PORTC, 5, PULL_IO_UP, SENSE_IO_EDGES_BOTH); io_set_int(&PORTC, INT_LEVEL_LOW, 0, (1<<5), false); break;
		default: io_pin2in(&PORTH, 7, PULL_IO_UP, SENSE_IO_EDGES_BOTH); io_set_int(&PORTH, INT_LEVEL_LOW, 0, (1<<7), false); break;
	}
}

static void homing_params_of(uint8_t i, homing_params_t *p)
{
	p->config  = app_regs.REG_HOMING_CONFIG[i];
	p->fast_us = app_regs.REG_HOMING_STEP_INTERVAL[i];
	p->slow_us = app_regs.REG_HOMING_SLOW_STEP_INTERVAL[i];
	p->search  = app_regs.REG_HOMING_SEARCH_DISTANCE[i];
	p->backoff = app_regs.REG_HOMING_BACKOFF[i];
}

/************************************************************************/
/* REG_HOME_MOTORS                                                      */
/************************************************************************/
void app_read_REG_HOME_MOTORS(void)
{
	app_regs.REG_HOME_MOTORS = homing_active_mask();
}

bool app_write_REG_HOME_MOTORS(void *a)
{
	uint8_t reg = *((uint8_t*)a);
	homing_params_t p[MOTORS_QUANTITY];

	if (reg & 0xF0) return false;

	/* Axes already homing keep going; only the others start (all or none) */
	uint8_t start = reg & (uint8_t)~homing_active_mask();
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
	{
		homing_params_of(i, &p[i]);
		if (!(start & (1 << i))) continue;
		if (motor_driver_off(i)) return false;
		if (p[i].search == 0) return false;   /* search distance not configured */
	}
	if (start && !homing_admit(start, p)) return false;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
	{
		if (!(start & (1 << i))) continue;
		enable_input_interrupt(p[i].config & HOMING_CFG_INPUT_MASK);
		homing_start(i, &p[i]);   /* stops a move in progress, then homes */
	}

	app_regs.REG_HOME_MOTORS = reg;
	return true;
}

/************************************************************************/
/* REG_HOMING_STATE                                                     */
/************************************************************************/
void app_read_REG_HOMING_STATE(void)
{
	app_regs.REG_HOMING_STATE = homing_state();
}

bool app_write_REG_HOMING_STATE(void *a) { return false; }

/************************************************************************/
/* REG_HOMING_CONFIG                                                    */
/************************************************************************/
void app_read_REG_HOMING_CONFIG(void) {}
bool app_write_REG_HOMING_CONFIG(void *a)
{
	uint8_t *reg = ((uint8_t*)a);

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] & (uint8_t)~HOMING_CFG_VALID_BITS) return false;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) app_regs.REG_HOMING_CONFIG[i] = reg[i];
	return true;
}

/************************************************************************/
/* REG_HOMING_STEP_INTERVAL and REG_HOMING_SLOW_STEP_INTERVAL           */
/************************************************************************/
static bool valid_intervals(const uint16_t *reg)
{
	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] < PERIOD_LIMIT || reg[i] > 16000) return false;
	return true;
}

void app_read_REG_HOMING_STEP_INTERVAL(void) {}
bool app_write_REG_HOMING_STEP_INTERVAL(void *a)
{
	uint16_t *reg = ((uint16_t*)a);

	if (!valid_intervals(reg)) return false;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) app_regs.REG_HOMING_STEP_INTERVAL[i] = reg[i];
	return true;
}

void app_read_REG_HOMING_SLOW_STEP_INTERVAL(void) {}
bool app_write_REG_HOMING_SLOW_STEP_INTERVAL(void *a)
{
	uint16_t *reg = ((uint16_t*)a);

	if (!valid_intervals(reg)) return false;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) app_regs.REG_HOMING_SLOW_STEP_INTERVAL[i] = reg[i];
	return true;
}

/************************************************************************/
/* REG_HOMING_SEARCH_DISTANCE                                           */
/************************************************************************/
void app_read_REG_HOMING_SEARCH_DISTANCE(void) {}
bool app_write_REG_HOMING_SEARCH_DISTANCE(void *a)
{
	uint32_t *reg = ((uint32_t*)a);

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] > 0x7FFFFFFFUL) return false;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) app_regs.REG_HOMING_SEARCH_DISTANCE[i] = reg[i];
	return true;
}

/************************************************************************/
/* REG_HOMING_BACKOFF                                                   */
/************************************************************************/
void app_read_REG_HOMING_BACKOFF(void) {}
bool app_write_REG_HOMING_BACKOFF(void *a)
{
	uint16_t *reg = ((uint16_t*)a);

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++)
		if (reg[i] == 0) return false;

	for (uint8_t i = 0; i < MOTORS_QUANTITY; i++) app_regs.REG_HOMING_BACKOFF[i] = reg[i];
	return true;
}

/************************************************************************/
/* REG_RESET_STATUS                                                     */
/************************************************************************/
void app_read_REG_RESET_STATUS(void)
{
	app_regs.REG_RESET_STATUS[0] = wd_cause();
	app_regs.REG_RESET_STATUS[1] = wd_fault_count();
	app_regs.REG_RESET_STATUS[2] = wd_reported_stage();
	app_regs.REG_RESET_STATUS[3] = wd_reported_register();
}

bool app_write_REG_RESET_STATUS(void *a)
{
	return false;   /* read-only */
}
