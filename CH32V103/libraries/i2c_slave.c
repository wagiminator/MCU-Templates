// ===================================================================================
// Basic I2C Slave Functions for CH32V103                                     * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c_slave.h"

// I2C module clock (PCLK1 = F_CPU) in MHz; FREQ[5:0] must be 2..36 (RM)
#define I2C_PCLK_MHZ  (F_CPU / 1000000)
#define I2C_FREQ      (I2C_PCLK_MHZ > 36 ? 36 : I2C_PCLK_MHZ)
#if I2C_CLKRATE > 100000 && F_CPU < 4000000
  #warning I2C fast mode (400kHz) requires PCLK1 >= 4MHz
#elif F_CPU < 2000000
  #warning I2C requires PCLK1 >= 2MHz
#endif

// Clock control value (CCR[11:0] counts PCLK1 cycles, min. 1 in fast and 4 in std mode)
#if I2C_CLKRATE > 100000
  #define I2C_CCR     ((F_CPU / (3 * I2C_CLKRATE)) < 1 ? 1 : (F_CPU / (3 * I2C_CLKRATE)))
#else
  #define I2C_CCR     ((F_CPU / (2 * I2C_CLKRATE)) < 4 ? 4 : (F_CPU / (2 * I2C_CLKRATE)))
#endif
#if I2C_CCR > 4095
  #error I2C clock rate too low for this F_CPU
#endif

// Slave registers
uint8_t I2C_REG_ptr;                              // register address pointer
volatile uint8_t I2C_REG[I2C_REG_SIZE];           // registers
volatile uint8_t I2C_FLAG_changed = 0;            // register changed flag
#if I2C_REG_SLCT > 0
uint8_t I2C_FLAG_reg;                             // register address pending flag
#endif

// Init I2C slave device
void I2C_init(void) {
  // Setup GPIO pins (alternate function output, open-drain, 10MHz)
  RCC->APB2PCENR |= RCC_AFIOEN | RCC_IOPBEN;
  #if I2C_MAP == 0
    // PB6 (SCL), PB7 (SDA)
    AFIO->PCFR1  &= ~AFIO_PCFR1_I2C1_REMAP;
    GPIOB->CFGLR  = (GPIOB->CFGLR & ~(((uint32_t)0b1111<<(6<<2)) | ((uint32_t)0b1111<<(7<<2))))
                                  |  (((uint32_t)0b1101<<(6<<2)) | ((uint32_t)0b1101<<(7<<2)));
  #elif I2C_MAP == 1
    // PB8 (SCL), PB9 (SDA)
    AFIO->PCFR1  |= AFIO_PCFR1_I2C1_REMAP;
    GPIOB->CFGHR  = (GPIOB->CFGHR & ~(((uint32_t)0b1111<<(0<<2)) | ((uint32_t)0b1111<<(1<<2))))
                                  |  (((uint32_t)0b1101<<(0<<2)) | ((uint32_t)0b1101<<(1<<2)));
  #elif I2C_MAP == 2
    // PB10 (SCL), PB11 (SDA)
    GPIOB->CFGHR  = (GPIOB->CFGHR & ~(((uint32_t)0b1111<<(2<<2)) | ((uint32_t)0b1111<<(3<<2))))
                                  |  (((uint32_t)0b1101<<(2<<2)) | ((uint32_t)0b1101<<(3<<2)));
  #else
    #error Wrong I2C_MAP
  #endif

  // Setup and enable I2C
  RCC->APB1PCENR  |=  I2Cx_EN;                    // enable I2C module clock
  RCC->APB1PRSTR  |=  I2Cx_RST;                   // reset I2C module after pin setup
  RCC->APB1PRSTR  &= ~I2Cx_RST;                   // (clears a stuck BUSY flag)
  I2Cx->CTLR2      =  I2C_FREQ;                   // set module clock rate (MHz)
  #if I2C_CLKRATE > 100000
    I2Cx->CKCFGR   =  I2C_CCR                     // set clock division factor (duty 1:2)
                   |  I2C_CKCFGR_FS;              // enable fast mode (400kHz)
    I2Cx->RTR      = (I2C_FREQ * 300 / 1000) + 1; // set maximum rise time (300ns)
  #else
    I2Cx->CKCFGR   =  I2C_CCR;                    // set clock division, standard mode
    I2Cx->RTR      =  I2C_FREQ + 1;               // set maximum rise time (1000ns)
  #endif
  I2Cx->CTLR2 |= I2C_CTLR2_ITBUFEN                // enable buffer interrupt
              |  I2C_CTLR2_ITEVTEN                // enable event interrupt
              |  I2C_CTLR2_ITERREN;               // enable error interrupt
  NVIC_EnableIRQ(I2C_EV_IRQn);                    // enable the event IRQ
  NVIC_EnableIRQ(I2C_ER_IRQn);                    // enable the error IRQ
  I2Cx->OADDR1 = I2C_ADDR << 1;                   // set device address
  I2Cx->CTLR1  = I2C_CTLR1_PE;                    // enable I2C
  I2Cx->CTLR1 |= I2C_CTLR1_ACK;                   // enable ACK (after PE)
}

// I2C event interrupt service routine
void I2C_EV_IRQHandler(void) __attribute__((interrupt));
void I2C_EV_IRQHandler(void) {
  uint16_t status = I2Cx->STAR1;                  // read interrupt flags

  // Data byte received (master write)
  if(status & I2C_STAR1_RXNE) {
    uint8_t data = I2Cx->DATAR;                   // read received byte
    #if I2C_REG_SLCT > 0
    if(I2C_FLAG_reg) {
      I2C_REG_ptr  = (data < I2C_REG_SIZE) ? data : 0; // set register address (pointer)
      I2C_FLAG_reg = 0;                           // next bytes will be data
    }
    else
    #endif
    {
      I2C_REG[I2C_REG_ptr] = data;                // write register value
      if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0; // next register (wrap around)
      I2C_FLAG_changed = 1;                       // set register changed flag
    }
  }

  // Address match (start/repeated start)
  if(status & I2C_STAR1_ADDR) {
    uint16_t dir = I2Cx->STAR2 & I2C_STAR2_TRA;   // read direction, clear ADDR flag
    #if I2C_REG_SLCT > 0
    if(!dir) I2C_FLAG_reg = 1;                    // write: first byte will be reg ptr
    #else                                         // read: continue at reg ptr
    (void)dir;
    I2C_REG_ptr = 0;                              // reset register pointer
    #endif
  }

  // Data byte needed (master read)
  if(status & I2C_STAR1_TXE) {
    I2Cx->DATAR = I2C_REG[I2C_REG_ptr];           // send register value
    if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0; // next register (wrap around)
  }

  // Stop condition
  if(status & I2C_STAR1_STOPF)
    I2Cx->CTLR1 |= I2C_CTLR1_PE;                  // clear flag (read STAR1, write CTLR1)
}

// I2C error interrupt service routine
void I2C_ER_IRQHandler(void) __attribute__((interrupt));
void I2C_ER_IRQHandler(void) {
  I2Cx->STAR1 = (uint16_t)~(I2C_STAR1_BERR | I2C_STAR1_ARLO | I2C_STAR1_AF); // clear flags
}
