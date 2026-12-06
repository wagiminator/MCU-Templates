// ===================================================================================
// High-Speed Timer/Counter 1 (TC1) Functions for ATtiny25/45/85              * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// TC1_timer_init(n)        init periodic timer with period n timer ticks (1..256, CTC)
// TC1_PWM_init()           init 8-bit PWM with TOP = TC1_PWM_TOP (outputs off)
// TC1_PWM_start(ch)        enable PWM output on channel ch (0: OC1A, 1: OC1B)
// TC1_PWM_stop(ch)         disable PWM output on channel ch (pins are set LOW)
// TC1_PWM_write(ch,v)      set duty cycle of channel ch (0 .. TOP)
// TC1_PWM_setTOP(v)        set TOP value, PWM frequency = F_TC1 / (TOP + 1)
// TC1_DT_set(ch,r,f)       set dead time of channel ch: r: delay of the rising edge of
//                          OC1x, f: delay of the rising edge of /OC1x (0..15 DT ticks)
// TC1_CNT_read()           read counter value
// TC1_CNT_write(n)         write counter value
//
// TC1_enable()             enable timer (start clock with prescaler)
// TC1_disable()            disable timer (stop clock)
// TC1_INT_enable()         enable compare match A interrupt (TIM1_COMPA_vect)
// TC1_INT_disable()        disable compare match A interrupt
// TC1_FLAG_read()          read compare match A interrupt flag
// TC1_FLAG_clear()         clear compare match A interrupt flag
//
// Timer pins:
// -----------
// Channel     0     1
// OC1x       PB1   PB4
// /OC1x      PB0   PB3   (complementary outputs, TC1_PWM_COMP = 1)
//
// Notes:
// ------
// - The timer clock is F_TC1 = F_PCK / TC1_PRESC. F_PCK is the system clock
//   (TC1_CLK = 0), the 64MHz PLL clock (TC1_CLK = 1) or the 32MHz PLL clock in
//   low-speed mode (TC1_CLK = 2, needed below 2.7V). The PLL runs from the internal
//   8MHz RC oscillator (not with a crystal).
// - With TC1_PWM_COMP = 1 both pins of a channel are outputs: OC1x is the PWM signal,
//   /OC1x the inverted signal. The dead time generator delays the rising edges by
//   r and f dead time ticks (F_PCK / TC1_DT_PRESC), e.g. for half bridges.
// - The PWM is always 8 bits wide (TOP = OCR1C), a duty cycle of 0 gives a short
//   pulse, a duty cycle of TOP or higher a constant HIGH level.
// - Silicon erratum of older chip revisions (ATtiny25/45/85 rev B-C): OC1B only works
//   if COM1A is set to the same mode as COM1B. TC1_OC1B_FIX = 1 does this for
//   channel 1. If channel 0 is not used, OC1A then drives PB1 (non-PWM mode), so PB1
//   cannot be used as an output.
// - In timer mode, the compare match A interrupt is triggered once per period.
// - The pwm and millis libraries also use timer 1.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// ===================================================================================
// TC1 Parameters
// ===================================================================================
#define TC1_CLK           1             // clock: 0: system clock, 1: PLL 64MHz, 2: 32MHz
#define TC1_PRESC         1             // prescaler (1, 2, 4, 8, ..., 16384)
#define TC1_PWM_TOP       0xFF          // default PWM TOP value
#define TC1_PWM_COMP      0             // 1: complementary outputs with dead time
#define TC1_DT_PRESC      1             // dead time prescaler (1, 2, 4, 8)
#define TC1_OC1B_FIX      0             // 1: workaround for OC1B erratum (see notes)

// ===================================================================================
// TC1 Functions and Macros
// ===================================================================================
#define TC1_CS            (__builtin_ctzl(TC1_PRESC) + 1)   // clock select bits
#define TC1_COM           (TC1_PWM_COMP ? 1 : 2)            // output mode (COM1x)

#define TC1_enable()      TCCR1 = (TCCR1 & 0xf0) | TC1_CS
#define TC1_disable()     TCCR1 &= 0xf0
#define TC1_CNT_read()    (TCNT1)
#define TC1_CNT_write(n)  TCNT1 = (n)
#define TC1_PWM_setTOP(v) OCR1C = (v)
#define TC1_DT_set(ch,r,f) do { if(ch) DT1B = ((r)<<4) | (f);                           \
                                else   DT1A = ((r)<<4) | (f); } while(0)
#define TC1_PWM_write(ch,v) do { if(ch) OCR1B = (v); else OCR1A = (v); } while(0)

#define TC1_INT_enable()  TIMSK |=  (1<<OCIE1A)
#define TC1_INT_disable() TIMSK &= ~(1<<OCIE1A)
#define TC1_FLAG_read()   (TIFR  &  (1<<OCF1A))
#define TC1_FLAG_clear()  TIFR   =  (1<<OCF1A)

void TC1_timer_init(uint16_t n);        // init periodic timer
void TC1_PWM_init(void);                // init PWM (outputs off)

// Enable PWM output on channel (0: OC1A, 1: OC1B)
static inline void TC1_PWM_start(uint8_t ch) {
  if(ch) {
    GTCCR |= (1<<PWM1B) | (TC1_COM<<COM1B0);      // PWM on channel B
    if(TC1_OC1B_FIX) TCCR1 |= (TC1_COM<<COM1A0);  // same mode on A (erratum)
    PIN_output(PB4);
    if(TC1_PWM_COMP) PIN_output(PB3);
  }
  else {
    TCCR1 |= (1<<PWM1A) | (TC1_COM<<COM1A0);      // PWM on channel A
    PIN_output(PB1);
    if(TC1_PWM_COMP) PIN_output(PB0);
  }
}

// Disable PWM output on channel, set pins LOW
static inline void TC1_PWM_stop(uint8_t ch) {
  if(ch) {
    GTCCR &= ~((1<<PWM1B) | (3<<COM1B0));         // disconnect channel B
    if(TC1_OC1B_FIX && !(TCCR1 & (1<<PWM1A))) TCCR1 &= ~(3<<COM1A0);
    PIN_low(PB4);
    if(TC1_PWM_COMP) PIN_low(PB3);
  }
  else {
    TCCR1 &= ~((1<<PWM1A) | (3<<COM1A0));         // disconnect channel A
    PIN_low(PB1);
    if(TC1_PWM_COMP) PIN_low(PB0);
  }
}

#ifdef __cplusplus
}
#endif
