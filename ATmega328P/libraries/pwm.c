// ===================================================================================
// 8-bit PWM Functions using Timer 0, 1 and 2 for ATmega8/48/88/168/328       * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "pwm.h"
#include "gpio.h"

// Clock select bits for timer 0/1 (prescaler 1, 8, 64, 256, 1024)
#if   PWM_PRESC == 1
  #define PWM_CS          1
  #define PWM_CS2         1             // timer 2 has more prescalers
#elif PWM_PRESC == 8
  #define PWM_CS          2
  #define PWM_CS2         2
#elif PWM_PRESC == 64
  #define PWM_CS          3
  #define PWM_CS2         4
#elif PWM_PRESC == 256
  #define PWM_CS          4
  #define PWM_CS2         6
#elif PWM_PRESC == 1024
  #define PWM_CS          5
  #define PWM_CS2         7
#else
  #error Wrong PWM_PRESC
#endif

// Waveform generation mode bits (8-bit fast PWM or phase-correct PWM)
#if PWM_MODE == 0
  #define PWM_WGM8        3             // timer 0/2: WGMx1, WGMx0
  #define PWM_WGM1A       1             // timer 1: WGM10 (TCCR1A)
  #define PWM_WGM1B       (1<<WGM12)    // timer 1: WGM12 (TCCR1B)
#else
  #define PWM_WGM8        1
  #define PWM_WGM1A       1
  #define PWM_WGM1B       0
#endif

// Valid channels (ATmega8: 2, 3, 4)
#if defined(TCCR2)
  #define PWM_ATMEGA8     1
  #define PWM_invalid(ch) ((ch) < 2 || (ch) > 4)
#else
  #define PWM_invalid(ch) ((ch) > 5)
#endif

// Output pins of the channels
static const uint8_t PWM_pins[] = { PD6, PD5, PB1, PB2, PB3, PD3 };

// Init and start PWM timers
void PWM_init(void) {
  #if PWM_TIM0 > 0 && !defined(PWM_ATMEGA8)
  TCCR0A = PWM_WGM8;                            // 8-bit PWM, outputs off
  TCCR0B = PWM_CS;                              // start timer
  #endif
  #if PWM_TIM1 > 0
  TCCR1A = PWM_WGM1A;                           // 8-bit PWM, outputs off
  TCCR1B = PWM_WGM1B | PWM_CS;                  // start timer
  #endif
  #if PWM_TIM2 > 0
    #ifdef PWM_ATMEGA8
    TCCR2  = (PWM_WGM8 & 1) << WGM20 | (PWM_WGM8 >> 1) << WGM21 | PWM_CS2;
    #else
    TCCR2A = PWM_WGM8;                          // 8-bit PWM, outputs off
    TCCR2B = PWM_CS2;                           // start timer
    #endif
  #endif
}

// Control register and output bit (COMxx1) of a channel
static volatile uint8_t* PWM_ctrl(uint8_t ch, uint8_t* bit) {
  *bit = (ch & 1) ? (1<<5) : (1<<7);            // COMxB1 or COMxA1
  switch(ch >> 1) {
    #ifndef PWM_ATMEGA8
    case 0:  return &TCCR0A;
    case 1:  return &TCCR1A;
    default: return &TCCR2A;
    #else
    case 1:  return &TCCR1A;
    default: *bit = (1<<COM21); return &TCCR2;  // OC2 (channel 4)
    #endif
  }
}

// Enable PWM output on channel
void PWM_start(uint8_t ch) {
  uint8_t bit;
  if(PWM_invalid(ch)) return;
  *PWM_ctrl(ch, &bit) |= bit;                   // connect output (non-inverting)
  PIN_output(PWM_pins[ch]);
}

// Disable PWM output on channel
void PWM_stop(uint8_t ch) {
  uint8_t bit;
  if(PWM_invalid(ch)) return;
  *PWM_ctrl(ch, &bit) &= ~bit;                  // disconnect output
  PIN_low(PWM_pins[ch]);
}

// Set duty cycle of channel
void PWM_write(uint8_t ch, uint8_t v) {
  switch(ch) {
    #ifndef PWM_ATMEGA8
    case 0:  OCR0A = v; break;
    case 1:  OCR0B = v; break;
    case 4:  OCR2A = v; break;
    case 5:  OCR2B = v; break;
    #else
    case 4:  OCR2  = v; break;
    #endif
    case 2:  OCR1A = v; break;
    case 3:  OCR1B = v; break;
    default: break;
  }
}
