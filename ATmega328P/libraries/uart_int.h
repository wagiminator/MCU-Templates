// ===================================================================================
// USART with RX Interrupt and Ring Buffer for ATmega8/48/88/168/328          * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// UART_init()              Init UART with 8N1 and default BAUD rate (see below)
// UART_setBAUD(n)          Set BAUD rate (double-speed mode)
// UART_setDataBits(n)      Set number of data bits (n = 5, 6, 7, 8)
// UART_setStopBits(n)      Set number of stop bits (n = 1, 2)
// UART_setNoParity()       Set no parity bit
// UART_setOddParity()      Set parity bit, odd
// UART_setEvenParity()     Set parity bit, even
//
// UART_ready()             Check if UART is ready to write
// UART_available()         Check if there is something to read
// UART_completed()         Check if transmission is completed
//
// UART_read()              Read character via UART
// UART_write(c)            Send character via UART
// UART_writeBuffer(buf,len) Send buffer (*buf) with length (len) via UART
// UART_readBuffer(buf,len) Read buffer (*buf) with length (len) via UART (waits)
//
// UART_TX_enable()         Enable transmitter
// UART_TX_disable()        Disable transmitter
// UART_RX_enable()         Enable receiver
// UART_RX_disable()        Disable receiver
//
// If print functions are activated (see below, print.h must be included):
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
// USART pins:
// -----------
// UART_NUM   0     1 (ATmega328PB only)
// TX-pin    PD1   PB3
// RX-pin    PD0   PB4
//
// Notes:
// ------
// - Received bytes are stored in a ring buffer by the RX complete interrupt. Global
//   interrupts are enabled by UART_init(). If the buffer is full, new bytes are lost.
// - The double-speed mode (U2X) is selected automatically if it gives the smaller
//   BAUD rate error. A warning is shown if the error is above 2.5%, e.g. 115200 BAUD
//   at 8MHz (3.5%). Then use a lower BAUD rate (e.g. 38400) or a crystal with a
//   "UART frequency" (e.g. 7.3728MHz or 14.7456MHz).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// UART parameters
#define UART_NUM              0           // USART number (0, 1)
#define UART_BAUD             38400       // default UART baud rate
#define UART_PRINT            0           // 1: include print functions (needs print.h)
#define UART_RX_BUF_SIZE      64          // RX buffer size (power of 2: 4, 8, ..., 128)

// Select USART registers (internal)
#if defined(UCSRA)                        // ATmega8
  #define UART_UCSRA          UCSRA
  #define UART_UCSRB          UCSRB
  #define UART_UDR            UDR
  #define UART_UCSRC_write(v) UCSRC = (1<<URSEL) | (v)
  static inline uint8_t UART_UCSRC_read(void) {
    uint8_t v, sreg = SREG; cli();
    __asm__ volatile("in %0, %1 \n in %0, %1" : "=r" (v) : "I" (_SFR_IO_ADDR(UCSRC)));
    SREG = sreg; return v;
  }
  #define UART_UBRR_write(v)  do { UBRRH = (v) >> 8; UBRRL = (v); } while(0)
#elif UART_NUM == 0
  #define UART_UCSRA          UCSR0A
  #define UART_UCSRB          UCSR0B
  #define UART_UDR            UDR0
  #define UART_UCSRC_write(v) UCSR0C = (v)
  #define UART_UCSRC_read()   (UCSR0C)
  #define UART_UBRR_write(v)  UBRR0 = (v)
#elif UART_NUM == 1 && defined(UCSR1A)
  #define UART_UCSRA          UCSR1A
  #define UART_UCSRB          UCSR1B
  #define UART_UDR            UDR1
  #define UART_UCSRC_write(v) UCSR1C = (v)
  #define UART_UCSRC_read()   (UCSR1C)
  #define UART_UBRR_write(v)  UBRR1 = (v)
#else
  #error Wrong UART_NUM (USART1 only on ATmega328PB)
#endif

// UART macros (bit positions are the same for all USARTs and devices)
#define UART_available()      (UART_rptr != UART_wptr) // something in buffer?
#define UART_ready()          (UART_UCSRA &  (1<<5))  // UDRE: ready to write
#define UART_completed()      (UART_UCSRA &  (1<<6))  // TXC: transmission completed
#define UART_TX_enable()      UART_UCSRB |=  (1<<3)   // enable transmitter
#define UART_TX_disable()     UART_UCSRB &= ~(1<<3)   // disable transmitter
#define UART_RX_enable()      UART_UCSRB |=  (1<<4)   // enable receiver
#define UART_RX_disable()     UART_UCSRB &= ~(1<<4)   // disable receiver
#define UART_setBaud(n)       do { UART_UCSRA |= (1<<1);                                  \
                                   UART_UBRR_write((uint16_t)(((F_CPU) + 4UL * (n)) / (8UL * (n)) - 1)); \
                              } while(0)
#define UART_setBAUD          UART_setBaud                // alias
#define UART_setDataBits(n)   UART_UCSRC_write((UART_UCSRC_read() & 0xf9) | ((((n) - 5) & 3) << 1))
#define UART_setStopBits(n)   UART_UCSRC_write((UART_UCSRC_read() & 0xf7) | ((n) == 2 ? (1<<3) : 0))
#define UART_setNoParity()    UART_UCSRC_write( UART_UCSRC_read() & 0xcf)
#define UART_setEvenParity()  UART_UCSRC_write((UART_UCSRC_read() & 0xcf) | (2<<4))
#define UART_setOddParity()   UART_UCSRC_write((UART_UCSRC_read() & 0xcf) | (3<<4))

// UART variables
extern volatile uint8_t UART_rptr;        // UART RX buffer read pointer
extern volatile uint8_t UART_wptr;        // UART RX buffer write pointer

// UART functions
void UART_init(void);                     // init UART with default BAUD rate
char UART_read(void);                     // read character via UART
void UART_write(const char c);            // send character via UART
void UART_writeBuffer(const uint8_t* buf, uint16_t len); // send buffer
void UART_readBuffer(uint8_t* buf, uint16_t len); // receive buffer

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
