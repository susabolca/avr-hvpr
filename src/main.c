#include <avr/io.h>
#include "SSD1306.h"
#include <stdint.h>
#include "reprogram.h"
#include "hvsp.h"
#include "delay.h" 

#define HVPP 0  // high voltage pallellal programmer
#define HVSP 1  // high voltage serial programmer

// low, high, ext, lock
#define FUSE_LIST_ATMEGA(V) \
    V(0b11100001, 0b11011001, 0b11111111, 0b11111111, m8,  HVPP) \
    V(0b01100010, 0b11011111, 0b11111111, 0b11111111, m48, HVPP) \
    V(0b01100010, 0b11011111, 0b11111001, 0b11111111, m88, HVPP) \
    V(0b01100010, 0b11011001, 0b11111111, 0b11111111, m328, HVPP)

#define FUSE_LIST_ATTINY(V) \
    V(0b01100010, 0b11011111, 0b11111111, 0b11111111, t85, HVSP) 

#define FUSE_LIST(V) \
    FUSE_LIST_ATMEGA(V) \
    FUSE_LIST_ATTINY(V)

enum FUSE_TYPE {
#define FUSE_ENUM(low, high, ext, lock, name, hvtype) FUSE_##name,
    FUSE_LIST(FUSE_ENUM)
#undef FUSE_ENUM 
    FUSE_MAX
};

// id[0:3], name, fuse
#define ID_LIST_ATMEGA(V) \
    V(0x1e, 0x93, 0x07, ATmega8, m8) \
    V(0x1e, 0x92, 0x05, ATmega48, m48) \
    V(0x1e, 0x92, 0x0a, ATmega48p, m48) \
    V(0x1e, 0x93, 0x0a, ATmega88, m88) \
    V(0x1e, 0x93, 0x0f, ATmega88p, m88) \
    V(0x1e, 0x94, 0x06, ATmega168, m88) \
    V(0x1e, 0x94, 0x0b, ATmega168p, m88) \
    V(0x1e, 0x95, 0x0f, ATmega328p, m328)

#define ID_LIST_ATTINY(V) \
    V(0x1e, 0x93, 0x0b, ATtiny85, t85) \
    V(0x1e, 0x92, 0x06, ATtiny45, t85) \
    V(0x1e, 0x91, 0x08, ATtiny25, t85)

#define ID_LIST(V) \
    ID_LIST_ATMEGA(V) \
    ID_LIST_ATTINY(V)

// chip id
uint8_t cid[3] = {0};
uint8_t fuse[4] = {0};

static void reset_fuse_type(enum FUSE_TYPE type)
{
    switch (type) {
#define FUSE_RESET(low, high, ext, lock, name, hvtype) \
        case FUSE_##name: { \
            uint8_t t[4] = {low, high, ext, lock}; \
            if (hvtype == HVSP) { \
                hvsp_write_fuse(t); \
            } else { \
                reprogram_write_fuse(t); \
            } \
            break; \
        }
        FUSE_LIST(FUSE_RESET)
#undef FUSE_RESET
        default:
            break;
    }
}

