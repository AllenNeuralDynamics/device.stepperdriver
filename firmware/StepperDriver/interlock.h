/*
 * interlock.h - the EMERGENCY connector (InterlockEnabled) and the driver enables.
 *
 * The drivers may be on only while the interlock permits it and the re-enable
 * debounce has completed. Losing permission switches every driver off at once,
 * whatever the path: the connector edge, an InterlockEnabled write, or the level
 * check every core slot (an edge can be missed, and a configuration write makes
 * none). Only re-enabling is debounced (ENABLE_DEVICE_DEBOUNCE_TICKS x 10 ms of
 * uninterrupted permission). A driver with a latched fault (MotorRaisedError) is
 * never switched back on. Everything here runs at the LOW interrupt level.
 */
#ifndef _INTERLOCK_H_
#define _INTERLOCK_H_
#include <stdint.h>

#ifndef bool
	#define bool uint8_t
#endif

#define ENABLE_DEVICE_DEBOUNCE_TICKS 25   /* x 10 ms: 250 ms of permission before re-enabling */

/* The connector state matches InterlockEnabled. */
bool interlock_permits(void);
/* The drivers may be switched on now: permitted and the debounce has completed. */
bool interlock_ready(void);
/* Switch the drivers off if the interlock no longer permits them (after an
 * InterlockEnabled write, and from the connector interrupt). */
void interlock_check(void);
/* Every core slot; ten_ms is true once every 10 ms (debounce steps). */
void interlock_tick(bool ten_ms);

#endif /* _INTERLOCK_H_ */
