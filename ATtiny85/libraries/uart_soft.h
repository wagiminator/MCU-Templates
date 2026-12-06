// ===================================================================================
// Software UART Functions (interrupt-driven, full-duplex) for ATtiny25/45/85 * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// UART_init()              Init UART with 8N1 and UART_BAUD (see below)
// UART_ready()             Check if UART is ready to write
// UART_available()         Check if there is something to read
// UART_read()              Read character via UART (waits)
// UART_write(c)            Send character via UART
// UART_writeBuffer(buf,len) Send buffer (*buf) with length (len) via UART
// UART_readBuffer(buf,len) Read buffer (*buf) with length (len) via UART (waits)
//
// If print functions are activated (see below, print.c must be compiled):
// -----------------------------------------------------------------------
// UART_printf(f, ...)      printf (supports %s, %c, %d, %u, %x, %b, %02d, %%, %ld)
// UART_printD(n)           Print decimal value
// UART_printW(n)           Print 32-bit hex word value
// UART_printH(n)           Print 16-bit hex half-word value
// UART_printB(n)           Print  8-bit hex byte value
// UART_printS(s)           Print string
// UART_print(s)            Print string (alias)
// UART_println(s)          Print string with newline
// UART_newline()           Send newline
//
// UART pins:
// ----------
// TX-pin    PB1 (OC0B, fixed)
// RX-pin    PIN_RXD (any other pin, default PB0)
//
// Notes:
// ------
// - Timer 0 runs freely with prescaler 8. TX: each bit is put out by the compare match
//   unit B (OC0B) at the exact time, the interrupt (TIM0_COMPB_vect) only prepares the
//   next bit. RX: the start bit is detected by the pin change interrupt (PCINT0_vect),
//   then all bits (start bit, data bits, stop bit) are sampled in their middle by
//   compare match A (TIM0_COMPA_vect). Short glitches (no LOW level in the middle of
//   the start bit) are ignored. The interrupt latency does not affect the bit timing.
// - UART_BAUD must give 48 .. 255 timer ticks per bit (F_CPU / 8 / UART_BAUD), e.g.
//   4800 .. 19200 BAUD at 8MHz, 9600 .. 38400 BAUD at 16MHz.
// - Timer 0 (PWM channels 0, 1; millis with MIL_TIMER 0) and the pin change interrupt
//   cannot be used for other purposes. Received characters are stored in a ring buffer
//   of UART_RXBUF bytes.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// UART parameters
#define PIN_TXD               PB1         // TX pin (must be PB1)
#define PIN_RXD               PB0         // RX pin (any other pin)
#define UART_BAUD             9600        // UART baud rate
#define UART_RXBUF            8           // size of RX buffer (power of 2)
#define UART_RXLAT            4           // RX start bit latency in timer ticks
#define UART_PRINT            0           // 1: include print functions (needs print.c)

// UART functions
void UART_init(void);                     // init UART
uint8_t UART_ready(void);                 // check if UART is ready to write
uint8_t UART_available(void);             // check if there is something to read
char UART_read(void);                     // read character via UART
void UART_write(char c);                  // send character via UART
void UART_writeBuffer(const uint8_t* buf, uint16_t len); // send buffer
void UART_readBuffer(uint8_t* buf, uint16_t len);        // receive buffer

// Additional print functions (if activated, see above)
#if UART_PRINT == 1
#include "print.h"
#define UART_printD(n)        printD(UART_write, n)   // print decimal as string
#define UART_printW(n)        printW(UART_write, n)   // print word as string
#define UART_printH(n)        printH(UART_write, n)   // print half-word as string
#define UART_printB(n)        printB(UART_write, n)   // print byte as string
#define UART_printS(s)        printS(UART_write, s)   // print string
#define UART_println(s)       println(UART_write, s)  // print string with newline
#define UART_print            UART_printS             // alias
#define UART_newline()        UART_write('\n')        // send newline
#define UART_printf(f, ...)   printF(UART_write, f, ##__VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif
