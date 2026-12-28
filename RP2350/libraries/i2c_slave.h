// ===================================================================================
// Basic I2C Slave Functions for RP2350 (I2C0/I2C1)                           * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// I2C_init()               init I2C slave device with parameters set below
// I2C_busy()               check if I2C communication is currently on-going
// I2C_changed()            check if something was changed in the slave registers
// I2C_clear()              clear the changed flag
// I2C_REG[]                slave register array
//
// I2C pins (set below in I2C parameters, SCL = SDA + 1):
// ------------------------------------------------------
// I2C0 SDA: GP0, GP4, GP8,  GP12, GP16, GP20, GP24, GP28
// I2C1 SDA: GP2, GP6, GP10, GP14, GP18, GP22, GP26
//
// Notes:
// ------
// - The I2C module (I2C0 or I2C1) is selected automatically by the SDA pin.
// - The slave works with clock rates up to 400kHz.
// - The library defines I2C0_IRQ_IRQHandler and I2C1_IRQ_IRQHandler.
//
// External pull-up resistors (4k7 - 10k) are mandatory!
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// I2C parameters
#ifndef I2C_SDA_PIN
  #define I2C_SDA_PIN   GP4         // SDA pin (see above), SCL pin = SDA pin + 1
#endif
#ifndef I2C_ADDR
  #define I2C_ADDR      0x36        // I2C address of the device
#endif
#ifndef I2C_REG_SIZE
  #define I2C_REG_SIZE  10          // number of 8-bit registers (max 255)
#endif

#define I2C_REG_SLCT    0           // 0: transmission will always start with register 0
                                    // 1: first byte written is register address (pointer),
                                    //    a following read continues at this address

// Interrupt enable check
#if SYS_USE_VECTORS == 0
  #error Interrupt vector table must be enabled (SYS_USE_VECTORS in system.h)!
#endif

// I2C instance (selected by SDA pin, evaluated by the compiler)
#define I2C_SCL_PIN     (I2C_SDA_PIN + 1)
#define I2C_NUM         ((I2C_SDA_PIN >> 1) & 1)
#define I2C_DEV         (I2C_NUM ? I2C1 : I2C0)
#define I2C_RESET       (I2C_NUM ? RESETS_RESET_I2C1 : RESETS_RESET_I2C0)
#define I2C_IRQn        (I2C_NUM ? I2C1_IRQ_IRQn : I2C0_IRQ_IRQn)

_Static_assert(((I2C_SDA_PIN & 1) == 0) && (I2C_SDA_PIN < GP29), "Wrong I2C SDA pin");

// I2C slave registers
extern volatile uint8_t I2C_REG[];        // slave register array
extern volatile uint8_t I2C_FLAG_changed; // slave register change flag

// I2C slave functions and macros
void I2C_init(void);                // I2C slave init function

#define I2C_busy()      (I2C_DEV->IC_STATUS & I2C_IC_STATUS_SLV_ACTIVITY)
#define I2C_changed()   (I2C_FLAG_changed)
#define I2C_clear()     I2C_FLAG_changed = 0

#ifdef __cplusplus
};
#endif
