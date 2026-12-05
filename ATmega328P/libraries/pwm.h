// ===================================================================================
// 8-bit PWM Functions using Timer 0, 1 and 2 for ATmega8/48/88/168/328       * v1.0 *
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
// Channel     0     1     2     3     4     5
// Output     OC0A  OC0B  OC1A  OC1B  OC2A  OC2B
// Pin        PD6   PD5   PB1   PB2   PB3   PD3
// Timer       0     0     1     1     2     2
// ATmega8     -     -    OC1A  OC1B  OC2    -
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
// - Timer 1 runs in 8-bit mode. For 16-bit PWM with adjustable period use the tc16
//   library.
// - The timers used by this library cannot be used for other purposes (e.g. millis
//   with the same timer), set PWM_TIM0/1/2 accordingly. On the ATmega8, timer 0 has
//   no PWM outputs.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// ===================================================================================
// PWM Parameters
// ===================================================================================
#define PWM_MODE          0             // 0: fast PWM, 1: phase-correct PWM
#define PWM_PRESC         64            // prescaler (1, 8, 64, 256, 1024)
#define PWM_TIM0          1             // 1: use timer 0 (channels 0, 1)
#define PWM_TIM1          1             // 1: use timer 1 (channels 2, 3)
#define PWM_TIM2          1             // 1: use timer 2 (channels 4, 5)

// ===================================================================================
// PWM Functions
// ===================================================================================
void PWM_init(void);                    // init and start PWM timers
void PWM_start(uint8_t ch);             // enable PWM output on channel
void PWM_stop(uint8_t ch);              // disable PWM output on channel
void PWM_write(uint8_t ch, uint8_t v);  // set duty cycle of channel

#ifdef __cplusplus
}
#endif
