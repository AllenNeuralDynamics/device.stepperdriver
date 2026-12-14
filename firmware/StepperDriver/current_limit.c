#include "current_limit.h"

// https://www.amci.com/industrial-automation-resources/plc-automation-tutorials/stepper-motor-drivers-rms-or-peak-current/

uint8_t current_limit_config(float rms, uint8_t *range)
{
	float KFIS;
	float IFS;
	float RREF;
	float digi_pot_value;

	/* Calculate current peak */
	IFS = rms * 1.414213562373095f /* sqrt(2) */;

	/* Apply boundaries */
	if (IFS < CURRENT_KIFS_1A / CURRENT_RREF_MAX) IFS = CURRENT_KIFS_1A / CURRENT_RREF_MAX;
	if (IFS > CURRENT_KIFS_3A / CURRENT_RREF_MIN) IFS = CURRENT_KIFS_3A / CURRENT_RREF_MIN;

	/* Find KFIS and the CFG2/CFG3 range */
	if (IFS < 0.95f)
	{
		KFIS = CURRENT_KIFS_1A;
		*range = CURRENT_RANGE_1A;
	}
	else if (IFS < 1.95f)
	{
		KFIS = CURRENT_KIFS_2A;
		*range = CURRENT_RANGE_2A;
	}
	else
	{
		KFIS = CURRENT_KIFS_3A;
		*range = CURRENT_RANGE_3A;
	}

	/* Calculate external resistor RREF value */
	RREF = KFIS / IFS;

	/* Apply boundaries */
	if (RREF < CURRENT_RREF_MIN) RREF = CURRENT_RREF_MIN;
	if (RREF > CURRENT_RREF_MAX) RREF = CURRENT_RREF_MAX;

	/* Calculate digital word to be written to digital potentiometer */
	digi_pot_value = (RREF - CURRENT_RREF_MIN) * 5.12f - 1.6384f;

	/* Apply boundaries */
	if (digi_pot_value < 0)   digi_pot_value = 0;
	if (digi_pot_value > 255) digi_pot_value = 255;

	return (uint8_t) digi_pot_value;
}

/* Full scale = KIFS(range) / RREF(potentiometer). Going up a range, the
 * potentiometer (RREF) changes first, still on the old, lower KIFS; going down or
 * staying, the pins (KIFS) change first, still on the old RREF. Either way the
 * intermediate state is never above max(old, new). */
bool current_limit_apply(uint8_t motor, float rms)
{
	uint8_t range;
	uint8_t pot = current_limit_config(rms, &range);
	uint8_t old_range = current_hal_read_range(motor);
	bool ok;

	if (range > old_range)
	{
		ok = current_hal_write_pot(motor, pot);
		if (ok) current_hal_write_range(motor, range);
	}
	else
	{
		current_hal_write_range(motor, range);
		ok = current_hal_write_pot(motor, pot);
	}

	/* A failed write leaves the potentiometer at its old word or, if the device
	 * NACKed the data byte after latching it, at the new one. Either combination
	 * with the pins as they now stand is within max(old, new); putting the pins
	 * back is not (old, higher KIFS with a new, lower RREF). The register no
	 * longer matches the hardware, so the driver goes off. */
	if (!ok) current_hal_disable(motor);
	return ok;
}
