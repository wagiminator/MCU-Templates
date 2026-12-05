// ===================================================================================
// 16-bit Timer/Counter (TC1, TC3, TC4) Functions for ATmega8/48/88/168/328   * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// TC16_timer_init(n)       init periodic timer with period n timer ticks (CTC mode)
// TC16_PWM_init()          init 16-bit fast PWM with TOP = TC16_PWM_TOP (outputs off)
// TC16_PWM_start(ch)       enable PWM output on channel ch (0: OCnA, 1: OCnB)
// TC16_PWM_stop(ch)        disable PWM output on channel ch (pin is set LOW)
// TC16_PWM_write(ch,v)     set duty cycle of channel ch (0 .. TOP)
// TC16_PWM_setTOP(v)       set TOP value, PWM frequency = F_TC16 / (TOP + 1)
// TC16_FRQ_init()          init period measurement on input capture pin
// TC16_PW_init()           init pulse-width measurement on input capture pin
// TC16_FRQPW_init()        init period and pulse-width measurement on input capture pin
// TC16_CAPT_available()    check if a new measured value is available
// TC16_CAPT_read()         read measured value in timer ticks (clears available flag)
// TC16_PER_read()          read measured period in timer ticks (FRQPW mode)
// TC16_CNT_read()          read counter value in timer ticks
// TC16_CNT_write(n)        write counter value
//
// TC16_enable()            enable timer (start clock with prescaler)
// TC16_disable()           disable timer (stop clock)
// TC16_INT_enable()        enable compare match A interrupt (TIMERn_COMPA_vect)
// TC16_INT_disable()       disable compare match A interrupt
// TC16_FLAG_read()         read compare match A interrupt flag
// TC16_FLAG_clear()        clear compare match A interrupt flag
//
// Timer pins:
// -----------
// TC16_NUM      1     3     4   (3, 4: ATmega328PB only)
// OCnA         PB1   PD0   PD1
// OCnB         PB2   PD2   PD2
// ICPn         PB0   PE2   PE0
//
// Notes:
// ------
// - The timer clock is F_TC16 = F_CPU / TC16_PRESC.
// - In FRQ mode the measured value is the period of the input signal, in PW mode the
//   duration of the pulse (high pulse if TC16_EDGE = 0), in FRQPW mode
//   TC16_CAPT_read() returns the pulse width, TC16_PER_read() the period. The values
//   are measured in the input capture interrupt (TIMERn_CAPT_vect, used by this
//   library). The first value is valid after two edges. The period must be shorter
//   than 65536 timer ticks.
// - The analog comparator can be used as input capture source of timer 1 instead of
//   the ICP1 pin (CMP_ICP_enable() in gpio.h).
// - On the ATmega328PB, OC3B and OC4B share the pin PD2 (output compare modulator).
// - The pwm library also uses timer 1 (channels 2 and 3).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// ===================================================================================
// TC16 Parameters
// ===================================================================================
#define TC16_NUM          1             // timer number (1, 3, 4)
#define TC16_PRESC        8             // prescaler (1, 8, 64, 256, 1024)
#define TC16_PWM_TOP      0xFFFF        // default PWM TOP value
#define TC16_EDGE         0             // start edge of measurement (0: rising, 1: falling)

// ===================================================================================
// TC16 Registers (internal)
// ===================================================================================
#if   TC16_NUM == 1
  #define TC16_TCCRA      TCCR1A
  #define TC16_TCCRB      TCCR1B
  #define TC16_TCNT       TCNT1
  #define TC16_OCRA       OCR1A
  #define TC16_OCRB       OCR1B
  #define TC16_ICR        ICR1
  #ifdef TIMSK1
    #define TC16_TIMSK    TIMSK1
    #define TC16_TIFR     TIFR1
  #endif
#elif TC16_NUM == 3 && defined(TCCR3A)
  #define TC16_TCCRA      TCCR3A
  #define TC16_TCCRB      TCCR3B
  #define TC16_TCNT       TCNT3
  #define TC16_OCRA       OCR3A
  #define TC16_OCRB       OCR3B
  #define TC16_ICR        ICR3
  #define TC16_TIMSK      TIMSK3
  #define TC16_TIFR       TIFR3
#elif TC16_NUM == 4 && defined(TCCR4A)
  #define TC16_TCCRA      TCCR4A
  #define TC16_TCCRB      TCCR4B
  #define TC16_TCNT       TCNT4
  #define TC16_OCRA       OCR4A
  #define TC16_OCRB       OCR4B
  #define TC16_ICR        ICR4
  #define TC16_TIMSK      TIMSK4
  #define TC16_TIFR       TIFR4
#else
  #error Wrong TC16_NUM (timer 3 and 4 only on ATmega328PB)
#endif

// Interrupt mask/flag bits (ATmega8: common registers for all timers)
#ifdef TC16_TIMSK
  #define TC16_ICIE       (1<<5)        // input capture
  #define TC16_OCIEA      (1<<1)        // compare match A
#else
  #define TC16_TIMSK      TIMSK
  #define TC16_TIFR       TIFR
  #define TC16_ICIE       (1<<TICIE1)
  #define TC16_OCIEA      (1<<OCIE1A)
#endif

// Clock select bits
#if   TC16_PRESC == 1
  #define TC16_CS         1
#elif TC16_PRESC == 8
  #define TC16_CS         2
#elif TC16_PRESC == 64
  #define TC16_CS         3
#elif TC16_PRESC == 256
  #define TC16_CS         4
#elif TC16_PRESC == 1024
  #define TC16_CS         5
#else
  #error Wrong TC16_PRESC
#endif

// ===================================================================================
// TC16 Functions and Macros
// ===================================================================================
void TC16_timer_init(uint16_t n);       // init periodic timer
void TC16_PWM_init(void);               // init 16-bit fast PWM
void TC16_PWM_start(uint8_t ch);        // enable PWM output on channel
void TC16_PWM_stop(uint8_t ch);         // disable PWM output on channel
void TC16_FRQ_init(void);               // init period measurement
void TC16_PW_init(void);                // init pulse-width measurement
void TC16_FRQPW_init(void);             // init period and pulse-width measurement
uint16_t TC16_CAPT_read(void);          // read measured value
uint16_t TC16_PER_read(void);           // read measured period (FRQPW mode)
extern volatile uint8_t TC16_new;       // new value flag

#define TC16_PWM_write(ch,v)  do { if(ch) TC16_OCRB = (v); else TC16_OCRA = (v); } while(0)
#define TC16_PWM_setTOP(v)    TC16_ICR = (v)
#define TC16_CAPT_available() (TC16_new)
#define TC16_CNT_read()       (TC16_TCNT)
#define TC16_CNT_write(n)     TC16_TCNT = (n)

#define TC16_enable()         TC16_TCCRB = (TC16_TCCRB & ~7) | TC16_CS
#define TC16_disable()        TC16_TCCRB &= ~7
#define TC16_INT_enable()     TC16_TIMSK |=  TC16_OCIEA
#define TC16_INT_disable()    TC16_TIMSK &= ~TC16_OCIEA
#define TC16_FLAG_read()      (TC16_TIFR &   TC16_OCIEA)
#define TC16_FLAG_clear()     TC16_TIFR  =   TC16_OCIEA

#ifdef __cplusplus
}
#endif
