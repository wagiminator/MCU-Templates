// ===================================================================================
// Software UART Functions (blocking, half-duplex) for ATtiny13/13A           * v1.0 *
// ===================================================================================
//
// Bit timing (in clock cycles):
// - TX: the pin changes 4 cycles after the start of the bit loop for both levels. Each
//   bit takes 10 cycles for output and loop plus the delay (see below).
// - RX: the start bit is detected by a polling loop of 3 cycles. The first data bit is
//   sampled 1.5 bit times after the edge (on average 1.5 cycles detection latency +
//   5 cycles + first delay), then every bit time. Each bit takes 7 cycles for
//   sampling and loop plus the delay (+1 nop).
// - Delay: 2 cycles to load the counter, 4 cycles per run of the loop (sbiw/brne, -1
//   for the last run) and 1 to 4 nops.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "uart_soft.h"

#define UART_BIT      ((F_CPU + UART_BAUD / 2) / UART_BAUD)       // cycles per bit
#define UART_TXD      (UART_BIT - 12)                             // TX delay cycles
#define UART_RXD      (UART_BIT - 8)                              // RX delay cycles
#define UART_RX1      ((3 * UART_BIT - 13) / 2)                   // first RX delay
#define UART_PORT     _SFR_IO_ADDR(PORTB)
#define UART_PIN      _SFR_IO_ADDR(PINB)

#if UART_TXD < 4 || UART_RXD < 4 || UART_RX1 < 4
  #error UART_BAUD too high for F_CPU
#endif
#if PIN_TXD > PB5 || PIN_RXD > PB5 || PIN_TXD == PIN_RXD
  #error Invalid UART pins
#endif

// Delay of 4 * loops + nops + 2 cycles (counter in a word register)
#define UART_DELAY(l)  "  ldi  %A[cnt], lo8(" #l ") \n"                               \
                       "  ldi  %B[cnt], hi8(" #l ") \n"                               \
                       "9: sbiw %[cnt], 1          \n"                                \
                       "  brne 9b                  \n"

// Send character via UART (start bit, 8 data bits LSB first, stop bit)
void UART_write(char c) {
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
    UART_DELAY(%[loops])                        // delay
    "  .rept %[nops] + 1        \n"
    "  nop                      \n"
    "  .endr                    \n"
    "  lsr  %[data]             \n"             // 1 cycle: next bit to carry
    "  dec  %[bits]             \n"             // 1 cycle
    "  brne 1b                  \n"             // 2 cycles
    : [bits] "=&d" (bits), [data] "+r" (data), [cnt] "=&w" (cnt)
    : [port] "I" (UART_PORT), [pin] "I" (PIN_TXD),
      [loops] "n" (UART_TXD / 4), [nops] "n" (UART_TXD % 4)
  );
  SREG = sreg;                                    // restore interrupt status
}

// Receive character via UART (waits for start bit, stop bit is not checked)
char UART_read(void) {
  uint8_t data = 0, bits;
  uint16_t cnt;
  uint8_t sreg = SREG;                            // save interrupt status
  cli();                                          // disable interrupts
  asm volatile (
    "1:                         \n"
    "  sbic %[pinr], %[pin]     \n"             // 1/2 cycles: wait for start bit
    "  rjmp 1b                  \n"             // 2 cycles
    "  ldi  %[bits], 8          \n"             // 1 cycle: 8 data bits
    UART_DELAY(%[loops1])                       // delay to middle of first data bit
    "  .rept %[nops1]           \n"
    "  nop                      \n"
    "  .endr                    \n"
    "2:                         \n"
    "  lsr  %[data]             \n"             // 1 cycle: shift data (LSB first)
    "  sbic %[pinr], %[pin]     \n"             // 1/2 cycles: sample bit
    "  ori  %[data], 0x80       \n"             // 1 cycle (= 2 cycles in both cases)
    UART_DELAY(%[loops])                        // delay
    "  .rept %[nops]            \n"
    "  nop                      \n"
    "  .endr                    \n"
    "  dec  %[bits]             \n"             // 1 cycle
    "  brne 2b                  \n"             // 2 cycles
    : [bits] "=&d" (bits), [data] "+d" (data), [cnt] "=&w" (cnt)
    : [pinr] "I" (UART_PIN), [pin] "I" (PIN_RXD),
      [loops1] "n" (UART_RX1 / 4), [nops1] "n" (UART_RX1 % 4),
      [loops] "n" (UART_RXD / 4), [nops] "n" (UART_RXD % 4 + 1)
  );
  SREG = sreg;                                    // restore interrupt status
  return data;
}

// Send buffer via UART
void UART_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(len--) UART_write(*buf++);
}

// Receive buffer via UART
void UART_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = UART_read();
}
