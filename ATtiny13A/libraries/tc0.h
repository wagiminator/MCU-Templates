// ===================================================================================
// Timer/Counter 0 (TC0) Functions for ATtiny13/13A                           * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// TC0_timer_init(n)        init periodic timer with period n timer ticks (1..256, CTC)
// TC0_FRQ_start()          output square wave on OC0A (PB0), frequency F_TC0 / (2 * n)
// TC0_FRQ_stop()           stop square wave output (pin is set LOW)
// TC0_PWM_init()           init fast PWM on OC0B with TOP = TC0_PWM_TOP (output off)
// TC0_PWM_start()          enable PWM output on OC0B (PB1, sets pin as output)
// TC0_PWM_stop()           disable PWM output (pin is set LOW)
// TC0_PWM_write(v)         set duty cycle (0 .. TOP)
// TC0_PWM_setTOP(v)        set TOP value, PWM frequency = F_TC0 / (TOP + 1)
// TC0_CNT_read()           read counter value
// TC0_CNT_write(n)         write counter value
//
// TC0_enable()             enable timer (start clock with prescaler)
// TC0_disable()            disable timer (stop clock)
// TC0_INT_enable()         enable compare match A interrupt (TIM0_COMPA_vect)
// TC0_INT_disable()        disable compare match A interrupt
// TC0_FLAG_read()          read compare match A interrupt flag
// TC0_FLAG_clear()         clear compare match A interrupt flag
//
// Notes:
// ------
// - The timer clock is F_TC0 = F_CPU / TC0_PRESC.
// - The period is set by OCR0A (CTC mode and PWM mode 7), so only OC0B can be used as
//   PWM output. In timer mode the compare match A interrupt is triggered once per
//   period, it is also available in PWM mode (once per PWM period).
// - The pwm and millis libraries also use timer 0.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// ===================================================================================
// TC0 Parameters
// ===================================================================================
#define TC0_PRESC         8             // prescaler (1, 8, 64, 256, 1024)
#define TC0_PWM_TOP       0xFF          // default PWM TOP value

// ===================================================================================
// TC0 Functions and Macros
// ===================================================================================
#if   TC0_PRESC == 1
  #define TC0_CS          1
#elif TC0_PRESC == 8
  #define TC0_CS          2
#elif TC0_PRESC == 64
  #define TC0_CS          3
#elif TC0_PRESC == 256
  #define TC0_CS          4
#elif TC0_PRESC == 1024
  #define TC0_CS          5
#else
  #error Wrong TC0_PRESC
#endif

#define TC0_enable()      TCCR0B = (TCCR0B & ~7) | TC0_CS
#define TC0_disable()     TCCR0B &= ~7
#define TC0_CNT_read()    (TCNT0)
#define TC0_CNT_write(n)  TCNT0 = (n)

#define TC0_FRQ_start()   do { TCCR0A |= (1<<COM0A0); PIN_output(PB0); } while(0)
#define TC0_FRQ_stop()    do { TCCR0A &= ~(1<<COM0A0); PIN_low(PB0); } while(0)

#define TC0_PWM_start()   do { TCCR0A |= (1<<COM0B1); PIN_output(PB1); } while(0)
#define TC0_PWM_stop()    do { TCCR0A &= ~(1<<COM0B1); PIN_low(PB1); } while(0)
#define TC0_PWM_write(v)  OCR0B = (v)
#define TC0_PWM_setTOP(v) OCR0A = (v)

#define TC0_INT_enable()  TIMSK0 |=  (1<<OCIE0A)
#define TC0_INT_disable() TIMSK0 &= ~(1<<OCIE0A)
#define TC0_FLAG_read()   (TIFR0  &  (1<<OCF0A))
#define TC0_FLAG_clear()  TIFR0   =  (1<<OCF0A)

// Init periodic timer with period n timer ticks (1..256)
static inline void TC0_timer_init(uint16_t n) {
  TCCR0B = 0;                                     // stop timer
  TCCR0A = (1<<WGM01);                            // CTC mode, TOP = OCR0A
  OCR0A  = n - 1;                                 // set period
  TCNT0  = 0;                                     // reset counter
  TCCR0B = TC0_CS;                                // start timer
}

// Init fast PWM with TOP = OCR0A (mode 7), output OC0B off
static inline void TC0_PWM_init(void) {
  TCCR0B = 0;                                     // stop timer
  TCCR0A = (1<<WGM01) | (1<<WGM00);               // fast PWM ...
  OCR0A  = TC0_PWM_TOP;                           // ... with TOP = OCR0A
  TCNT0  = 0;                                     // reset counter
  TCCR0B = (1<<WGM02) | TC0_CS;                   // start timer
}

#ifdef __cplusplus
}
#endif
