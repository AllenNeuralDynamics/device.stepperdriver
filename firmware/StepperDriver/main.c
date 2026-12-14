#include <avr/io.h>

#include "app.h"
#include "app_ios_and_regs.h"
#include "watchdog.h"

int main(void)
{
	/* Initialize device */
	hwbp_app_initialize();

	/* Watchdog on, fed by the 1 ms callback (watchdog.h). Not earlier: the core
	   disables it at start-up and may write EEPROM before returning. The period
	   is long (2 s) until the first 1 ms callback: the first slot can come up to
	   1 s after interrupts are enabled. */
	wd_arm();

	/* Enable interrupts */
	hwbp_app_enable_interrupts;
	
	/* Infinite loop */
	while(1);
		//__asm volatile("sleep");
}