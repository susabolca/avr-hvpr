#include "board.h"
#include "delay.h" 

static uint8_t reprogram_read()
{
	IO_PORT(BIO_DAT0) = 0;
	IO_PORT(BIO_DAT1) = 0;
	IO_PORT(BIO_DAT2) = 0;
	IO_PORT(BIO_DAT3) = 0;
	IO_PORT(BIO_DAT4) = 0;
	IO_PORT(BIO_DAT5) = 0;
	IO_PORT(BIO_DAT6) = 0;
	IO_PORT(BIO_DAT7) = 0;

	_delay_us(10);

	IO_DDR(BIO_DAT0) = 0;
	IO_DDR(BIO_DAT1) = 0;
	IO_DDR(BIO_DAT2) = 0;
	IO_DDR(BIO_DAT3) = 0;
	IO_DDR(BIO_DAT4) = 0;
	IO_DDR(BIO_DAT5) = 0;
	IO_DDR(BIO_DAT6) = 0;
	IO_DDR(BIO_DAT7) = 0;

	_delay_us(10);

	uint8_t i;
	BIT8(i).b0 = IO_PIN(BIO_DAT0);
	BIT8(i).b1 = IO_PIN(BIO_DAT1);
	BIT8(i).b2 = IO_PIN(BIO_DAT2);
	BIT8(i).b3 = IO_PIN(BIO_DAT3);
	BIT8(i).b4 = IO_PIN(BIO_DAT4);
	BIT8(i).b5 = IO_PIN(BIO_DAT5);
	BIT8(i).b6 = IO_PIN(BIO_DAT6);
	BIT8(i).b7 = IO_PIN(BIO_DAT7);

	return i;
}

static void reprogram_write(uint8_t data)
{
	uint8_t v = data;

	IO_DDR(BIO_DAT0) = 1;
	IO_DDR(BIO_DAT1) = 1;
	IO_DDR(BIO_DAT2) = 1;
	IO_DDR(BIO_DAT3) = 1;
	IO_DDR(BIO_DAT4) = 1;
	IO_DDR(BIO_DAT5) = 1;
	IO_DDR(BIO_DAT6) = 1;
	IO_DDR(BIO_DAT7) = 1;

	_delay_us(10);

	IO_PORT(BIO_DAT0) = BIT8(v).b0;
	IO_PORT(BIO_DAT1) = BIT8(v).b1;
	IO_PORT(BIO_DAT2) = BIT8(v).b2;
	IO_PORT(BIO_DAT3) = BIT8(v).b3;
	IO_PORT(BIO_DAT4) = BIT8(v).b4;
	IO_PORT(BIO_DAT5) = BIT8(v).b5;
	IO_PORT(BIO_DAT6) = BIT8(v).b6;
	IO_PORT(BIO_DAT7) = BIT8(v).b7;
	
	_delay_us(10);
}

static void reprogram_load_command(uint8_t cmd)
{
	IO_PORT(BIO_XA1) = 1;
	IO_PORT(BIO_XA0) = 0;
	IO_PORT(BIO_BS1) = 0;

	reprogram_write(cmd);
	
	IO_PORT(BIO_XTAL1) = 1;
	_delay_us(500);
	IO_PORT(BIO_XTAL1) = 0;
	_delay_us(200);

	reprogram_write(0);
}

static void reprogram_load_data_low(uint8_t data)
{
	IO_PORT(BIO_XA1) = 0;
	IO_PORT(BIO_XA0) = 1;

	reprogram_write(data);
	
	IO_PORT(BIO_XTAL1) = 1;
	_delay_us(500);
	IO_PORT(BIO_XTAL1) = 0;
	_delay_us(200);

	reprogram_write(0);
}

static void reprogram_load_address_low(uint8_t addr)
{
	IO_PORT(BIO_XA1) = 0;
	IO_PORT(BIO_XA0) = 0;
	IO_PORT(BIO_BS1) = 0;

	reprogram_write(addr);

	IO_PORT(BIO_XTAL1) = 1;
	_delay_us(500);
	IO_PORT(BIO_XTAL1) = 0;
	_delay_us(200);

	reprogram_write(0);
}

