// ===================================================================================
// Millis Functions for ATmega8/48/88/168/328 (A/P/PA/PB)                     * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// MIL_init()               init and start millis counter
// MIL_read()               read current millis counter value (32-bit)
//
// Notes:
// ------
// - MIL_TIMER 0 uses timer 0, MIL_TIMER 2 uses timer 2 (compare match interrupt). On
//   the ATmega8, timer 0 has no compare unit, its overflow interrupt is used instead.
// - The interrupt period is a multiple of the prescaler that is close to 1ms. The
//   counter adds the exact number of clock cycles in each interrupt, so it is exact on
//   average for every F_CPU. The counter can lag behind by up to one interrupt period
//   (below 1ms; ATmega8 with timer 0: 256 * prescaler, e.g. 2ms at 1MHz).
// - The timer cannot be used for other purposes (e.g. PWM channels of this timer).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// Millis parameters
#define MIL_TIMER           0   // timer: 0 or 2

// Millis functions
void MIL_init(void);
uint32_t MIL_read(void);

#ifdef __cplusplus
}
#endif
