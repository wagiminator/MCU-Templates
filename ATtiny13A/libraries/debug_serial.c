// ===================================================================================
// Basic Serial Debug Functions (bit-banged TX) for ATtiny13/13A              * v1.0 *
// ===================================================================================
//
// Bit timing (in clock cycles): the pin changes 4 cycles after the start of the bit
// loop for both levels. Each bit takes 10 cycles for output and loop, 2 cycles to
// load the delay counter, 4 cycles per run of the delay loop (sbiw/brne, -1 for the
// last run) and 1 to 4 nops.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "debug_serial.h"

#if DEBUG_ENABLE > 0

#define DEBUG_BIT     ((F_CPU + DEBUG_BAUD / 2) / DEBUG_BAUD)  // cycles per bit
#define DEBUG_D       (DEBUG_BIT - 12)            // cycles for delay loop and nops
#define DEBUG_LOOPS   (DEBUG_D / 4)               // delay loop runs (4 cycles each)
#define DEBUG_NOPS    (DEBUG_D % 4)               // remaining cycles
#define DEBUG_PORT    _SFR_IO_ADDR(PORTB)

#if DEBUG_LOOPS < 1
  #error DEBUG_BAUD too high for F_CPU
#endif

// Send character via TX pin (start bit, 8 data bits LSB first, stop bit)
void DEBUG_write(char c) {
  uint8_t data = ~c, bits;                        // inverted: carry 1 = LOW
  uint16_t cnt;
  uint8_t sreg = SREG;                            // save interrupt status
  cli();                                          // disable interrupts
  asm volatile (
    "  ldi  %[bits], 10         \n"             // start bit, 8 data bits, stop bit
    "  sec                      \n"             // carry = 1: start bit (LOW)
    "1:                         \n"
    "  brcs 2f                  \n"             // 1/2 cycles
    "  nop                      \n"             // 1 cycle
    "  sbi  %[port], %[pin]     \n"             // 2 cycles: HIGH (at cycle 4)
    "  rjmp 3f                  \n"             // 2 cycles
    "2:                         \n"
    "  cbi  %[port], %[pin]     \n"             // 2 cycles: LOW  (at cycle 4)
    "  rjmp 3f                  \n"             // 2 cycles
    "3:                         \n"             // = 6 cycles in both cases
    "  ldi  %A[cnt], lo8(%[loops]) \n"          // 1 cycle
    "  ldi  %B[cnt], hi8(%[loops]) \n"          // 1 cycle
    "4:                         \n"
    "  sbiw %[cnt], 1           \n"             // 2 cycles
    "  brne 4b                  \n"             // 2/1 cycles: 4 * loops - 1
    "  .rept %[nops] + 1        \n"
    "  nop                      \n"             // remaining cycles + 1
    "  .endr                    \n"
    "  lsr  %[data]             \n"             // 1 cycle: next bit to carry
    "  dec  %[bits]             \n"             // 1 cycle
    "  brne 1b                  \n"             // 2 cycles
    : [bits] "=&d" (bits), [data] "+r" (data), [cnt] "=&w" (cnt)
    : [port] "I" (DEBUG_PORT), [pin] "I" (DEBUG_PIN),
      [loops] "n" (DEBUG_LOOPS), [nops] "n" (DEBUG_NOPS)
  );
  SREG = sreg;                                    // restore interrupt status
}

#endif // DEBUG_ENABLE > 0