static void reprogram_fuse_low(uint8_t data)
{
	// 1. load 0x40 command "0100 0000"
	reprogram_load_command(0x40);
	
	// 2. load data low
	reprogram_load_data_low(data);

	// 3. BS1:0, BS2:0	low byte
	IO_PORT(BIO_BS1) = 0;
	IO_PORT(BIO_BS2) = 0;

	// 4. give /WR neigative tigger
	IO_PORT(BIO_WR) = 0;
	_delay_us(500);
	IO_PORT(BIO_WR) = 1;
	_delay_us(500);
	while(!IO_PIN(BIO_RDY_BSY));		// wait RDY
}

static void reprogram_fuse_high(uint8_t data)
{
	// 1. load 0x40 command
	reprogram_load_command(0x40);
	
	// 2. load data low
	reprogram_load_data_low(data);

	// 3. BS1:1, BS2:0	high byte
	IO_PORT(BIO_BS1) = 1;
	IO_PORT(BIO_BS2) = 0;

	// 4. give /WR neigative tigger
	IO_PORT(BIO_WR) = 0;
	_delay_us(500);
	IO_PORT(BIO_WR) = 1;
	_delay_us(500);
	while(!IO_PIN(BIO_RDY_BSY));		// wait RDY

	// 5. set bs1 0
	IO_PORT(BIO_BS1) = 0;
}

static void reprogram_fuse_ext(uint8_t data)
{
	// 1. load 0x40 command
	reprogram_load_command(0x40);
	
	// 2. load data low
	reprogram_load_data_low(data);

	// 3. BS1:0, BS2:1	extented byte
	IO_PORT(BIO_BS1) = 0;
	IO_PORT(BIO_BS2) = 1;

	// 4. give /WR neigative tigger
	IO_PORT(BIO_WR) = 0;
	_delay_us(500);
	IO_PORT(BIO_WR) = 1;
	_delay_us(500);
	while(!IO_PIN(BIO_RDY_BSY));		// wait RDY

	// 5. set bs2 0
	IO_PORT(BIO_BS2) = 0;
}

static void reprogram_fuse_lock(uint8_t data)
{
	// 1. load 0x40 command
	reprogram_load_command(0x40);
	
	// 2. load data low
	reprogram_load_data_low(data);

	// 3. BS1:0, BS2:1 lock bits	
	IO_PORT(BIO_BS1) = 1;
	IO_PORT(BIO_BS2) = 1;

	// 4. give /WR neigative tigger
	IO_PORT(BIO_WR) = 0;
	_delay_us(500);
	IO_PORT(BIO_WR) = 1;
	_delay_us(500);
	while(!IO_PIN(BIO_RDY_BSY));		// wait RDY

	// 5. reset bs1&2
	IO_PORT(BIO_BS1) = 0;
	IO_PORT(BIO_BS2) = 0;
}

void reprogram_enter_program_mode()
{
	int i;
	// enter programming mode
	// 1. set RESET to 0
	IO_PORT(BIO_RST_12V) = 1;	// shut
	//_delay_us(10000);
	_delay_ms(10);

	// 2. XTAL1 at least 6 times
	for (i=0; i<20; i++) {
		IO_PORT(BIO_XTAL1) = 1;
		_delay_us(400);
		IO_PORT(BIO_XTAL1) = 0;
		_delay_us(400);
	}

	// 3. Prog_enable "0000"
	IO_PORT(BIO_PAGEL) = 0;
	IO_PORT(BIO_XA1) = 0;
	IO_PORT(BIO_XA0) = 0;
	IO_PORT(BIO_BS1) = 0;
	_delay_us(200);

	// 4. apply 12V to RESET
	IO_PORT(BIO_RST_12V) = 0;	// 12V
	_delay_us(5000);

	// entered programming mode
}

/* Chip erase function for ATmega using parallel programming */
void reprogram_chip_erase(void)
{
	// Enter programming mode
	reprogram_enter_program_mode();
	
	// Load chip erase command "1000 0000"
	reprogram_load_command(0x80);
	
	// Give /WR negative trigger to start chip erase
	IO_PORT(BIO_WR) = 0;
	_delay_us(500);
	IO_PORT(BIO_WR) = 1;
	
	// Wait for chip erase to complete (typically 10ms)
	_delay_ms(15);
	while(!IO_PIN(BIO_RDY_BSY));		// wait RDY
}

