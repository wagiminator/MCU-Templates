// ===================================================================================
// Basic GPIO, ADC and CMP Functions for ATtiny13/13A                         * v1.0 *
// ===================================================================================
//
// Pins must be defined as PB0, PB1, .., PB5 - e.g.:
// #define PIN_LED PB0      // LED on pin PB0
//
// PIN functions available:
// ------------------------
// PIN_input(PIN)           set PIN as INPUT (*)
// PIN_output(PIN)          set PIN as OUTPUT
// PIN_pullup(PIN)          enable internal PULLUP resistor on PIN (PIN must be INPUT)
// PIN_pulloff(PIN)         disable internal PULLUP resistor on PIN (*)
//
// PIN_low(PIN)             set PIN output value to LOW (*)
// PIN_high(PIN)            set PIN output value to HIGH
// PIN_toggle(PIN)          toggle PIN output value
// PIN_read(PIN)            read PIN input value
// PIN_write(PIN, val)      write PIN output value (0 = LOW / 1 = HIGH)
//
// PIN_enable(PIN)          enable digital input buffer of PIN (*)
// PIN_disable(PIN)         disable digital input buffer of PIN (for ADC, AIN0, AIN1)
//
// PIN_INT_enable(PIN)      enable pin change interrupt on PIN (PCINT0_vect)
// PIN_INT_falling(PIN)     enable external interrupt on falling edge (PB1 only)
// PIN_INT_rising(PIN)      enable external interrupt on rising edge (PB1 only)
// PIN_INT_change(PIN)      enable external interrupt on both edges (PB1 only)
// PIN_INT_level(PIN)       enable external interrupt on low level (PB1 only)
// PIN_INT_disable(PIN)     disable pin change and external interrupt on PIN (*)
// PIN_FLAG_read(PIN)       read pin change interrupt flag
// PIN_FLAG_clear(PIN)      clear pin change interrupt flag
// INT0_FLAG_read()         read external interrupt flag (INT0, PB1)
// INT0_FLAG_clear()        clear external interrupt flag (INT0, PB1)
//
// PORT functions available:
// -------------------------
// PORTB_input()            set complete PORT as input
// PORTB_output()           set complete PORT as output
// PORTB_low()              set complete PORT output value to LOW
// PORTB_high()             set complete PORT output value to HIGH
// PORTB_write(val)         write PORT output value
// PORTB_toggle()           toggle PORT output value
// PORTB_read()             read PORT input value
// PORTB_dir(val)           write PORT direction register (1 = output)
//
// ADC functions available:
// ------------------------
// ADC_init()               init and enable ADC, 10-bit, single-shot, VCC as reference
// ADC_enable()             enable analog-to-digital converter (ADC)
// ADC_disable()            disable ADC (*)
// ADC_set8bit()            set ADC result to 8 bits (left adjusted, use ADC_read_8bit())
// ADC_set10bit()           set ADC result to 10 bits (*)
// ADC_freerun()            set ADC to free-run (continuous) mode
// ADC_singleshot()         set ADC to single-shot mode (*)
// ADC_trigger(n)           start conversion by trigger n (0: free-run, 1: comparator,
//                          2: INT0, 3: timer 0 compare A, 4: timer 0 overflow,
//                          5: timer 0 compare B, 6: pin change interrupt)
// ADC_slow()               set ADC clock to 50 .. 100kHz (high-impedance sources)
// ADC_medium()             set ADC clock to 100 .. 200kHz (full resolution) (*)
// ADC_fast()               set ADC clock to 400 .. 800kHz (about 8-bit resolution)
//
// ADC_input(PIN)           select PIN as ADC input (PB2, PB3, PB4, PB5)
// ADC_input_channel(n)     select channel n as ADC input (0..3, see notes)
//
// ADC_REF_VCC()            select VCC as ADC reference (*)
// ADC_REF_1V1()            select internal 1.1V reference
//
// ADC_start()              start ADC conversion
// ADC_start_freerun()      set ADC to free-run mode and start conversions
// ADC_read()               sample and read 10-bit ADC value (single-shot mode)
// ADC_read_8bit()          sample and read 8-bit ADC value (8-bit single-shot mode)
// ADC_read_freerun()       wait for and read next 10-bit value (free-run mode)
//
// ADC_isRunning()          check if ADC conversion is running
// ADC_isReady()            check if ADC result is ready to be read
// ADC_FLAG_read()          check if ADC result is ready to be read (alias)
// ADC_FLAG_clear()         clear result ready flag
// ADC_INT_enable()         enable ADC result ready interrupt (ADC_vect)
// ADC_INT_disable()        disable ADC result ready interrupt (*)
//
// CMP (analog comparator) functions available:
// --------------------------------------------
// CMP_enable()             enable comparator (*)
// CMP_disable()            disable comparator
// CMP_POS_AIN0()           set AIN0 (PB0) as non-inverting input (*)
// CMP_POS_VBG()            set internal bandgap reference as non-inverting input
// CMP_NEG_AIN1()           set AIN1 (PB1) as inverting input (*)
// CMP_NEG_ADC(PIN)         set ADC pin as inverting input (disables the ADC)
// CMP_OUT_read()           read comparator output (1: pos > neg)
//
// CMP_INT_mode(n)          set interrupt mode (0: both edges (*), 2: falling, 3: rising)
// CMP_INT_enable()         enable comparator interrupt (ANA_COMP_vect)
// CMP_INT_disable()        disable comparator interrupt (*)
// CMP_FLAG_read()          read comparator interrupt flag
// CMP_FLAG_clear()         clear comparator interrupt flag
//
// Notes:
// ------
// - (*) reset state
// - With constant pin names the macros compile to single sbi/cbi/sbis instructions.
// - PIN_pullup() and PIN_high() set the same bit: on an input it switches the pull-up
//   on, on an output it drives the pin high.
// - PB5 is RESET (if not disabled by fuse), PB3 is the input of an external clock.
// - All pins share one pin change interrupt vector (PCINT0_vect). The external
//   interrupt INT0 (INT0_vect) is on PB1.
// - ADC channels: 0: ADC0 (PB5), 1: ADC1 (PB2), 2: ADC2 (PB4), 3: ADC3 (PB3).
//   Pins used for ADC and CMP should be set with PIN_input() and PIN_disable().
// - The internal 1.1V reference needs some time to settle after switching on.
//   There is no temperature sensor and the bandgap cannot be measured by the ADC.
// - The comparator interrupt mode should only be changed while the interrupt is off.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// ===================================================================================
// PIN Designators: avr-libc defines PB0..PB5 as bit numbers (0..5), they are used
// as pin numbers directly
// ===================================================================================
#define _GPIO_BIT(x)        (1<<((x)&7))

