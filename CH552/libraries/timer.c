// ===================================================================================
// Basic Timer Functions using TIMER0 for CH551, CH552 and CH554              * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "timer.h"

static uint16_t TIM_reload;                 // reload value

// Init timer
void TIM_init(void) {
  TIM_stop();                               // stop timer and interrupt
  T2MOD &= ~bT0_CLK;                        // TIMER0 clock = Fsys/12
  TMOD   = (TMOD & 0xf0) | 0x01;            // TIMER0 16-bit timer
}

// Start periodic interrupt every n timer ticks
void TIM_startTicks(uint16_t ticks) {
  TIM_stop();                               // stop timer and interrupt
  TIM_reload = (uint16_t)0 - ticks;         // set reload value
  TL0 = (uint8_t)TIM_reload;                // set start value
  TH0 = (uint8_t)(TIM_reload >> 8);
  TF0 = 0;                                  // clear interrupt flag
  ET0 = 1;                                  // enable TIMER0 interrupt
  EA  = 1;                                  // enable global interrupts
  TR0 = 1;                                  // start timer
}

// TIMER0 interrupt service routine
void TIM_interrupt(void) __interrupt(INT_NO_TMR0) {
  __asm
    clr   _TR0                              ; stop timer (about one tick long)
    setb  c                                 ; compensate for the lost tick
    mov   a, _TL0                           ; add reload value to the counter, so
    addc  a, _TIM_reload                    ; that the interrupt latency does not
    mov   _TL0, a                           ; affect the period
    mov   a, _TH0
    addc  a, (_TIM_reload + 1)
    mov   _TH0, a
    setb  _TR0                              ; continue
  __endasm;
  TIM_callback();                           // call user function
}
