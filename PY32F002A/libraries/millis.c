// ===================================================================================
// Millis Functions for PY32F0xx (using timer TIM16 or TIM17)                 * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "millis.h"

#if   MIL_TIMER == 16
  #define MIL_TIM         TIM16
  #define MIL_TIM_enable() (RCC->APBENR2 |= RCC_APBENR2_TIM16EN)
  #define MIL_IRQn        TIM16_IRQn
  #define MIL_IRQHandler  TIM16_IRQHandler
#elif MIL_TIMER == 17
  #define MIL_TIM         TIM17
  #define MIL_TIM_enable() (RCC->APBENR2 |= RCC_APBENR2_TIM17EN)
  #define MIL_IRQn        TIM17_IRQn
  #define MIL_IRQHandler  TIM17_IRQHandler
#else
  #error Wrong MIL_TIMER
#endif

static volatile uint32_t MIL_millis;      // millis counter

// Init and start millis counter
void MIL_init(void) {
  MIL_TIM_enable();                       // enable timer clock
  MIL_TIM->CR1  = 0;                      // stop timer
  MIL_TIM->PSC  = F_CPU / 1000000 - 1;    // counter clock: 1MHz
  MIL_TIM->ARR  = 1000 - 1;               // 1ms period
  MIL_TIM->EGR  = TIM_EGR_UG;             // load registers, reset counter
  MIL_TIM->SR   = 0;                      // clear flags
  MIL_TIM->DIER = TIM_DIER_UIE;           // enable update interrupt
  MIL_millis    = 0;                      // start at zero
  NVIC_EnableIRQ(MIL_IRQn);               // enable timer IRQ
  MIL_TIM->CR1  = TIM_CR1_CEN;            // start timer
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
void MIL_IRQHandler(void);
void MIL_IRQHandler(void) {
  MIL_TIM->SR = 0;                        // clear interrupt flag
  MIL_millis++;                           // increase millis counter
}
