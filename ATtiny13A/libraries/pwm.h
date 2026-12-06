// ===================================================================================
// 8-bit PWM Functions using Timer 0 for ATtiny13/13A                         * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// PWM_init()               init timer 0 for PWM and start it
// PWM_start(ch)            enable PWM output on channel ch (sets pin as output)
// PWM_stop(ch)             disable PWM output on channel ch (pin is set LOW)
// PWM_write(ch,v)          set duty cycle of channel ch (0 .. 255)
//
// PWM channels:
// -------------
// Channel     0     1
// Output     OC0A  OC0B
// Pin        PB0   PB1
//
// PWM modes (set below in PWM parameters):
// ----------------------------------------
// PWM_MODE 0: fast PWM, frequency = F_CPU / PWM_PRESC / 256
// PWM_MODE 1: phase-correct PWM, frequency = F_CPU / PWM_PRESC / 510
//
// Notes:
// ------
// - In fast PWM mode, a duty cycle of 0 still gives a short pulse of 1/256 period,
//   use PWM_stop() or the phase-correct mode for a constant LOW level.
// - The functions are inline: with a constant channel number they compile to a few
//   instructions.
// - For PWM with adjustable period use the tc0 library. Timer 0 cannot be used for
//   other purposes (millis, tc0).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// ===================================================================================
// PWM Parameters
// ===================================================================================
#define PWM_MODE          0             // 0: fast PWM, 1: phase-correct PWM
#define PWM_PRESC         64            // prescaler (1, 8, 64, 256, 1024)

// ===================================================================================
// PWM Functions
// ===================================================================================
void PWM_init(void);                    // init and start PWM timer

// Enable PWM output on channel (non-inverting mode)
static inline void PWM_start(uint8_t ch) {
  if(ch) { TCCR0A |= (1<<COM0B1); PIN_output(PB1); }
  else   { TCCR0A |= (1<<COM0A1); PIN_output(PB0); }
}

// Disable PWM output on channel, set pin LOW
static inline void PWM_stop(uint8_t ch) {
  if(ch) { TCCR0A &= ~(1<<COM0B1); PIN_low(PB1); }
  else   { TCCR0A &= ~(1<<COM0A1); PIN_low(PB0); }
}

// Set duty cycle of channel
static inline void PWM_write(uint8_t ch, uint8_t v) {
  if(ch) OCR0B = v;
  else   OCR0A = v;
}

#ifdef __cplusplus
}
#endif
