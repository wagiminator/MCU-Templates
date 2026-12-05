// ===================================================================================
// Basic SPI Master Functions for ATmega8/48/88/168/328 (A/P/PA/PB)           * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "spi.h"

// SPI init
void SPI_init(void) {
  #if SPI_NUM == 0
    DDRB  |= (1<<2) | (1<<3) | (1<<5);          // SS (PB2), MOSI (PB3), SCK (PB5) output
    PORTB |= (1<<2) | (1<<4);                   // SS high, pullup on MISO (PB4)
  #else
    DDRE  |= (1<<2) | (1<<3);                   // SS (PE2), MOSI (PE3) as output
    DDRC  |= (1<<1);                            // SCK (PC1) as output
    PORTE |= (1<<2);                            // SS high
    PORTC |= (1<<0);                            // pullup on MISO (PC0)
  #endif

  SPI_SPCR = (1<<6)                             // enable SPI (SPE)
           | (1<<4)                             // master mode (MSTR)
           | (SPI_PRESC >> 1);                 // prescaler (SPR1:0)
  #if SPI_PRESC < 6 && !(SPI_PRESC & 1)
  SPI_SPSR = 1;                                 // double speed (SPI2X)
  #endif
}

// SPI transmit and receive a byte
uint8_t SPI_transfer(uint8_t data) {
  SPI_SPDR = data;                              // start exchanging data byte
  while(!SPI_ready());                          // wait for transfer to complete
  return SPI_SPDR;                              // return received byte (clears flag)
}

// ===================================================================================
// Buffer Functions
// ===================================================================================

// Send buffer (*buf) with length (len) via SPI
void SPI_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(len--) SPI_transfer(*buf++);
}

// Receive buffer (*buf) with length (len) via SPI
void SPI_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = SPI_transfer(0xff);
}
