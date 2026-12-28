// ===================================================================================
// Millis Functions for STC8H Microcontrollers                                * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "millis.h"

#define MIL_RELOAD      (uint16_t)(65536 - F_CPU / 1000)  // 1ms with timer clock = F_CPU

static volatile uint32_t MIL_counter = 0;   // millis counter

// Init and start millis counter
void MIL_init(void) {
  #if MIL_TIMER == 0
  TR0   = 0;                                // stop TIMER0
  AUXR |= 0x80;                             // TIMER0 clock = F_CPU
  TMOD &= 0xf0;                             // TIMER0 16-bit auto-reload mode
  TL0   = (uint8_t)MIL_RELOAD;              // set start and reload value
  TH0   = (uint8_t)(MIL_RELOAD >> 8);
  TF0   = 0;                                // clear interrupt flag
  ET0   = 1;                                // enable TIMER0 interrupt
  TR0   = 1;                                // start TIMER0
  #else
  AUXR  = (AUXR & ~0x18) | 0x04;            // stop TIMER2, timer mode, clock = F_CPU
  T2L   = (uint8_t)MIL_RELOAD;              // set start and reload value
  T2H   = (uint8_t)(MIL_RELOAD >> 8);
  IE2  |= 0x04;                             // enable TIMER2 interrupt
  AUXR |= 0x10;                             // start TIMER2
  #endif
  EA    = 1;                                // enable global interrupts
}

// Read millis counter
uint32_t MIL_read(void) {
  uint32_t result;
  __critical {result = MIL_counter;}        // atomic read
  return result;
}

// Read lower 16 bits of millis counter
uint16_t MIL_read16(void) {
  uint16_t result;
  __critical {result = (uint16_t)MIL_counter;}
  return result;
}

// Timer interrupt service routine (every millisecond, flag is cleared by hardware)
void MIL_interrupt(void) __interrupt(MIL_INT_NO) {
  MIL_counter++;                            // increase millis counter
}