// ===================================================================================
// PIN Functions
// ===================================================================================
#define PIN_input(x)        DDRB  &= ~_GPIO_BIT(x)
#define PIN_output(x)       DDRB  |=  _GPIO_BIT(x)
#define PIN_pullup(x)       PORTB |=  _GPIO_BIT(x)
#define PIN_pulloff(x)      PORTB &= ~_GPIO_BIT(x)
#define PIN_low(x)          PORTB &= ~_GPIO_BIT(x)
#define PIN_high(x)         PORTB |=  _GPIO_BIT(x)
#define PIN_toggle(x)       PINB   =  _GPIO_BIT(x)
#define PIN_read(x)         (PINB &   _GPIO_BIT(x))
#define PIN_write(x, v)     ((v) ? (PIN_high(x)) : (PIN_low(x)))

// Digital input buffer: DIDR0 bit n belongs to pin PBn
#define PIN_enable(x)       DIDR0 &= ~_GPIO_BIT(x)
#define PIN_disable(x)      DIDR0 |=  _GPIO_BIT(x)

// External interrupt INT0 (PB2)
#define _GPIO_EXT(x, m)     do { _Static_assert((x)==PB1,                             \
                                 "external interrupt only on PB1 (INT0)");            \
                                 GIMSK &= ~(1<<INT0);                                 \
                                 MCUCR  = (MCUCR & ~(3<<ISC00)) | ((m)<<ISC00);       \
                                 GIFR   =  (1<<INTF0);                                \
                                 GIMSK |=  (1<<INT0); } while(0)
