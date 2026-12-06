// ===================================================================================
// Millis Functions for ATtiny13/13A                                          * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "millis.h"

#define MIL_CYCLES    (F_CPU / 1000)              // clock cycles per millisecond

static volatile uint32_t MIL_counter = 0;         // millis counter
static uint16_t MIL_acc = 0;                      // clock cycle accumulator

// Prescaler (1, 8, 64, 256) with an interrupt period <= 1ms, clock select bits
#if   MIL_CYCLES <= 256
  #define MIL_PRESC   1
  #define MIL_CS      1
#elif MIL_CYCLES <= 8 * 256UL
  #define MIL_PRESC   8
  #define MIL_CS      2
#elif MIL_CYCLES <= 64 * 256UL
  #define MIL_PRESC   64
  #define MIL_CS      3
#else
  #define MIL_PRESC   256
  #define MIL_CS      4
#endif

#define MIL_TOP       (MIL_CYCLES / MIL_PRESC)    // timer steps per interrupt
#define MIL_PERIOD    (MIL_TOP * MIL_PRESC)       // clock cycles per interrupt

#if MIL_CYCLES + MIL_PERIOD > 65535
  #error F_CPU too high for millis
#endif

// Init millis counter
void MIL_init(void) {
  TCCR0A = (1<<WGM01);                            // CTC mode
  OCR0A  = MIL_TOP - 1;                           // set period
  TCCR0B = MIL_CS;                                // start timer with prescaler
  TIMSK0 = (1<<OCIE0A);                           // enable compare match interrupt
  INT_enable();                                   // global interrupt enable
}

// Timer interrupt service routine (about every millisecond)
ISR(TIM0_COMPA_vect) {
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
