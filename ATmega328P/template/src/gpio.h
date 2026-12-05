// ===================================================================================
// Basic GPIO, ADC and CMP Functions for ATmega8/48/88/168/328 (A/P/PA/PB)    * v1.0 *
// ===================================================================================
//
// Pins must be defined as PB0, PB1, .., PD7 (PE0..PE3 on PB devices) - e.g.:
// #define PIN_LED PB5      // LED on pin PB5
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
// PIN_enable(PIN)          enable digital input buffer of analog PIN (*)
// PIN_disable(PIN)         disable digital input buffer of analog PIN (ADC, AIN0, AIN1)
//
// PIN_INT_enable(PIN)      enable pin change interrupt on PIN (any pin, not ATmega8)
// PIN_INT_falling(PIN)     enable external interrupt on falling edge (PD2, PD3 only)
// PIN_INT_rising(PIN)      enable external interrupt on rising edge (PD2, PD3 only)
// PIN_INT_change(PIN)      enable external interrupt on both edges (PD2, PD3 only)
// PIN_INT_level(PIN)       enable external interrupt on low level (PD2, PD3 only)
// PIN_INT_disable(PIN)     disable pin change and external interrupt on PIN (*)
// PIN_FLAG_read(PIN)       read interrupt flag (PD2/PD3: external, else pin change)
// PIN_FLAG_clear(PIN)      clear interrupt flag (PD2/PD3: external, else pin change)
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
// PORTC_...(), PORTD_...() and PORTE_...() (PB devices) accordingly.
//
// ADC functions available:
// ------------------------
// ADC_init()               init and enable ADC, 10-bit, single-shot, AVCC as reference
// ADC_enable()             enable analog-to-digital converter (ADC)
// ADC_disable()            disable ADC (*)
// ADC_set8bit()            set ADC result to 8 bits (left adjusted, use ADC_read_8bit())
// ADC_set10bit()           set ADC result to 10 bits (*)
// ADC_freerun()            set ADC to free-run (continuous) mode
// ADC_singleshot()         set ADC to single-shot mode (*)
// ADC_trigger(n)           start conversion by trigger n (0: free-run, 1: comparator,
//                          2: INT0, 3: timer 0 compare A, 4: timer 0 overflow, 5: timer 1
//                          compare B, 6: timer 1 overflow, 7: timer 1 capture; not ATmega8)
// ADC_slow()               set ADC clock to 50 .. 100kHz (high-impedance sources)
// ADC_medium()             set ADC clock to 100 .. 200kHz (full resolution) (*)
// ADC_fast()               set ADC clock to 400 .. 800kHz (about 8-bit resolution)
//
// ADC_input(PIN)           select PIN as ADC input (PC0..PC5, PE2/PE3 on PB devices)
// ADC_input_channel(n)     select channel n as ADC input (0..7: ADC0..ADC7)
// ADC_input_TEMP()         select internal temperature sensor as ADC input (not ATmega8)
// ADC_input_VBG()          select internal bandgap reference as ADC input
// ADC_input_GND()          select ground as ADC input
//
// ADC_REF_AVCC()           select AVCC as ADC reference
// ADC_REF_EXT()            select external reference on pin AREF (*)
// ADC_REF_INT()            select internal reference (1.1V, ATmega8: 2.56V)
// ADC_REF_1V1()            select internal 1.1V reference (not ATmega8)
// ADC_REF_2V56()           select internal 2.56V reference (ATmega8 only)
//
// ADC_start()              start ADC conversion
// ADC_start_freerun()      set ADC to free-run mode and start conversions
// ADC_read()               sample and read 10-bit ADC value (single-shot mode)
// ADC_read_8bit()          sample and read 8-bit ADC value (8-bit single-shot mode)
// ADC_read_freerun()       wait for and read next 10-bit value (free-run mode)
// ADC_read_VDD()           sample and read supply voltage (AVCC) in mV
// ADC_read_TEMP()          sample and read chip temperature in °C (not ATmega8)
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
// CMP_POS_AIN0()           set AIN0 (PD6) as non-inverting input (*)
// CMP_POS_VBG()            set internal bandgap reference as non-inverting input
// CMP_NEG_AIN1()           set AIN1 (PD7) as inverting input (*)
// CMP_NEG_ADC(PIN)         set ADC pin as inverting input (disables the ADC)
// CMP_OUT_read()           read comparator output (1: pos > neg)
// CMP_OUT_enable()         enable comparator output on pin PE0 (PB devices only)
// CMP_OUT_disable()        disable comparator output on pin PE0 (PB devices only) (*)
// CMP_ICP_enable()         connect comparator output to input capture of timer 1
// CMP_ICP_disable()        disconnect comparator from timer 1 (*)
//
// CMP_INT_mode(n)          set interrupt mode (0: both edges (*), 2: falling, 3: rising)
// CMP_INT_enable()         enable comparator interrupt (ANALOG_COMP_vect)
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
// - PB6/PB7 are used by the crystal, PC6 is RESET (if not disabled by fuse).
// - Pin change interrupt vectors: PCINT0_vect (PORTB), PCINT1_vect (PORTC),
//   PCINT2_vect (PORTD), PCINT3_vect (PORTE). External interrupts: INT0_vect (PD2),
//   INT1_vect (PD3). The ATmega8 has no pin change interrupts.
// - On the ATmega8, PIN_toggle() reads and writes the port (not atomic).
// - ADC6/ADC7 are analog-only inputs on the 32-pin packages (TQFP, QFN), on the PB
//   devices they are on PE2/PE3. Pins used for ADC and CMP should be set with
//   PIN_input() and PIN_disable() beforehand.
// - The internal references need about 1ms to settle after switching on (more with a
//   capacitor on AREF). ADC_read_VDD() and ADC_read_TEMP() wait for this, they
//   restore the reference and input settings afterwards.
// - ADC_read_TEMP() uses the typical values of the datasheet (242mV at -45°C, 314mV
//   at 25°C, 380mV at 85°C), the accuracy is about +/-10°C without calibration.
// - The comparator interrupt mode should only be changed while the interrupt is off.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// ===================================================================================
// Enumerate PIN Designators (use these designators to define pins)
// ===================================================================================
// avr-libc defines PB0..PE7 as bit numbers (0..7); they are replaced by pin numbers
#undef PB0
#undef PB1
#undef PB2
#undef PB3
#undef PB4
#undef PB5
#undef PB6
#undef PB7
#undef PC0
#undef PC1
#undef PC2
#undef PC3
#undef PC4
#undef PC5
#undef PC6
#undef PC7
#undef PD0
#undef PD1
#undef PD2
#undef PD3
#undef PD4
#undef PD5
#undef PD6
#undef PD7
#undef PE0
#undef PE1
#undef PE2
#undef PE3
#undef PE4
#undef PE5
#undef PE6
#undef PE7