#define PIN_INT_level(x)    _GPIO_EXT(x, 0)
#define PIN_INT_change(x)   _GPIO_EXT(x, 1)
#define PIN_INT_falling(x)  _GPIO_EXT(x, 2)
#define PIN_INT_rising(x)   _GPIO_EXT(x, 3)
#define INT0_FLAG_read()    (GIFR & (1<<INTF0))
#define INT0_FLAG_clear()   GIFR = (1<<INTF0)

// Pin change interrupts (one vector for all pins)
#define PIN_INT_enable(x)   do { PCMSK |= _GPIO_BIT(x); GIMSK |= (1<<PCIE); } while(0)
#define PIN_INT_disable(x)  do { PCMSK &= ~_GPIO_BIT(x);                              \
                                 if((x)==PB1) GIMSK &= ~(1<<INT0); } while(0)
#define PIN_FLAG_read(x)    (GIFR & (1<<PCIF))
#define PIN_FLAG_clear(x)   GIFR = (1<<PCIF)

// ===================================================================================
// PORT Functions
// ===================================================================================
#define PORTB_input()       DDRB  = 0x00
#define PORTB_output()      DDRB  = 0x3f
#define PORTB_low()         PORTB = 0x00
#define PORTB_high()        PORTB = 0x3f
#define PORTB_write(v)      PORTB = (v)
#define PORTB_toggle()      PINB  = 0x3f
#define PORTB_read()        (PINB)
#define PORTB_dir(v)        DDRB  = (v)

// ===================================================================================
// ADC Functions
// ===================================================================================

// ADC prescaler (ADPS) for an ADC clock of 100 .. 200kHz
#if   F_CPU > 12800000
  #define ADC_PRESC         7           // divide by 128
#elif F_CPU >  6400000
  #define ADC_PRESC         6           // divide by 64
#elif F_CPU >  3200000
  #define ADC_PRESC         5           // divide by 32
#elif F_CPU >  1600000
  #define ADC_PRESC         4           // divide by 16
#elif F_CPU >   800000
  #define ADC_PRESC         3           // divide by 8
#elif F_CPU >   400000
  #define ADC_PRESC         2           // divide by 4
#else
  #define ADC_PRESC         1           // divide by 2
#endif

#define _ADC_setPRESC(n)    ADCSRA = (ADCSRA & ~((1<<ADIF) | 7)) | (n)
#define ADC_slow()          _ADC_setPRESC(ADC_PRESC < 7 ? ADC_PRESC + 1 : 7)
#define ADC_medium()        _ADC_setPRESC(ADC_PRESC)
#define ADC_fast()          _ADC_setPRESC(ADC_PRESC > 3 ? ADC_PRESC - 2 : 1)

#define ADC_enable()        ADCSRA  = (ADCSRA & ~(1<<ADIF)) | (1<<ADEN)
#define ADC_disable()       ADCSRA &= ~((1<<ADEN) | (1<<ADIF))
#define ADC_set8bit()       ADMUX  |=  (1<<ADLAR)
#define ADC_set10bit()      ADMUX  &= ~(1<<ADLAR)
#define ADC_start()         ADCSRA  = (ADCSRA & ~(1<<ADIF)) | (1<<ADSC)
#define ADC_isRunning()     (ADCSRA &  (1<<ADSC))
#define ADC_isReady()       (ADCSRA &  (1<<ADIF))
#define ADC_FLAG_read()     (ADCSRA &  (1<<ADIF))
#define ADC_FLAG_clear()    ADCSRA |=  (1<<ADIF)
#define ADC_INT_enable()    ADCSRA  = (ADCSRA & ~(1<<ADIF)) | (1<<ADIE)
#define ADC_INT_disable()   ADCSRA &= ~((1<<ADIE) | (1<<ADIF))

