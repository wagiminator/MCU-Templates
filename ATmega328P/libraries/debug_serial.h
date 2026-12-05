// ===================================================================================
// Basic Serial Debug Functions for ATmega8/48/88/168/328                     * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// DEBUG_init()             Init serial DEBUG (USART TX)   with default BAUD rate (38400)
// DEBUG_setBaud(n)         Set BAUD rate (double-speed mode)
//
// DEBUG_write(c)           Send character
// DEBUG_print(s)           Send string
// DEBUG_println(s)         Send string with newline
// DEBUG_printS(s)          Send string (alias)
// DEBUG_printD(n)          Send decimal value as string
// DEBUG_printW(n)          Send 32-bit word hex value as string
// DEBUG_printH(n)          Send 16-bit half-word hex value as string
// DEBUG_printB(n)          Send  8-bit byte hex value as string
// DEBUG_newline()          Send newline
// DEBUG_printf(s, ...)     Uses printf (supports %s, %c, %d, %u, %x, %b, %02d, %%, %ld)
//
// USART TX pin:
// -------------
// DEBUG_NUM  0     1 (ATmega328PB only)
// TX-pin    PD1   PB3
//
// Notes:
// ------
// - The double-speed mode (U2X) is selected automatically if it gives the smaller
//   BAUD rate error. A warning is shown if the error is above 2.5%.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// DEBUG parameters
#define DEBUG_ENABLE      1                 // enable serial DEBUG (0:no, 1:yes)
#define DEBUG_NUM         0                 // USART number (0, 1)
#define DEBUG_BAUD        38400             // default UART baud rate

// Select USART registers (internal)
#if defined(UCSRA)                          // ATmega8
  #define DEBUG_UCSRA     UCSRA
  #define DEBUG_UCSRB     UCSRB
  #define DEBUG_UDR       UDR
  #define DEBUG_UBRR_write(v) do { UBRRH = (v) >> 8; UBRRL = (v); } while(0)
#elif DEBUG_NUM == 0
  #define DEBUG_UCSRA     UCSR0A
  #define DEBUG_UCSRB     UCSR0B
  #define DEBUG_UDR       UDR0
  #define DEBUG_UBRR_write(v) UBRR0 = (v)
#elif DEBUG_NUM == 1 && defined(UCSR1A)
  #define DEBUG_UCSRA     UCSR1A
  #define DEBUG_UCSRB     UCSR1B
  #define DEBUG_UDR       UDR1
  #define DEBUG_UBRR_write(v) UBRR1 = (v)
#else
  #error Wrong DEBUG_NUM (USART1 only on ATmega328PB)
#endif

// DEBUG functions
#if DEBUG_ENABLE > 0
  void DEBUG_init(void);                    // init UART with default BAUD rate
  void DEBUG_write(const char c);           // send character via UART
  void DEBUG_print(const char* str);        // send string via UART
  void DEBUG_println(const char* str);      // send string with newline via UART
  void DEBUG_printD(uint16_t value);        // send decimal value as string
  void DEBUG_printW(uint32_t value);        // send hex word value as string
  void DEBUG_printH(uint16_t value);        // send hex half-word value as string
  void DEBUG_printB(uint8_t value);         // send hex byte value as string
  void DEBUG_printf(const char *format, ...); // use printf (requires more memory)
  #define DEBUG_setBaud(n)  do { DEBUG_UCSRA |= (1<<1);                                 \
                                 DEBUG_UBRR_write((uint16_t)(((F_CPU) + 4UL * (n)) / (8UL * (n)) - 1)); \
                            } while(0)
  #define DEBUG_newline()   DEBUG_write('\n')
#else
  #define DEBUG_init()
  #define DEBUG_write(x)
  #define DEBUG_print(x)
  #define DEBUG_println(x)
  #define DEBUG_printD(x)
  #define DEBUG_printW(x)
  #define DEBUG_printH(x)
  #define DEBUG_printB(x)
  #define DEBUG_printf(f, ...)
  #define DEBUG_setBaud(n)
  #define DEBUG_newline()
#endif

#define DEBUG_setBAUD     DEBUG_setBaud     // alias
#define DEBUG_printS      DEBUG_print       // alias for print
#define DEBUG_out         DEBUG_println     // default DEBUG function

#ifdef __cplusplus
}
#endif
