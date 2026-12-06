// ===================================================================================
// 8-bit PWM Functions using Timer 0 for ATtiny13/13A                         * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "pwm.h"

// Clock select bits for the prescaler
#if   PWM_PRESC == 1
  #define PWM_CS      1
#elif PWM_PRESC == 8
  #define PWM_CS      2
#elif PWM_PRESC == 64
  #define PWM_CS      3
#elif PWM_PRESC == 256
  #define PWM_CS      4
#elif PWM_PRESC == 1024
  #define PWM_CS      5
#else
  #error Wrong PWM_PRESC
#endif

// Init and start PWM timer (outputs stay disconnected until PWM_start())
void PWM_init(void) {
  TCCR0A = (PWM_MODE ? 0 : (1<<WGM01)) | (1<<WGM00); // fast or phase-correct PWM
  TCCR0B = PWM_CS;                                // start timer with prescaler
}
