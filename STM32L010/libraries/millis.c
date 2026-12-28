// ===================================================================================
// Millis Functions for STM32L0xx (using low-power timer LPTIM1)              * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "millis.h"

// Prescaler (LPTIM1 clock = F_CPU / 2^MIL_PRESC, 16-bit counter)
#if   F_CPU % 8000 == 0
  #define MIL_PRESC   3
#elif F_CPU % 2000 == 0
  #define MIL_PRESC   1
#else
  #define MIL_PRESC   0
#endif

static volatile uint32_t MIL_millis;      // millis counter

// Init and start millis counter
void MIL_init(void) {
  RCC->APB1ENR |= RCC_APB1ENR_LPTIM1EN;   // enable timer clock
  RCC->CCIPR   &= ~RCC_CCIPR_LPTIM1SEL;   // clock source: APB clock
  LPTIM1->CR    = 0;                      // disable timer (needed for CFGR and IER)
  LPTIM1->CFGR  = MIL_PRESC << LPTIM_CFGR_PRESC_Pos;  // set prescaler
  LPTIM1->IER   = LPTIM_IER_ARRMIE;       // enable auto-reload match interrupt
  LPTIM1->ICR   = 0x7f;                   // clear all flags
  LPTIM1->CR    = LPTIM_CR_ENABLE;        // enable timer
  LPTIM1->ARR   = (F_CPU >> MIL_PRESC) / 1000 - 1;    // 1ms period
  while(!(LPTIM1->ISR & LPTIM_ISR_ARROK));            // wait until ARR is written
  MIL_millis    = 0;                      // start at zero
  NVIC_EnableIRQ(LPTIM1_IRQn);            // enable timer IRQ
  LPTIM1->CR    = LPTIM_CR_ENABLE | LPTIM_CR_CNTSTRT; // start in continuous mode
}

// Read millis counter value
uint32_t MIL_read(void) {
  return MIL_millis;
}

// Reset millis counter value
void MIL_reset(void) {
  MIL_millis = 0;
}

// Interrupt service routine
void LPTIM1_IRQHandler(void);
void LPTIM1_IRQHandler(void) {
  LPTIM1->ICR = LPTIM_ICR_ARRMCF;         // clear interrupt flag
  MIL_millis++;                           // increase millis counter
}
