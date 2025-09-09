#ifndef _AVR_DELAY_H_
#define _AVR_DELAY_H_

//#include <util/delay.h>
#define _delay_us(x) 	{uint32_t d=x/12; while(d--) asm("");}
#define _delay_ms(x) 	_delay_us(((uint32_t)x)*1000)

#endif