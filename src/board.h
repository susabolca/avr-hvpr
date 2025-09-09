#ifndef BOARD_H
#define BOARD_H

#include "avr_io.h" 

#define BIO_OE				IO_PD2
#define BIO_WR				IO_PD3
#define BIO_BS1				IO_PD4
#define BIO_XA0				IO_PD5
#define BIO_XA1				IO_PD6
#define BIO_PAGEL			IO_PD7

#if 1
#define BIO_DAT0			IO_PB0
#define BIO_DAT1			IO_PB1
#define BIO_DAT2			IO_PB2
#define BIO_DAT3			IO_PB3
#define BIO_DAT4			IO_PB4
#define BIO_DAT5			IO_PB5
#define BIO_DAT6			IO_PC0
#define BIO_DAT7			IO_PC1
#else
#define BIO_DAT0			IO_PC0
#define BIO_DAT1			IO_PC1
#define BIO_DAT2			IO_PB0
#define BIO_DAT3			IO_PB1
#define BIO_DAT4			IO_PB2
#define BIO_DAT5			IO_PB3
#define BIO_DAT6			IO_PB4
#define BIO_DAT7			IO_PB5
#endif

#define BIO_BS2				IO_PC2
#define BIO_RDY_BSY			IO_PD1
#define BIO_XTAL1			IO_PB6
#define BIO_RST_12V			IO_PD0

#endif