#define ADC_trigger(n)      do { ADCSRB = (ADCSRB & ~7) | ((n) & 7);                  \
                                 ADCSRA = (ADCSRA & ~(1<<ADIF)) | (1<<ADATE); } while(0)
#define ADC_freerun()       ADC_trigger(0)
#define ADC_singleshot()    ADCSRA &= ~((1<<ADATE) | (1<<ADIF))
#define ADC_start_freerun() do { ADC_freerun(); ADC_FLAG_clear(); ADC_start(); } while(0)

// References (REFS0 = 0: VCC, 1: internal 1.1V)
#define ADC_REF_VCC()       ADMUX &= ~(1<<REFS0)
#define ADC_REF_1V1()       ADMUX |=  (1<<REFS0)

// Inputs: PB5 -> ADC0, PB2 -> ADC1, PB4 -> ADC2, PB3 -> ADC3
#define _ADC_CH(x)          ((x)==PB5 ? 0 : (x)==PB2 ? 1 : (x)==PB4 ? 2 : 3)
#define ADC_input_channel(n) ADMUX = (ADMUX & 0xfc) | ((n) & 0x03)
#define ADC_input(PIN)      ADC_input_channel(_ADC_CH(PIN))

// ADC init: 10-bit, single-shot, VCC as reference, ADC clock 100 .. 200kHz
static inline void ADC_init(void) {
  ADMUX  = 0;                                 // VCC as reference, channel 0
  ADCSRA = (1<<ADEN) | ADC_PRESC;             // enable ADC, set prescaler
}

// ADC sample and read (10-bit, single-shot mode)
static inline uint16_t ADC_read(void) {
  ADC_start();                                // start conversion
  while(ADCSRA & (1<<ADSC));                  // wait until conversion is complete
  return ADC;                                 // return sample value
}

// ADC sample and read (8-bit, single-shot mode, ADC_set8bit() before)
static inline uint8_t ADC_read_8bit(void) {
  ADC_start();                                // start conversion
  while(ADCSRA & (1<<ADSC));                  // wait until conversion is complete
  return ADCH;                                // return high byte of sample value
}

// ADC read next value (free-run mode, must be started first)
static inline uint16_t ADC_read_freerun(void) {
  while(~ADCSRA & (1<<ADIF));                 // wait until conversion is complete
  ADC_FLAG_clear();                           // clear flag
  return ADC;                                 // return sample value
}

// ===================================================================================
// CMP (Analog Comparator) Functions
// ===================================================================================
#define _CMP_set(m, v)      ACSR = (ACSR & ~((m) | (1<<ACI))) | (v)

#define CMP_enable()        _CMP_set(1<<ACD, 0)
#define CMP_disable()       _CMP_set(1<<ACD | 1<<ACIE, 1<<ACD)
#define CMP_POS_AIN0()      _CMP_set(1<<ACBG, 0)
#define CMP_POS_VBG()       _CMP_set(1<<ACBG, 1<<ACBG)
#define CMP_NEG_AIN1()      ADCSRB &= ~(1<<ACME)
#define CMP_NEG_ADC(PIN)    do { ADC_disable(); ADCSRB |= (1<<ACME);                  \
                                 ADC_input(PIN); } while(0)
#define CMP_OUT_read()      ((ACSR & (1<<ACO)) >> ACO)

#define CMP_INT_mode(n)     _CMP_set(3<<ACIS0, ((n) & 3)<<ACIS0)
#define CMP_INT_enable()    _CMP_set(1<<ACIE, 1<<ACIE)
#define CMP_INT_disable()   _CMP_set(1<<ACIE, 0)
#define CMP_FLAG_read()     (ACSR &  (1<<ACI))
#define CMP_FLAG_clear()    ACSR |=  (1<<ACI)

#ifdef __cplusplus
}
#endif
