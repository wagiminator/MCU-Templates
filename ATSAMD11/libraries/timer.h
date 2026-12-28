// ===================================================================================
// Basic Timer Functions using a TC for SAMD11                                * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// TIM_init()               init timer TCx (counts microseconds)
// TIM_start(n)             start periodic interrupt every n microseconds (1..65536)
// TIM_stop()               stop periodic interrupt
// TIM_read()               read timer counter value (microseconds within the period)
// TIM_reset()              reset timer counter to zero
// TIM_ISR { }              timer interrupt service routine (called periodically)
//
// Notes:
// ------
// - The timer/counter to be used is set below. The millis library uses TC2 by default.
// - The timer runs with 1MHz supplied by generic clock generator GCLK5 (F_CPU must be a
//   multiple of 1MHz). The millis library uses the same generator,
//   since TC1 and TC2 share their clock channel.
// - The interrupt flag is cleared automatically, TIM_ISR is an ordinary function.
// - The interrupt vector table must be enabled (SYS_USE_VECTORS = 1 in system.h).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// TIM parameters
#define TIM_TIMER     1           // timer/counter to be used (1: TC1, 2: TC2)
#define TIM_GCLK      5           // generic clock generator for 1MHz (free one)

// Interrupt enable check
#if SYS_USE_VECTORS == 0
  #error Interrupt vector table must be enabled (SYS_USE_VECTORS in system.h)!
#endif
#if F_CPU % 1000000
  #error F_CPU must be a multiple of 1MHz for the timer library
#endif

void TIM_init(void);                // init timer
void TIM_start(uint32_t us);        // start periodic interrupt
void TIM_stop(void);                // stop periodic interrupt
uint16_t TIM_read(void);            // read counter value
void TIM_reset(void);               // reset counter to zero

#define TIM_ISR   void TIM_callback(void)

#ifdef __cplusplus
};
#endif
