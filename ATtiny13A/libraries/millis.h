// ===================================================================================
// Millis Functions for ATtiny13/13A                                          * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// MIL_init()               init and start millis counter
// MIL_read()               read current millis counter value (32-bit)
//
// Notes:
// ------
// - Timer 0 runs in CTC mode, the compare match A interrupt (TIM0_COMPA_vect) is used.
// - The interrupt period is a multiple of the prescaler that is close to 1ms. The
//   counter adds the exact number of clock cycles in each interrupt, so it is exact on
//   average for every F_CPU. The counter can lag behind by up to one interrupt period
//   (below 1ms).
// - Timer 0 cannot be used for other purposes (pwm, tc0).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// Millis functions
void MIL_init(void);
uint32_t MIL_read(void);

#ifdef __cplusplus
}
#endif
