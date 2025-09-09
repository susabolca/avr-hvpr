#include "hvsp.h"
#include "board.h"
#include "delay.h"
#include "avr_io.h"

// ATtiny85 HVSP pin definitions (PCB固定连接)
// 主控 PB2 -> 目标 PB3 (SCI - Serial Clock Input)
// 主控 PB3 <-> 目标 PB2 (SDO - Serial Data Output) 
// 主控 PB4 -> 目标 PB1 (SII - Serial Instruction Input)
// 主控 PB5 -> 目标 PB0 (SDI - Serial Data Input)
// 主控 PD0 -> 目标 RESET (12V复位信号 1: 0v, 0: 12v)

#define HVSP_SCI    IO_PB2  // Serial Clock Input
#define HVSP_SDO    IO_PB3  // Serial Data Output (input to MCU)
#define HVSP_SII    IO_PB4  // Serial Instruction Input
#define HVSP_SDI    IO_PB5  // Serial Data Input
#define HVSP_RESET  IO_PD0  // 12V Reset signal
#define HVSP_VCC	IO_PD4  // VCC control for ATtiny85: 0=0V, 1=5V

// byte constants for HVSP-programming instructions
// see attiny85 datasheet table 20-16
#define _0_0000_0000_00 0b00000000
#define _0_0000_0100_00 0b00000100
#define _0_0000_1000_00 0b00001000
#define _0_0000_1100_00 0b00001100
#define _0_0010_0000_00 0b00100000
#define _0_0010_1100_00 0b00101100
#define _0_0100_0000_00 0b01000000
#define _0_0100_1100_00 0b01001100
#define _0_0110_0100_00 0b01100100
#define _0_0110_0110_00 0b01100110
#define _0_0110_1000_00 0b01101000
#define _0_0110_1010_00 0b01101010
#define _0_0110_1100_00 0b01101100
#define _0_0110_1110_00 0b01101110
#define _0_0111_0100_00 0b01110100
#define _0_0111_1000_00 0b01111000
#define _0_0111_1010_00 0b01111010
#define _0_0111_1100_00 0b01111100
#define _0_0111_1110_00 0b01111110
#define _0_1000_0000_00 0b10000000

// Initialize HVSP interface
void hvsp_init(void)
{
    // Configure pin directions
    IO_DDR(HVSP_SCI) = 1;    // Output - clock
    IO_DDR(HVSP_SDO) = 1;    // Output - data from target
    IO_DDR(HVSP_SII) = 1;    // Output - instruction to target
    IO_DDR(HVSP_SDI) = 1;    // Output - data to target
    IO_DDR(HVSP_RESET) = 1;  // Output - reset control
    IO_DDR(HVSP_VCC) = 1;    // Output - VCC control
    
    // Set initial states
    IO_PORT(HVSP_SCI) = 0;   // Clock low
    IO_PORT(HVSP_SDO) = 0;    // Output - data from target
    IO_PORT(HVSP_SII) = 0;   // Instruction low
    IO_PORT(HVSP_SDI) = 0;   // Data low
    IO_PORT(HVSP_RESET) = 1; // Reset inactive (0V)
    IO_PORT(HVSP_VCC) = 0;   // VCC off (0V)
    
    // Enable pull-up for SDO
    //IO_PORT(HVSP_SDO) = 1;
    _delay_ms(10);
}