/* API functions
*/

/* Initialize Reprogram */
void reprogram_init()
{
	IO_DDR(BIO_RDY_BSY) = 0;	// input
	IO_DDR(BIO_OE) = 1;
	IO_DDR(BIO_WR) = 1;
	IO_DDR(BIO_BS1) = 1;
	IO_DDR(BIO_XA0) = 1;
	IO_DDR(BIO_XA1) = 1;
	IO_DDR(BIO_PAGEL) = 1;
	IO_DDR(BIO_BS2) = 1;
	IO_DDR(BIO_RST_12V) = 1;
	IO_DDR(BIO_XTAL1) = 1;

	IO_PORT(BIO_WR) = 1;	// write when low
	IO_PORT(BIO_OE) = 1;	// output when low

	IO_DDR(BIO_DAT0) = 1;
	IO_DDR(BIO_DAT1) = 1;
	IO_DDR(BIO_DAT2) = 1;
	IO_DDR(BIO_DAT3) = 1;
	IO_DDR(BIO_DAT4) = 1;
	IO_DDR(BIO_DAT5) = 1;
	IO_DDR(BIO_DAT6) = 1;
	IO_DDR(BIO_DAT7) = 1;
}

/* Read Chip ID (signature)*/
void reprogram_read_signature(uint8_t chid[3])
{
	// enter programming mode
	reprogram_enter_program_mode();

	// read signature Bytes
	// 1. load command "0000 1000"
	reprogram_load_command(0x08);

	// 2. load address low (0x00 ~ 0x02)
	uint8_t i;
	for (i=0; i<=0x02; i++) {
		reprogram_load_address_low(i);

		// 3. SET OE to 0, BS1 to 0
		IO_PORT(BIO_OE) = 0;
		IO_PORT(BIO_BS1) = 0;
		_delay_us(50);

		// 4. read DATA
		chid[i]  = reprogram_read();

		// 5. set OE = 1
		IO_PORT(BIO_OE) = 1;
		_delay_us(50);
	}
}

/* Read Fuse */
void reprogram_read_fuse(uint8_t fuse[4])
{
	//uint8_t fusel, fuseh, locks;
	// enter programming mode
	reprogram_enter_program_mode();

	// read fuse bytes
	// 1. load command "0000 0100"
	reprogram_load_command(0x04);

	// 2. set OE:0, BS2:0, BS1:0, read fuse low
	IO_PORT(BIO_OE) = 0;
	IO_PORT(BIO_BS2) = 0;
	IO_PORT(BIO_BS1) = 0;
	_delay_us(50);
	fuse[0] = reprogram_read();
	_delay_us(50);

	// 3. set OE:0, BS2:1, BS1:1, read fuse high
	IO_PORT(BIO_OE) = 0;
	IO_PORT(BIO_BS2) = 1;
	IO_PORT(BIO_BS1) = 1;
	_delay_us(50);
	fuse[1] = reprogram_read();
	_delay_us(50);

	// 3. set OE:0, BS2:1, BS1:0, read fuse extended 
	IO_PORT(BIO_OE) = 0;
	IO_PORT(BIO_BS2) = 1;
	IO_PORT(BIO_BS1) = 0;
	_delay_us(50);
	fuse[2] = reprogram_read();
	_delay_us(50);

	// 4. set OE:0, BS2:0, BS1:1, read lock bits
	IO_PORT(BIO_OE) = 0;
	IO_PORT(BIO_BS2) = 0;
	IO_PORT(BIO_BS1) = 1;
	_delay_us(50);
	fuse[3] = reprogram_read();
	_delay_us(50);

	// 5. set OE:1
	IO_PORT(BIO_OE) = 1;
	_delay_us(50);
}

/* Write FUSE */
void reprogram_write_fuse(uint8_t fuse[4])
{
	reprogram_enter_program_mode();
	reprogram_fuse_low(fuse[0]);
	reprogram_fuse_high(fuse[1]);
	reprogram_fuse_ext(fuse[2]);
	reprogram_fuse_lock(fuse[3]);
}