// ===================================================================================
// Millis Functions for ATmega8/48/88/168/328 (A/P/PA/PB)                     * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "millis.h"

#define MIL_CYCLES    (F_CPU / 1000)              // clock cycles per millisecond

static volatile uint32_t MIL_counter = 0;         // millis counter
static uint16_t MIL_acc = 0;                      // clock cycle accumulator

// ===================================================================================
// Timer Settings: prescaler (MIL_PRESC), clock select bits (MIL_CS), compare value
// ===================================================================================
#if MIL_TIMER == 0 && defined(TCCR0)              // ATmega8: overflow interrupt
  #if   MIL_CYCLES >= 256 * 256UL                 // prescaler with period <= 1ms
    #define MIL_PRESC 256                         // (minimum 8)
    #define MIL_CS    4
  #elif MIL_CYCLES >= 64 * 256UL
    #define MIL_PRESC 64
    #define MIL_CS    3
  #else
    #define MIL_PRESC 8
    #define MIL_CS    2
  #endif
  #define MIL_PERIOD  (MIL_PRESC * 256UL)         // clock cycles per interrupt
  #define MIL_vect    TIMER0_OVF_vect
#elif MIL_TIMER == 0                              // prescalers 1, 8, 64, 256, 1024
  #if   MIL_CYCLES <= 256
    #define MIL_PRESC 1
    #define MIL_CS    1
  #elif MIL_CYCLES <= 8 * 256UL
    #define MIL_PRESC 8
    #define MIL_CS    2
  #elif MIL_CYCLES <= 64 * 256UL
    #define MIL_PRESC 64
    #define MIL_CS    3
  #else
    #define MIL_PRESC 256
    #define MIL_CS    4
  #endif
  #define MIL_vect    TIMER0_COMPA_vect
#elif MIL_TIMER == 2                              // prescalers 1, 8, 32, 64, 128, 256
  #if   MIL_CYCLES <= 256
    #define MIL_PRESC 1
    #define MIL_CS    1
  #elif MIL_CYCLES <= 8 * 256UL
    #define MIL_PRESC 8
    #define MIL_CS    2
  #elif MIL_CYCLES <= 32 * 256UL
    #define MIL_PRESC 32
    #define MIL_CS    3
  #elif MIL_CYCLES <= 64 * 256UL
    #define MIL_PRESC 64
    #define MIL_CS    4
  #elif MIL_CYCLES <= 128 * 256UL
    #define MIL_PRESC 128
    #define MIL_CS    5
  #else
    #define MIL_PRESC 256
    #define MIL_CS    6
  #endif
  #ifdef TCCR2
    #define MIL_vect  TIMER2_COMP_vect            // ATmega8
  #else
    #define MIL_vect  TIMER2_COMPA_vect
  #endif
#else
  #error Wrong MIL_TIMER
#endif

#ifndef MIL_PERIOD
  #define MIL_TOP     (MIL_CYCLES / MIL_PRESC)    // timer steps per interrupt
  #define MIL_PERIOD  (MIL_TOP * MIL_PRESC)       // clock cycles per interrupt
#endif

#if MIL_CYCLES + MIL_PERIOD > 65535
  #error F_CPU too high for millis
#endif

// ===================================================================================
// Millis Functions
// ===================================================================================

// Init millis counter
void MIL_init(void) {
  #if MIL_TIMER == 0 && defined(TCCR0)            // ATmega8: timer 0 overflow
  TCCR0  = MIL_CS;                                // start timer with prescaler
  TIMSK |= (1<<TOIE0);                            // enable overflow interrupt
  #elif MIL_TIMER == 0
  TCCR0A = (1<<WGM01);                            // CTC mode
  OCR0A  = MIL_TOP - 1;                           // set period
  TCCR0B = MIL_CS;                                // start timer with prescaler
  TIMSK0 = (1<<OCIE0A);                           // enable compare match interrupt
  #elif defined(TCCR2)                            // ATmega8: timer 2 CTC mode
  OCR2   = MIL_TOP - 1;                           // set period
  TCCR2  = (1<<WGM21) | MIL_CS;                   // CTC mode, start timer
  TIMSK |= (1<<OCIE2);                            // enable compare match interrupt
  #else
  TCCR2A = (1<<WGM21);                            // CTC mode
  OCR2A  = MIL_TOP - 1;                           // set period
  TCCR2B = MIL_CS;                                // start timer with prescaler
  TIMSK2 = (1<<OCIE2A);                           // enable compare match interrupt
  #endif
  INT_enable();                                   // global interrupt enable
}

// Timer interrupt service routine (about every millisecond)
ISR(MIL_vect) {
  MIL_acc += MIL_PERIOD;                          // add clock cycles of this period
  while(MIL_acc >= MIL_CYCLES) {                  // a millisecond has passed?
    MIL_acc -= MIL_CYCLES;
    MIL_counter++;                                // increase millis counter
  }
}

// Read millis counter value
uint32_t MIL_read(void) {
  uint32_t result;
  INT_ATOMIC_BLOCK {                              // atomic read
    result = MIL_counter;                         // get millis counter value
  }
  return result;                                  // return value
}