// Enter high-voltage serial programming mode
// Following ATtiny85 datasheet section 20.7.1 exactly
void hvsp_enter_program_mode(void)
{
    // Step 1: Set Prog_enable pins to "000", RESET pin and VCC to 0V
    // According to Table 20-14: SDI=Prog_enable[0], SII=Prog_enable[1], SDO=Prog_enable[2]
    IO_PORT(HVSP_VCC) = 0;   // VCC to 0V first
    IO_PORT(HVSP_RESET) = 1; // RESET to 0V (PD0=1 for shutdown)
    IO_PORT(HVSP_SDI) = 0;   // SDI = 0 (Prog_enable[0])
    IO_PORT(HVSP_SII) = 0;   // SII = 0 (Prog_enable[1]) 
    
    // Temporarily set SDO as output to set Prog_enable[2] = 0
    IO_DDR(HVSP_SDO) = 1;    // Set SDO as output
    IO_PORT(HVSP_SDO) = 0;   // SDO = 0 (Prog_enable[2])
    _delay_ms(1); // Ensure stable state
    
    // Step 2: Apply 4.5-5.5V between VCC and GND
    IO_PORT(HVSP_VCC) = 1;   // Apply 5V to VCC (PD4=1 for 5V)
    
    // Step 3: Wait 20-60μs, then apply 11.5-12.5V to RESET
    _delay_us(50); // Wait 50μs (within 20-60μs range)
    IO_PORT(HVSP_RESET) = 0; // Apply 12V to RESET (PD0=0 for 12V)
    
    // Step 4: Keep Prog_enable pins unchanged for at least 10μs
    _delay_us(15); // Wait 15μs (>10μs requirement)
    
    // Step 5: Release Prog_enable[2] pin (SDO) to avoid drive contention
    // SDO becomes input for data reading
    IO_DDR(HVSP_SDO) = 0; // Set SDO as input for data reading
    IO_PORT(HVSP_SDO) = 1; // Enable pull-up for SDO
    
    // Step 6: Wait at least 300μs before giving serial instructions
    _delay_us(350); // Wait 350μs (>300μs requirement)
}

// Exit programming mode
// Following ATtiny85 datasheet section 20.7.1 step 7
void hvsp_exit_program_mode(void)
{
    // Set all programming pins to safe state
    IO_PORT(HVSP_SCI) = 0;  // Clock low
    IO_PORT(HVSP_SII) = 0;  // Instruction low
    IO_PORT(HVSP_SDI) = 0;  // Data low
    
    // Step 7: Exit Programming mode by bringing RESET pin to 0V
    IO_PORT(HVSP_RESET) = 1; // RESET to 0V (PD0=1 for shutdown)
    
    // Turn off VCC for safe exit
    IO_PORT(HVSP_VCC) = 0;   // VCC to 0V (PD4=0 for 0V)
    
    // Wait for stable exit
    _delay_ms(1);
}

// Send instruction to target (ATtiny85 HVSP format)
// Clock pulse function - equivalent to Arduino clockPulse()
static void hvsp_clock_pulse(void)
{
    IO_PORT(HVSP_SCI) = 1;  // Clock high
    _delay_us(2);           // Hold time
    IO_PORT(HVSP_SCI) = 0;  // Clock low
    _delay_us(2);           // Setup time
}

// Send instruction bytes and return response - equivalent to Arduino hvsp_bytes_out()
static uint8_t hvsp_send_instruction(uint8_t b1, uint8_t b2)
{
    uint8_t inBits = 0;
    int i;
    
    // Wait until DATAIN (SDO) goes high - target is ready
    while (!IO_PIN(HVSP_SDO));
    
    // Each instruction command has 11 clock pulses:
    // - Initial clock pulse while DATAOUT and INSTOUT LOW
    // - 8 data bits with clock pulses
    // - Two final clock pulses with DATAOUT and INSTOUT LOW
    
    // Initial clock pulse while SDI and SII are LOW
    IO_PORT(HVSP_SDI) = 0;  // DATAOUT = LOW
    IO_PORT(HVSP_SII) = 0;  // INSTOUT = LOW
    hvsp_clock_pulse();
    
    // Send 8 data bits (MSB first)
    for (i = 0; i < 8; i++) {
        // Set data bit on SDI (DATAOUT)
        if (b1 & (1 << (7 - i))) {
            IO_PORT(HVSP_SDI) = 1;
        } else {
            IO_PORT(HVSP_SDI) = 0;
        }
        
        // Set instruction bit on SII (INSTOUT)
        if (b2 & (1 << (7 - i))) {
            IO_PORT(HVSP_SII) = 1;
        } else {
            IO_PORT(HVSP_SII) = 0;
        }
        
        // Read return bit from SDO (DATAIN) before clock pulse
        // Return byte starts one bit before output bits
        inBits <<= 1;
        if (IO_PIN(HVSP_SDO)) {
            inBits |= 1;
        }
        
        // Send clock pulse
        hvsp_clock_pulse();
    }
    
    // Two final clock pulses with SDI and SII LOW
    IO_PORT(HVSP_SDI) = 0;  // DATAOUT = LOW
    IO_PORT(HVSP_SII) = 0;  // INSTOUT = LOW
    hvsp_clock_pulse();
    hvsp_clock_pulse();
    
    // Return the 8 bits read from target
    return inBits;
}

