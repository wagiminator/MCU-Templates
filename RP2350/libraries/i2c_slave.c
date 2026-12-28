// ===================================================================================
// Basic I2C Slave Functions for RP2350 (I2C0/I2C1)                           * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c_slave.h"
#include "gpio.h"

// Slave registers
uint8_t I2C_REG_ptr;                              // register address pointer
volatile uint8_t I2C_REG[I2C_REG_SIZE];           // registers
volatile uint8_t I2C_FLAG_changed = 0;            // register changed flag
#if I2C_REG_SLCT > 0
uint8_t I2C_FLAG_reg;                             // register address pending flag
#endif

// Init I2C slave device
void I2C_init(void) {
  // Reset and setup I2C module (slave)
  RESET_cycle(I2C_RESET);
  I2C_DEV->IC_ENABLE = 0;                         // disable for configuration
  I2C_DEV->IC_CON    = I2C_IC_CON_RX_FIFO_FULL_HLD_CTRL // stretch clock if RX FIFO full
                     | I2C_IC_CON_IC_RESTART_EN
                     | ((uint32_t)2 << I2C_IC_CON_SPEED_Pos); // fast-mode
  I2C_DEV->IC_SAR    = I2C_ADDR;                  // set device address
  I2C_DEV->IC_RX_TL  = 0;                         // interrupt after each received byte
  I2C_DEV->IC_FS_SPKLEN = (F_PERI >= 20000000) ? F_PERI / 20000000 : 1; // 50ns filter
  I2C_DEV->IC_SDA_HOLD  = (I2C_DEV->IC_SDA_HOLD & ~I2C_IC_SDA_HOLD_IC_SDA_TX_HOLD_Msk)
                        | ((F_PERI * 3) / 10000000 + 1);      // SDA hold: 300ns
  I2C_DEV->IC_INTR_MASK = I2C_IC_INTR_MASK_M_RX_FULL          // receive interrupt
                        | I2C_IC_INTR_MASK_M_RD_REQ;          // read request interrupt
  I2C_DEV->IC_ENABLE = 1;                         // enable I2C
  NVIC_EnableIRQ(I2C_IRQn);                       // enable the I2C IRQ

  // Setup pins (pull-ups enabled, external pull-ups are still required)
  PIN_alternate(I2C_SDA_PIN, GPIO_FUNC_I2C);
  PIN_alternate(I2C_SCL_PIN, GPIO_FUNC_I2C);
  PIN_pullup(I2C_SDA_PIN);
  PIN_pullup(I2C_SCL_PIN);
}

// Interrupt handler (used by both I2C instances)
static void I2C_handler(void) {
  // Data bytes received (master write)
  while(I2C_DEV->IC_RXFLR) {
    uint32_t data = I2C_DEV->IC_DATA_CMD;         // read received byte
    if(data & I2C_IC_DATA_CMD_FIRST_DATA_BYTE) {  // first byte after address?
      #if I2C_REG_SLCT > 0
      I2C_REG_ptr = data & 0xff;                  // -> set register address (pointer)
      if(I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0; // keep pointer in range
      continue;                                   // -> next bytes will be data
      #else
      I2C_REG_ptr = 0;                            // -> reset register pointer
      #endif
    }
    I2C_REG[I2C_REG_ptr] = data;                  // write register value
    if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0; // next register (wrap around)
    I2C_FLAG_changed = 1;                         // set register changed flag
  }

  // Data byte needed (master read)
  if(I2C_DEV->IC_INTR_STAT & I2C_IC_INTR_STAT_R_RD_REQ) {
    #if I2C_REG_SLCT == 0
    if(I2C_DEV->IC_RAW_INTR_STAT & (I2C_IC_RAW_INTR_STAT_START_DET | I2C_IC_RAW_INTR_STAT_RESTART_DET)) {
      (void)I2C_DEV->IC_CLR_START_DET;            // first byte after (repeated) start?
      (void)I2C_DEV->IC_CLR_RESTART_DET;          // -> clear flags
      I2C_REG_ptr = 0;                            // -> reset register pointer
    }
    #endif
    (void)I2C_DEV->IC_CLR_TX_ABRT;                // release TX FIFO (flushed by hardware)
    (void)I2C_DEV->IC_CLR_RD_REQ;                 // clear read request
    I2C_DEV->IC_DATA_CMD = I2C_REG[I2C_REG_ptr];  // send register value
    if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0; // next register (wrap around)
  }
}

// Interrupt service routines
void I2C0_IRQ_IRQHandler(void) { if(!I2C_NUM) I2C_handler(); }
void I2C1_IRQ_IRQHandler(void) { if( I2C_NUM) I2C_handler(); }
