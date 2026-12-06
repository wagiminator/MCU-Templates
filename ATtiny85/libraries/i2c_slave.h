// ===================================================================================
// USI I2C Slave Functions for ATtiny25/45/85                                 * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// I2C_init()               I2C slave init function (USI two-wire mode)
// I2C_busy()               check if a transmission to this slave is in progress
// I2C_changed()            check if a register was changed by the master
// I2C_clear()              clear register changed flag
//
// I2C_REG[]                slave register array (I2C_REG_SIZE bytes)
//
// I2C pins:
// ---------
// SDA   PB0
// SCL   PB2
//
// Notes:
// ------
// - The master writes to the registers starting at register 0 (I2C_REG_SLCT = 0) or
//   at the register whose number is sent as the first byte (I2C_REG_SLCT = 1). The
//   master reads the registers starting at register 0 or at the last selected
//   register. The register pointer wraps around at the end of the array.
// - The USI detects the start condition (USI_START_vect) and shifts the bytes
//   (USI_OVF_vect, used by this library). SCL is held low after each byte until the
//   interrupt has handled it (clock stretching).
// - External pull-up resistors (4k7 - 10k) are mandatory!
// - The USI is shared with the USI SPI and I2C master libraries.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"

// I2C Slave Parameters
#define I2C_ADDR        0x36              // I2C address of the device
#define I2C_REG_SIZE    10                // number of 8-bit registers
#define I2C_REG_SLCT    0                 // 0: transmission will always start with register 0
                                          // 1: first byte written is register address (pointer),
                                          //    a following read starts at this register

// I2C Slave Registers
extern volatile uint8_t I2C_REG[];        // slave register array
extern volatile uint8_t I2C_FLAG_changed; // slave register change flag
extern volatile uint8_t I2C_FLAG_busy;    // I2C busy flag (cleared at end of transmission)

// I2C Slave Functions and Macros
void I2C_init(void);                      // I2C slave init function
#define I2C_busy()      (I2C_FLAG_busy && !(USISR & (1<<USIPF)))
#define I2C_changed()   (I2C_FLAG_changed)
#define I2C_clear()     I2C_FLAG_changed = 0

#ifdef __cplusplus
}
#endif
