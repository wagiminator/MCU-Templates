// ===================================================================================
// Basic Serial Debug Functions (bit-banged TX) for ATtiny13/13A              * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// DEBUG_init()             Init serial DEBUG (TX pin) with DEBUG_BAUD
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
// Notes:
// ------
// - The TX signal (8N1) is generated in software on any pin with exact cycle timing.
//   Interrupts are disabled while a character is sent. A bit must take at least 16
//   clock cycles (F_CPU / DEBUG_BAUD), e.g. 115200 BAUD needs F_CPU >= 2MHz.
// - The print functions use print.c (must be compiled as well).
// - Set DEBUG_ENABLE to 0 to remove all debug functions from the code.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// DEBUG parameters
#define DEBUG_ENABLE    1           // enable DEBUG (1) or not (0)
#define DEBUG_PIN       PB3         // TX pin (any pin)
#define DEBUG_BAUD      115200      // UART baud rate (8N1)

// DEBUG functions
#if DEBUG_ENABLE > 0
  #include "print.h"
  #define DEBUG_init()      do { PIN_high(DEBUG_PIN); PIN_output(DEBUG_PIN); } while(0)
  void DEBUG_write(char c);                         // send character
  #define DEBUG_print(s)    printS(DEBUG_write, s)  // send string
  #define DEBUG_println(s)  println(DEBUG_write, s) // send string with newline
  #define DEBUG_printD(n)   printD(DEBUG_write, n)  // send decimal value
  #define DEBUG_printW(n)   printW(DEBUG_write, n)  // send hex word value
  #define DEBUG_printH(n)   printH(DEBUG_write, n)  // send hex half-word value
  #define DEBUG_printB(n)   printB(DEBUG_write, n)  // send hex byte value
  #define DEBUG_printf(f, ...) printF(DEBUG_write, f, ##__VA_ARGS__)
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
  #define DEBUG_newline()
#endif

#define DEBUG_printS      DEBUG_print       // alias for print
#define DEBUG_out         DEBUG_println     // default DEBUG function

#ifdef __cplusplus
}
#endif
