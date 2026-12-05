// ===================================================================================
// Basic System Functions for ATmega8/48/88/168/328 (A/P/PA/PB)               * v1.0 *
// ===================================================================================
//
// System clock functions available:
// ---------------------------------
// CLK_init()               init system clock prescaler according to F_CPU and CLK_SOURCE
// HSI_CAL_read()           read internal RC oscillator calibration value (OSCCAL)
// HSI_CAL_write(v)         write internal RC oscillator calibration value (OSCCAL)
// CFD_INT_enable()         enable clock failure detection interrupt (CFD_vect, PB only)
// CFD_INT_disable()        disable clock failure detection interrupt (PB only)
// CFD_FLAG_read()          read clock failure detection flag (PB only)
// CFD_FLAG_clear()         clear clock failure detection flag (PB only)
//
// Watchdog Timer (WDT) functions available:
// -----------------------------------------
// WDT_start(ms)            start WDT reset with period in ms (16, 32, 64, ..., 8192)
// WDT_INT_start(ms)        start WDT interrupt (WDT_vect) with period in ms (not ATmega8)
// WDT_stop()               stop watchdog timer
// WDT_reset()              reset watchdog timer
// WDT_feed()               reset watchdog timer (alias)
//
// Delay (DLY) functions available:
// --------------------------------
// DLY_ticks(n)             delay n clock cycles
// DLY_cycles(n)            delay n clock cycles (alias)
// DLY_us(n)                delay n microseconds
// DLY_ms(n)                delay n milliseconds
//
// Sleep functions available:
// --------------------------
// SLEEP_set_IDLE()         set sleep mode to IDLE
// SLEEP_set_ADC()          set sleep mode to ADC NOISE REDUCTION
// SLEEP_set_PDOWN()        set sleep mode to POWER-DOWN
// SLEEP_set_PSAVE()        set sleep mode to POWER-SAVE (timer 2 keeps running)
// SLEEP_set_STDBY()        set sleep mode to STANDBY (crystal keeps running)
// SLEEP_set_EXTSTDBY()     set sleep mode to EXTENDED STANDBY (not ATmega8)
// SLEEP_now()              start sleep mode
// SLEEP_now_noBOD()        start sleep mode with brown-out detector off (P/PA/PB only)
//
// Power reduction (PWR) functions available (not ATmega8):
// --------------------------------------------------------
// PWR_ADC_off()            switch off clock of ADC (disable ADC first)
// PWR_USART_off()          switch off clock of USART0
// PWR_SPI_off()            switch off clock of SPI0
// PWR_TWI_off()            switch off clock of TWI0
// PWR_TIM0_off()           switch off clock of timer 0
// PWR_TIM1_off()           switch off clock of timer 1
// PWR_TIM2_off()           switch off clock of timer 2 (not in asynchronous mode)
// PWR_all_off()            switch off clock of all these peripherals
// PWR_..._on()             switch on clock of peripheral again (e.g. PWR_ADC_on())
// PWR_all_on()             switch on clock of all peripherals (*)
//
// Reset (RST) functions available:
// --------------------------------
// RST_now()                conduct software reset (via watchdog)
// RST_clearFlags()         clear all reset flags
// RST_wasWDT()             check if last reset was caused by watchdog
// RST_wasExternal()        check if last reset was caused by external
// RST_wasBrownout()        check if last reset was caused by brown-out
// RST_wasPower()           check if last reset was caused by power-on
//
// Interrupt (INT) functions available:
// ------------------------------------
// INT_enable()             global interrupt enable
// INT_disable()            global interrupt disable
// INT_SREG_read()          read status register (SREG)
// INT_SREG_write(v)        write status register (SREG)
// INT_ATOMIC_BLOCK { }     execute block without being interrupted
//
// EEPROM functions available:
// ---------------------------
// EEPROM_read(a)             read  8-bit byte from EEPROM address a
// EEPROM_read_byte(a)        read  8-bit byte from EEPROM address a (alias)
// EEPROM_read_word(a)        read 16-bit word from EEPROM address a
// EEPROM_read_block(p,a,l)   read block of length l from EEPROM address a to pointer p
// EEPROM_write(a,b)          write (update)  8-bit byte b to EEPROM address a
// EEPROM_write_byte(a,b)     write (update)  8-bit byte b to EEPROM address a (alias)
// EEPROM_write_word(a,w)     write (update) 16-bit word w to EEPROM address a
// EEPROM_write_block(p,a,l)  write block of length l to EEPROM address a from pointer p
//
// Chip identification (ID) and fuse functions available:
// ------------------------------------------------------
// ID_DEV_read()            read 24-bit device ID (signature, e.g. 0x1E950F for ATmega328P)
// ID_CAL_read()            read factory calibration byte of the internal RC oscillator
// ID_SER_read(n)           read byte n (0..9) of the serial number (PB only, see notes)
// FUSE_LOW_read()          read low fuse byte
// FUSE_HIGH_read()         read high fuse byte
// FUSE_EXT_read()          read extended fuse byte (not ATmega8)
// FUSE_LOCK_read()         read lock bits
//
// Notes:
// ------
// - (*) reset state
// - The clock source (internal RC, external crystal) is selected by the fuses.
//   CLK_init() only sets the system clock prescaler (CLKPR), CLK_SOURCE is the
//   frequency of the clock source (default: F_CPU). The fuse CKDIV8 is overridden.
//   The ATmega8 has no prescaler: there the fuses alone must match F_CPU.
// - F_CPU (and CLK_SOURCE) must be defined before system.h is included (e.g. in the
//   makefile).
// - After a watchdog reset (e.g. by RST_now()), the watchdog stays enabled with the
//   shortest period. If the watchdog is used, WDT_stop() should be called at the
//   start of the program (after reading the reset flags, it clears them).
// - The ATmega8 has a maximum watchdog period of 2048ms and no watchdog interrupt.
// - SLEEP_now_noBOD() works on the P/PA/PB devices only (BODS bit).
// - The ATmega8 cannot read its signature row: ID_DEV_read() returns the signature
//   of the selected device, ID_CAL_read() and ID_SER_read() are not available.
// - The serial number is documented for the PB devices only: 10 bytes (328PB) or 9
//   bytes (48PB/88PB/168PB) at signature row addresses 0x0E..0x17. ID_SER_read(n)
//   returns the byte at address 0x0E + n, the order of the bytes differs between the
//   devices (see datasheet).
// - DLY_us() and DLY_ms() expect compile-time constants.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// ===================================================================================
// System Clock (CLK) Functions
// ===================================================================================
#ifndef F_CPU
  #define F_CPU               1000000   // default (8MHz internal RC / 8 after reset)