enum { PB0, PB1, PB2, PB3, PB4, PB5, PB6, PB7,
       PC0, PC1, PC2, PC3, PC4, PC5, PC6, PC7,
       PD0, PD1, PD2, PD3, PD4, PD5, PD6, PD7,
       PE0, PE1, PE2, PE3, PE4, PE5, PE6, PE7 };

// Port registers: PINx, DDRx and PORTx follow each other for B, C, D (and E). On the
// ATmega8 the ports are in descending order.
#ifdef MCUCSR
  #define _GPIO_STEP          (-3)      // ATmega8
#else
  #define _GPIO_STEP          3
#endif
#define _GPIO_PIN(x)        (&PINB )[((x)>>3)*_GPIO_STEP]
#define _GPIO_DDR(x)        (&DDRB )[((x)>>3)*_GPIO_STEP]
#define _GPIO_PORT(x)       (&PORTB)[((x)>>3)*_GPIO_STEP]
#define _GPIO_BIT(x)        (1<<((x)&7))

// ===================================================================================
// PIN Functions
// ===================================================================================
#define PIN_input(x)        _GPIO_DDR(x)  &= ~_GPIO_BIT(x)
#define PIN_output(x)       _GPIO_DDR(x)  |=  _GPIO_BIT(x)
#define PIN_pullup(x)       _GPIO_PORT(x) |=  _GPIO_BIT(x)
#define PIN_pulloff(x)      _GPIO_PORT(x) &= ~_GPIO_BIT(x)
#define PIN_low(x)          _GPIO_PORT(x) &= ~_GPIO_BIT(x)
#define PIN_high(x)         _GPIO_PORT(x) |=  _GPIO_BIT(x)
#define PIN_read(x)         (_GPIO_PIN(x) &   _GPIO_BIT(x))
#define PIN_write(x, v)     ((v) ? (PIN_high(x)) : (PIN_low(x)))
#ifdef MCUCSR
  #define PIN_toggle(x)     _GPIO_PORT(x) ^=  _GPIO_BIT(x)
