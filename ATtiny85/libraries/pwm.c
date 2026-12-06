// ===================================================================================
// 8-bit PWM Functions using Timer 0 and 1 for ATtiny25/45/85                 * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "pwm.h"

// Clock select bits for the prescaler (timer 0: 1, 8, 64, 256, 1024; timer 1: 2^(n-1))
#if   PWM_PRESC == 1
  #define PWM_CS0     1
  #define PWM_CS1     1
#elif PWM_PRESC == 8
  #define PWM_CS0     2
  #define PWM_CS1     4
#elif PWM_PRESC == 64
  #define PWM_CS0     3
  #define PWM_CS1     7
#elif PWM_PRESC == 256
  #define PWM_CS0     4
  #define PWM_CS1     9
#elif PWM_PRESC == 1024
  #define PWM_CS0     5
  #define PWM_CS1     11
#else
  #error Wrong PWM_PRESC
#endif

// Init and start PWM timers (outputs stay disconnected until PWM_start())
void PWM_init(void) {
  #if PWM_TIM0 > 0
  TCCR0A = (1<<WGM01) | (1<<WGM00);               // fast PWM, TOP = 0xff
  TCCR0B = PWM_CS0;                               // start timer with prescaler
  #endif
  #if PWM_TIM1 > 0
  OCR1C  = 0xff;                                  // TOP = 0xff
  GTCCR  = (1<<PWM1B);                            // PWM mode on channel B
  TCCR1  = PWM_CS1;                               // start timer with prescaler
  #endif
}
