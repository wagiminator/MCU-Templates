// ===================================================================================
// High-Speed Timer/Counter 1 (TC1) Functions for ATtiny25/45/85              * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "tc1.h"

#if TC1_PRESC < 1 || TC1_PRESC > 16384 || (TC1_PRESC & (TC1_PRESC - 1))
  #error Wrong TC1_PRESC
#endif
#if TC1_DT_PRESC != 1 && TC1_DT_PRESC != 2 && TC1_DT_PRESC != 4 && TC1_DT_PRESC != 8
  #error Wrong TC1_DT_PRESC
#endif

// Select timer clock (system clock or PLL), stop timer
static void TC1_clk_init(void) {
  TCCR1 = 0;                                      // stop timer
  GTCCR = 0;                                      // channel B off
  #if TC1_CLK > 0
  PLLCSR = (TC1_CLK == 2 ? (1<<LSM) : 0) | (1<<PLLE); // start PLL
  DLY_us(100);                                    // wait before checking the lock
  while(!(PLLCSR & (1<<PLOCK)));                  // wait for PLL lock
  PLLCSR |= (1<<PCKE);                            // use PLL as timer clock
  #endif
  DTPS1 = __builtin_ctz(TC1_DT_PRESC);            // dead time prescaler
}

// Init periodic timer with period n timer ticks (1..256)
void TC1_timer_init(uint16_t n) {
  TC1_clk_init();                                 // select clock
  OCR1C = n - 1;                                  // TOP
  OCR1A = n - 1;                                  // interrupt at TOP
  TCNT1 = 0;                                      // reset counter
  TCCR1 = (1<<CTC1) | TC1_CS;                     // CTC mode, start timer
}

// Init 8-bit PWM with TOP = TC1_PWM_TOP, outputs off
void TC1_PWM_init(void) {
  TC1_clk_init();                                 // select clock
  OCR1C = TC1_PWM_TOP;                            // TOP
  TCNT1 = 0;                                      // reset counter
  TCCR1 = TC1_CS;                                 // start timer
}
