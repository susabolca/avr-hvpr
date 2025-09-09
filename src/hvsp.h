#ifndef _AVR_HVSP_H_
#define _AVR_HVSP_H_

#include <stdint.h>

// ATtiny85 High-voltage Serial Programming (HVSP) Interface

// Fuse type definitions
#define HVSP_FUSE_LOW    0x00
#define HVSP_FUSE_HIGH   0x01
#define HVSP_FUSE_EXT    0x02

// HVSP instruction codes (ATtiny85 datasheet Table 20-16)
#define HVSP_CMD_CHIP_ERASE      0x80
#define HVSP_CMD_WRITE_FUSE      0x40
#define HVSP_CMD_WRITE_LOCK      0x20
#define HVSP_CMD_WRITE_FLASH     0x10
#define HVSP_CMD_WRITE_EEPROM    0x11
#define HVSP_CMD_READ_SIGNATURE  0x08
#define HVSP_CMD_READ_FUSE       0x04
#define HVSP_CMD_READ_LOCK       0x02
#define HVSP_CMD_READ_FLASH      0x01
#define HVSP_CMD_READ_EEPROM     0x03
#define HVSP_CMD_NOP            0x00

// Address bits for signature reading
#define HVSP_SIG_ADDR_0         0x00
#define HVSP_SIG_ADDR_1         0x01
#define HVSP_SIG_ADDR_2         0x02

// Core HVSP functions
void hvsp_init(void);
void hvsp_enter_program_mode(void);
void hvsp_exit_program_mode(void);

// Low-level communication
//uint8_t hvsp_send_instruction(uint8_t b1, uint8_t b2);

// High-level operations
void hvsp_chip_erase(void);
void hvsp_read_signature(uint8_t signature[3]);
void hvsp_read_fuse(uint8_t fuse[4]);
void hvsp_write_fuse(uint8_t fuse[4]);

// Individual fuse operations
//uint8_t hvsp_read_fuse_byte(uint8_t b2, uint8_t b3);
//void hvsp_write_fuse_byte(uint8_t b3, uint8_t b4, uint8_t val);

#endif