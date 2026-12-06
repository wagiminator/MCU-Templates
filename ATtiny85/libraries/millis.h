// ===================================================================================
// Millis Functions for ATtiny25/45/85                                        * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// MIL_init()               init and start millis counter
// MIL_read()               read current millis counter value (32-bit)
//
// Notes:
// ------
// - MIL_TIMER 0 uses timer 0, MIL_TIMER 1 uses timer 1 (CTC mode, compare match
//   interrupt). Timer 1 is the better choice if timer 0 is used by uart_soft or the
//   PWM channels 0 and 1.
// - The interrupt period is a multiple of the prescaler that is close to 1ms. The
//   counter adds the exact number of clock cycles in each interrupt, so it is exact on
//   average for every F_CPU. The counter can lag behind by up to one interrupt period
//   (below 1ms).
// - The timer cannot be used for other purposes (e.g. PWM channels of this timer).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// Millis parameters
#define MIL_TIMER           1   // timer: 0 or 1

// Millis functions
void MIL_init(void);
uint32_t MIL_read(void);

#ifdef __cplusplus
}
#endif
