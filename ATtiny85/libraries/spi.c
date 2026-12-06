// ===================================================================================
// USI SPI Master Functions for ATtiny25/45/85                                * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "spi.h"

// Init USI as SPI master
void SPI_init(void) {
  PIN_input(PB0);                                 // MISO (DI) as input
  PIN_output(PB1);                                // MOSI (DO) as output
  PIN_output(PB2);                                // SCK (USCK) as output
  SPI_setMODE(SPI_MODE);                          // three-wire mode, set SPI mode
}

// Transmit and receive one data byte
uint8_t SPI_transfer(uint8_t data) {
  USIDR = data;                                   // data to send
  USISR = (1<<USIOIF);                            // clear flag and counter
  uint8_t ctrl = USICR | (1<<USITC);              // toggle USCK by software strobe
  do {
    USICR = ctrl;                                 // toggle clock (16 edges)
  } while(!(USISR & (1<<USIOIF)));                // until 8 bits are transferred
  return USIDR;                                   // received data
}

// Transmit buffer
void SPI_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(len--) SPI_transfer(*buf++);
}

// Receive buffer
void SPI_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = SPI_transfer(0xff);
}
