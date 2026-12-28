// ===================================================================================
// Basic I2C Slave Functions for CH32V203                                     * v1.0 *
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
// I2C pin mapping (set below in I2C parameters):
// ----------------------------------------------
// I2C_MAP     0      1      2
// Module    I2C1   I2C1   I2C2 (*)
// SDA-pin    PB7    PB9    PB11
// SCL-pin    PB6    PB8    PB10
//
// (*) I2C2 is only available on CH32V203C8 (and RB).
// Note: PB6/PB7 are also the USBFS pins (USB_DM/USB_DP)!
//
// External pull-up resistors (4k7 - 10k) are mandatory!
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// I2C Parameters
#ifndef I2C_MAP
  #define I2C_MAP       0           // I2C pin mapping (see above)
#endif
#ifndef I2C_ADDR
  #define I2C_ADDR      0x36        // I2C address of the device
#endif
#ifndef I2C_REG_SIZE
  #define I2C_REG_SIZE  10          // number of 8-bit registers (max 255)
#endif

#define I2C_CLKRATE     400000      // I2C bus clock rate (Hz)

#define I2C_REG_SLCT    0           // 0: transmission will always start with register 0
                                    // 1: first byte written is register address (pointer),
                                    //    a following read continues at this address

// Interrupt enable check
#if SYS_USE_VECTORS == 0
  #error Interrupt vector table must be enabled (SYS_USE_VECTORS in system.h)!
#endif

// I2C module
#if I2C_MAP < 2
  #define I2Cx              I2C1
  #define I2Cx_EN           RCC_I2C1EN
  #define I2Cx_RST          RCC_I2C1RST
  #define I2C_EV_IRQn       I2C1_EV_IRQn
  #define I2C_ER_IRQn       I2C1_ER_IRQn
  #define I2C_EV_IRQHandler I2C1_EV_IRQHandler
  #define I2C_ER_IRQHandler I2C1_ER_IRQHandler
#else
  #define I2Cx              I2C2
  #define I2Cx_EN           RCC_I2C2EN
  #define I2Cx_RST          RCC_I2C2RST
  #define I2C_EV_IRQn       I2C2_EV_IRQn
  #define I2C_ER_IRQn       I2C2_ER_IRQn
  #define I2C_EV_IRQHandler I2C2_EV_IRQHandler
  #define I2C_ER_IRQHandler I2C2_ER_IRQHandler
#endif

// I2C Slave Registers
extern volatile uint8_t I2C_REG[];        // slave register array
extern volatile uint8_t I2C_FLAG_changed; // slave register change flag

// I2C Slave Functions and Macros
void I2C_init(void);                // I2C slave init function

#define I2C_busy()      (I2Cx->STAR2 & I2C_STAR2_BUSY)
#define I2C_changed()   (I2C_FLAG_changed)
#define I2C_clear()     I2C_FLAG_changed = 0

#ifdef __cplusplus
};
#endif
