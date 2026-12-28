// ===================================================================================
// USI I2C Master Functions for ATtiny25/45/85                                * v1.0 *
// ===================================================================================
//
// In two-wire mode the USI drives SDA (PB0) low if PORTB0 or the MSB of USIDR is 0,
// and SCL (PB2) low if PORTB2 is 0 (open drain, pins set as outputs). Start and stop
// conditions are generated with PORTB0/PORTB2, the data bits are shifted by the USI.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c.h"

#define I2C_SDA       PB0
#define I2C_SCL       PB2
#define I2C_DELAY()   DLY_us(500000.0 / I2C_CLKRATE)  // half clock period

// USICR value: two-wire mode, external clock (software strobe), toggle SCL
#define I2C_STROBE    ((1<<USIWM1) | (1<<USICS1) | (1<<USICLK) | (1<<USITC))

// Init I2C (USI two-wire mode, bus idle)
void I2C_init(void) {
  PORTB |= (1<<I2C_SDA) | (1<<I2C_SCL);           // release SDA and SCL
  DDRB  |= (1<<I2C_SDA) | (1<<I2C_SCL);           // open-drain outputs (by USI)
  USIDR  = 0xff;                                  // release SDA
  USICR  = (1<<USIWM1) | (1<<USICS1) | (1<<USICLK); // two-wire mode
  USISR  = 0xf0;                                  // clear flags and counter
}

// Shift bits: 16 clock edges (8 bits) or 2 clock edges (1 bit, cnt = 0x0e)
static uint8_t I2C_transfer(uint8_t cnt) {
  USISR = 0xf0 | cnt;                             // clear flags, set counter
  do {
    I2C_DELAY();                                  // SCL low time
    USICR = I2C_STROBE;                           // SCL rising edge
    while(!PIN_read(I2C_SCL));                    // wait for clock stretching
    I2C_DELAY();                                  // SCL high time
    USICR = I2C_STROBE;                           // SCL falling edge
  } while(!(USISR & (1<<USIOIF)));                // until all bits are shifted
  I2C_DELAY();
  uint8_t data = USIDR;                           // received data
  USIDR = 0xff;                                   // release SDA
  PIN_output(I2C_SDA);                            // SDA controlled by USI again
  return data;
}

// Start (or repeated start) and send address byte, returns ACK bit (0: ACK)
uint8_t I2C_start(uint8_t addr) {
  PIN_high(I2C_SCL);                              // release SCL (repeated start)
  while(!PIN_read(I2C_SCL));                      // wait for SCL high
  I2C_DELAY();
  PIN_low(I2C_SDA);                               // START: SDA low while SCL high
  I2C_DELAY();
  PIN_low(I2C_SCL);                               // SCL low
  PIN_high(I2C_SDA);                              // SDA controlled by USIDR again
  return I2C_write(addr);                         // send address byte
}

// Send data byte, returns ACK bit (0: ACK)
uint8_t I2C_write(uint8_t data) {
  USIDR = data;                                   // data to send
  I2C_transfer(0x00);                             // shift 8 bits
  PIN_input(I2C_SDA);                             // release SDA for ACK
  return I2C_transfer(0x0e) & 1;                  // read ACK bit
}

// Receive data byte, send ACK (ack = 1) or NACK (ack = 0)
uint8_t I2C_read(uint8_t ack) {
  PIN_input(I2C_SDA);                             // release SDA
  uint8_t data = I2C_transfer(0x00);              // shift in 8 bits
  USIDR = ack ? 0x00 : 0xff;                      // ACK (low) or NACK (high)
  I2C_transfer(0x0e);                             // send ACK bit
  return data;
}

// Stop transmission
void I2C_stop(void) {
  PIN_low(I2C_SDA);                               // SDA low
  PIN_high(I2C_SCL);                              // release SCL
  while(!PIN_read(I2C_SCL));                      // wait for SCL high
  I2C_DELAY();
  PIN_high(I2C_SDA);                              // STOP: SDA high while SCL high
  I2C_DELAY();
}

// Send data buffer via I2C bus and stop
void I2C_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(len--) I2C_write(*buf++);                 // write buffer
  I2C_stop();                                     // stop transmission
}

// Read data via I2C bus to buffer (NACK after the last byte) and stop
void I2C_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = I2C_read(len > 0);        // read buffer
  I2C_stop();                                     // stop transmission
}
