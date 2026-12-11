/* Host-side tests of current_limit.c: write order of the range pins and the
 * digital potentiometer, and what happens when the I2C write fails. */
#include "../StepperDriver/current_limit.h"
#include <stdio.h>
#include <math.h>

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("  FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* --- simulated driver: the full-scale current follows every write --- */
static uint8_t sim_range, sim_pot, sim_disabled, sim_fail_pot, sim_nack_after_latch;
static double sim_peak;   /* highest full scale seen since the last reset_peak() */

static double kifs(uint8_t range)
{
	return range == CURRENT_RANGE_1A ? CURRENT_KIFS_1A : range == CURRENT_RANGE_2A ? CURRENT_KIFS_2A : CURRENT_KIFS_3A;
}
/* Inverse of current_limit_config's potentiometer word. */
static double full_scale(void) { return kifs(sim_range) / (CURRENT_RREF_MIN + (sim_pot + 1.6384) / 5.12); }
static void track(void) { double i = full_scale(); if (i > sim_peak) sim_peak = i; }
static void reset_peak(void) { sim_peak = full_scale(); }

uint8_t current_hal_read_range(uint8_t motor) { return sim_range; }
void current_hal_write_range(uint8_t motor, uint8_t range) { sim_range = range; track(); }
bool current_hal_write_pot(uint8_t motor, uint8_t pot)
{
	if (sim_fail_pot && !sim_nack_after_latch) return false;
	sim_pot = pot; track();
	return !sim_fail_pot;
}
void current_hal_disable(uint8_t motor) { sim_disabled = 1; }

static void set_state(float rms)
{
	sim_fail_pot = sim_nack_after_latch = sim_disabled = 0;
	sim_pot = current_limit_config(rms, &sim_range);
}

#define NGRID 60
static float grid(int k) { return 0.05f + 2.2f * (float)k / (NGRID - 1); }   /* 0.05 .. 2.25 A rms */

static void test_config(void)
{
	printf("current limit configuration\n");
	double last = 0;
	for (int k = 0; k < 400; k++) {
		float rms = 0.10f + 2.1f * (float)k / 399;
		set_state(rms);
		double ipk = full_scale(), want = rms * sqrt(2.0);
		if (want >= CURRENT_KIFS_1A / CURRENT_RREF_MAX && want <= CURRENT_KIFS_3A / CURRENT_RREF_MIN)
			CHECK(fabs(ipk - want) <= 0.03 * want, "%.3f A rms: full scale %.3f A, want %.3f A", rms, ipk, want);
		CHECK(ipk >= last - 0.03, "%.3f A rms: full scale fell from %.3f to %.3f A", rms, last, ipk);
		last = ipk;
	}
	set_state(0.0f);  CHECK(sim_range == CURRENT_RANGE_1A && sim_pot == 244, "0 A: range %u pot %u", sim_range, sim_pot);
	set_state(10.0f); CHECK(sim_range == CURRENT_RANGE_3A && sim_pot == 0,   "10 A: range %u pot %u", sim_range, sim_pot);
}

static void test_order(void)
{
	printf("intermediate current never above max(old, new)\n");
	int range_changes = 0;
	for (int a = 0; a < NGRID; a++)
		for (int b = 0; b < NGRID; b++) {
			set_state(grid(b));
			double want = full_scale(); uint8_t new_range = sim_range;
			set_state(grid(a));
			double old = full_scale(); uint8_t old_range = sim_range;
			range_changes += old_range != new_range;
			reset_peak();
			bool ok = current_limit_apply(0, grid(b));
			CHECK(ok && !sim_disabled, "%.2f -> %.2f A: refused", grid(a), grid(b));
			CHECK(fabs(full_scale() - want) < 1e-9, "%.2f -> %.2f A: ended at %.3f, want %.3f", grid(a), grid(b), full_scale(), want);
			double bound = old > want ? old : want;
			CHECK(sim_peak <= bound + 1e-9, "%.2f -> %.2f A: peaked at %.3f A (old %.3f, new %.3f)", grid(a), grid(b), sim_peak, old, want);
		}
	CHECK(range_changes > NGRID, "only %d range changes exercised", range_changes);
}

static void test_i2c_failure(void)
{
	printf("failed potentiometer write\n");
	for (int nack_late = 0; nack_late <= 1; nack_late++)
		for (int a = 0; a < NGRID; a += 3)
			for (int b = 0; b < NGRID; b += 3) {
				set_state(grid(b));
				double want = full_scale();
				set_state(grid(a));
				double old = full_scale();
				sim_fail_pot = 1; sim_nack_after_latch = (uint8_t)nack_late;
				reset_peak();
				bool ok = current_limit_apply(0, grid(b));
				CHECK(!ok, "%.2f -> %.2f A: failure reported as success", grid(a), grid(b));
				CHECK(sim_disabled, "%.2f -> %.2f A: driver left on", grid(a), grid(b));
				double bound = old > want ? old : want;
				CHECK(sim_peak <= bound + 1e-9, "%.2f -> %.2f A: peaked at %.3f A", grid(a), grid(b), sim_peak);
				CHECK(full_scale() <= bound + 1e-9, "%.2f -> %.2f A: left at %.3f A (old %.3f, new %.3f)", grid(a), grid(b), full_scale(), old, want);
			}
}

int main(void)
{
	test_config();
	test_order();
	test_i2c_failure();
	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