#endif

#include <avr/io.h>
#include <avr/wdt.h>
#include <avr/sleep.h>
#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/boot.h>
#include <util/delay.h>
#include <util/atomic.h>

// System clock prescaler (CLKPR) - the clock source frequency is set with CLK_SOURCE
#ifndef CLK_SOURCE
  #define CLK_SOURCE          F_CPU     // frequency of the clock source (crystal or RC)
#endif

#ifdef CLKPR
  #if   CLK_SOURCE == F_CPU
    #define CLK_PRESC_VAL     0x00      // no prescaler
  #elif CLK_SOURCE == F_CPU * 2
    #define CLK_PRESC_VAL     0x01      // divide by 2
  #elif CLK_SOURCE == F_CPU * 4
    #define CLK_PRESC_VAL     0x02      // divide by 4
  #elif CLK_SOURCE == F_CPU * 8
    #define CLK_PRESC_VAL     0x03      // divide by 8
  #elif CLK_SOURCE == F_CPU * 16
    #define CLK_PRESC_VAL     0x04      // divide by 16
  #elif CLK_SOURCE == F_CPU * 32
    #define CLK_PRESC_VAL     0x05      // divide by 32
  #elif CLK_SOURCE == F_CPU * 64
    #define CLK_PRESC_VAL     0x06      // divide by 64
  #elif CLK_SOURCE == F_CPU * 128
    #define CLK_PRESC_VAL     0x07      // divide by 128
  #elif CLK_SOURCE == F_CPU * 256
    #define CLK_PRESC_VAL     0x08      // divide by 256
  #else
    #warning Unsupported system clock frequency, using fuse settings.
  #endif
#elif CLK_SOURCE != F_CPU
  #warning This device has no clock prescaler, CLK_SOURCE must be F_CPU.
#endif

#ifdef CLK_PRESC_VAL
  #define CLK_init()          do { uint8_t _sreg = SREG; cli();                  \
                                   CLKPR = 1<<CLKPCE; CLKPR = CLK_PRESC_VAL;       \
                                   SREG = _sreg; } while(0)
