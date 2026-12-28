// ===================================================================================
// Basic Timer Functions using TIMER0 for STC8H Microcontrollers              * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "timer.h"

// Init timer
void TIM_init(void) {
  TIM_stop();                               // stop timer and interrupt
  AUXR &= 0x7f;                             // TIMER0 clock = F_CPU/12
  TMOD &= 0xf0;                             // TIMER0 16-bit auto-reload mode
}

// Start periodic interrupt every n timer ticks
void TIM_startTicks(uint16_t ticks) {
  TIM_stop();                               // stop timer and interrupt
  ticks = (uint16_t)0 - ticks;              // calculate reload value
  TL0 = (uint8_t)ticks;                     // set start and reload value
  TH0 = (uint8_t)(ticks >> 8);
  TF0 = 0;                                  // clear interrupt flag
  ET0 = 1;                                  // enable TIMER0 interrupt
  EA  = 1;                                  // enable global interrupts
  TR0 = 1;                                  // start timer
}

// TIMER0 interrupt service routine (flag is cleared by hardware)
void TIM_interrupt(void) __interrupt(INT_NO_TMR0) {
  TIM_callback();                           // call user function
}
