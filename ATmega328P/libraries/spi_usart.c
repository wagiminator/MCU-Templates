// ===================================================================================
// SPI Master Functions using the USART (MSPIM) for ATmega48/88/168/328       * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "spi_usart.h"

// UBRR value for the SPI clock rate (rounded to the next lower or equal rate)
#define SPI_UBRR_VAL  ((F_CPU / 2 + SPI_CLKRATE - 1) / SPI_CLKRATE - 1)
#if SPI_UBRR_VAL > 4095
  #error SPI_CLKRATE too low
#endif

// SPI init
void SPI_init(void) {
  SPI_UBRR  = 0;                                // must be zero while enabling
  #if SPI_UART == 0
    DDRD   |= (1<<1) | (1<<4);                  // MOSI (PD1), SCK (PD4) as output
    PORTD  |= (1<<0);                           // pullup on MISO (PD0)
  #else
    DDRB   |= (1<<3) | (1<<5);                  // MOSI (PB3), SCK (PB5) as output
    PORTB  |= (1<<4);                           // pullup on MISO (PB4)
  #endif
  SPI_UCSRC = (3<<6);                           // master SPI mode, MSB first, mode 0
  SPI_UCSRB = (1<<4) | (1<<3);                  // enable receiver and transmitter
  SPI_UBRR  = SPI_UBRR_VAL;                     // set clock rate
}

// SPI transmit and receive a byte
uint8_t SPI_transfer(uint8_t data) {
  while(!SPI_ready());                          // wait for empty transmit buffer
  SPI_UDR = data;                               // start exchanging data byte
  while(!(SPI_UCSRA & (1<<7)));                 // wait for received byte (RXC)
  return SPI_UDR;                               // return received byte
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