#else
  #define CLK_init()
#endif

#define HSI_CAL_read()        (OSCCAL)
#define HSI_CAL_write(v)      OSCCAL = (v)

// Clock failure detection (PB devices)
#ifdef XFDCSR
  #define CFD_INT_enable()    XFDCSR |=  (1<<XFDIE)
  #define CFD_INT_disable()   XFDCSR &= ~(1<<XFDIE)
  #define CFD_FLAG_read()     (XFDCSR &  (1<<XFDIF))
  #define CFD_FLAG_clear()    XFDCSR |=  (1<<XFDIF)
#endif

// ===================================================================================
// Watchdog Timer (WDT) Functions
// ===================================================================================
#ifdef WDTO_8S
  #define _WDT_MAX            WDTO_8S
#else
  #define _WDT_MAX            WDTO_2S   // ATmega8
#endif

// WDT period setting for a period in ms (rounded up)
#define _WDT_PER(ms)          ( (ms) <=   16 ? WDTO_15MS  : (ms) <=   32 ? WDTO_30MS  : \
                                (ms) <=   64 ? WDTO_60MS  : (ms) <=  128 ? WDTO_120MS : \
                                (ms) <=  256 ? WDTO_250MS : (ms) <=  512 ? WDTO_500MS : \
                                (ms) <= 1024 ? WDTO_1S    : (ms) <= 2048 ? WDTO_2S    : \
                                _WDT_MAX )

#define WDT_start(ms)         wdt_enable(_WDT_PER(ms))
#define WDT_reset()           wdt_reset()
#define WDT_feed()            wdt_reset()

#ifdef WDTCSR
  // Interrupt mode: WDIE set, WDE cleared (timed sequence)
  #define WDT_INT_start(ms)   do { uint8_t _sreg = SREG; cli(); wdt_reset();         \
                                   WDTCSR = (1<<WDCE) | (1<<WDE);                    \
                                   WDTCSR = (1<<WDIE) | (_WDT_PER(ms) & 7)           \
                                          | ((_WDT_PER(ms) & 8) << 2);               \
                                   SREG = _sreg; } while(0)
  #define WDT_stop()          do { MCUSR &= ~(1<<WDRF); wdt_disable(); } while(0)
#else
  #define WDT_stop()          do { MCUCSR &= ~(1<<WDRF); wdt_disable(); } while(0)
#endif

// ===================================================================================
// Delay (DLY) Functions
// ===================================================================================
#define DLY_ticks(n)          __builtin_avr_delay_cycles(n)
#define DLY_cycles(n)         __builtin_avr_delay_cycles(n)
#define DLY_us(n)             _delay_us(n)
#define DLY_ms(n)             _delay_ms(n)

// ===================================================================================
// Sleep Functions
// ===================================================================================
#define SLEEP_set_IDLE()      do { set_sleep_mode(SLEEP_MODE_IDLE);       sleep_enable(); } while(0)
#define SLEEP_set_ADC()       do { set_sleep_mode(SLEEP_MODE_ADC);        sleep_enable(); } while(0)
#define SLEEP_set_PDOWN()     do { set_sleep_mode(SLEEP_MODE_PWR_DOWN);   sleep_enable(); } while(0)
#define SLEEP_set_PSAVE()     do { set_sleep_mode(SLEEP_MODE_PWR_SAVE);   sleep_enable(); } while(0)
#define SLEEP_set_STDBY()     do { set_sleep_mode(SLEEP_MODE_STANDBY);    sleep_enable(); } while(0)
#ifdef SLEEP_MODE_EXT_STANDBY
  #define SLEEP_set_EXTSTDBY() do { set_sleep_mode(SLEEP_MODE_EXT_STANDBY); sleep_enable(); } while(0)
#endif
#define SLEEP_now()           sleep_cpu()
#ifdef BODS
  #define SLEEP_now_noBOD()   do { sleep_bod_disable(); sleep_cpu(); } while(0)
#endif

