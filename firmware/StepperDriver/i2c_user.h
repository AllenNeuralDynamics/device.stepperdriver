#ifndef _I2C_USER_H_
#define _I2C_USER_H_

/************************************************************************/
/* User: define system clock frequency                                  */
/************************************************************************/
#define F_CPU 32000000

/* Data bytes per i2c_dev_t. The digital pots only take register writes; a register
   read fills 2 bytes. Each byte here costs SRAM twice (two devices). */
#define MAX_I2C_DATA 2


/************************************************************************/
/* User: don't change                                                   */
/************************************************************************/
#include <avr/io.h>
#include "i2c_timing.h"


/************************************************************************/
/* Define I2C bus 0                                                     */
/************************************************************************/
#define I2C0_CLK CLK_32MHZ_400KHz
#define I2C0_PORT PORTK
#define I2C0_SDA 7
#define I2C0_SCL 6


/************************************************************************/
/* Define I2C bus 1                                                     */
/************************************************************************/
/*
#define I2C1_CLK CLK_32MHZ_300KHz
#define I2C1_PORT PORTD
#define I2C1_SDA 1
#define I2C1_SCL 0
*/


#endif