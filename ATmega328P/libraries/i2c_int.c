// ===================================================================================
// I2C Master Functions with Interrupt for ATmega8/48/88/168/328              * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c_int.h"

// Bit rate: f_SCL = F_CPU / (16 + 2 * TWBR), prescaler 1
#define I2C_TWBR_CALC   (((F_CPU / I2C_CLKRATE) - 16) / 2)
#if defined(MCUCSR) && I2C_TWBR_CALC < 10
  #define I2C_TWBR_VAL  10                        // ATmega8: minimum 10 in master mode
#elif I2C_TWBR_CALC < 0
  #define I2C_TWBR_VAL  0                         // fastest possible at low F_CPU
#else
  #define I2C_TWBR_VAL  I2C_TWBR_CALC
#endif

// TWCR bits
#define I2C_TWINT       (1<<7)                    // interrupt flag
#define I2C_TWEA        (1<<6)                    // enable acknowledge
#define I2C_TWSTA       (1<<5)                    // start condition
#define I2C_TWSTO       (1<<4)                    // stop condition
#define I2C_TWEN        (1<<2)                    // enable TWI
#define I2C_TWIE        (1<<0)                    // interrupt enable

// Wait until the current bus operation is finished
#define I2C_wait()      while(!(I2C_TWCR & I2C_TWINT))

// TWI interrupt vector
#if   defined(TWI_vect)
  #define I2C_INT_vect  TWI_vect
#elif I2C_NUM == 0
  #define I2C_INT_vect  TWI0_vect                 // ATmega328PB
#else
  #define I2C_INT_vect  TWI1_vect
#endif

// Interrupt driven buffer transfer
volatile uint8_t I2C_INT_busy = 0;              // buffer transfer ongoing flag
static const uint8_t* volatile I2C_INT_ptr;     // pointer to next byte
static volatile uint16_t I2C_INT_len;           // remaining bytes
static volatile uint8_t  I2C_closed;            // transfer already stopped by ISR

// Init I2C
void I2C_init(void) {
  #if I2C_NUM == 0
  PORTC |= (1<<4) | (1<<5);                       // internal pull-ups on SDA and SCL
  #else
  PORTE |= (1<<0) | (1<<1);                       // internal pull-ups on SDA and SCL
  #endif
  I2C_TWSR = 0;                                   // prescaler 1
  I2C_TWBR = I2C_TWBR_VAL;                        // set bit rate
  I2C_TWCR = I2C_TWEN;                            // enable TWI
  INT_enable();                                   // global interrupt enable
}

// I2C start transmission
void I2C_start(uint8_t addr) {
  while(I2C_INT_busy);                            // wait for buffer transfer
  I2C_closed = 0;
  I2C_TWCR = I2C_TWINT | I2C_TWSTA | I2C_TWEN;    // send START condition
  I2C_wait();
  I2C_TWDR = addr;                                // send slave address
  I2C_TWCR = I2C_TWINT | I2C_TWEN;
  I2C_wait();
}

// I2C restart transmission
void I2C_restart(uint8_t addr) {
  I2C_start(addr);                                // repeated START condition
}

// I2C stop transmission
void I2C_stop(void) {
  while(I2C_INT_busy);                            // wait for buffer transfer
  if(I2C_closed) return;                          // already stopped by ISR
  I2C_TWCR = I2C_TWINT | I2C_TWSTO | I2C_TWEN;    // send STOP condition
  while(I2C_TWCR & I2C_TWSTO);                    // wait until STOP is sent
}

// I2C transmit one data byte to the slave, ignore ACK bit
void I2C_write(uint8_t data) {
  while(I2C_INT_busy);                            // wait for buffer transfer
  I2C_TWDR = data;                                // send data byte
  I2C_TWCR = I2C_TWINT | I2C_TWEN;
  I2C_wait();
}

// I2C receive one data byte from slave; ack=0: last byte, ack>0: more bytes to follow
uint8_t I2C_read(uint8_t ack) {
  I2C_TWCR = I2C_TWINT | I2C_TWEN | (ack ? I2C_TWEA : 0); // receive, ACK or NACK
  I2C_wait();
  return I2C_TWDR;                                // return received byte
}

// ===================================================================================
// Buffer Functions
// ===================================================================================

// Send data buffer via I2C bus and stop (interrupt driven, returns immediately)
void I2C_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(I2C_INT_busy);                            // wait for previous transfer
  if(!len) {                                      // nothing to send?
    I2C_stop();                                   // -> just stop
    return;
  }
  I2C_INT_ptr  = buf + 1;                         // set buffer pointer
  I2C_INT_len  = len - 1;                         // set number of remaining bytes
  I2C_INT_busy = 1;                               // set busy flag
  I2C_TWDR     = *buf;                            // send first byte...
  I2C_TWCR     = I2C_TWINT | I2C_TWEN | I2C_TWIE; // ...with interrupt
}

// TWI interrupt service routine (send next byte or STOP)
ISR(I2C_INT_vect) {
  if(!I2C_INT_len || ((I2C_TWSR & 0xf8) != 0x28)) { // done, NACK or error?
    I2C_TWCR     = I2C_TWINT | I2C_TWSTO | I2C_TWEN;  // send STOP condition
    I2C_closed   = 1;                             // transfer closed
    I2C_INT_busy = 0;                             // transfer finished
    return;
  }
  I2C_TWDR = *I2C_INT_ptr++;                      // send next data byte
  I2C_INT_len--;
  I2C_TWCR = I2C_TWINT | I2C_TWEN | I2C_TWIE;
}

// Read data via I2C bus to buffer and stop
void I2C_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = I2C_read(len > 0);        // read buffer
  I2C_stop();                                     // stop transmission
}
