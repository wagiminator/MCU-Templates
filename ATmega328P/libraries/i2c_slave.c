// ===================================================================================
// Basic I2C Slave Functions for ATmega8/48/88/168/328 (A/P/PA/PB)            * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c_slave.h"

// TWI interrupt vector
#if   defined(TWI_vect)
  #define I2C_INT_vect  TWI_vect
#elif I2C_NUM == 0
  #define I2C_INT_vect  TWI0_vect                 // ATmega328PB
#else
  #define I2C_INT_vect  TWI1_vect
#endif

// I2C slave registers
static uint8_t I2C_REG_ptr;                       // register pointer
volatile uint8_t I2C_REG[I2C_REG_SIZE];           // register array
volatile uint8_t I2C_FLAG_changed = 0;            // register change flag
volatile uint8_t I2C_FLAG_busy = 0;               // I2C busy flag
static uint8_t I2C_FLAG_first;                    // first data byte of transaction

// TWCR value to continue: clear flag, ACK next byte, keep TWI and interrupt enabled
#define I2C_CONTINUE    ((1<<7) | (1<<6) | (1<<2) | (1<<0))  // TWINT, TWEA, TWEN, TWIE

// I2C slave init
void I2C_init(void) {
  #if I2C_NUM == 0
  PORTC |= (1<<4) | (1<<5);                       // internal pull-ups on SDA and SCL
  #else
  PORTE |= (1<<0) | (1<<1);                       // internal pull-ups on SDA and SCL
  #endif
  I2C_TWAR = I2C_ADDR << 1;                       // set address (no general call)
  I2C_TWCR = (1<<6) | (1<<2) | (1<<0);            // ACK, enable TWI and interrupt
  INT_enable();                                   // global interrupt enable
}

// Next register (with wrap around)
static inline void I2C_REG_next(void) {
  if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0;
}

// I2C slave interrupt service routine
ISR(I2C_INT_vect) {
  switch(I2C_TWSR & 0xf8) {
    // Own address + write received (master writes to slave)
    case 0x60:
    case 0x68:
      #if I2C_REG_SLCT == 0
      I2C_REG_ptr = 0;                            // always start with register 0
      #endif
      I2C_FLAG_first = 1;                         // next byte is the first one
      I2C_FLAG_busy  = 1;                         // set I2C busy flag
      break;

    // Data byte received from master
    case 0x80:
    case 0x88: {
      uint8_t data = I2C_TWDR;                    // get data byte
      #if I2C_REG_SLCT > 0
      if(I2C_FLAG_first) {                        // first byte is register address
        I2C_REG_ptr = (data < I2C_REG_SIZE) ? data : 0;
        I2C_FLAG_first = 0;
        break;                                    // don't increase pointer
      }
      #endif
      I2C_FLAG_first = 0;
      I2C_REG[I2C_REG_ptr] = data;                // write register value from master
      I2C_FLAG_changed = 1;                       // set register changed flag
      I2C_REG_next();                             // increase pointer
      break;
    }

    // Own address + read received (master reads from slave)
    case 0xa8:
    case 0xb0:
      #if I2C_REG_SLCT == 0
      I2C_REG_ptr = 0;                            // always start with register 0
      #endif
      I2C_FLAG_busy = 1;                          // set I2C busy flag
      /* fall through */                          // send first byte

    // Data byte transmitted, ACK received: send next byte
    case 0xb8:
      I2C_TWDR = I2C_REG[I2C_REG_ptr];            // send register value to master
      I2C_REG_next();                             // increase pointer
      break;

    // Bus error: release the bus
    case 0x00:
      I2C_TWCR = I2C_CONTINUE | (1<<4);           // recover by STOP (not sent)
      I2C_FLAG_busy = 0;
      return;

    // Stop condition, repeated start, last byte transmitted (NACK) etc.
    default:
      I2C_FLAG_busy = 0;                          // clear I2C busy flag
      break;
  }
  I2C_TWCR = I2C_CONTINUE;                        // continue, ACK next byte
}