// ===================================================================================
// Power Reduction (PWR) Functions
// ===================================================================================
#if defined(PRR) || defined(PRR0)
  #ifdef PRR0
    #define _PWR_REG          PRR0      // PB devices
  #else
    #define _PWR_REG          PRR
  #endif
  #define PWR_ADC_off()       _PWR_REG |=  (1<<0)
  #define PWR_ADC_on()        _PWR_REG &= ~(1<<0)
  #define PWR_USART_off()     _PWR_REG |=  (1<<1)
  #define PWR_USART_on()      _PWR_REG &= ~(1<<1)
  #define PWR_SPI_off()       _PWR_REG |=  (1<<2)
  #define PWR_SPI_on()        _PWR_REG &= ~(1<<2)
  #define PWR_TIM1_off()      _PWR_REG |=  (1<<3)
  #define PWR_TIM1_on()       _PWR_REG &= ~(1<<3)
  #define PWR_TIM0_off()      _PWR_REG |=  (1<<5)
  #define PWR_TIM0_on()       _PWR_REG &= ~(1<<5)
  #define PWR_TIM2_off()      _PWR_REG |=  (1<<6)
  #define PWR_TIM2_on()       _PWR_REG &= ~(1<<6)
  #define PWR_TWI_off()       _PWR_REG |=  (1<<7)
  #define PWR_TWI_on()        _PWR_REG &= ~(1<<7)
  #define PWR_all_off()       _PWR_REG  =  0xef
  #define PWR_all_on()        _PWR_REG  =  0x00
#endif

// ===================================================================================
// Reset (RST) Functions
// ===================================================================================
#ifdef MCUSR
  #define _RST_REG            MCUSR
#else
  #define _RST_REG            MCUCSR    // ATmega8
#endif

#define RST_now()             do { wdt_enable(WDTO_15MS); while(1); } while(0)
#define RST_clearFlags()      _RST_REG = 0
#define RST_wasWDT()          (_RST_REG & (1<<WDRF))
#define RST_wasExternal()     (_RST_REG & (1<<EXTRF))
#define RST_wasBrownout()     (_RST_REG & (1<<BORF))
#define RST_wasPower()        (_RST_REG & (1<<PORF))

// ===================================================================================
// Interrupt (INT) Functions
// ===================================================================================
#define INT_enable()          sei()
#define INT_disable()         cli()
#define INT_SREG_read()       (SREG)
#define INT_SREG_write(v)     SREG = (v)
#define INT_ATOMIC_BLOCK      ATOMIC_BLOCK(ATOMIC_RESTORESTATE)

// ===================================================================================
// EEPROM Functions
// ===================================================================================
#define EEPROM_read(a)            eeprom_read_byte((const uint8_t*)(uint16_t)(a))
#define EEPROM_read_byte(a)       eeprom_read_byte((const uint8_t*)(uint16_t)(a))
#define EEPROM_read_word(a)       eeprom_read_word((const uint16_t*)(uint16_t)(a))
#define EEPROM_read_block(p,a,l)  eeprom_read_block((void*)(p), (const void*)(uint16_t)(a), (l))
#define EEPROM_write(a,b)         eeprom_update_byte((uint8_t*)(uint16_t)(a), (b))
#define EEPROM_write_byte(a,b)    eeprom_update_byte((uint8_t*)(uint16_t)(a), (b))
#define EEPROM_write_word(a,w)    eeprom_update_word((uint16_t*)(uint16_t)(a), (w))
#define EEPROM_write_block(p,a,l) eeprom_update_block((const void*)(p), (void*)(uint16_t)(a), (l))

// ===================================================================================
// Chip Identification (ID) and Fuse Functions
// ===================================================================================
#ifdef SIGRD
  #define ID_DEV_read()       (((uint32_t)boot_signature_byte_get(0) << 16) | \
                               ((uint16_t)boot_signature_byte_get(2) <<  8) | \
                                          boot_signature_byte_get(4))
  #define ID_CAL_read()       boot_signature_byte_get(1)
  #define ID_SER_read(n)      boot_signature_byte_get(0x0E + (n))
#else
  #define ID_DEV_read()       (((uint32_t)SIGNATURE_0 << 16) | ((uint16_t)SIGNATURE_1 << 8) | SIGNATURE_2)
#endif

#define FUSE_LOW_read()       boot_lock_fuse_bits_get(GET_LOW_FUSE_BITS)
#define FUSE_HIGH_read()      boot_lock_fuse_bits_get(GET_HIGH_FUSE_BITS)
#define FUSE_LOCK_read()      boot_lock_fuse_bits_get(GET_LOCK_BITS)
#ifdef CLKPR
  #define FUSE_EXT_read()     boot_lock_fuse_bits_get(GET_EXTENDED_FUSE_BITS)
#endif

#ifdef __cplusplus
}
#endif
