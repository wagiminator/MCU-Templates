// ===================================================================================
// 8-bit PWM Functions using Timer 0 and 1 for ATtiny25/45/85                 * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// PWM_init()               init the timers selected below for PWM and start them
// PWM_start(ch)            enable PWM output on channel ch (sets pin as output)
// PWM_stop(ch)             disable PWM output on channel ch (pin is set LOW)
// PWM_write(ch,v)          set duty cycle of channel ch (0 .. 255)
//
// PWM channels:
// -------------
// Channel     0     1     2
// Output     OC0A  OC0B  OC1B
// Pin        PB0   PB1   PB4
// Timer       0     0     1
//
// Notes:
// ------
// - Fast PWM mode, frequency = F_CPU / PWM_PRESC / 256. A duty cycle of 0 still gives
//   a short pulse of 1/256 period, use PWM_stop() for a constant LOW level.
// - The functions are inline: with a constant channel number they compile to a few
//   instructions.
// - Silicon erratum of older chip revisions (ATtiny25/45/85 rev B-C): OC1B only works
//   if COM1A is set to the same mode as COM1B. PWM_OC1B_FIX = 1 does this for
//   channel 2, but then OC1A also drives PB1, so channel 1 and PB1 as an output
//   cannot be used at the same time.
// - For PWM with adjustable period, the 64MHz PLL clock, complementary outputs and
//   dead time use the tc1 library.
// - The timers used by this library cannot be used for other purposes (e.g. millis
//   with the same timer), set PWM_TIM0/1 accordingly.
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
#define PWM_PRESC         64            // prescaler (1, 8, 64, 256, 1024)
#define PWM_TIM0          1             // 1: use timer 0 (channels 0, 1)
#define PWM_TIM1          1             // 1: use timer 1 (channel 2)
#define PWM_OC1B_FIX      0             // 1: workaround for OC1B erratum (see notes)

// ===================================================================================
// PWM Functions
// ===================================================================================
void PWM_init(void);                    // init and start PWM timers

// Enable PWM output on channel (non-inverting mode)
static inline void PWM_start(uint8_t ch) {
  switch(ch) {
    case 0:  TCCR0A |= (1<<COM0A1); PIN_output(PB0); break;
    case 1:  TCCR0A |= (1<<COM0B1); PIN_output(PB1); break;
    default: GTCCR  |= (1<<COM1B1); PIN_output(PB4);
             if(PWM_OC1B_FIX) TCCR1 |= (1<<COM1A1);
             break;
  }
}

// Disable PWM output on channel, set pin LOW
static inline void PWM_stop(uint8_t ch) {
  switch(ch) {
    case 0:  TCCR0A &= ~(1<<COM0A1); PIN_low(PB0); break;
    case 1:  TCCR0A &= ~(1<<COM0B1); PIN_low(PB1); break;
    default: GTCCR  &= ~(1<<COM1B1); PIN_low(PB4);
             if(PWM_OC1B_FIX) TCCR1 &= ~(1<<COM1A1);
             break;
  }
}

// Set duty cycle of channel
static inline void PWM_write(uint8_t ch, uint8_t v) {
  switch(ch) {
    case 0:  OCR0A = v; break;
    case 1:  OCR0B = v; break;
    default: OCR1B = v; break;
  }
}

#ifdef __cplusplus
}
#endif
