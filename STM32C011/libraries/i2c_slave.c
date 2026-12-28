// ===================================================================================
// Basic I2C Slave Functions for STM32C0xx                                    * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c_slave.h"

// I2C timings (see RM0490, chapter 23.4.10), I2C kernel clock = PCLK = F_CPU
#if   I2C_CLKRATE <= 100000                     // Standard-mode (Sm)
  #define I2C_TREF        4000000               // max prescaled timing clock
  #define I2C_TLOW_NS     (500000000 / I2C_CLKRATE)   // SCL low  time: 50% of period
  #define I2C_THIGH_NS    (400000000 / I2C_CLKRATE)   // SCL high time: 40% of period
  #define I2C_SCLDEL_NS   1250                  // data setup time (tr + tSU;DAT)
  #define I2C_SDADEL_NS   500                   // data hold time
  #define I2C_FCPU_MIN    1000000               // min I2C kernel clock (*)
#elif I2C_CLKRATE <= 400000                     // Fast-mode (Fm)
  #define I2C_TREF        8000000
  #define I2C_TLOW_NS     (500000000 / I2C_CLKRATE)
  #define I2C_THIGH_NS    (200000000 / I2C_CLKRATE)
  #define I2C_SCLDEL_NS   500
  #define I2C_SDADEL_NS   250
  #define I2C_FCPU_MIN    4000000
#else                                           // Fast-mode Plus (Fm+)
  #define I2C_TREF        8000000
  #define I2C_TLOW_NS     (500000000 / I2C_CLKRATE)
  #define I2C_THIGH_NS    (250000000 / I2C_CLKRATE)
  #define I2C_SCLDEL_NS   250
  #define I2C_SDADEL_NS   0
  #define I2C_FCPU_MIN    17000000
  #define I2C_FMP         1                     // enable Fast-mode Plus drive
#endif

// (*) tI2CCLK < (tLOW - tfilters) / 4 and tI2CCLK < tHIGH (RM0490, chapter 23.4.4)

#define I2C_PRESC         ((F_CPU + I2C_TREF - 1) / I2C_TREF - 1)
#define I2C_TDIV          (1000000000ULL * (I2C_PRESC + 1))
#define I2C_TICKS(ns)     ((1ULL * (ns) * F_CPU + I2C_TDIV - 1) / I2C_TDIV)
#define I2C_SCLL          (I2C_TICKS(I2C_TLOW_NS)   - 1)
#define I2C_SCLH          (I2C_TICKS(I2C_THIGH_NS)  - 1)
#define I2C_SCLDEL        (I2C_TICKS(I2C_SCLDEL_NS) - 1)
#define I2C_SDADEL        ((1ULL * I2C_SDADEL_NS * F_CPU) / I2C_TDIV)

#if F_CPU < I2C_FCPU_MIN
  #warning F_CPU too low for selected I2C_CLKRATE