#else
  #define PIN_toggle(x)     _GPIO_PIN(x)   =  _GPIO_BIT(x)
#endif

// Digital input buffer of analog pins (DIDR0: ADC0..ADC7, DIDR1: AIN0/AIN1)
#ifdef DIDR0
  #ifdef PORTE
    #define _GPIO_DIDR(x, op) ( ((x)>=PC0 && (x)<=PC5) ? (DIDR0 op (1<<((x)-PC0))) :        \
                                ((x)==PE2 || (x)==PE3) ? (DIDR0 op (1<<((x)-PE2+6))) :     \
                                ((x)==PD6 || (x)==PD7) ? (DIDR1 op (1<<((x)-PD6))) : 0 )
  #else
    #define _GPIO_DIDR(x, op) ( ((x)>=PC0 && (x)<=PC5) ? (DIDR0 op (1<<((x)-PC0))) :        \
                                ((x)==PD6 || (x)==PD7) ? (DIDR1 op (1<<((x)-PD6))) : 0 )
  #endif
  #define PIN_enable(x)     (void)_GPIO_DIDR(x, &= ~)
  #define PIN_disable(x)    (void)_GPIO_DIDR(x, |=)
#else
  #define PIN_enable(x)                 // ATmega8: no digital input disable
  #define PIN_disable(x)
#endif

// External interrupts INT0 (PD2) and INT1 (PD3)
#ifdef EICRA
  #define _GPIO_ISC         EICRA       // interrupt sense control
  #define _GPIO_EIMSK       EIMSK       // interrupt mask
  #define _GPIO_EIFR        EIFR        // interrupt flags
  #define _GPIO_EIBIT(x)    (1<<((x)&1))  // PD2: bit 0, PD3: bit 1
#else
  #define _GPIO_ISC         MCUCR       // ATmega8
  #define _GPIO_EIMSK       GICR
  #define _GPIO_EIFR        GIFR
  #define _GPIO_EIBIT(x)    (1<<(((x)&1)+6))
#endif

#define _GPIO_EXT(x, m)     do { _Static_assert((x)==PD2 || (x)==PD3,                \
                                 "external interrupts only on PD2 (INT0) and PD3 (INT1)"); \
                                 _GPIO_EIMSK &= ~_GPIO_EIBIT(x);                     \
                                 _GPIO_ISC = (_GPIO_ISC & ~(3<<(((x)&1)*2)))        \
                                           | ((m)<<(((x)&1)*2));                    \
                                 _GPIO_EIFR  =  _GPIO_EIBIT(x);                      \
                                 _GPIO_EIMSK |= _GPIO_EIBIT(x); } while(0)
#define PIN_INT_level(x)    _GPIO_EXT(x, 0)
#define PIN_INT_change(x)   _GPIO_EXT(x, 1)
#define PIN_INT_falling(x)  _GPIO_EXT(x, 2)
#define PIN_INT_rising(x)   _GPIO_EXT(x, 3)

// Pin change interrupts (PCMSK0..PCMSK2 follow each other, PCMSK3 on PB devices)
#ifdef PCICR
  #ifdef PCMSK3
    #define _GPIO_PCMSK(x)  (*(((x)>>3) == 3 ? &PCMSK3 : &(&PCMSK0)[(x)>>3]))
  #else
    #define _GPIO_PCMSK(x)  (&PCMSK0)[(x)>>3]
  #endif
  #define PIN_INT_enable(x) do { _GPIO_PCMSK(x) |= _GPIO_BIT(x);                     \
                                 PCICR |= 1<<((x)>>3); } while(0)
  #define PIN_INT_disable(x) do { _GPIO_PCMSK(x) &= ~_GPIO_BIT(x);                   \
                                 if((x)==PD2 || (x)==PD3) _GPIO_EIMSK &= ~_GPIO_EIBIT(x); \
                               } while(0)
  #define PIN_FLAG_read(x)  (((x)==PD2 || (x)==PD3) ? (_GPIO_EIFR & _GPIO_EIBIT(x))   \
                                                    : (PCIFR & (1<<((x)>>3))))
  #define PIN_FLAG_clear(x) do { if((x)==PD2 || (x)==PD3) _GPIO_EIFR = _GPIO_EIBIT(x); \
                                 else PCIFR = 1<<((x)>>3); } while(0)