// Chip erase function for ATtiny using HVSP
void hvsp_chip_erase(void)
{
    hvsp_enter_program_mode();
    // Send chip erase command (0x80) with instruction (0x4C)
    // According to ATtiny85 datasheet Table 20-16
    hvsp_send_instruction(_0_1000_0000_00, _0_0100_1100_00);
    hvsp_send_instruction(_0_0000_0000_00, _0_0110_0100_00);
    hvsp_send_instruction(_0_0000_0000_00, _0_0110_1100_00);
    
    // Wait for chip erase to complete (typically 10ms)
    while (!IO_PIN(HVSP_SDO));
}

// Read chip signature
void hvsp_read_signature(uint8_t signature[3])
{
    uint8_t i;
    
    hvsp_enter_program_mode();
   
    //instr.1
    hvsp_send_instruction(_0_0000_1000_00, _0_0100_1100_00);

    // Read 3 signature bytes (addresses 0, 1, 2)
    for (i = 0; i < 3; i++) {
        // ATtiny85 HVSP instruction format:
        // Bits 10-8: Address (000, 001, 010 for signature bytes 0,1,2)
        // Bits 7-0: Command (0x08 for READ_SIGNATURE)
        // instr.2
        hvsp_send_instruction(i, _0_0000_1100_00);
        // instr.3
        hvsp_send_instruction(_0_0000_0000_00, _0_0110_1000_00);

        // instr.4
        signature[i] = hvsp_send_instruction(_0_0000_0000_00, _0_0110_1100_00); 
        
        // Wait between operations
        _delay_us(10);
    }
    
    //hvsp_exit_program_mode();
}

// Read single fuse byte
static uint8_t hvsp_read_fuse_byte(uint8_t b2, uint8_t b3)
{
    uint8_t fuse_data;
    // instr.1
    hvsp_send_instruction(_0_0000_0100_00, _0_0100_1100_00);
    // instr.2
    hvsp_send_instruction(_0_0000_0000_00, b2);
    // instr.3
    fuse_data = hvsp_send_instruction(_0_0000_0000_00, b3);
    // Wait after operation
    _delay_us(10);
    return fuse_data;
}

// Read all fuse bytes
void hvsp_read_fuse(uint8_t fuse[4])
{
    //hvsp_enter_program_mode();
    
    // Read low, high, and extended fuse
    fuse[0] = hvsp_read_fuse_byte(_0_0110_1000_00, _0_0110_1100_00); // low
    fuse[1] = hvsp_read_fuse_byte(_0_0111_1010_00, _0_0111_1110_00); // high
    fuse[2] = hvsp_read_fuse_byte(_0_0110_1010_00, _0_0110_1110_00); // ext
    fuse[3] = hvsp_read_fuse_byte(_0_0111_1000_00, _0_0111_1100_00); // lock 
    
    //hvsp_exit_program_mode();
}
// Write single fuse byte
static void hvsp_write_fuse_byte(uint8_t b3, uint8_t b4, uint8_t val)
{
    hvsp_send_instruction(_0_0100_0000_00, _0_0100_1100_00);
    hvsp_send_instruction(val, _0_0010_1100_00);
    hvsp_send_instruction(_0_0000_0000_00, b3);
    hvsp_send_instruction(_0_0000_0000_00, b4);
    // Wait until SDO goes high
    while (!IO_PIN(HVSP_SDO));
}

static void hvsp_write_lock_byte(uint8_t val)
{
    hvsp_send_instruction(_0_0010_0000_00, _0_0100_1100_00);
    hvsp_send_instruction(val, _0_0010_1100_00);
    hvsp_send_instruction(_0_0000_0000_00, _0_0110_0100_00);
    hvsp_send_instruction(_0_0000_0000_00, _0_0110_1100_00);
    // Wait until SDO goes high
    while (!IO_PIN(HVSP_SDO));
}

// Write all fuse bytes
void hvsp_write_fuse(uint8_t fuse[4])
{
    //hvsp_enter_program_mode();
    
    // Write low, high, and extended fuse
    hvsp_write_fuse_byte(_0_0110_0100_00, _0_0110_1100_00, fuse[0]);
    hvsp_write_fuse_byte(_0_0111_0100_00, _0_0111_1100_00, fuse[1]);
    hvsp_write_fuse_byte(_0_0110_0110_00, _0_0110_1110_00, fuse[2]);
    hvsp_write_lock_byte(fuse[3]);
    
    //hvsp_exit_program_mode();
}