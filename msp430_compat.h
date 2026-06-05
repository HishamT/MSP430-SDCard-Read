#ifndef MSP430_COMPAT_H
#define MSP430_COMPAT_H

/*
 * MSP430 GCC device-header wrapper.
 *
 * The target device is selected by the Makefile using -mmcu=msp430g2553.
 * With MSP430 GCC, the generic <msp430.h> header then exposes the correct
 * register definitions for the selected chip.
 */
#include <msp430.h>

#endif
