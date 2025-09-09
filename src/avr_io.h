#ifndef IO_H
#define IO_H

#include <avr/io.h>

#include "bits.h"
#include "bool.h"

// Usage:
//  IO_PB0(DDR) = 1; 	// DDRB |= 1<<0;
//  IO_PB1(PORT) = 0; 	// PORTB &= ~(1<<1)

#define _IO(x,y)	BIT8(x).b##y

#define IO_DDR(x)	x(DDR)
#define IO_PORT(x)	x(PORT)
#define IO_PIN(x)	x(PIN)

// DDR flags
#define IO_DDR_OUT	1	
#define IO_DDR_IN	0

// IO boolean
#define IO_TRUE		TRUE
#define IO_FALSE	FALSE

// by port index
#define IO_PA0(x)	_IO(x##A,0)
#define IO_PA1(x)	_IO(x##A,1)
#define IO_PA2(x)	_IO(x##A,2)
#define IO_PA3(x)	_IO(x##A,3)
#define IO_PA4(x)	_IO(x##A,4)
#define IO_PA5(x)	_IO(x##A,5)
#define IO_PA6(x)	_IO(x##A,6)
#define IO_PA7(x)	_IO(x##A,7)

#define IO_PB0(x)	_IO(x##B,0)
#define IO_PB1(x)	_IO(x##B,1)
#define IO_PB2(x)	_IO(x##B,2)
#define IO_PB3(x)	_IO(x##B,3)
#define IO_PB4(x)	_IO(x##B,4)
#define IO_PB5(x)	_IO(x##B,5)
#define IO_PB6(x)	_IO(x##B,6)
#define IO_PB7(x)	_IO(x##B,7)

#define IO_PC0(x)	_IO(x##C,0)
#define IO_PC1(x)	_IO(x##C,1)
#define IO_PC2(x)	_IO(x##C,2)
#define IO_PC3(x)	_IO(x##C,3)
#define IO_PC4(x)	_IO(x##C,4)
#define IO_PC5(x)	_IO(x##C,5)
#define IO_PC6(x)	_IO(x##C,6)
#define IO_PC7(x)	_IO(x##C,7)

#define IO_PD0(x)	_IO(x##D,0)
#define IO_PD1(x)	_IO(x##D,1)
#define IO_PD2(x)	_IO(x##D,2)
#define IO_PD3(x)	_IO(x##D,3)
#define IO_PD4(x)	_IO(x##D,4)
#define IO_PD5(x)	_IO(x##D,5)
#define IO_PD6(x)	_IO(x##D,6)
#define IO_PD7(x)	_IO(x##D,7)

#endif
