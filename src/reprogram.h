#ifndef _AVR_REPROGRAM_H_
#define _AVR_REPROGRAM_H_

#include <stdint.h>

void reprogram_init();
void reprogram_chip_erase(void);
void reprogram_read_signature(uint8_t chid[3]);
//void reprogram_enter_program_mode();
//void reprogram_fuse_low(uint8_t data);
//void reprogram_fuse_high(uint8_t data);
//void reprogram_fuse_ext(uint8_t data);
void reprogram_read_fuse(uint8_t fuse[4]);
void reprogram_write_fuse(uint8_t fuse[4]);

#endif