#else
  #define PIN_INT_disable(x) do { if((x)==PD2 || (x)==PD3) _GPIO_EIMSK &= ~_GPIO_EIBIT(x); \
                               } while(0)
  #define PIN_FLAG_read(x)  (((x)==PD2 || (x)==PD3) ? (_GPIO_EIFR & _GPIO_EIBIT(x)) : 0)
  #define PIN_FLAG_clear(x) do { if((x)==PD2 || (x)==PD3) _GPIO_EIFR = _GPIO_EIBIT(x); \
                               } while(0)
#endif

// ===================================================================================
// PORT Functions
// ===================================================================================
#ifdef MCUCSR
  #define _GPIO_PORT_TOGGLE(p) PORT##p ^= 0xff
#else
  #define _GPIO_PORT_TOGGLE(p) PIN##p   = 0xff
#endif

#define PORTB_input()       DDRB  = 0x00
#define PORTB_output()      DDRB  = 0xff
#define PORTB_low()         PORTB = 0x00
#define PORTB_high()        PORTB = 0xff
#define PORTB_write(v)      PORTB = (v)
#define PORTB_toggle()      _GPIO_PORT_TOGGLE(B)
#define PORTB_read()        (PINB)
#define PORTB_dir(v)        DDRB  = (v)

#define PORTC_input()       DDRC  = 0x00
#define PORTC_output()      DDRC  = 0xff
#define PORTC_low()         PORTC = 0x00
#define PORTC_high()        PORTC = 0xff
#define PORTC_write(v)      PORTC = (v)
#define PORTC_toggle()      _GPIO_PORT_TOGGLE(C)
#define PORTC_read()        (PINC)
#define PORTC_dir(v)        DDRC  = (v)

#define PORTD_input()       DDRD  = 0x00
#define PORTD_output()      DDRD  = 0xff
#define PORTD_low()         PORTD = 0x00
#define PORTD_high()        PORTD = 0xff
#define PORTD_write(v)      PORTD = (v)
#define PORTD_toggle()      _GPIO_PORT_TOGGLE(D)
#define PORTD_read()        (PIND)
#define PORTD_dir(v)        DDRD  = (v)

#ifdef PORTE
  #define PORTE_input()     DDRE  = 0x00
  #define PORTE_output()    DDRE  = 0x0f
  #define PORTE_low()       PORTE = 0x00
  #define PORTE_high()      PORTE = 0x0f
  #define PORTE_write(v)    PORTE = (v)
  #define PORTE_toggle()    _GPIO_PORT_TOGGLE(E)
  #define PORTE_read()      (PINE)
  #define PORTE_dir(v)      DDRE  = (v)
#endif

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

#ifdef ADATE
  #define ADC_trigger(n)    do { ADCSRB = (ADCSRB & ~7) | ((n) & 7);                   \
                                 ADCSRA = (ADCSRA & ~(1<<ADIF)) | (1<<ADATE); } while(0)
  #define ADC_freerun()     ADC_trigger(0)
  #define ADC_singleshot()  ADCSRA &= ~((1<<ADATE) | (1<<ADIF))
#else
  #define ADC_freerun()     ADCSRA  = (ADCSRA & ~(1<<ADIF)) | (1<<ADFR)    // ATmega8
  #define ADC_singleshot()  ADCSRA &= ~((1<<ADFR) | (1<<ADIF))
#endif
#define ADC_start_freerun() do { ADC_freerun(); ADC_FLAG_clear(); ADC_start(); } while(0)

#define ADC_REF_EXT()       ADMUX  &= ~((1<<REFS1) | (1<<REFS0))
#define ADC_REF_AVCC()      ADMUX   = (ADMUX & ~(1<<REFS1)) | (1<<REFS0)
#define ADC_REF_INT()       ADMUX  |=  (1<<REFS1) | (1<<REFS0)
#ifdef MCUCSR
  #define ADC_REF_2V56()    ADC_REF_INT()                   // ATmega8
  #define ADC_VBG_MV        1300        // nominal bandgap voltage in mV
#else
  #define ADC_REF_1V1()     ADC_REF_INT()
  #define ADC_VBG_MV        1100        // nominal bandgap voltage in mV
#endif