#endif
#if (I2C_SCLL > 255) || (I2C_SCLH > 255)
  #error I2C_CLKRATE too low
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
  // Setup GPIO pins
  #if I2C_MAP == 0
    // Setup pin PA9 (SCL) and pin PA10 (SDA)
    RCC->IOPENR    |= RCC_IOPENR_GPIOAEN;
    GPIOA->MODER    = (GPIOA->MODER  & ~(((uint32_t)0b11<<(9<<1)) | ((uint32_t)0b11<<(10<<1))))
                      |  (((uint32_t)0b10<<(9<<1)) | ((uint32_t)0b10<<(10<<1)));
    GPIOA->OTYPER  |=  (((uint32_t)1<<9) | ((uint32_t)1<<10));
    GPIOA->PUPDR    = (GPIOA->PUPDR  & ~(((uint32_t)0b11<<(9<<1)) | ((uint32_t)0b11<<(10<<1))))
                      |  (((uint32_t)0b01<<(9<<1)) | ((uint32_t)0b01<<(10<<1)));
    GPIOA->AFR[1]   = (GPIOA->AFR[1] & ~(((uint32_t)0xf<<(1<<2)) | ((uint32_t)0xf<<(2<<2))))
                      |  (((uint32_t)0x6<<(1<<2)) | ((uint32_t)0x6<<(2<<2)));
  #elif I2C_MAP == 1
    // Setup pin PA9 (SCL) and pin PA10 (SDA), remapped to PA11/PA12 by SYSCFG
    RCC->IOPENR    |= RCC_IOPENR_GPIOAEN;
    GPIOA->MODER    = (GPIOA->MODER  & ~(((uint32_t)0b11<<(9<<1)) | ((uint32_t)0b11<<(10<<1))))
                      |  (((uint32_t)0b10<<(9<<1)) | ((uint32_t)0b10<<(10<<1)));
    GPIOA->OTYPER  |=  (((uint32_t)1<<9) | ((uint32_t)1<<10));
    GPIOA->PUPDR    = (GPIOA->PUPDR  & ~(((uint32_t)0b11<<(9<<1)) | ((uint32_t)0b11<<(10<<1))))
                      |  (((uint32_t)0b01<<(9<<1)) | ((uint32_t)0b01<<(10<<1)));
    GPIOA->AFR[1]   = (GPIOA->AFR[1] & ~(((uint32_t)0xf<<(1<<2)) | ((uint32_t)0xf<<(2<<2))))
                      |  (((uint32_t)0x6<<(1<<2)) | ((uint32_t)0x6<<(2<<2)));
    RCC->APBENR2   |= RCC_APBENR2_SYSCFGEN;
    SYSCFG->CFGR1  |= SYSCFG_CFGR1_PA11_RMP | SYSCFG_CFGR1_PA12_RMP;
  #elif I2C_MAP == 2
    // Setup pin PB6 (SCL) and pin PB7 (SDA)
    RCC->IOPENR    |= RCC_IOPENR_GPIOBEN;
    GPIOB->MODER    = (GPIOB->MODER  & ~(((uint32_t)0b11<<(6<<1)) | ((uint32_t)0b11<<(7<<1))))
                      |  (((uint32_t)0b10<<(6<<1)) | ((uint32_t)0b10<<(7<<1)));
    GPIOB->OTYPER  |=  (((uint32_t)1<<6) | ((uint32_t)1<<7));
    GPIOB->PUPDR    = (GPIOB->PUPDR  & ~(((uint32_t)0b11<<(6<<1)) | ((uint32_t)0b11<<(7<<1))))
                      |  (((uint32_t)0b01<<(6<<1)) | ((uint32_t)0b01<<(7<<1)));
    GPIOB->AFR[0]   = (GPIOB->AFR[0] & ~(((uint32_t)0xf<<(6<<2)) | ((uint32_t)0xf<<(7<<2))))
                      |  (((uint32_t)0x6<<(6<<2)) | ((uint32_t)0x6<<(7<<2)));
  #elif I2C_MAP == 3
    // Setup pin PB8 (SCL) and pin PB9 (SDA)
    RCC->IOPENR    |= RCC_IOPENR_GPIOBEN;
    GPIOB->MODER    = (GPIOB->MODER  & ~(((uint32_t)0b11<<(8<<1)) | ((uint32_t)0b11<<(9<<1))))
                      |  (((uint32_t)0b10<<(8<<1)) | ((uint32_t)0b10<<(9<<1)));
    GPIOB->OTYPER  |=  (((uint32_t)1<<8) | ((uint32_t)1<<9));
    GPIOB->PUPDR    = (GPIOB->PUPDR  & ~(((uint32_t)0b11<<(8<<1)) | ((uint32_t)0b11<<(9<<1))))
                      |  (((uint32_t)0b01<<(8<<1)) | ((uint32_t)0b01<<(9<<1)));
    GPIOB->AFR[1]   = (GPIOB->AFR[1] & ~(((uint32_t)0xf<<(0<<2)) | ((uint32_t)0xf<<(1<<2))))
                      |  (((uint32_t)0x6<<(0<<2)) | ((uint32_t)0x6<<(1<<2)));
  #elif I2C_MAP == 4
    // Setup pin PB7 (SCL) and pin PC14 (SDA)
    RCC->IOPENR    |= RCC_IOPENR_GPIOBEN | RCC_IOPENR_GPIOCEN;
    GPIOB->MODER    = (GPIOB->MODER  & ~((uint32_t)0b11<<(7<<1)))
                      |  ((uint32_t)0b10<<(7<<1));
    GPIOB->OTYPER  |=  ((uint32_t)1<<7);
    GPIOB->PUPDR    = (GPIOB->PUPDR  & ~((uint32_t)0b11<<(7<<1)))
                      |  ((uint32_t)0b01<<(7<<1));
    GPIOB->AFR[0]   = (GPIOB->AFR[0] & ~((uint32_t)0xf<<(7<<2)))
                      |  ((uint32_t)0xe<<(7<<2));
    GPIOC->MODER    = (GPIOC->MODER  & ~((uint32_t)0b11<<(14<<1)))
                      |  ((uint32_t)0b10<<(14<<1));
    GPIOC->OTYPER  |=  ((uint32_t)1<<14);
    GPIOC->PUPDR    = (GPIOC->PUPDR  & ~((uint32_t)0b11<<(14<<1)))
                      |  ((uint32_t)0b01<<(14<<1));
    GPIOC->AFR[1]   = (GPIOC->AFR[1] & ~((uint32_t)0xf<<(6<<2)))
                      |  ((uint32_t)0xe<<(6<<2));
  #else
    #warning No automatic pin mapping for I2C1
  #endif

  // Setup and enable I2C
  RCC->APBENR1  |=  RCC_APBENR1_I2C1EN;           // enable I2C module clock
  RCC->APBRSTR1 |=  RCC_APBRSTR1_I2C1RST;         // reset I2C module
  RCC->APBRSTR1 &= ~RCC_APBRSTR1_I2C1RST;
  RCC->CCIPR    &= ~RCC_CCIPR_I2C1SEL;            // I2C kernel clock = PCLK
  #ifdef I2C_FMP
  RCC->APBENR2  |=  RCC_APBENR2_SYSCFGEN;         // enable SYSCFG module clock
  SYSCFG->CFGR1 |=  SYSCFG_CFGR1_I2C1_FMP;        // enable Fast-mode Plus drive
  #endif
  I2C1->TIMINGR  = ((uint32_t)I2C_PRESC  << I2C_TIMINGR_PRESC_Pos)
                 | ((uint32_t)I2C_SCLDEL << I2C_TIMINGR_SCLDEL_Pos)
                 | ((uint32_t)I2C_SDADEL << I2C_TIMINGR_SDADEL_Pos)
                 | ((uint32_t)I2C_SCLH   << I2C_TIMINGR_SCLH_Pos)
                 | ((uint32_t)I2C_SCLL   << I2C_TIMINGR_SCLL_Pos);
  I2C1->OAR1 = (I2C_ADDR << 1) | I2C_OAR1_OA1EN;  // set and enable device address
  I2C1->CR1  = I2C_CR1_ADDRIE                     // enable address match interrupt
             | I2C_CR1_RXIE                       // enable receive interrupt
             | I2C_CR1_TXIE                       // enable transmit interrupt
             | I2C_CR1_STOPIE | I2C_CR1_NACKIE    // enable stop and NACK interrupt
             | I2C_CR1_ERRIE                      // enable error interrupt
             | I2C_CR1_PE;                        // enable I2C
  NVIC_EnableIRQ(I2C1_IRQn);                      // enable the I2C IRQ
}

