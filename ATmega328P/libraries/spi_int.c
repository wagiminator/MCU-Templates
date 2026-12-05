// ===================================================================================
// SPI Master Functions with Interrupt for ATmega8/48/88/168/328              * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "spi_int.h"

// SPI interrupt vector
#if   defined(SPI_STC_vect)
  #define SPI_INT_vect    SPI_STC_vect
#elif SPI_NUM == 0
  #define SPI_INT_vect    SPI0_STC_vect         // ATmega328PB
#else
  #define SPI_INT_vect    SPI1_STC_vect
#endif

// Interrupt driven buffer transfer
volatile uint8_t SPI_INT_busy = 0;            // buffer transfer ongoing flag
static const uint8_t* volatile SPI_INT_ptr;   // pointer to next byte
static volatile uint16_t SPI_INT_len;         // remaining bytes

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
  INT_enable();                                 // global interrupt enable
}

// SPI transmit and receive a byte
uint8_t SPI_transfer(uint8_t data) {
  while(SPI_INT_busy);                          // wait for buffer transfer
  SPI_SPDR = data;                              // start exchanging data byte
  while(!SPI_ready());                          // wait for transfer to complete
  return SPI_SPDR;                              // return received byte (clears flag)
}

// ===================================================================================
// Buffer Functions
// ===================================================================================

// Transmit buffer (*buf) with length (len) (interrupt driven, returns immediately)
void SPI_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(SPI_INT_busy);                          // wait for previous transfer
  if(!len) return;                              // nothing to send
  SPI_INT_ptr  = buf + 1;                       // set buffer pointer
  SPI_INT_len  = len - 1;                       // set number of remaining bytes
  SPI_INT_busy = 1;                             // set busy flag
  SPI_SPCR    |= (1<<7);                        // enable interrupt (SPIE)
  SPI_SPDR     = *buf;                          // send first byte
}

// SPI interrupt service routine (send next byte)
ISR(SPI_INT_vect) {
  (void)SPI_SPDR;                               // discard received byte
  if(SPI_INT_len) {                             // more bytes to send?
    SPI_SPDR = *SPI_INT_ptr++;                  // send next byte
    SPI_INT_len--;
  }
  else {
    SPI_SPCR    &= ~(1<<7);                     // disable interrupt
    SPI_INT_busy = 0;                           // transfer finished
  }
}

// Receive buffer (*buf) with length (len) via SPI
void SPI_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = SPI_transfer(0xff);
}
