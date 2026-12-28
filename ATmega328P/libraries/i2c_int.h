// ===================================================================================
// I2C Master Functions with Interrupt for ATmega8/48/88/168/328              * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// I2C_init()               Init I2C with defined clock rate (see below)
// I2C_start(addr)          I2C start transmission, addr must contain R/W bit
// I2C_restart(addr)        I2C restart transmission, addr must contain R/W bit
// I2C_write(b)             I2C transmit one data byte via I2C
// I2C_read(ack)            I2C receive one data byte from slave, ack=0: last byte
// I2C_stop()               I2C stop transmission
// I2C_busy()               Check if buffer transfer is ongoing
//
// I2C_sendBuffer(addr,buf,len) Send buffer (*buf) with length (len) to device (addr)
// I2C_getBuffer(addr,buf,len)  Receive buffer (*buf) with length (len) from (addr)
// I2C_writeBuffer(buf,len)     Write buffer (*buf) with length (len) via I2C and stop (interrupt)
// I2C_readBuffer(buf,len)      Read buffer (*buf) with length (len) via I2C and stop
//
// I2C pins:
// ---------
// I2C_NUM   0     1 (ATmega328PB only)
// SDA-pin  PC4   PE0
// SCL-pin  PC5   PE1
//
// I2C_writeBuffer() is interrupt driven (TWI master interrupt) and returns
// immediately; the buffer must not be changed until I2C_busy() returns 0. The STOP
// condition is sent by the interrupt service routine (also on NACK). All other
// functions wait until the transfer is finished. Global interrupts are enabled by
// I2C_init().
//
// The internal pull-up resistors are enabled, but external pull-up resistors
// (4k7 - 10k) are mandatory!
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// I2C Parameters
#define I2C_CLKRATE   400000    // I2C bus clock rate (Hz)
#define I2C_NUM       0         // I2C number (0, 1)

// I2C registers (internal)
#if   I2C_NUM == 0 && defined(TWCR0)    // ATmega328PB
  #define I2C_TWCR      TWCR0
  #define I2C_TWSR      TWSR0
  #define I2C_TWDR      TWDR0
  #define I2C_TWBR      TWBR0
  #define I2C_TWAR      TWAR0
#elif I2C_NUM == 1 && defined(TWCR1)
  #define I2C_TWCR      TWCR1
  #define I2C_TWSR      TWSR1
  #define I2C_TWDR      TWDR1
  #define I2C_TWBR      TWBR1
  #define I2C_TWAR      TWAR1
#elif I2C_NUM == 0
  #define I2C_TWCR      TWCR
  #define I2C_TWSR      TWSR
  #define I2C_TWDR      TWDR
  #define I2C_TWBR      TWBR
  #define I2C_TWAR      TWAR
#else
  #error Wrong I2C_NUM (TWI1 only on ATmega328PB)
#endif

// I2C Functions
void I2C_init(void);            // I2C init function
void I2C_start(uint8_t addr);   // I2C start transmission, addr must contain R/W bit
void I2C_restart(uint8_t addr); // I2C restart transmission
void I2C_write(uint8_t data);   // I2C transmit one data byte via I2C
uint8_t I2C_read(uint8_t ack);  // I2C receive one data byte from slave
void I2C_stop(void);            // I2C stop transmission

void I2C_writeBuffer(const uint8_t* buf, uint16_t len);
extern volatile uint8_t I2C_INT_busy;   // buffer transfer ongoing flag
#define I2C_busy()      (I2C_INT_busy)
void I2C_readBuffer(uint8_t* buf, uint16_t len);

#define I2C_sendBuffer(addr,buf,len)  do {I2C_start(addr); I2C_writeBuffer(buf,len);} while(0)
#define I2C_getBuffer(addr,buf,len)   do {I2C_start(addr); I2C_readBuffer(buf,len);} while(0)

#ifdef __cplusplus
}
#endif