static void reset_fuse(uint8_t chip[3])
{
    if (chip[0] != 0x1e) {
        return;
    }
    uint16_t id = chip[1] << 8 | chip[2];
    
    // Other chips use parallel programming
    switch (id) {
#define ID_RESET(id0, id1, id2, name, type) \
        case id1 << 8 | id2: { \
            reset_fuse_type(FUSE_##type); \
            break; \
        }
        ID_LIST(ID_RESET)
#undef ID_RESET        
    }
}

static const char* chip_name(uint8_t chip[3])
{
    uint16_t id = chip[1] << 8 | chip[2];
    switch (id) {
#define ID_NAME(id0, id1, id2, name, type) \
        case id1 << 8 | id2: { \
            return #name; \
        }
        ID_LIST(ID_NAME)
#undef ID_NAME
    }
    return "Unknown";
}

void ClearScreen()
{
    int i;
    for (i = 0; i < 7; i++) {
        OLED_ClearLine(i);
    }
}

int ReadFuse(uint8_t chip_mode)
{
    ClearScreen();
    
    // Read chip ID based on selected programming mode
    if (chip_mode == 0) {
        // ATmega series - use parallel programming
        reprogram_read_signature(cid);
    } else {
        // ATtiny series - use HVSP
        hvsp_read_signature(cid);
    }
    
    OLED_SetCursor(0, 0);
    OLED_Printf("CHIP: %02x %02x %02x", cid[0], cid[1], cid[2]);
    
    if (cid[0] != 0x1e) {
        OLED_SetCursor(2, 0);
        OLED_Printf("Unknown Chip ID.");
        return -1;
    }
    
    OLED_SetCursor(1, 6*6);
    OLED_Printf(chip_name(cid));
    
    // Read fuse based on selected programming mode
    if (chip_mode == 0) {
        // ATmega series - use parallel programming
        reprogram_read_fuse(fuse);
    } else {
        // ATtiny series - use HVSP (only 3 bytes)
        hvsp_read_fuse(fuse);
    }
    OLED_SetCursor(3, 0);
    OLED_Printf("FUSE: %02x %02x %02x %02x", fuse[0], fuse[1], fuse[2], fuse[3]);

    return 0;
}

void ResetFuse(uint8_t chip_mode)
{   
    if (ReadFuse(chip_mode)) {
        return;
    }

    // reset FUSE based on chip id
    reset_fuse(cid);
    
    // read out fuse (new) based on programming mode
    if (chip_mode == 0) {
        // ATmega series - use parallel programming
        reprogram_read_fuse(fuse);
    } else {
        // ATtiny series - use HVSP
        hvsp_read_fuse(fuse);
    }
    OLED_SetCursor(4, 0);
    OLED_Printf(" NEW: %02x %02x %02x %02x", fuse[0], fuse[1], fuse[2], fuse[3]);
}

void ChipErase(uint8_t chip_mode)
{
    ClearScreen();
    //OLED_SetCursor(0, 0);
    //OLED_Printf("CHIP ERASE");
    
    // Read chip ID based on selected programming mode
    if (chip_mode == 0) {
        // ATmega series - use parallel programming
        reprogram_read_signature(cid);
    } else {
        // ATtiny series - use HVSP
        hvsp_read_signature(cid);
    }
    OLED_SetCursor(0, 0);
    OLED_Printf("CHIP: %02x %02x %02x", cid[0], cid[1], cid[2]);
    
    if (cid[0] != 0x1e) {
        OLED_SetCursor(2, 0);
        OLED_Printf("Unknown Chip ID.");
        return;
    }
    
    OLED_SetCursor(1, 6*6);
    OLED_Printf(chip_name(cid));
    
    OLED_SetCursor(2, 0);
    OLED_Printf("Erasing ...");
    if (chip_mode == 0) {
        // ATmega series - use parallel programming
        reprogram_chip_erase();
    } else {
        // ATtiny series - use HVSP
        hvsp_chip_erase();
    }
    
    OLED_SetCursor(3, 0);
    OLED_Printf("Erase completed!");
}

void ShowMode(uint8_t mode)
{
    OLED_ClearLine(7);
    OLED_SetCursor(7, 0);
    switch (mode) {
        case 0: {
            OLED_Printf("[0] READ FUSE");
            break;
        }
        case 1: {
            OLED_Printf("[1] RESET FUSE");
            break;
        }
        case 2: {
            OLED_Printf("[2] CHIP ERASE");
            break;
        }
        case 3: {
            OLED_Printf("[3] CHIP SELECT");
            break;
        }
    }
    OLED_SetCursor(7, 116);
    OLED_Printf(">>");
}

void ShowChipSelect(uint8_t chip_mode)
{
    ClearScreen();
    OLED_SetCursor(0, 0);
    OLED_Printf("AVR FUSE PROGRAMMER");    
    OLED_SetCursor(2, 0);
    if (chip_mode == 0) {
        OLED_Printf("> m8/48/88/168/328");
        OLED_SetCursor(3, 0);
        OLED_Printf("  t85/45/25");
    } else {
        OLED_Printf("  m8/48/88/168/328");
        OLED_SetCursor(3, 0);
        OLED_Printf("> t85/45/25");
    }
}

uint16_t ADC_Read(uint8_t ch)
{
	ADMUX = (1 << REFS0) | (1 << REFS1) | (ch & 0xF);
	ADCSRA |= (1 << ADSC);
	loop_until_bit_is_set(ADCSRA, ADIF);
	ADCSRA |= (1 << ADIF); // clear ADIF flag.
	return ADC;
}

// Global variable to track programming interface initialization
static uint8_t programming_interface_initialized = 0; // 0=none, 1=parallel, 2=hvsp

int main(void) 
{
    uint8_t mode = 0;   // current mode
    uint8_t chip_mode = 0; // 0=ATmega, 1=ATtiny
    uint8_t in_chip_select = 1; // flag for chip selection mode - start in chip select
    
    // enable ADC
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADIE); 	// 1/64

    OLED_Init();
    OLED_Clear();

    ShowChipSelect(chip_mode);
    OLED_SetCursor(7, 7*6);
    OLED_Printf("2013/04/28 Loy");
    
    while(1) {
        uint8_t key = 0;
#define KEY_LEFT        (1<<1)
#define KEY_RIGHT       (1<<2)
#define KEY_LEFT_LONG   (1<<3)
#define KEY_RIGHT_LONG  (1<<4)

        // save sampled count
        uint8_t key_l = 0;
        uint8_t key_r = 0;
        
        // key event loop, we need to wait for key up event
        while (1) {
            uint16_t adc = ADC_Read(3);
            if (adc < 250) {    // right down
                key_r ++;
            } else if (adc < 500) { // left down
                key_l ++;
            } else {    // key up
                if (key_r > 10) {   // right short press
                    key |= KEY_RIGHT;
                } 
                if (key_l > 10) {   // left short press
                    key |= KEY_LEFT;
                }
                // key up
                if (key) {
                    break;
                }
                // clear  
                key_l = 0;
                key_r = 0; 
            }
            _delay_ms(5);
        }

        // do keypress event
        if (key & KEY_LEFT) {  // left
            if (in_chip_select) {
                chip_mode = (chip_mode + 1) % 2;
                ShowChipSelect(chip_mode);
            } else {
                mode = (mode + 1) % 4;
                ShowMode(mode);
            }
        }
        if (key & KEY_RIGHT) {  // right
            if (in_chip_select) {
                // Exit chip selection mode and initialize programming interface
                in_chip_select = 0;
                
                // Initialize programming interface based on chip selection
                if (chip_mode == 0) {
                    // ATmega series - use parallel programming
                    if (programming_interface_initialized != 1) {
                        reprogram_init();
                        programming_interface_initialized = 1;
                    }
                } else {
                    // ATtiny series - use HVSP
                    if (programming_interface_initialized != 2) {
                        hvsp_init();
                        programming_interface_initialized = 2;
                    }
                }
                
                ClearScreen();
                OLED_SetCursor(0, 0);
                OLED_Printf("AVR FUSE PROGRAMMER");
                OLED_SetCursor(2, 0);
                if (chip_mode == 0) {
                    OLED_Printf("ATmega: m8/48/88/168/328");
                    OLED_SetCursor(3, 0);
                    OLED_Printf("Parallel mode ready");
                } else {
                    OLED_Printf("ATtiny: t85/45/25");
                    OLED_SetCursor(3, 0);
                    OLED_Printf("HVSP mode ready");
                }
                //OLED_SetCursor(5, 7*6);
                //OLED_Printf("2013/04/28 Loy");
                ShowMode(mode);
            } else {
                // do something based on mode
                switch (mode) {
                    case 0: {   // read fuse
                        if (programming_interface_initialized > 0) {
                            ReadFuse(chip_mode);
                        } else {
                            ClearScreen();
                            OLED_SetCursor(2, 0);
                            OLED_Printf("Please select chip");
                            OLED_SetCursor(3, 0);
                            OLED_Printf("series first!");
                        }
                        break;
                    }
                    case 1: { // reset fuse
                        if (programming_interface_initialized > 0) {
                            ResetFuse(chip_mode);
                        } else {
                            ClearScreen();
                            OLED_SetCursor(2, 0);
                            OLED_Printf("Please select chip");
                            OLED_SetCursor(3, 0);
                            OLED_Printf("series first!");
                        }
                        break;
                    }
                    case 2: { // chip erase
                        if (programming_interface_initialized > 0) {
                            ChipErase(chip_mode);
                        } else {
                            ClearScreen();
                            OLED_SetCursor(2, 0);
                            OLED_Printf("Please select chip");
                            OLED_SetCursor(3, 0);
                            OLED_Printf("series first!");
                        }
                        break;
                    }
                    case 3: { // chip select
                        in_chip_select = 1;
                        ShowChipSelect(chip_mode);
                        break;
                    }
                }
            }
        }
        // clear key events
        key = 0;
    }
    // never reach here
}