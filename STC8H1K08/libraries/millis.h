// ===================================================================================
// Millis Functions for STC8H Microcontrollers                                * v1.0 *
// ===================================================================================
//
// Millisecond counter using TIMER0 or TIMER2 in 16-bit auto-reload mode (no drift).
//
// Functions available:
// --------------------
// MIL_init()               init and start millis counter
// MIL_read()               read millis counter (32-bit)
// MIL_read16()             read lower 16 bits of millis counter (faster)
//
// Notes:
// ------
// - The header must be included in the file containing main(), so that SDCC knows
//   the interrupt service routine.
// - The selected timer is not available for other purposes (TIMER0: timer library,
//   TIMER2: UART2 and UART1 with UART1_TIMER 2).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once
#include <stdint.h>
#include "stc8h.h"

// MIL parameters
#define MIL_TIMER       2                   // timer to be used (0: TIMER0, 2: TIMER2)

// Interrupt number
#if   MIL_TIMER == 0
  #define MIL_INT_NO    INT_NO_TMR0
#elif MIL_TIMER == 2
  #define MIL_INT_NO    INT_NO_TMR2
#else
  #error Wrong MIL_TIMER
#endif

void MIL_init(void);                        // init and start millis counter
uint32_t MIL_read(void);                    // read millis counter
uint16_t MIL_read16(void);                  // read lower 16 bits of millis counter
void MIL_interrupt(void) __interrupt(MIL_INT_NO);
