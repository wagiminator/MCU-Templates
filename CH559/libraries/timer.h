// ===================================================================================
// Basic Timer Functions using TIMER0 for CH558 and CH559                     * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// TIM_init()               init TIMER0
// TIM_start(n)             start periodic interrupt every n microseconds (see below)
// TIM_stop()               stop periodic interrupt
// TIM_ISR { }              timer interrupt service routine (called periodically)
//
// Notes:
// ------
// - TIMER0 is a 16-bit timer clocked by F_CPU/12, so the maximum period is
//   786420 / F_CPU [MHz] microseconds (e.g. 14043us at 56MHz). Longer periods are
//   limited to this value.
// - The header must be included in the file containing main(), so that SDCC knows
//   the interrupt service routine.
// - TIM_ISR is an ordinary function, it is called by the interrupt service routine.
// - TIMER0 has no 16-bit auto-reload. The period is reloaded by the interrupt service
//   routine independent of its latency, but with a small deviation (below one timer
//   clock cycle). Use the millis library for long-term accuracy.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once
#include <stdint.h>
#include "ch559.h"

// Calculate timer ticks from microseconds (evaluated by the compiler for constants)
#define TIM_TICKS(us)   ((uint32_t)(us) * (F_CPU / 1000) / 12000)
#define TIM_LIMIT(t)    ((t) > 65535 ? 65535 : (t) ? (t) : 1)

// Timer functions and macros
#define TIM_start(us)   TIM_startTicks((uint16_t)TIM_LIMIT(TIM_TICKS(us)))
#define TIM_stop()      do {TR0 = 0; ET0 = 0;} while(0)
#define TIM_ISR         void TIM_callback(void)

void TIM_init(void);                        // init timer
void TIM_startTicks(uint16_t ticks);        // start periodic interrupt (F_CPU/12 ticks)
void TIM_callback(void);                    // user function (TIM_ISR)
void TIM_interrupt(void) __interrupt(INT_NO_TMR0);