#define ADC_input_channel(n) ADMUX = (ADMUX & 0xf0) | ((n) & 0x0f)
#ifdef PORTE
  #define ADC_input(PIN)    ADC_input_channel((PIN) >= PE2 ? (PIN) - PE2 + 6 : (PIN) - PC0)
#else
  #define ADC_input(PIN)    ADC_input_channel((PIN) - PC0)
#endif
#ifndef MCUCSR
  #define ADC_input_TEMP()  ADC_input_channel(8)
#endif
#define ADC_input_VBG()     ADC_input_channel(14)
#define ADC_input_GND()     ADC_input_channel(15)

// ADC init: 10-bit, single-shot, AVCC as reference, ADC clock 100 .. 200kHz
static inline void ADC_init(void) {
  ADMUX  = (1<<REFS0);                        // AVCC as reference, channel 0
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

// Sample and read supply voltage (AVCC) in millivolts (nominal bandgap voltage)
static inline uint16_t ADC_read_VDD(void) {
  uint16_t raw = 0;
  uint8_t admux = ADMUX;                      // save settings
  ADMUX = (1<<REFS0) | 14;                    // AVCC as reference, bandgap as input
  DLY_ms(1);                                  // time for the bandgap to settle
  ADC_read();                                 // discard first sample
  for(uint8_t i=8; i; i--) raw += ADC_read(); // sum of 8 samples
  ADMUX = admux;                              // restore settings
  if(!raw) return 0xffff;                     // prevent division by zero
  return (ADC_VBG_MV * 1024UL * 8) / raw;     // VDD = VBG * 1024 / ADC
}

// Sample and read chip temperature in degrees Celsius (typical values)
#ifndef MCUCSR
static inline int16_t ADC_read_TEMP(void) {
  uint16_t raw = 0;
  uint8_t admux = ADMUX;                      // save settings
  ADMUX = (1<<REFS1) | (1<<REFS0) | 8;        // 1.1V as reference, temp sensor as input
  DLY_ms(25);                                 // time for the reference to settle
  ADC_read();                                 // discard first sample
  for(uint8_t i=8; i; i--) raw += ADC_read(); // sum of 8 samples
  ADMUX = admux;                              // restore settings
  return (int16_t)((raw + 4) >> 3) - 267;     // typical: 314mV (ADC 292) at 25°C,
}                                             // about 1°C per LSB
#endif

// ===================================================================================
// CMP (Analog Comparator) Functions
// ===================================================================================
#ifdef SFIOR
  #define _CMP_ACME_REG     SFIOR       // ATmega8
#else
  #define _CMP_ACME_REG     ADCSRB
#endif

#define _CMP_set(m, v)      ACSR = (ACSR & ~((m) | (1<<ACI))) | (v)

#define CMP_enable()        _CMP_set(1<<ACD, 0)
#define CMP_disable()       _CMP_set(1<<ACD | 1<<ACIE, 1<<ACD)
#define CMP_POS_AIN0()      _CMP_set(1<<ACBG, 0)
#define CMP_POS_VBG()       _CMP_set(1<<ACBG, 1<<ACBG)
#define CMP_NEG_AIN1()      _CMP_ACME_REG &= ~(1<<ACME)
#define CMP_NEG_ADC(PIN)    do { ADC_disable(); _CMP_ACME_REG |= (1<<ACME);            \
                                 ADC_input(PIN); } while(0)
#define CMP_OUT_read()      ((ACSR & (1<<ACO)) >> ACO)
#ifdef ACSRB
  #define CMP_OUT_enable()  do { DDRE |= (1<<0); ACSRB |= (1<<ACOE); } while(0)
  #define CMP_OUT_disable() ACSRB &= ~(1<<ACOE)
#endif
#define CMP_ICP_enable()    _CMP_set(1<<ACIC, 1<<ACIC)
#define CMP_ICP_disable()   _CMP_set(1<<ACIC, 0)

#define CMP_INT_mode(n)     _CMP_set(3<<ACIS0, ((n) & 3)<<ACIS0)
#define CMP_INT_enable()    _CMP_set(1<<ACIE, 1<<ACIE)
#define CMP_INT_disable()   _CMP_set(1<<ACIE, 0)
#define CMP_FLAG_read()     (ACSR &  (1<<ACI))
#define CMP_FLAG_clear()    ACSR |=  (1<<ACI)

#ifdef __cplusplus
}
#endif
