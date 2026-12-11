/*
 * current_limit.h - motor current limit: register value -> range pins + digital potentiometer.
 *
 * Each driver's full-scale peak current is KIFS / RREF: the CFG2/CFG3 pins pick KIFS
 * (the 1, 2 or 3 A range) and an I2C digital potentiometer sets RREF. Hardware access
 * goes through the current_hal_* hooks: app_funcs.c on the board, the host tests in
 * ../tests.
 */
#ifndef CURRENT_LIMIT_H
#define CURRENT_LIMIT_H

#include <stdint.h>
/* The Harp core library predates <stdbool.h>; keep its convention so the
 * prototypes it exports see the same `bool` everywhere. */
#ifndef bool
	#define bool uint8_t
#endif
#ifndef true
	#define true 1
	#define false 0
#endif

/* Range codes, as the CFG2 (bit 0) and CFG3 (bit 1) pins carry them. */
#define CURRENT_RANGE_1A 0
#define CURRENT_RANGE_2A 1
#define CURRENT_RANGE_3A 2

#define CURRENT_KIFS_1A  11.75f
#define CURRENT_KIFS_2A  24.0f
#define CURRENT_KIFS_3A  36.0f
#define CURRENT_RREF_MIN 12.0f   /* ohm; also the fixed resistance in series with the potentiometer */
#define CURRENT_RREF_MAX 60.0f

/* Range code and potentiometer word for an RMS current limit (A), clamped to what
 * the hardware can do. */
uint8_t current_limit_config(float rms, uint8_t *range);

/* Applies an RMS current limit to a motor. The pins and the potentiometer are
 * written in the order that keeps the current in between at or below
 * max(old, new), also when the potentiometer write fails part-way. On a failure
 * the driver is switched off and false is returned. */
bool current_limit_apply(uint8_t motor, float rms);

/* Hardware hooks */
uint8_t current_hal_read_range(uint8_t motor);
void current_hal_write_range(uint8_t motor, uint8_t range);
bool current_hal_write_pot(uint8_t motor, uint8_t pot);   /* false: the I2C write failed */
void current_hal_disable(uint8_t motor);

#endif
