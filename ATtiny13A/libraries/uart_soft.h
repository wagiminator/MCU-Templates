// ===================================================================================
// Software UART Functions (blocking, half-duplex) for ATtiny13/13A           * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// UART_init()              Init UART pins (8N1, UART_BAUD)
// UART_available()         Check if a start bit is on the RX line
// UART_read()              Read character via UART (waits for start bit)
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
// Notes:
// ------
// - TX and RX can be any pins. The bits are sent and sampled in assembler loops with
//   a fixed number of clock cycles per bit, interrupts are disabled during a
//   character. No timer and no RAM buffer are used.
// - Characters are only received while UART_read() waits for them. A sender should
//   pause between the characters if the program has to do something else in the
//   meantime (the stop bit gives the time to return and call UART_read() again).
// - A bit must take at least 16 clock cycles (F_CPU / UART_BAUD), e.g. 115200 BAUD
//   needs F_CPU >= 2MHz. The internal RC oscillator should be calibrated (OSCCAL) for
//   reliable communication.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// UART parameters
#define PIN_TXD               PB1         // TX pin (any pin)
#define PIN_RXD               PB2         // RX pin (any pin)
#define UART_BAUD             9600        // UART baud rate
#define UART_PRINT            0           // 1: include print functions (needs print.c)

// UART functions
#define UART_init()           do { PIN_high(PIN_TXD); PIN_output(PIN_TXD);              \
                                   PIN_pullup(PIN_RXD); } while(0)
#define UART_available()      (!PIN_read(PIN_RXD))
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
