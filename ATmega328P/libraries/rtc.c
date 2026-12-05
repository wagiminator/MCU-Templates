// ===================================================================================
// Real-Time Counter (Timer 2 asynchronous) for ATmega8/48/88/168/328         * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "rtc.h"

// Clock select bits of timer 2
#if   RTC_PRESC == 1
  #define RTC_CS          1
#elif RTC_PRESC == 8
  #define RTC_CS          2
#elif RTC_PRESC == 32
  #define RTC_CS          3
#elif RTC_PRESC == 64
  #define RTC_CS          4
#elif RTC_PRESC == 128
  #define RTC_CS          5
#elif RTC_PRESC == 256
  #define RTC_CS          6
#elif RTC_PRESC == 1024
  #define RTC_CS          7
#else
  #error Wrong RTC_PRESC
#endif

static volatile uint32_t RTC_ticks = 0;         // tick counter

// Start real-time counter
void RTC_init(void) {
  #ifdef TCCR2                                  // ATmega8
  TIMSK &= ~((1<<OCIE2) | (1<<TOIE2));          // disable timer 2 interrupts
  ASSR   = (1<<AS2);                            // asynchronous clock (crystal)
  TCNT2  = 0;
  TCCR2  = RTC_CS;                              // normal mode, start timer
  while(ASSR & ((1<<TCN2UB) | (1<<OCR2UB) | (1<<TCR2UB)));  // wait for update
  TIFR   = (1<<TOV2) | (1<<OCF2);               // clear interrupt flags
  TIMSK |= (1<<TOIE2);                          // enable overflow interrupt
  #else
  TIMSK2 = 0;                                   // disable timer 2 interrupts
  ASSR   = (1<<AS2);                            // asynchronous clock (crystal)
  TCNT2  = 0;
  TCCR2A = 0;                                   // normal mode
  TCCR2B = RTC_CS;                              // start timer
  while(ASSR & 0x1f);                           // wait for update of all registers
  TIFR2  = 7;                                   // clear interrupt flags
  TIMSK2 = (1<<TOIE2);                          // enable overflow interrupt
  #endif
  INT_enable();                                 // global interrupt enable
}

// Read tick counter
uint32_t RTC_read(void) {
  uint32_t result;
  INT_ATOMIC_BLOCK {
    result = RTC_ticks;
  }
  return result;
}

// Write tick counter
void RTC_write(uint32_t n) {
  INT_ATOMIC_BLOCK {
    RTC_ticks = n;
  }
}

// Wait until timer 2 is ready for POWER-SAVE (dummy write and wait for update)
void RTC_sync(void) {
  #ifdef TCCR2
  TCCR2 = RTC_CS;
  while(ASSR & (1<<TCR2UB));
  #else
  TCCR2A = 0;
  while(ASSR & (1<<TCR2AUB));
  #endif
}

// Timer 2 overflow interrupt service routine
ISR(TIMER2_OVF_vect) {
  RTC_ticks++;                                  // increase tick counter
}