// I2C interrupt service routine
void I2C1_IRQHandler(void);
void I2C1_IRQHandler(void) {
  uint32_t status = I2C1->ISR;                    // read interrupt flags

  // Data byte received (master write)
  if(status & I2C_ISR_RXNE) {
    uint8_t data = I2C1->RXDR;                    // read received byte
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
  if(status & I2C_ISR_ADDR) {
    #if I2C_REG_SLCT > 0
    if(!(status & I2C_ISR_DIR)) I2C_FLAG_reg = 1; // write: first byte will be reg ptr
    #else                                         // read: continue at reg ptr
    I2C_REG_ptr = 0;                              // reset register pointer
    #endif
    if(status & I2C_ISR_DIR) I2C1->ISR = I2C_ISR_TXE; // read: flush old data byte
    I2C1->ICR = I2C_ICR_ADDRCF;                   // clear flag, release SCL
    return;                                       // status is outdated now
  }

  // Data byte needed (master read)
  if(status & I2C_ISR_TXIS) {
    I2C1->TXDR = I2C_REG[I2C_REG_ptr];            // send register value
    if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0; // next register (wrap around)
  }

  // Stop condition, end of master read (NACK), errors
  I2C1->ICR = status & (I2C_ISR_STOPF | I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO | I2C_ISR_OVR);
}
