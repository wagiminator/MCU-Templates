// ===================================================================================
// SPI Master Functions using the USART (MSPIM) for ATmega48/88/168/328       * v1.0 *
// ===================================================================================
//
// The USART can be used as an additional SPI master (Master SPI Mode, MSPIM). The
// functions have the same names as those of the spi library, so this library can be
// used instead of it (e.g. for the external device libraries).
//
// Functions available:
// --------------------
// SPI_init()               Init SPI with defined clock rate (see below)
// SPI_transfer(d)          Transmit and receive one data byte
// SPI_write(d)             Transmit one data byte
// SPI_read()               Receive one data byte (sends 0xFF)
// SPI_writeBuffer(buf,len) Transmit buffer (*buf) with length (len)
// SPI_readBuffer(buf,len)  Receive buffer (*buf) with length (len), sends 0xFF
//
// SPI_ready()              Check if SPI is ready for transfer
// SPI_enable()             Enable SPI (transmitter and receiver)
// SPI_disable()            Disable SPI
// SPI_MSB_first()          The MSB of the data byte is transmitted firstly
// SPI_LSB_first()          The LSB of the data byte is transmitted firstly
// SPI_setCLKRATE(n)        Set SPI clock rate in Hz (F_CPU / 2 maximum)
// SPI_setMODE(n)           Set SPI mode 0..3 (phase and polarity)
//
// SPI pins:
// ---------
// SPI_UART    0      1 (ATmega328PB only)
// MOSI-pin   PD1    PB3   (TXD)
// MISO-pin   PD0    PB4   (RXD)
// SCK-pin    PD4    PB5   (XCK)
//
// Notes:
// ------
// - Not available on the ATmega8 (its USART has no master SPI mode).
// - Slave select pins (NSS) must be defined and controlled by the application.
// - SPI clock = F_CPU / (2 * (UBRR + 1)), maximum F_CPU / 2. The rate is rounded up
//   to the next possible value below or equal SPI_CLKRATE.
// - This library cannot be combined with the spi library or with the uart/debug
//   libraries on the same USART.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "system.h"

// ===================================================================================
// SPI Parameters
// ===================================================================================
#define SPI_UART          0             // USART number (0, 1)
#define SPI_CLKRATE       1000000       // SPI clock rate in Hz

// ===================================================================================
// USART Registers (internal)
// ===================================================================================
#if defined(UCSRA)
  #error The ATmega8 has no master SPI mode on the USART
#elif SPI_UART == 0
  #define SPI_UCSRA       UCSR0A
  #define SPI_UCSRB       UCSR0B
  #define SPI_UCSRC       UCSR0C
  #define SPI_UBRR        UBRR0
  #define SPI_UDR         UDR0
#elif SPI_UART == 1 && defined(UCSR1A)
  #define SPI_UCSRA       UCSR1A
  #define SPI_UCSRB       UCSR1B
  #define SPI_UCSRC       UCSR1C
  #define SPI_UBRR        UBRR1
  #define SPI_UDR         UDR1
#else
  #error Wrong SPI_UART (USART1 only on ATmega328PB)
#endif

// ===================================================================================
// SPI Functions and Macros
// ===================================================================================
#define SPI_ready()       (SPI_UCSRA & (1<<5))  // UDRE
#define SPI_enable()      SPI_UCSRB |=  (1<<4) | (1<<3)
#define SPI_disable()     SPI_UCSRB &= ~((1<<4) | (1<<3))
#define SPI_LSB_first()   SPI_UCSRC |=  (1<<2)  // UDORD
#define SPI_MSB_first()   SPI_UCSRC &= ~(1<<2)
#define SPI_setMODE(n)    SPI_UCSRC  = (SPI_UCSRC & ~3) | (((n) & 1) << 1) | (((n) >> 1) & 1)
#define SPI_setCLKRATE(n) SPI_UBRR   = ((F_CPU) / 2 + (n) - 1) / (n) - 1

void SPI_init(void);
uint8_t SPI_transfer(uint8_t data);
#define SPI_write(d)        (void)SPI_transfer(d)  // transmit one data byte
#define SPI_read()          SPI_transfer(0xff)     // receive one data byte
void SPI_writeBuffer(const uint8_t* buf, uint16_t len);
void SPI_readBuffer(uint8_t* buf, uint16_t len);

#ifdef __cplusplus
}
#endif
