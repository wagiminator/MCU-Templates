// ===================================================================================
// SPI Master Functions with Interrupt for ATmega8/48/88/168/328              * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// SPI_init()               Init SPI with defined clock rate (see below)
// SPI_transfer(d)          Transmit and receive one data byte
// SPI_write(d)             Transmit one data byte
// SPI_read()               Receive one data byte (sends 0xFF)
// SPI_writeBuffer(buf,len) Transmit buffer (*buf) with length (len) (interrupt)
// SPI_readBuffer(buf,len)  Receive buffer (*buf) with length (len), sends 0xFF
//
// SPI_busy()               Check if buffer transfer is ongoing
// SPI_ready()              Check if SPI is ready for transfer
// SPI_enable()             Enable SPI module
// SPI_disable()            Disable SPI module
// SPI_MSB_first()          The MSB of the data byte is transmitted firstly
// SPI_LSB_first()          The LSB of the data byte is transmitted firstly
// SPI_setPRESC(n)          Set SPI clock prescaler (0:2, 1:4, 2:8, 3:16, 4:32, 5:64, 6:128)
// SPI_setMODE(n)           Set SPI mode 0..3 (phase and polarity)
//
// SPI pins:
// ---------
// SPI_NUM     0      1 (ATmega328PB only)
// MOSI-pin   PB3    PE3
// MISO-pin   PB4    PC0
// SCK-pin    PB5    PC1
// SS-pin     PB2    PE2
//
// Notes:
// ------
// - Slave select pins (NSS) must be defined and controlled by the application.
// - The SS pin of the SPI module is set as output by SPI_init(). If it was an input
//   with LOW level, the SPI module would switch from master to slave mode. It can be
//   used as slave select pin for one of the devices.
// - SPI clock = F_CPU / prescaler (e.g. 4MHz at 8MHz with prescaler 2).
// - SPI_writeBuffer() is interrupt driven and returns immediately; the buffer must
//   not be changed until SPI_busy() returns 0. Use SPI_busy() before releasing the
//   slave select pin. Received data is ignored. All other functions wait until the
//   transfer is finished. Global interrupts are enabled by SPI_init().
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
#define SPI_NUM           0             // SPI number (0, 1)
#define SPI_PRESC         0             // SPI clock divider (0:2, 1:4, 2:8, 3:16, 4:32, 5:64, 6:128)

// ===================================================================================
// SPI Registers (internal)
// ===================================================================================
#if   SPI_NUM == 0 && defined(SPCR0)    // ATmega328PB
  #define SPI_SPCR        SPCR0
  #define SPI_SPSR        SPSR0
  #define SPI_SPDR        SPDR0
#elif SPI_NUM == 1 && defined(SPCR1)
  #define SPI_SPCR        SPCR1
  #define SPI_SPSR        SPSR1
  #define SPI_SPDR        SPDR1
#elif SPI_NUM == 0
  #define SPI_SPCR        SPCR
  #define SPI_SPSR        SPSR
  #define SPI_SPDR        SPDR
#else
  #error Wrong SPI_NUM (SPI1 only on ATmega328PB)
#endif

// ===================================================================================
// SPI Functions and Macros
// ===================================================================================
#define SPI_ready()       (SPI_SPSR & (1<<7))   // SPIF
#define SPI_enable()      SPI_SPCR |=  (1<<6)   // SPE
#define SPI_disable()     SPI_SPCR &= ~(1<<6)
#define SPI_LSB_first()   SPI_SPCR |=  (1<<5)   // DORD
#define SPI_MSB_first()   SPI_SPCR &= ~(1<<5)
#define SPI_setMODE(n)    SPI_SPCR  = (SPI_SPCR & ~(3<<2)) | (((n) & 3) << 2) // CPOL, CPHA
#define SPI_setPRESC(n)   do { SPI_SPCR = (SPI_SPCR & ~3) | ((n) >> 1);             \
                               if((n) < 6 && !((n) & 1)) SPI_SPSR |= 1;                \
                               else SPI_SPSR &= ~1; } while(0)

extern volatile uint8_t SPI_INT_busy;   // buffer transfer ongoing flag
#define SPI_busy()        (SPI_INT_busy)

void SPI_init(void);
uint8_t SPI_transfer(uint8_t data);
#define SPI_write(d)        (void)SPI_transfer(d)  // transmit one data byte
#define SPI_read()          SPI_transfer(0xff)     // receive one data byte
void SPI_writeBuffer(const uint8_t* buf, uint16_t len);
void SPI_readBuffer(uint8_t* buf, uint16_t len);

#ifdef __cplusplus
}
#endif
