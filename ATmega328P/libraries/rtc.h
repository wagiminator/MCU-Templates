// ===================================================================================
// Real-Time Counter (Timer 2 asynchronous) for ATmega8/48/88/168/328         * v1.0 *
// ===================================================================================
//
// Timer 2 is clocked by an external 32.768kHz watch crystal on TOSC1/TOSC2 (PB6/PB7)
// and keeps running in POWER-SAVE sleep mode. Its overflow interrupt increases a tick
// counter and wakes up the MCU.
//
// Functions available:
// --------------------
// RTC_init()               start crystal oscillator and timer 2, enable interrupt
// RTC_read()               read tick counter (32-bit, seconds with RTC_PRESC = 128)
// RTC_write(n)             write tick counter
// RTC_CNT_read()           read timer counter (fraction of the tick in 1/256)
// RTC_sync()               wait until timer 2 is ready for POWER-SAVE (see notes)
//
// Notes:
// ------
// - The tick period is RTC_PRESC / 128 seconds (1/128 s .. 8 s), e.g. 1s with
//   RTC_PRESC = 128.
// - The system clock must come from the internal RC oscillator (PB6/PB7 are needed
//   for the watch crystal). The crystal needs about 1s to start.
// - Call RTC_sync() before entering POWER-SAVE sleep mode if the MCU was woken up by
//   timer 2: the asynchronous registers need one 32kHz cycle to be ready again.
// - Timer 2 cannot be used for other purposes (millis, PWM channels 4/5).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// RTC parameters
#define RTC_PRESC           128   // prescaler (1, 8, 32, 64, 128, 256, 1024)

// RTC functions
void RTC_init(void);              // start real-time counter
uint32_t RTC_read(void);          // read tick counter
void RTC_write(uint32_t n);       // write tick counter
void RTC_sync(void);              // wait until ready for POWER-SAVE
#ifdef TCNT2
  #define RTC_CNT_read()    (TCNT2)
#endif

#ifdef __cplusplus
}
#endif
