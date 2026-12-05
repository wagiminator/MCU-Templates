// ===================================================================================
// Basic I2C Slave Functions for ATmega8/48/88/168/328 (A/P/PA/PB)            * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// I2C_init()               init I2C slave device with parameters set below
// I2C_busy()               check if I2C is currently receiving new register values
// I2C_changed()            check if something was changed in the slave registers
// I2C_clear()              clear the changed flag
// I2C_REG[]                slave register array
//
// I2C pins:
// ---------
// I2C_NUM   0     1 (ATmega328PB only)
// SDA-pin  PC4   PE0
// SCL-pin  PC5   PE1
//
// The internal pull-up resistors are enabled, but external pull-up resistors
// (4k7 - 10k) are mandatory!
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// I2C Slave Parameters
#define I2C_NUM         0                 // I2C number (0, 1)
#define I2C_ADDR        0x36              // I2C address of the device
#define I2C_REG_SIZE    10                // number of 8-bit registers
#define I2C_REG_SLCT    0                 // 0: transmission will always start with register 0
                                          // 1: first byte written is register address (pointer),
                                          //    a following read starts at this register

// I2C registers (internal)
#if   I2C_NUM == 0 && defined(TWCR0)    // ATmega328PB
  #define I2C_TWCR      TWCR0
  #define I2C_TWSR      TWSR0
  #define I2C_TWDR      TWDR0
  #define I2C_TWBR      TWBR0
  #define I2C_TWAR      TWAR0
#elif I2C_NUM == 1 && defined(TWCR1)
  #define I2C_TWCR      TWCR1
  #define I2C_TWSR      TWSR1
  #define I2C_TWDR      TWDR1
  #define I2C_TWBR      TWBR1
  #define I2C_TWAR      TWAR1
#elif I2C_NUM == 0
  #define I2C_TWCR      TWCR
  #define I2C_TWSR      TWSR
  #define I2C_TWDR      TWDR
  #define I2C_TWBR      TWBR
  #define I2C_TWAR      TWAR
#else
  #error Wrong I2C_NUM (TWI1 only on ATmega328PB)
#endif

// I2C Slave Registers
extern volatile uint8_t I2C_REG[];        // slave register array
extern volatile uint8_t I2C_FLAG_changed; // slave register change flag
extern volatile uint8_t I2C_FLAG_busy;    // I2C busy flag

// I2C Slave Functions and Macros
void I2C_init(void);                      // I2C slave init function

#define I2C_busy()      (I2C_FLAG_busy)
#define I2C_changed()   (I2C_FLAG_changed)
#define I2C_clear()     I2C_FLAG_changed = 0

#ifdef __cplusplus
}
#endif
