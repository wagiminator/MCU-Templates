// ===================================================================================
// Basic Timer Functions using a TC for SAMD21                                * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "timer.h"

#if   TIM_TIMER == 3
  #define TIM_TC          TC3
  #define TIM_APBMASK     PM_APBCMASK_TC3
  #define TIM_GCLK_ID     TC3_GCLK_ID
  #define TIM_IRQn        TC3_IRQn
  #define TIM_IRQHandler  TC3_IRQHandler
#elif TIM_TIMER == 4
  #define TIM_TC          TC4
  #define TIM_APBMASK     PM_APBCMASK_TC4
  #define TIM_GCLK_ID     TC4_GCLK_ID
  #define TIM_IRQn        TC4_IRQn
  #define TIM_IRQHandler  TC4_IRQHandler
#elif TIM_TIMER == 5
  #define TIM_TC          TC5
  #define TIM_APBMASK     PM_APBCMASK_TC5
  #define TIM_GCLK_ID     TC5_GCLK_ID
  #define TIM_IRQn        TC5_IRQn
  #define TIM_IRQHandler  TC5_IRQHandler
#else
  #error Wrong TIM_TIMER
#endif

// Clock source of the 1MHz generic clock generator (same source as system clock)
#ifdef CLK_PRESC
  #define TIM_GCLK_SRC    GCLK_SOURCE_OSC8M
  #define TIM_GCLK_DIV    (F_CPU / 1000000)
#else
  #define TIM_GCLK_SRC    GCLK_SOURCE_DFLL48M
  #define TIM_GCLK_DIV    48
#endif

#define TIM_REG           TIM_TC->COUNT16
#define TIM_sync()        while(TIM_REG.STATUS.reg & TC_STATUS_SYNCBUSY)

void TIM_callback(void);                  // user function (TIM_ISR)

// Init timer (1MHz counter clock, free running)
void TIM_init(void) {
  PM->APBCMASK.reg |= TIM_APBMASK;                    // enable TC module clock
  GCLK_setGEN(TIM_GCLK, TIM_GCLK_SRC, TIM_GCLK_DIV);  // GCLKx: 1MHz
  GCLK_setCH(TIM_GCLK_ID, TIM_GCLK);                  // GCLKx -> TC
  TIM_REG.CTRLA.reg = TC_CTRLA_SWRST;                 // reset timer
  while(TIM_REG.CTRLA.reg & TC_CTRLA_SWRST);
  TIM_REG.CTRLA.reg = TC_CTRLA_MODE_COUNT16           // 16-bit counter
                    | TC_CTRLA_WAVEGEN_MFRQ;          // TOP = CC0
  TIM_REG.CC[0].reg = 0xFFFF;                         // free running
  TIM_sync();
  TIM_REG.CTRLA.reg |= TC_CTRLA_ENABLE;               // start counter
  TIM_sync();
}

// Start periodic interrupt every n microseconds (1..65536)
void TIM_start(uint32_t us) {
  if(!us) us = 1;
  if(us > 65536) us = 65536;
  TIM_stop();                                         // stop interrupt
  TIM_REG.CC[0].reg = us - 1;                         // set period
  TIM_sync();
  TIM_reset();                                        // reset counter
  TIM_REG.INTFLAG.reg  = TC_INTFLAG_OVF;              // clear flag
  TIM_REG.INTENSET.reg = TC_INTENSET_OVF;             // enable overflow interrupt
  NVIC_EnableIRQ(TIM_IRQn);
}

// Stop periodic interrupt
void TIM_stop(void) {
  TIM_REG.INTENCLR.reg = TC_INTENCLR_OVF;             // disable interrupt
  NVIC_DisableIRQ(TIM_IRQn);
}

// Read counter value
uint16_t TIM_read(void) {
  TIM_REG.READREQ.reg = TC_READREQ_RREQ | TC_READREQ_ADDR(TC_COUNT16_COUNT_OFFSET);
  TIM_sync();                                         // wait for synchronization
  return TIM_REG.COUNT.reg;
}

// Reset counter to zero
void TIM_reset(void) {
  TIM_REG.COUNT.reg = 0;
  TIM_sync();
}

// Interrupt service routine
void TIM_IRQHandler(void) {
  TIM_REG.INTFLAG.reg = TC_INTFLAG_OVF;               // clear interrupt flag
  TIM_callback();                                     // call user function
}
